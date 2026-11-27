#ifndef CXX14_ATOMIC_HPP
#define CXX14_ATOMIC_HPP 1

/**
 * @file atomic.hpp
 * @brief cxx14 原子与锁模块：纯 C++98 头文件实现（允许使用编译器内建函数）。
 *
 * 本模块是 shared_ptr/weak_ptr 控制块的底层支撑：引用计数的原子加减、
 * “若引用计数非 0 则 +1”（add_ref_lock）语义、自旋锁与内存栅栏都收敛于此。
 * 与 type_traits 模块不同，本模块允许使用 GCC/Clang 的 __sync_* 与
 * __atomic_* 内建函数——在 C++98 语言层面没有任何可移植的无锁原语可用。
 *
 * ---------------------------------------------------------------------------
 * 一、后端分派策略（编译期选择，运行时零开销）
 * ---------------------------------------------------------------------------
 *  优先级  后端宏常量                             启用条件
 *  高      CXX14_ATOMIC_BACKEND_ATOMIC (2)        __atomic_* 可用
 *                                                 （GCC >= 4.7 / Clang 全系）
 *  中      CXX14_ATOMIC_BACKEND_SYNC   (1)        __sync_* 可用
 *                                                 （GCC >= 4.1 / Clang 全系）
 *  低      CXX14_ATOMIC_BACKEND_LOCK   (0)        仅在前两者都不可用时兜底；
 *                                                 另用于“目标宽度不保证无锁”
 *                                                 的类型（见第三节）
 *
 *  - __atomic_* 后端：顺序一致（__ATOMIC_SEQ_CST）实现，弱序实参逐字映射到
 *    __ATOMIC_RELAXED/CONSUME/ACQUIRE/RELEASE/ACQ_REL/SEQ_CST，语义与 C++11
 *    <atomic> 对齐（consume 在 GCC/Clang 上均退化为 acquire）。
 *  - __sync_* 后端：内建只有“全栅栏”一组原语，因此所有 memory_order 实参
 *    被接受但忽略，一律按“不低于 seq_cst”的强度实现（读/写前后各有
 *    __sync_synchronize 全栅栏）。语义安全，只是性能有损。
 *  - 锁后端：用全局自旋锁池保护普通内存访问，同样忽略 memory_order 实参。
 *    不保证异步信号安全，也不保证在可抢占的单核系统上不会自旋过久。
 *
 * 后端选择可以显式覆盖（主要用于测试三条路径，见文件末尾说明）：
 *    -DCXX14_FORCE_ATOMIC_BACKEND   强制 __atomic_* 后端
 *    -DCXX14_FORCE_SYNC_BACKEND     强制 __sync_*   后端
 *    -DCXX14_FORCE_LOCK_BACKEND     强制自旋锁后端
 *
 * ---------------------------------------------------------------------------
 * 二、编译期能力探测宏（对外可见，便于调用方按需分档）
 * ---------------------------------------------------------------------------
 *   CXX14_HAS_BUILTIN(x)                  __has_builtin(x) 的统一封装；
 *                                         老 GCC（如 6.4）没有该算子时恒为 0。
 *   CXX14_HAS_FEATURE(x)                  __has_feature(x) 的统一封装（Clang
 *                                         特性探测；非 Clang 编译器恒为 0）。
 *   CXX14_HAS_ATOMIC_BUILTINS             __atomic_* 是否可用（1/0）。
 *   CXX14_HAS_SYNC_BUILTINS               __sync_*   是否可用（1/0）。
 *   CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE     __atomic_always_lock_free 是否可用。
 *   CXX14_HAS_ATOMIC / CXX14_HAS_SYNC     上面两个完整名字的短别名。
 *   CXX14_ATOMIC_BACKEND                  本编译单元的默认后端常量（0/1/2）。
 *
 * ---------------------------------------------------------------------------
 * 三、8 字节原子与 32 位目标的链接风险（重要）
 * ---------------------------------------------------------------------------
 *  __atomic_* 对“编译器认为不保证无锁”的宽度不会报错，而是生成对
 *  libatomic 辅助符号（如 __atomic_load_8 / __atomic_fetch_add_8）的调用；
 *  若调用方未链接 -latomic，则表现为**编译通过、链接失败**（undefined
 *  reference）。典型目标：32 位 ARM（armv7 无 LPAE 时 64 位原子并非恒定
 *  无锁）、部分 32 位 MIPS/PowerPC 配置。
 *
 *  本头文件的处理方式：默认后端为 __atomic_* 且 __atomic_always_lock_free
 *  可用时，detail::selected_backend<T> 会用编译期常量
 *  __atomic_always_lock_free(sizeof(T), 0) 判断该宽度是否“恒定无锁”；
 *  为假时自动降级到自旋锁后端，从根上避免 libatomic 链接依赖。
 *  若目标编译器没有 __atomic_always_lock_free，则退化为保守判据
 *  sizeof(T) <= sizeof(void*)，超出者同样走锁后端。
 *
 *  调用方若要自己探测，可在编译期使用：
 *      #if __atomic_always_lock_free(8, 0)
 *          // 8 字节原子恒无锁，可直接用 __atomic_*_8
 *      #else
 *          // 需要 -latomic，或改用本模块的锁后端
 *      #endif
 *  __sync_* 的局限与此类似：__sync_*_8 在 32 位目标上可能落到 libgcc 的
 *  辅助符号甚至直接不支持；本模块的 sync 后端只用于 sizeof(T) <= 指针宽度
 *  的类型，更宽的类型走锁后端（见 detail::compile_time_lock_free）。
 *
 * ---------------------------------------------------------------------------
 * 四、x86 与 ARM 的内存序差异
 * ---------------------------------------------------------------------------
 *  x86/x86-64 是 TSO（Total Store Order）：普通 load 天然具有 acquire 语义，
 *  普通 store 天然具有 release 语义，唯一需要显式处理的是 StoreLoad 重排，
 *  因此 __atomic_thread_fence(SEQ_CST) 在 x86 上通常落成 mfence（或 lock
 *  前缀指令）。这意味着在 x86 上即使把内存序降级为 relaxed/acquire/release，
 *  实际硬件行为常常“看起来正确”，从而掩盖代码里缺失的栅栏。
 *
 *  ARM（含 AArch64）是弱内存模型：load 可以被重排到 store 之前，两个无关
 *  的 load 也可以互换。因此：
 *    * acquire 需要 LDAR/ldar 或 DMB ISH（ARMv7 用 dmb ish），
 *      release 需要 STLR/stlr 或 DMB ISH；
 *    * CAS / fetch_add 由 LL/SC（ldxr/stxr）或 LSE 原子指令实现，
 *      高竞争下会因 stxr 失败而重试，性能和公平性都与 x86 的 lock cmpxchg
 *      不同；自旋锁循环中应插入 yield（本模块已按架构插入 pause/yield）；
 *    * 32 位 ARM 上 8 字节原子需要内建辅助（见上节）。
 *  结论：本模块统一按 seq_cst 提供原子操作；不要在 x86 上测试通过就假设
 *  ARM 上弱序实现是对的——这是移植 shared_ptr 时最常见的坑。
 *
 * ---------------------------------------------------------------------------
 * 五、C++98 约束与已知局限
 * ---------------------------------------------------------------------------
 *  * 无 constexpr / noexcept / =delete / alignas / 变参模板，全部用 C++98
 *    等价写法（私有拷贝声明、显式构造、默认实参、模板分派）。
 *  * atomic<T> 仅支持整型（含 char/bool/long 等，具体以编译器内建支持为准）
 *    与指针 atomic<T*>；浮点、聚合类型请勿使用（锁后端不会替你报错）。
 *  * atomic<T> 与 atomic_flag 不可拷贝/赋值（与 C++11 语义一致）。
 *  * 没有 ATOMIC_VAR_INIT 宏：C++98 用直接初始化 atomic<int> a(0); 即可。
 *  * 锁后端的“静态锁池”在静态初始化阶段构造；静态存储期对象先做零初始化，
 *    因此即使其他 TU 的静态初始化早于锁池构造函数，锁字也已经是 0。
 *  * is_lock_free() 依据编译期 __atomic_always_lock_free 判断，结果为
 *    “恒定无锁”而非“本次调用恰好走了原子指令”；锁后端恒返回 false。
 *  * 本模块不提供 atomic<T>::wait/notify，也不提供 shared_ptr 的原子自由
 *    函数本身（那属于 shared_ptr_atomic 模块），只提供它们所需的基础件。
 *
 * ---------------------------------------------------------------------------
 * 六、供 shared_ptr 控制块使用的 detail 接口
 * ---------------------------------------------------------------------------
 *  cxx14::detail::refcount_ops<T>（T 为计数整型，通常是 int/long）：
 *    - load(address)                     acquire 语义读计数
 *    - load_relaxed(address)             relaxed 语义读计数（use_count 用）
 *    - increment(address)                计数 +1（add_ref 语义）
 *    - decrement_and_test(address)       “-1 且判断是否归零”，返回 true 表示
 *                                        本次递减是最后一个强引用（old == 1）
 *    - add_ref_lock(address)             CAS 循环：计数非 0 才 +1，返回 false
 *                                        表示已归零（weak_ptr::lock 的失败路径）
 *
 * ---------------------------------------------------------------------------
 * 七、验证方式（本仓库）
 * ---------------------------------------------------------------------------
 *   g++     -std=c++98 -Wall -Wextra -pedantic src/tests/atomic_test.cpp
 *   clang++ -std=c++98 -Wall -Wextra -pedantic src/tests/atomic_test.cpp
 *   三种后端路径可分别加 -DCXX14_FORCE_{ATOMIC,SYNC,LOCK}_BACKEND 重跑，
 *   自测 TU 对三条路径都保持可编译、可运行。
 */

#include <cstddef>

/* ======================================================================
 * 0. 编译器与内建能力探测
 * ====================================================================== */

/* ---- 编译器品牌（只用于诊断输出，后端一律按能力判据分派）---- */
#if defined(__clang__)
# define CXX14_COMPILER_CLANG __clang_major__
#elif defined(__GNUC__)
# define CXX14_COMPILER_GCC __GNUC__
#endif

/* ---- CXX14_HAS_BUILTIN(x)：__has_builtin 的统一封装 ----
 * Clang 全系、GCC 10+ 提供 __has_builtin；老 GCC（如 6.4）没有该算子，
 * 此时统一视为 0，能力改由 __GNUC__ 版本号分档（见下）。
 * 调用方只应把本宏用在 #if 里，不要把它当运行期表达式。 */
#if defined(__has_builtin)
# define CXX14_HAS_BUILTIN(x) __has_builtin(x)
#else
# define CXX14_HAS_BUILTIN(x) 0
#endif

/* ---- CXX14_HAS_FEATURE(x)：__has_feature 的统一封装 ----
 * Clang 用 __has_feature 探测语言特性（如 cxx_rvalue_references）；
 * GCC 没有该算子，统一回 0。 */
#if defined(__has_feature)
# define CXX14_HAS_FEATURE(x) __has_feature(x)
#else
# define CXX14_HAS_FEATURE(x) 0
#endif

/* ---- __sync_*：GCC 4.1 引入，Clang 全系支持 ---- */
#if defined(CXX14_HAS_SYNC_BUILTINS)
  /* 允许构建方显式覆盖（例如关掉探测以测试降级路径）。 */
#elif defined(__clang__) \
      || (defined(__GNUC__) && ((__GNUC__ > 4) || (__GNUC__ == 4 && __GNUC_MINOR__ >= 1)))
# define CXX14_HAS_SYNC_BUILTINS 1
#else
# define CXX14_HAS_SYNC_BUILTINS 0
#endif

/* ---- __atomic_*：GCC 4.7 引入，Clang 3.1 起提供 ----
 * Clang 走 __has_builtin 逐个确认；GCC 走版本号（4.7+ 全系都有这组内建）。 */
#if defined(CXX14_HAS_ATOMIC_BUILTINS)
  /* 允许构建方显式覆盖。 */
#elif defined(__clang__)
# if CXX14_HAS_BUILTIN(__atomic_load_n) \
  && CXX14_HAS_BUILTIN(__atomic_store_n) \
  && CXX14_HAS_BUILTIN(__atomic_exchange_n) \
  && CXX14_HAS_BUILTIN(__atomic_compare_exchange_n) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_add) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_sub)
#  define CXX14_HAS_ATOMIC_BUILTINS 1
# else
#  define CXX14_HAS_ATOMIC_BUILTINS 0
# endif
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 407)
# define CXX14_HAS_ATOMIC_BUILTINS 1
#else
# define CXX14_HAS_ATOMIC_BUILTINS 0
#endif

/* ---- __atomic_always_lock_free(尺寸, 地址)：编译期判断某宽度是否恒无锁 ----
 * 用于避免“编译通过、链接时缺 libatomic”的 8 字节原子陷阱（见文件头第三节）。 */
#if defined(CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE)
  /* 允许构建方显式覆盖。 */
#elif CXX14_HAS_ATOMIC_BUILTINS \
      && (CXX14_HAS_BUILTIN(__atomic_always_lock_free) \
          || (defined(__GNUC__) && !defined(__clang__) \
              && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 407)))
# define CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE 1
#else
# define CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE 0
#endif

/* ---- 短别名（任务书写法 CXX14_HAS_ATOMIC / CXX14_HAS_SYNC）---- */
#define CXX14_HAS_ATOMIC CXX14_HAS_ATOMIC_BUILTINS
#define CXX14_HAS_SYNC   CXX14_HAS_SYNC_BUILTINS

/* 既无 __atomic_* 也无 __sync_* 时无法保证任何原子性：明确报错，拒绝静默退化。
 * （MSVC 的 Interlocked* 后端尚未移植，同样落在这里。） */
#if !CXX14_HAS_ATOMIC_BUILTINS && !CXX14_HAS_SYNC_BUILTINS
# error "cxx14/atomic/atomic.hpp: 当前编译器既不提供 __atomic_* 也不提供 __sync_*，无法实现原子操作与自旋锁（MSVC 等平台尚未移植）。"
#endif

/* ---- 后端标识 ---- */
#define CXX14_ATOMIC_BACKEND_LOCK   0
#define CXX14_ATOMIC_BACKEND_SYNC   1
#define CXX14_ATOMIC_BACKEND_ATOMIC 2

/* ---- 默认后端：__atomic_* > __sync_* > 锁 ---- */
#if defined(CXX14_FORCE_LOCK_BACKEND)
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_LOCK
#elif defined(CXX14_FORCE_SYNC_BACKEND)
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_SYNC
#elif defined(CXX14_FORCE_ATOMIC_BACKEND)
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_ATOMIC
#elif CXX14_HAS_ATOMIC_BUILTINS
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_ATOMIC
#else
# define CXX14_ATOMIC_BACKEND CXX14_ATOMIC_BACKEND_SYNC
#endif

#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_SYNC) && !CXX14_HAS_SYNC_BUILTINS
# error "CXX14_FORCE_SYNC_BACKEND: 目标编译器没有 __sync_* 内建，无法启用 sync 后端。"
#endif
#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_ATOMIC) && !CXX14_HAS_ATOMIC_BUILTINS
# error "CXX14_FORCE_ATOMIC_BACKEND: 目标编译器没有 __atomic_* 内建，无法启用 atomic 后端。"
#endif

/* ---- 自旋等待提示：x86 用 pause，ARM 用 yield，其他架构空转 ---- */
#if defined(__i386__) || defined(__x86_64__)
# define CXX14_CPU_RELAX() __asm__ __volatile__("pause" ::: "memory")
#elif defined(__aarch64__) || defined(__arm__)
# define CXX14_CPU_RELAX() __asm__ __volatile__("yield" ::: "memory")
#else
# define CXX14_CPU_RELAX() ((void)0)
#endif

namespace cxx14
{

/* ======================================================================
 * 1. 内存序词汇表
 * ====================================================================== */

/**
 * @brief std::memory_order 的 C++98 替身（[atomics.order] 逐条对译）。
 *
 * 只保证“按请求的强度或更强”实现：__atomic_* 后端逐档映射；__sync_* 与锁
 * 后端一律按 seq_cst 实现（弱序实参被接受但不降级）。取值与 GCC/Clang 的
 * __ATOMIC_* 常量一一对应，便于下方显式 switch 映射。
 */
enum memory_order
{
	memory_order_relaxed = 0,
	memory_order_consume = 1,
	memory_order_acquire = 2,
	memory_order_release = 3,
	memory_order_acq_rel = 4,
	memory_order_seq_cst = 5
};

namespace detail
{

#if CXX14_HAS_ATOMIC_BUILTINS
/**
 * @brief 把 memory_order 映射为编译器 __ATOMIC_* 常量。
 *
 * 实际上两者取值相同，这里仍显式 switch：语义意图清楚，且将来某编译器若
 * 改变取值也不会静默错位。非法值兜底为 SEQ_CST（宁强勿弱）。
 */
inline int to_builtin_order(memory_order order)
{
	switch (order)
	{
	case memory_order_relaxed:
		return __ATOMIC_RELAXED;
	case memory_order_consume:
		return __ATOMIC_CONSUME;
	case memory_order_acquire:
		return __ATOMIC_ACQUIRE;
	case memory_order_release:
		return __ATOMIC_RELEASE;
	case memory_order_acq_rel:
		return __ATOMIC_ACQ_REL;
	case memory_order_seq_cst:
		return __ATOMIC_SEQ_CST;
	}
	return __ATOMIC_SEQ_CST;
}
#endif // CXX14_HAS_ATOMIC_BUILTINS

} // namespace detail

/* ======================================================================
 * 2. 自旋锁与 lock_guard
 * ====================================================================== */

/**
 * @brief 不可重入、不可拷贝的自旋锁。
 *
 * 实现优先用 __atomic_test_and_set/__atomic_clear（acquire/release），退化
 * 到 __sync_lock_test_and_set/__sync_lock_release（全栅栏）。自旋体按架构插入
 * pause（x86）或 yield（ARM）以降低总线/流水线压力。
 *
 * 用途：仅作为锁后端与 shared_ptr 控制块的可选互斥；临界区必须极短。
 * 局限：不保证异步信号安全；在可抢占的单核系统上，持锁线程被抢占时其他
 * 线程会一直空转（真机请评估）。
 */
class spinlock
{
public:
	spinlock() : _M_lock(0) { }
	~spinlock() { }

	/// 获得锁；已被占用时忙等。
	void lock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		while (__atomic_test_and_set(&_M_lock, __ATOMIC_ACQUIRE))
			CXX14_CPU_RELAX();
#else
		while (__sync_lock_test_and_set(&_M_lock, 1))
			CXX14_CPU_RELAX();
#endif
	}

	/// 尝试获得锁；成功返回 true。
	bool try_lock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		return !__atomic_test_and_set(&_M_lock, __ATOMIC_ACQUIRE);
#else
		return __sync_lock_test_and_set(&_M_lock, 1) == 0;
#endif
	}

	/// 释放锁（release 语义）。
	void unlock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		__atomic_clear(&_M_lock, __ATOMIC_RELEASE);
#else
		__sync_lock_release(&_M_lock);
#endif
	}

private:
	spinlock(const spinlock&);
	spinlock& operator=(const spinlock&);

	unsigned char _M_lock; // 0 = 空闲，1 = 已占用
};

/**
 * @brief 作用域锁：构造时 lock()，析构时 unlock()。
 *
 * 只要求 Lock 提供 lock()/unlock()；对 cxx14::spinlock、pthread_mutex_t 的
 * 薄封装等均适用。不可拷贝、不可移动（C++98 无移动语义）。
 */
template <typename Lock>
class lock_guard
{
public:
	explicit lock_guard(Lock& lock) : _M_lock(lock) { _M_lock.lock(); }
	~lock_guard() { _M_lock.unlock(); }

private:
	lock_guard(const lock_guard&);
	lock_guard& operator=(const lock_guard&);

	Lock& _M_lock;
};

namespace detail
{

/* ======================================================================
 * 3. 后端标识与“按类型选择后端”
 * ====================================================================== */

enum atomic_backend_id
{
	atomic_backend_lock = 0,
	atomic_backend_sync = 1,
	atomic_backend_atomic = 2
};

/**
 * @brief 锁后端使用的自旋锁池：按对象地址散列到若干把锁。
 *
 * 为什么不用“每个 atomic 对象内嵌一把锁”：那会让 atomic<T> 的大小不再是
 * sizeof(T)，破坏控制块布局；锁后端本就是极少数平台的兜底，固定大小池足够。
 *
 * 静态初始化安全：静态存储期对象先零初始化，再跑构造函数；即便别的 TU 的
 * 静态初始化在本池构造之前就用到了锁，锁字也已经处于 0（空闲）状态。
 */
template <typename Tag>
struct spinlock_pool
{
	enum { lock_count = 64 };

	/// 按地址（16 字节粒度）散列到池中一把锁；不同对象共享同一把锁也正确。
	static spinlock& select(const void* address)
	{
		std::size_t index = reinterpret_cast<std::size_t>(address) >> 4;
		return locks_[index & (lock_count - 1)];
	}

private:
	static spinlock locks_[lock_count];
};

template <typename Tag>
spinlock spinlock_pool<Tag>::locks_[spinlock_pool<Tag>::lock_count];

/// 锁池标签（全模块共用一个池）。
struct atomic_lock_pool_tag
{
};

typedef spinlock_pool<atomic_lock_pool_tag> atomic_lock_pool;

/**
 * @brief 编译期“该类型原子宽度是否恒定无锁”的判据。
 *
 * 有 __atomic_always_lock_free 时直接问编译器（这才是判断 8 字节原子会不会
 * 拖进 libatomic 的可靠办法）；没有时按“不宽于指针”的保守判据近似。
 */
#if CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE
template <typename T>
struct compile_time_lock_free
{
	enum { value = __atomic_always_lock_free(sizeof(T), 0) ? 1 : 0 };
};
#else
template <typename T>
struct compile_time_lock_free
{
	enum { value = (sizeof(T) <= sizeof(void*)) ? 1 : 0 };
};
#endif

/**
 * @brief 单个类型 T 的后端选择：默认后端 + 非恒定无锁时降级到锁后端。
 *
 * 例如 32 位 ARM 上 T = 8 字节类型：__atomic_* 后端会生成 libatomic 调用，
 * 这里在编译期就换成自旋锁后端，避免“链接失败”。显式 -D 强制后端时不做
 * 这一降级（便于测试/诊断，风险由调用方承担）。
 */
template <typename T>
struct selected_backend
{
#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_ATOMIC) \
    && CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_ATOMIC
		            : CXX14_ATOMIC_BACKEND_LOCK
	};
#else
	enum { value = CXX14_ATOMIC_BACKEND };
#endif
};

/* ======================================================================
 * 4. 三套后端原语
 * ====================================================================== */

/**
 * @brief 后端原语表：Backend 为上面的 atomic_backend_id，T 为整型或指针。
 *
 * 每个后端提供同一组静态函数，签名统一（顺序一致/带序两用）：
 *   load(const T*, memory_order) -> T
 *   store(T*, T, memory_order)
 *   exchange(T*, T, memory_order) -> T
 *   compare_exchange(T*, T&, T, success_order, failure_order) -> bool
 *   fetch_add(T*, T, memory_order) -> T（返回旧值）
 *   fetch_sub(T*, T, memory_order) -> T（返回旧值）
 *
 * 只声明主模板、不给定义：某个后端未启用时若被误用，会在实例化处报错。
 */
template <int Backend, typename T>
struct atomic_ops;

#if CXX14_HAS_ATOMIC_BUILTINS
/// __atomic_* 后端：弱序逐档映射，语义与 C++11 <atomic> 一致。
template <typename T>
struct atomic_ops<atomic_backend_atomic, T>
{
	static T load(const T* address, memory_order order)
	{
		return __atomic_load_n(const_cast<T*>(address), to_builtin_order(order));
	}

	static void store(T* address, T value, memory_order order)
	{
		__atomic_store_n(address, value, to_builtin_order(order));
	}

	static T exchange(T* address, T value, memory_order order)
	{
		return __atomic_exchange_n(address, value, to_builtin_order(order));
	}

	static bool compare_exchange(T* address, T& expected, T desired,
	                             memory_order success, memory_order failure)
	{
		return __atomic_compare_exchange_n(address, &expected, desired, 0,
		                                   to_builtin_order(success),
		                                   to_builtin_order(failure));
	}

	static T fetch_add(T* address, T value, memory_order order)
	{
		return __atomic_fetch_add(address, value, to_builtin_order(order));
	}

	static T fetch_sub(T* address, T value, memory_order order)
	{
		return __atomic_fetch_sub(address, value, to_builtin_order(order));
	}
};
#endif // CXX14_HAS_ATOMIC_BUILTINS

#if CXX14_HAS_SYNC_BUILTINS
/// __sync_* 后端：只有全栅栏原语，memory_order 实参被忽略（一律按 seq_cst 实现）。
template <typename T>
struct atomic_ops<atomic_backend_sync, T>
{
	static T load(const T* address, memory_order order)
	{
		(void)order;
		__sync_synchronize();
		T value = *address;
		__sync_synchronize();
		return value;
	}

	static void store(T* address, T value, memory_order order)
	{
		(void)order;
		__sync_synchronize();
		*address = value;
		__sync_synchronize();
	}

	static T exchange(T* address, T value, memory_order order)
	{
		(void)order;
		T old = load(address, memory_order_seq_cst);
		while (!compare_exchange(address, old, value,
		                         memory_order_seq_cst, memory_order_seq_cst))
		{
			// compare_exchange 失败时已把最新值写回 old，直接重试。
		}
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired,
	                             memory_order success, memory_order failure)
	{
		(void)success;
		(void)failure;
		__sync_synchronize();
		T old = __sync_val_compare_and_swap(address, expected, desired);
		__sync_synchronize();
		if (old == expected)
			return true;
		expected = old; // 失败：按 C++11 语义把当前值写回 expected
		return false;
	}

	static T fetch_add(T* address, T value, memory_order order)
	{
		(void)order;
		__sync_synchronize();
		T old = __sync_fetch_and_add(address, value);
		__sync_synchronize();
		return old;
	}

	static T fetch_sub(T* address, T value, memory_order order)
	{
		(void)order;
		__sync_synchronize();
		T old = __sync_fetch_and_sub(address, value);
		__sync_synchronize();
		return old;
	}
};
#endif // CXX14_HAS_SYNC_BUILTINS

/// 锁后端：用全局自旋锁池保护普通读写；memory_order 实参被忽略。
template <typename T>
struct atomic_ops<atomic_backend_lock, T>
{
	static spinlock& mutex_for(const void* address)
	{
		return atomic_lock_pool::select(address);
	}

	static T load(const T* address, memory_order order)
	{
		(void)order;
		lock_guard<spinlock> guard(mutex_for(address));
		return *address;
	}

	static void store(T* address, T value, memory_order order)
	{
		(void)order;
		lock_guard<spinlock> guard(mutex_for(address));
		*address = value;
	}

	static T exchange(T* address, T value, memory_order order)
	{
		(void)order;
		lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = value;
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired,
	                             memory_order success, memory_order failure)
	{
		(void)success;
		(void)failure;
		lock_guard<spinlock> guard(mutex_for(address));
		if (*address == expected)
		{
			*address = desired;
			return true;
		}
		expected = *address;
		return false;
	}

	static T fetch_add(T* address, T value, memory_order order)
	{
		(void)order;
		lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old + value);
		return old;
	}

	static T fetch_sub(T* address, T value, memory_order order)
	{
		(void)order;
		lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old - value);
		return old;
	}
};

} // namespace detail

/* ======================================================================
 * 5. atomic<T>（整型）
 * ====================================================================== */

/**
 * @brief C++98 版 std::atomic<T>（T 为整型）。
 *
 * 接口：load/store/exchange/compare_exchange_strong/weak/fetch_add/fetch_sub、
 * operator++/--/+=/-=、operator T()、operator=(T)、is_lock_free()。
 *
 * 语义要点（与 C++11 对齐）：
 *  - compare_exchange_* 失败时把“当前值”写回 expected，并返回 false；
 *  - fetch_add/fetch_sub 返回**旧值**；
 *  - weak 版本允许伪失败，本实现不主动制造伪失败（合法且易于使用）；
 *  - 失败序实参不得为 release/acq_rel（C++11 限制），本实现不做运行期校验，
 *    由调用方与后端内建共同约束；
 *  - 对象不可拷贝，初始化一律用直接初始化：atomic<int> a(0);
 *  - bool 只建议用 load/store/exchange/CAS；算术操作对 bool 无意义，
 *    与 std::atomic<bool> 一致不保证可用（浮点/聚合类型请勿使用）。
 */
template <typename T>
class atomic
{
private:
	typedef detail::atomic_ops<detail::selected_backend<T>::value, T> _Ops;

public:
	atomic() : _M_value(0) { }
	explicit atomic(T value) : _M_value(value) { }

	/// 该类型的原子操作是否恒定无锁（依据编译期判据，非运行期探测）。
	bool is_lock_free() const
	{
		return static_cast<int>(detail::selected_backend<T>::value)
		       != static_cast<int>(detail::atomic_backend_lock);
	}

	T load(memory_order order = memory_order_seq_cst) const
	{
		return _Ops::load(&_M_value, order);
	}

	void store(T value, memory_order order = memory_order_seq_cst)
	{
		_Ops::store(&_M_value, value, order);
	}

	T exchange(T value, memory_order order = memory_order_seq_cst)
	{
		return _Ops::exchange(&_M_value, value, order);
	}

	bool compare_exchange_strong(T& expected, T desired)
	{
		return _Ops::compare_exchange(&_M_value, expected, desired,
		                              memory_order_seq_cst,
		                              memory_order_seq_cst);
	}

	bool compare_exchange_strong(T& expected, T desired,
	                             memory_order success, memory_order failure)
	{
		return _Ops::compare_exchange(&_M_value, expected, desired,
		                              success, failure);
	}

	bool compare_exchange_weak(T& expected, T desired)
	{
		return _Ops::compare_exchange(&_M_value, expected, desired,
		                              memory_order_seq_cst,
		                              memory_order_seq_cst);
	}

	bool compare_exchange_weak(T& expected, T desired,
	                           memory_order success, memory_order failure)
	{
		return _Ops::compare_exchange(&_M_value, expected, desired,
		                              success, failure);
	}

	T fetch_add(T value, memory_order order = memory_order_seq_cst)
	{
		return _Ops::fetch_add(&_M_value, value, order);
	}

	T fetch_sub(T value, memory_order order = memory_order_seq_cst)
	{
		return _Ops::fetch_sub(&_M_value, value, order);
	}

	T operator++()
	{
		return static_cast<T>(fetch_add(1) + 1); // 前缀：返回新值
	}

	T operator++(int)
	{
		return fetch_add(1); // 后缀：返回旧值
	}

	T operator--()
	{
		return static_cast<T>(fetch_sub(1) - 1);
	}

	T operator--(int)
	{
		return fetch_sub(1);
	}

	T operator+=(T value)
	{
		return static_cast<T>(fetch_add(value) + value);
	}

	T operator-=(T value)
	{
		return static_cast<T>(fetch_sub(value) - value);
	}

	/// 隐式读：int x = a; 等价于 a.load()。
	operator T() const
	{
		return load();
	}

	/// 隐式写：a = 1; 等价于 a.store(1)。
	T operator=(T value)
	{
		store(value);
		return value;
	}

private:
	atomic(const atomic&);
	atomic& operator=(const atomic&);

	T _M_value;
};

/* ======================================================================
 * 6. atomic<T>（指针特化）
 * ====================================================================== */

/**
 * @brief C++98 版 std::atomic<T*>：load/store/exchange/CAS 走统一后端，
 *        fetch_add/fetch_sub 采用 CAS 循环（避免各后端对“指针加法”支持不一）。
 *
 * 注意：fetch_add 的位移量类型为 std::ptrdiff_t，返回旧指针。
 * 与 std::atomic 一样，void* 形制只有 load/store/exchange/CAS；对 void* 调用
 * fetch_add/fetch_sub 会因 void* 无指针算术而编译失败（不提供该操作）。
 */
template <typename T>
class atomic<T*>
{
private:
	typedef detail::atomic_ops<detail::selected_backend<T*>::value, T*> _Ops;

public:
	atomic() : _M_value(0) { }
	explicit atomic(T* value) : _M_value(value) { }

	bool is_lock_free() const
	{
		return static_cast<int>(detail::selected_backend<T*>::value)
		       != static_cast<int>(detail::atomic_backend_lock);
	}

	T* load(memory_order order = memory_order_seq_cst) const
	{
		return _Ops::load(&_M_value, order);
	}

	void store(T* value, memory_order order = memory_order_seq_cst)
	{
		_Ops::store(&_M_value, value, order);
	}

	T* exchange(T* value, memory_order order = memory_order_seq_cst)
	{
		return _Ops::exchange(&_M_value, value, order);
	}

	bool compare_exchange_strong(T*& expected, T* desired)
	{
		return _Ops::compare_exchange(&_M_value, expected, desired,
		                              memory_order_seq_cst,
		                              memory_order_seq_cst);
	}

	bool compare_exchange_strong(T*& expected, T* desired,
	                             memory_order success, memory_order failure)
	{
		return _Ops::compare_exchange(&_M_value, expected, desired,
		                              success, failure);
	}

	bool compare_exchange_weak(T*& expected, T* desired)
	{
		return _Ops::compare_exchange(&_M_value, expected, desired,
		                              memory_order_seq_cst,
		                              memory_order_seq_cst);
	}

	bool compare_exchange_weak(T*& expected, T* desired,
	                           memory_order success, memory_order failure)
	{
		return _Ops::compare_exchange(&_M_value, expected, desired,
		                              success, failure);
	}

	/// 指针加法（按 T 的元素大小缩放），返回旧指针。
	T* fetch_add(std::ptrdiff_t delta,
	             memory_order order = memory_order_seq_cst)
	{
		T* old = load(memory_order_relaxed);
		while (!compare_exchange_weak(old, old + delta, order,
		                              memory_order_relaxed))
		{
			// compare_exchange_weak 失败时已把最新指针写回 old。
		}
		return old;
	}

	T* fetch_sub(std::ptrdiff_t delta,
	             memory_order order = memory_order_seq_cst)
	{
		T* old = load(memory_order_relaxed);
		while (!compare_exchange_weak(old, old - delta, order,
		                              memory_order_relaxed))
		{
		}
		return old;
	}

	T* operator++()
	{
		return fetch_add(1) + 1;
	}

	T* operator++(int)
	{
		return fetch_add(1);
	}

	T* operator--()
	{
		return fetch_sub(1) - 1;
	}

	T* operator--(int)
	{
		return fetch_sub(1);
	}

	T* operator+=(std::ptrdiff_t delta)
	{
		return fetch_add(delta) + delta;
	}

	T* operator-=(std::ptrdiff_t delta)
	{
		return fetch_sub(delta) - delta;
	}

	operator T*() const
	{
		return load();
	}

	T* operator=(T* value)
	{
		store(value);
		return value;
	}

private:
	atomic(const atomic&);
	atomic& operator=(const atomic&);

	T* _M_value;
};

/* ======================================================================
 * 7. atomic_flag
 * ====================================================================== */

/**
 * @brief C++98 版 std::atomic_flag：最简单的“置位-清除”原子标志。
 *
 * 直接使用可用的最底层原语（__atomic_test_and_set/__atomic_clear 优先，
 * __sync_* 全栅栏退化），与 atomic<T> 的锁后端选择无关——自旋锁本身也
 * 依赖这一原语，不能反过来依赖锁后端。默认构造即清零，因此 C++98 下
 * 不需要也不提供 ATOMIC_FLAG_INIT：直接 atomic_flag f; 即可。
 */
class atomic_flag
{
public:
	atomic_flag() : _M_flag(0) { }

	/// 置位并返回旧值（true 表示原来已置位）。默认 seq_cst。
	bool test_and_set(memory_order order = memory_order_seq_cst)
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		return __atomic_test_and_set(&_M_flag, detail::to_builtin_order(order));
#else
		(void)order;
		__sync_synchronize();
		unsigned char old = __sync_lock_test_and_set(&_M_flag, 1);
		__sync_synchronize();
		return old != 0;
#endif
	}

	/// 清零（release 语义）。
	void clear(memory_order order = memory_order_seq_cst)
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		__atomic_clear(&_M_flag, detail::to_builtin_order(order));
#else
		(void)order;
		__sync_synchronize();
		_M_flag = 0;
		__sync_synchronize();
#endif
	}

private:
	atomic_flag(const atomic_flag&);
	atomic_flag& operator=(const atomic_flag&);

	unsigned char _M_flag;
};

/* ======================================================================
 * 8. 栅栏
 * ====================================================================== */

/**
 * @brief 线程间内存栅栏（相当于 std::atomic_thread_fence）。
 *
 * __atomic_* 后端逐档映射；__sync_* 后端只能用全栅栏 __sync_synchronize，
 * 因此任何记忆序实参都会得到不弱于 seq_cst 的栅栏。
 */
inline void atomic_thread_fence(memory_order order)
{
#if CXX14_HAS_ATOMIC_BUILTINS
	__atomic_thread_fence(detail::to_builtin_order(order));
#else
	(void)order;
	__sync_synchronize();
#endif
}

/**
 * @brief 编译器栅栏（相当于 std::atomic_signal_fence），不产生硬件栅栏。
 *
 * 无 __atomic_signal_fence 时退化为空 asm 的 "memory" clobber（仅约束编译器）。
 */
inline void atomic_signal_fence(memory_order order)
{
#if CXX14_HAS_ATOMIC_BUILTINS
	__atomic_signal_fence(detail::to_builtin_order(order));
#else
	(void)order;
	__asm__ __volatile__("" ::: "memory");
#endif
}

/* ======================================================================
 * 9. 原子自由函数（供 shared_ptr_atomic 一类调用点使用）
 * ====================================================================== */

/// 等价于 object->load()。
template <typename T>
inline T atomic_load(const atomic<T>* object)
{
	return object->load();
}

template <typename T>
inline T atomic_load_explicit(const atomic<T>* object, memory_order order)
{
	return object->load(order);
}

/// 等价于 object->store(desired)。
template <typename T>
inline void atomic_store(atomic<T>* object, T desired)
{
	object->store(desired);
}

template <typename T>
inline void atomic_store_explicit(atomic<T>* object, T desired,
                                  memory_order order)
{
	object->store(desired, order);
}

/// 等价于 object->exchange(desired)。
template <typename T>
inline T atomic_exchange(atomic<T>* object, T desired)
{
	return object->exchange(desired);
}

template <typename T>
inline T atomic_exchange_explicit(atomic<T>* object, T desired,
                                  memory_order order)
{
	return object->exchange(desired, order);
}

/// 等价于 object->compare_exchange_strong(*expected, desired)。
template <typename T>
inline bool atomic_compare_exchange_strong(atomic<T>* object, T* expected,
                                           T desired)
{
	return object->compare_exchange_strong(*expected, desired);
}

template <typename T>
inline bool atomic_compare_exchange_strong_explicit(atomic<T>* object,
                                                    T* expected, T desired,
                                                    memory_order success,
                                                    memory_order failure)
{
	return object->compare_exchange_strong(*expected, desired, success,
	                                       failure);
}

template <typename T>
inline bool atomic_compare_exchange_weak(atomic<T>* object, T* expected,
                                         T desired)
{
	return object->compare_exchange_weak(*expected, desired);
}

template <typename T>
inline bool atomic_compare_exchange_weak_explicit(atomic<T>* object,
                                                  T* expected, T desired,
                                                  memory_order success,
                                                  memory_order failure)
{
	return object->compare_exchange_weak(*expected, desired, success, failure);
}

inline bool atomic_flag_test_and_set(atomic_flag* object)
{
	return object->test_and_set();
}

inline bool atomic_flag_test_and_set_explicit(atomic_flag* object,
                                             memory_order order)
{
	return object->test_and_set(order);
}

inline void atomic_flag_clear(atomic_flag* object)
{
	object->clear();
}

inline void atomic_flag_clear_explicit(atomic_flag* object, memory_order order)
{
	object->clear(order);
}

/* ======================================================================
 * 10. shared_ptr 控制块底层接口（detail）
 * ====================================================================== */

namespace detail
{

/**
 * @brief 引用计数原语（供 shared_ptr/weak_ptr 控制块使用）。
 *
 * T 为计数整型（GCC 基线用 int/long 均可）。语义对齐 libstdc++ 的
 * _Sp_counted_base::_M_add_ref_copy / _M_release / _M_add_ref_lock：
 *  - increment:            强/弱引用 +1；
 *  - decrement_and_test:   -1 并判断是否归零（用 fetch_sub 返回的**旧值**判
 *                          断，避免与并发加引用竞争）；
 *  - add_ref_lock:         CAS 循环实现“非 0 才 +1”，用于 weak_ptr::lock；
 *                          返回 false 表示计数已归零（调用方应抛
 *                          bad_weak_ptr 或返回空 shared_ptr）。
 *
 * 计数归零后的 dispose/destroy 动作仍由控制块自己完成（本层不涉及）。
 */
template <typename T>
struct refcount_ops
{
private:
	typedef atomic_ops<selected_backend<T>::value, T> _Ops;

public:
	/// acquire 语义读计数。
	static T load(const T* address)
	{
		return _Ops::load(address, memory_order_acquire);
	}

	/// relaxed 语义读计数（对应 libstdc++ _M_get_use_count 的取值口径；
	/// 只做“看一眼”，不建立同步关系）。
	static T load_relaxed(const T* address)
	{
		return _Ops::load(address, memory_order_relaxed);
	}

	/// 计数 +1（add_ref 语义，全栅栏以保证发布后被其他线程看见）。
	static void increment(T* address)
	{
		_Ops::fetch_add(address, T(1), memory_order_seq_cst);
	}

	/// 计数 -1；返回 true 表示本次递减把计数归零（旧值 == 1）。
	static bool decrement_and_test(T* address)
	{
		return _Ops::fetch_sub(address, T(1), memory_order_acq_rel) == T(1);
	}

	/**
	 * @brief “若引用计数非 0 则 +1”（add_ref_lock 语义）。
	 * @return true 表示成功 +1；false 表示计数为 0（未修改计数）。
	 */
	static bool add_ref_lock(T* address)
	{
		T expected = _Ops::load(address, memory_order_acquire);
		for (;;)
		{
			if (expected == T(0))
				return false;
			if (_Ops::compare_exchange(address, expected, T(expected + 1),
			                           memory_order_acq_rel,
			                           memory_order_relaxed))
				return true;
			// CAS 失败：expected 已被写回最新值，直接重试。
		}
	}
};

} // namespace detail

} // namespace cxx14

#endif // CXX14_ATOMIC_HPP

#include <cxx14/detail/pre47_compat.hpp>
