#ifndef CXX14_ATOMIC_HPP
#define CXX14_ATOMIC_HPP 1

/**
 * @file atomic.hpp
 * @brief cxx14 原子与锁模块：纯 C++98 头文件实现（允许使用编译器内建函数），
 *        公开面按 GCC 6.4 libstdc++ 的 C++14 <atomic> 对齐。
 *
 * 本模块原为 shared_ptr/weak_ptr 控制块的底层支撑（引用计数原子加减、
 * add_ref_lock、自旋锁、内存栅栏），本轮把**公开接口**扩展到 C++14 <atomic>
 * 的可模拟范围：memory_order/fence、atomic<T>（原生标量 + 其它平凡可拷贝类型）、
 * atomic<T*>、atomic_flag、整族自由函数、类型别名、ATOMIC_* 宏。
 * 与 C++14 的逐项对照（等价/近似/不模拟 + 原因）见
 * docs/原子模块_C++14对齐.md；本文件头只列实现层面的关键约定。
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
 *                                                 的标量类型（见第三节）
 *
 *  - __atomic_* 后端：弱序实参逐字映射到 __ATOMIC_RELAXED/CONSUME/ACQUIRE/
 *    RELEASE/ACQ_REL/SEQ_CST（consume 在 GCC/Clang 上均退化为 acquire）。
 *  - __sync_* 后端：内建只有“全栅栏”一组原语，memory_order 实参被接受但忽略，
 *    一律按“不低于 seq_cst”的强度实现（读/写前后各有 __sync_synchronize）。
 *  - 锁后端：用全局自旋锁池保护普通内存访问，同样忽略 memory_order 实参。
 *  - **非原生类型**（浮点、枚举、POD 聚合等平凡可拷贝类型）：std 明文允许用锁
 *    实现；本库统一走锁后端（memcpy/memcmp + 自旋锁池，见 detail::
 *    atomic_generic_ops），因此这些类型的 is_lock_free() 恒为 false。
 *
 * 后端选择可以显式覆盖（主要用于测试三条路径）：
 *    -DCXX14_FORCE_ATOMIC_BACKEND / -DCXX14_FORCE_SYNC_BACKEND /
 *    -DCXX14_FORCE_LOCK_BACKEND
 *
 * ---------------------------------------------------------------------------
 * 二、编译期能力探测宏（对外可见）
 * ---------------------------------------------------------------------------
 *   CXX14_HAS_BUILTIN(x) / CXX14_HAS_FEATURE(x)   算子封装（老 GCC 恒 0）
 *   CXX14_HAS_ATOMIC_BUILTINS / CXX14_HAS_SYNC_BUILTINS
 *   CXX14_HAS_ATOMIC_ALWAYS_LOCK_FREE
 *   CXX14_HAS_ATOMIC / CXX14_HAS_SYNC             短别名
 *   CXX14_ATOMIC_BACKEND                          默认后端常量（0/1/2）
 *   ATOMIC_{BOOL,CHAR,CHAR16_T,CHAR32_T,WCHAR_T,SHORT,INT,LONG,LLONG,POINTER}
 *   _LOCK_FREE                                    0/1/2（对齐 C++14 宏名）
 *
 * ---------------------------------------------------------------------------
 * 三、8 字节原子与 32 位目标的链接风险（重要）
 * ---------------------------------------------------------------------------
 *  __atomic_* 对“编译器认为不保证无锁”的宽度不会报错，而是生成对
 *  libatomic 辅助符号（如 __atomic_load_8 / __atomic_fetch_add_8）的调用；
 *  若调用方未链接 -latomic，则表现为**编译通过、链接失败**。典型目标：32 位
 *  ARM（armv7 无 LPAE 时 64 位原子并非恒定无锁）。
 *
 *  本头文件的处理方式：默认后端为 __atomic_* 且 __atomic_always_lock_free
 *  可用时，detail::selected_backend<T> 用编译期常量判断该宽度是否“恒定无锁”；
 *  为假时自动降级到自旋锁后端，从根上避免 libatomic 链接依赖。无该内建时退化
 *  为 sizeof(T) <= sizeof(void*) 的保守判据。__sync_*_8 的局限与此类似：sync
 *  后端只用于不宽于指针的类型，更宽的类型走锁后端。
 *
 * ---------------------------------------------------------------------------
 * 四、x86 与 ARM 的内存序差异
 * ---------------------------------------------------------------------------
 *  x86/x86-64 是 TSO：普通 load 天然 acquire、store 天然 release，只有
 *  StoreLoad 需要显式处理；在 x86 上把序降级为 relaxed/acquire/release 常常
 *  “看起来正确”，会掩盖缺失栅栏。ARM（含 AArch64）是弱内存模型：acquire 需要
 *  LDAR/DMB，release 需要 STLR/DMB；CAS/fetch_* 由 LL/SC 或 LSE 原子指令实现，
 *  高竞争下 stxr 失败会重试；自旋锁循环已按架构插入 pause/yield。
 *  结论：移植/测试不要以 x86 行为推定 ARM 正确。
 *
 * ---------------------------------------------------------------------------
 * 五、C++14 对齐的 C++98 手法（摘要，逐项见 docs/原子模块_C++14对齐.md）
 * ---------------------------------------------------------------------------
 *  * 拷贝封印：C++98 无 =delete，atomic/atomic_flag 用“私有未定义拷贝构造 +
 *    私有未定义 volatile 拷贝赋值”惯用法（GCC 6.4 的 `= delete` 语义等价）。
 *  * constexpr/noexcept/alignas 的**拼写**不模拟（C++98 语法不可表达）；构造
 *    本体不抛异常，语义按“无异常规格”提供。
 *  * volatile 重载：C++14 为每个成员/自由函数同时声明 volatile 与非 volatile
 *    两套；本库两套都提供，逻辑只有一份（volatile 版是本体，非 volatile 版经
 *    限定转换转调），重载决议与 std 同形。
 *  * long long：C++98 档属扩展，用 __extension__（并按 GCC 版本补 diagnostic
 *    开关）避免 -pedantic 告警；char16_t/char32_t 无独立类型，别名退化为
 *    __CHAR16_TYPE__/__CHAR32_TYPE__（通常是 unsigned short/int）。
 *  * 默认构造零初始化（std 为未初始化）：C++98 无 `= default`，自行声明构造
 *    必然非平凡；取“非平凡 + 清零”，比 std 的未定态安全，属不可消除的形制差异。
 *  * ATOMIC_VAR_INIT/ATOMIC_FLAG_INIT：C++98 没有花括号初始化非聚合类的规则，
 *    宏展开形制改为 `(value)` / `0L`，**用直接初始化**：
 *        cxx14::atomic<int> a(cxx14::ATOMIC_VAR_INIT(1));
 *        cxx14::atomic_flag f(cxx14::ATOMIC_FLAG_INIT);
 *    `= ATOMIC_VAR_INIT(...)` / `= ATOMIC_FLAG_INIT` 需要 C++11 的列表初始化，
 *    本档无法等价提供（文档化差异，不假装支持）。
 *  * 非原生平凡可拷贝类型的 CAS 按**对象表示**比较（memcmp；GCC >= 12 用
 *    __builtin_clear_padding 归一化填充，与同编译器 std 的“值表示”口径对齐）。
 *
 * ---------------------------------------------------------------------------
 * 六、供 shared_ptr 控制块使用的 detail 接口（保持向后兼容，勿改签名）
 * ---------------------------------------------------------------------------
 *   detail::atomic_ops<Backend, T>：load/store/exchange/compare_exchange/
 *   fetch_add/fetch_sub/fetch_and/fetch_or/fetch_xor；detail::selected_backend<T>；
 *   detail::refcount_ops<T>：load/load_relaxed/increment/decrement_and_test/
 *   add_ref_lock。ext_shim.hpp 直接依赖这些名字（ext_shim 不在本模块写权限内）。
 *
 * ---------------------------------------------------------------------------
 * 七、验证方式（本仓库）
 * ---------------------------------------------------------------------------
 *   g++/clang++ -std=c++98 -Wall -Wextra -pedantic src/tests/atomic_test.cpp
 *   g++/clang++ -std=c++98 -Wall -Wextra -pedantic \
 *       src/tests/atomic_cxx14_compat_test.cpp
 *   三套后端可分别加 -DCXX14_FORCE_{ATOMIC,SYNC,LOCK}_BACKEND 重跑；
 *   el6（GCC 4.4.7）走 __sync_* 后端，同一测试应零告警通过。
 */

#include <cstddef>
#include <cstring>
#include <stdint.h>

/* GCC < 4.7（CentOS 6 的 4.4.7 等）补齐 __ATOMIC_* 常量与 __is_final；
 * 必须在能力探测/后端实现之前包含（本头此前把它放在文件末尾，现移入顶部）。 */
#include <cxx14/detail/pre47_compat.hpp>

/* ======================================================================
 * 0. 编译器与内建能力探测
 * ====================================================================== */

/* ---- 编译器品牌（只用于诊断输出，后端一律按能力判据分派）---- */
#if defined(__clang__)
# define CXX14_DETAIL_COMPILER_CLANG __clang_major__
#elif defined(__GNUC__)
# define CXX14_DETAIL_COMPILER_GCC __GNUC__
#endif

/* ---- CXX14_HAS_BUILTIN(x)：__has_builtin 的统一封装 ----
 * Clang 全系、GCC 10+ 提供 __has_builtin；老 GCC（如 4.4.7/6.4）没有该算子，
 * 此时统一视为 0，能力改由 __GNUC__ 版本号分档（见下）。 */
#if defined(__has_builtin)
# define CXX14_HAS_BUILTIN(x) __has_builtin(x)
#else
# define CXX14_HAS_BUILTIN(x) 0
#endif

/* ---- CXX14_HAS_FEATURE(x)：__has_feature 的统一封装 ----
 * Clang 用 __has_feature 探测语言特性；GCC 没有该算子，统一回 0。 */
#if defined(__has_feature)
# define CXX14_HAS_FEATURE(x) __has_feature(x)
#else
# define CXX14_HAS_FEATURE(x) 0
#endif

/* ---- __sync_*：GCC 4.1 引入，Clang 全系支持 ---- */
#if defined(CXX14_HAS_SYNC_BUILTINS)
  /* 允许构建方显式覆盖。 */
#elif defined(__clang__) \
      || (defined(__GNUC__) && ((__GNUC__ > 4) || (__GNUC__ == 4 && __GNUC_MINOR__ >= 1)))
# define CXX14_HAS_SYNC_BUILTINS 1
#else
# define CXX14_HAS_SYNC_BUILTINS 0
#endif

/* ---- __atomic_*：GCC 4.7 引入，Clang 3.1 起提供 ----
 * Clang 走 __has_builtin 逐个确认；GCC 走版本号。 */
#if defined(CXX14_HAS_ATOMIC_BUILTINS)
  /* 允许构建方显式覆盖。 */
#elif defined(__clang__)
# if CXX14_HAS_BUILTIN(__atomic_load_n) \
  && CXX14_HAS_BUILTIN(__atomic_store_n) \
  && CXX14_HAS_BUILTIN(__atomic_exchange_n) \
  && CXX14_HAS_BUILTIN(__atomic_compare_exchange_n) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_add) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_sub) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_and) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_or) \
  && CXX14_HAS_BUILTIN(__atomic_fetch_xor)
#  define CXX14_HAS_ATOMIC_BUILTINS 1
# else
#  define CXX14_HAS_ATOMIC_BUILTINS 0
# endif
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 407)
# define CXX14_HAS_ATOMIC_BUILTINS 1
#else
# define CXX14_HAS_ATOMIC_BUILTINS 0
#endif

/* ---- __atomic_always_lock_free(尺寸, 地址)：编译期判断宽度是否恒无锁 ----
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

/* 既无 __atomic_* 也无 __sync_* 时无法保证任何原子性：明确报错。 */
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
# define CXX14_DETAIL_CPU_RELAX() __asm__ __volatile__("pause" ::: "memory")
#elif defined(__aarch64__) || defined(__arm__)
# define CXX14_DETAIL_CPU_RELAX() __asm__ __volatile__("yield" ::: "memory")
#else
# define CXX14_DETAIL_CPU_RELAX() ((void)0)
#endif

/* ======================================================================
 * 0b. C++14 无锁属性宏（标准宏名，全局预处理器名字，不在 namespace 内）
 *
 * 标准语义：0 = 永不无锁，1 = 有时无锁，2 = 恒无锁。
 * 有 __GCC_ATOMIC_*_LOCK_FREE（GCC 4.7+ / Clang 全系）时**直接照抄编译器
 * 对当前目标/ABI 的权威答案**；GCC 4.4.7 等没有这组宏的旧编译器，按本库
 * 实际后端给保守值：有 __sync_*（真实锁前缀/LL-SC 原语）→ 1（不断言恒无锁），
 * 否则 0。绝不能硬编码 2（32 位 -march=i386 等目标上 8 字节原子会降级到
 * libatomic 里的锁）。
 * ====================================================================== */

#if CXX14_HAS_SYNC_BUILTINS
# define CXX14_ATOMIC_FALLBACK_LOCK_FREE 1
#else
# define CXX14_ATOMIC_FALLBACK_LOCK_FREE 0
#endif

#ifndef ATOMIC_BOOL_LOCK_FREE
# if defined(__GCC_ATOMIC_BOOL_LOCK_FREE)
#  define ATOMIC_BOOL_LOCK_FREE __GCC_ATOMIC_BOOL_LOCK_FREE
# else
#  define ATOMIC_BOOL_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_CHAR_LOCK_FREE
# if defined(__GCC_ATOMIC_CHAR_LOCK_FREE)
#  define ATOMIC_CHAR_LOCK_FREE __GCC_ATOMIC_CHAR_LOCK_FREE
# else
#  define ATOMIC_CHAR_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_CHAR16_T_LOCK_FREE
# if defined(__GCC_ATOMIC_CHAR16_T_LOCK_FREE)
#  define ATOMIC_CHAR16_T_LOCK_FREE __GCC_ATOMIC_CHAR16_T_LOCK_FREE
# else
#  define ATOMIC_CHAR16_T_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_CHAR32_T_LOCK_FREE
# if defined(__GCC_ATOMIC_CHAR32_T_LOCK_FREE)
#  define ATOMIC_CHAR32_T_LOCK_FREE __GCC_ATOMIC_CHAR32_T_LOCK_FREE
# else
#  define ATOMIC_CHAR32_T_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_WCHAR_T_LOCK_FREE
# if defined(__GCC_ATOMIC_WCHAR_T_LOCK_FREE)
#  define ATOMIC_WCHAR_T_LOCK_FREE __GCC_ATOMIC_WCHAR_T_LOCK_FREE
# else
#  define ATOMIC_WCHAR_T_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_SHORT_LOCK_FREE
# if defined(__GCC_ATOMIC_SHORT_LOCK_FREE)
#  define ATOMIC_SHORT_LOCK_FREE __GCC_ATOMIC_SHORT_LOCK_FREE
# else
#  define ATOMIC_SHORT_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_INT_LOCK_FREE
# if defined(__GCC_ATOMIC_INT_LOCK_FREE)
#  define ATOMIC_INT_LOCK_FREE __GCC_ATOMIC_INT_LOCK_FREE
# else
#  define ATOMIC_INT_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_LONG_LOCK_FREE
# if defined(__GCC_ATOMIC_LONG_LOCK_FREE)
#  define ATOMIC_LONG_LOCK_FREE __GCC_ATOMIC_LONG_LOCK_FREE
# else
#  define ATOMIC_LONG_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_LLONG_LOCK_FREE
# if defined(__GCC_ATOMIC_LLONG_LOCK_FREE)
#  define ATOMIC_LLONG_LOCK_FREE __GCC_ATOMIC_LLONG_LOCK_FREE
# else
#  define ATOMIC_LLONG_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif
#ifndef ATOMIC_POINTER_LOCK_FREE
# if defined(__GCC_ATOMIC_POINTER_LOCK_FREE)
#  define ATOMIC_POINTER_LOCK_FREE __GCC_ATOMIC_POINTER_LOCK_FREE
# else
#  define ATOMIC_POINTER_LOCK_FREE CXX14_ATOMIC_FALLBACK_LOCK_FREE
# endif
#endif

namespace cxx14
{

/* ======================================================================
 * 1. 内存序词汇表（C++14 [atomics.order]）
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

/* ======================================================================
 * 1b. 内部基础模板工具（本模块自足：不依赖 type_traits 模块，避免并行改动耦合）
 * ====================================================================== */

template <bool B>
struct bool_constant
{
	enum { value = B ? 1 : 0 };
};

typedef bool_constant<true> true_type;
typedef bool_constant<false> false_type;

template <typename T, typename U>
struct is_same : false_type
{
};

template <typename T>
struct is_same<T, T> : true_type
{
};

template <typename T>
struct remove_const
{
	typedef T type;
};

template <typename T>
struct remove_const<const T>
{
	typedef T type;
};

template <typename T>
struct remove_volatile
{
	typedef T type;
};

template <typename T>
struct remove_volatile<volatile T>
{
	typedef T type;
};

template <typename T>
struct remove_cv
{
	typedef typename remove_const<typename remove_volatile<T>::type>::type type;
};

template <typename T>
struct is_void
	: bool_constant<is_same<typename remove_cv<T>::type, void>::value>
{
};

/* 是否为“完整对象类型”：指针算术 T* + n 的准入条件。
 * void / 函数类型 / 不完整类型都不能做指针算术（std 同样 ill-formed），
 * 用 sizeof(U) 的 SFINAE 探测；三端（GCC 4.4.7 / GCC 15 / Clang 22）一致。
 * 这样 atomic<函数指针>::fetch_add 等不会落到 GCC 的“函数指针算术”扩展
 * （该扩展只给警告、不报错），而是稳定地在 static_check 处编译失败。 */
template <typename T>
struct is_complete_object_type
{
	template <typename U>
	static char probe(char (*)[sizeof(U)]);
	template <typename U>
	static long probe(...);
	enum { value = sizeof(probe<T>(0)) == 1 };
};

/* C++98 没有 `long long` 的 ISO 拼写许可（-pedantic 会告警），且不同 GCC 版本
 * 对“__extension__ typedef” 的接受度不同：GCC 4.4.7 认 __extension__ 但不认
 * diagnostic push/pop；GCC >= 4.6 / clang 两者都认。故两者同时上：
 *  - __extension__ 一律保留（老 GCC 靠它）；
 *  - diagnostic push/ignored("-Wlong-long") 在 >= 4.6 / clang 上兜底。 */
#if defined(__clang__)
# pragma clang diagnostic push
# pragma clang diagnostic ignored "-Wc++11-long-long"
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wlong-long"
#endif
__extension__ typedef long long cxx14_long_long;
__extension__ typedef unsigned long long cxx14_unsigned_long_long;
#if defined(__clang__)
# pragma clang diagnostic pop
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 406)
# pragma GCC diagnostic pop
#endif

/* 整型判定：C++98 无内建 trait，显式列举全部基本整型（含扩展 long long）。
 * 枚举/浮点不走整型档（它们按“非原生平凡可拷贝类型”走锁路径）。 */
template <typename T>
struct atomic_integral_impl : false_type
{
};

template <>
struct atomic_integral_impl<bool> : true_type
{
};

template <>
struct atomic_integral_impl<char> : true_type
{
};

template <>
struct atomic_integral_impl<signed char> : true_type
{
};

template <>
struct atomic_integral_impl<unsigned char> : true_type
{
};

template <>
struct atomic_integral_impl<wchar_t> : true_type
{
};

template <>
struct atomic_integral_impl<short> : true_type
{
};

template <>
struct atomic_integral_impl<unsigned short> : true_type
{
};

template <>
struct atomic_integral_impl<int> : true_type
{
};

template <>
struct atomic_integral_impl<unsigned int> : true_type
{
};

template <>
struct atomic_integral_impl<long> : true_type
{
};

template <>
struct atomic_integral_impl<unsigned long> : true_type
{
};

template <>
struct atomic_integral_impl<cxx14_long_long> : true_type
{
};

template <>
struct atomic_integral_impl<cxx14_unsigned_long_long> : true_type
{
};

template <typename T>
struct is_integral : atomic_integral_impl<typename remove_cv<T>::type>
{
};

/* enable_if：成员模板做“软失败”（原子算术只对整型非 bool 开放）。 */
template <bool B, typename T = void>
struct enable_if
{
};

template <typename T>
struct enable_if<true, T>
{
	typedef T type;
};

/* 编译期断言：false 档主模板不完整，sizeof 处给出含 static_check 的诊断。
 * 用法：enum { x = sizeof(static_check<(cond)>) - 1 };（cond 为真时值为 0）。 */
template <bool B>
struct static_check;

template <>
struct static_check<true>
{
};

/* 原子运算的准入条件（std: 整型特化才有 fetch_* 与复合算符；bool 被排除）。
 * 条件挂在成员模板形参 A 上：C++98 的 SFINAE 只对“依赖立即形参”的替换失败
 * 生效，这样 atomic<Pod>/atomic<bool> 实例化类体时不会因 enable_if<false> 报错，
 * 只有真正调用 fetch_* 时才变成“无匹配函数”（与 std 同构）。 */
template <typename T, typename A>
struct atomic_arith_enabled
	: bool_constant<is_integral<T>::value && !is_same<T, bool>::value>
{
};

/* 原生路 = 整型（bool 也在内：std::atomic<bool> 有 load/store/exchange/CAS 与
 * operator bool，但没有 fetch_* 与 ++/--/复合赋值；本库用 enable_if / 硬断言
 * 复刻“用即失败”的行为）。指针由 atomic<T*> 特化单独处理。
 * 其余类型（浮点/枚举/POD 聚合）→ 锁路。 */
template <typename T>
struct atomic_is_native : is_integral<T>
{
};

/* ======================================================================
 * 1c. 内存序内部转换
 * ====================================================================== */

/**
 * @brief 把 memory_order 映射为编译器 __ATOMIC_* 常量。
 *
 * 实际上两者取值相同，这里仍显式 switch：语义意图清楚，且将来某编译器若
 * 改变取值也不会静默错位。非法值兜底为 SEQ_CST（宁强勿弱）。
 * __ATOMIC_* 在 GCC 4.4.7 等处由 pre47_compat.hpp 补齐，故本函数无条件可用。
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

/**
 * @brief 单序实参 CAS 落双序形态时的失败序（C++14 [atomics.types.operations.req]）。
 *
 * acq_rel -> acquire；release -> relaxed；其余与成功序相同。
 */
inline memory_order cas_failure_order(memory_order success)
{
	if (success == memory_order_acq_rel)
		return memory_order_acquire;
	if (success == memory_order_release)
		return memory_order_relaxed;
	return success;
}

} // namespace detail

/* ======================================================================
 * 2. 自旋锁与 __atomic_lock_guard
 * ====================================================================== */

/**
 * @brief 不可重入、不可拷贝的自旋锁。
 *
 * 实现优先用 __atomic_test_and_set/__atomic_clear（acquire/release），退化
 * 到 __sync_lock_test_and_set/__sync_lock_release（全栅栏）。自旋体按架构插入
 * pause（x86）或 yield（ARM）以降低总线/流水线压力。
 *
 * 用途：锁后端、非原生类型的原子操作、shared_ptr 控制块的可选互斥；临界区
 * 必须极短。局限：不保证异步信号安全；可抢占单核上会空转。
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
			CXX14_DETAIL_CPU_RELAX();
#else
		while (__sync_lock_test_and_set(&_M_lock, 1))
			CXX14_DETAIL_CPU_RELAX();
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
 * 只要求 Lock 提供 lock()/unlock()。不可拷贝、不可移动（C++98 无移动语义）。
 */
template <typename Lock>
class __atomic_lock_guard
{
public:
	explicit __atomic_lock_guard(Lock& lock) : _M_lock(lock) { _M_lock.lock(); }
	~__atomic_lock_guard() { _M_lock.unlock(); }

private:
	__atomic_lock_guard(const __atomic_lock_guard&);
	__atomic_lock_guard& operator=(const __atomic_lock_guard&);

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
 * 不用“每个原子对象内嵌一把锁”：那会让 atomic<T> 大小不再是 sizeof(T)；
 * 锁后端是兜底，固定大小池足够。静态初始化安全：静态存储期对象先零初始化，
 * 锁字在池构造前已是 0（空闲）。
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
 * 有 __atomic_always_lock_free 时直接问编译器（判断 8 字节原子会不会拖进
 * libatomic 的可靠办法）；没有时按“不宽于指针”的保守判据近似。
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
 * 这里在编译期换成自旋锁后端，避免链接失败。显式 -D 强制后端时不做降级。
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
 * 4. 三套后端原语（原生标量/指针）
 * ====================================================================== */

/**
 * @brief 后端原语表：Backend 为 atomic_backend_id，T 为整型（或指针）。
 *
 * 每个后端提供同一组静态函数：
 *   load(const T*, memory_order) -> T
 *   store(T*, T, memory_order)
 *   exchange(T*, T, memory_order) -> T
 *   compare_exchange(T*, T&, T, success_order, failure_order) -> bool
 *   fetch_add/fetch_sub/fetch_and/fetch_or/fetch_xor(T*, T, order) -> T（旧值）
 *
 * 只声明主模板、不给定义：某个后端未启用时误用会在实例化处报错。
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

	static T fetch_and(T* address, T value, memory_order order)
	{
		return __atomic_fetch_and(address, value, to_builtin_order(order));
	}

	static T fetch_or(T* address, T value, memory_order order)
	{
		return __atomic_fetch_or(address, value, to_builtin_order(order));
	}

	static T fetch_xor(T* address, T value, memory_order order)
	{
		return __atomic_fetch_xor(address, value, to_builtin_order(order));
	}
};
#endif // CXX14_HAS_ATOMIC_BUILTINS

#if CXX14_HAS_SYNC_BUILTINS
/// __sync_* 后端：只有全栅栏原语，memory_order 实参被忽略（一律按 seq_cst）。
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

	static T fetch_and(T* address, T value, memory_order order)
	{
		(void)order;
		__sync_synchronize();
		T old = __sync_fetch_and_and(address, value);
		__sync_synchronize();
		return old;
	}

	static T fetch_or(T* address, T value, memory_order order)
	{
		(void)order;
		__sync_synchronize();
		T old = __sync_fetch_and_or(address, value);
		__sync_synchronize();
		return old;
	}

	static T fetch_xor(T* address, T value, memory_order order)
	{
		(void)order;
		__sync_synchronize();
		T old = __sync_fetch_and_xor(address, value);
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
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		return *address;
	}

	static void store(T* address, T value, memory_order order)
	{
		(void)order;
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		*address = value;
	}

	static T exchange(T* address, T value, memory_order order)
	{
		(void)order;
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = value;
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired,
	                             memory_order success, memory_order failure)
	{
		(void)success;
		(void)failure;
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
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
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old + value);
		return old;
	}

	static T fetch_sub(T* address, T value, memory_order order)
	{
		(void)order;
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old - value);
		return old;
	}

	static T fetch_and(T* address, T value, memory_order order)
	{
		(void)order;
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old & value);
		return old;
	}

	static T fetch_or(T* address, T value, memory_order order)
	{
		(void)order;
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old | value);
		return old;
	}

	static T fetch_xor(T* address, T value, memory_order order)
	{
		(void)order;
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old ^ value);
		return old;
	}
};

/* ======================================================================
 * 4b. 非原生（平凡可拷贝）类型的锁路径原语
 * ====================================================================== */

/**
 * @brief 填充归一化（只影响“对象表示比较”的 CAS 口径）。
 *
 * std 的 CAS 比较的是**值表示**，填充位不参与；本库锁路径按对象表示 memcmp，
 * 故需先把复制体里的填充清零。GCC >= 12 有 __builtin_clear_padding，与同编译器
 * libstdc++ 的做法一致；clang 与 GCC 4.4 无该内建时退化为不清（对象表示口径，
 * 属文档化差异）。__builtin_clear_padding 要求类型 trivially copyable。
 */
template <typename T>
inline void clear_padding(T& value)
{
#if defined(__clang__)
	(void)value;
#elif defined(__GNUC__) && (((__GNUC__ * 100) + __GNUC_MINOR__) >= 1200)
	__builtin_clear_padding(&value);
#else
	(void)value;
#endif
}

/**
 * @brief 非原生类型（浮点/枚举/POD 聚合等）的原子原语：锁池 + memcpy/memcmp。
 *
 * std 明文允许原子类型用锁实现。语义：所有操作在自旋锁池保护下完成（恒
 * seq_cst 或更强）；CAS 按对象表示比较，失败时把当前对象表示写回 expected。
 * 不使用 `*p = d`/`T r = *p` 之类可能调用用户赋值算符的写法作为唯一路径——
 * 但 load 返回 T 必然要复制构造（RC 的平凡可拷贝类型安全；异常时 __atomic_lock_guard
 * 保证解锁），store/exchange/CAS 的写入一律 memcpy。
 */
template <typename T>
struct atomic_generic_ops
{
	static spinlock& mutex_for(const void* address)
	{
		return atomic_lock_pool::select(address);
	}

	static T load(const T* address, memory_order order)
	{
		(void)order;
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		return *address;
	}

	static void store(T* address, T value, memory_order order)
	{
		(void)order;
		T normalized = value;
		clear_padding(normalized);
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		std::memcpy(static_cast<void*>(address),
		            static_cast<const void*>(&normalized), sizeof(T));
	}

	static T exchange(T* address, T value, memory_order order)
	{
		(void)order;
		T normalized = value;
		clear_padding(normalized);
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		T old = *address;
		std::memcpy(static_cast<void*>(address),
		            static_cast<const void*>(&normalized), sizeof(T));
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired,
	                             memory_order success, memory_order failure)
	{
		(void)success;
		(void)failure;
		T exp = expected;
		clear_padding(exp);
		T des = desired;
		clear_padding(des);
		__atomic_lock_guard<spinlock> guard(mutex_for(address));
		if (std::memcmp(static_cast<const void*>(&exp),
		                static_cast<const void*>(address), sizeof(T)) == 0)
		{
			std::memcpy(static_cast<void*>(address),
			            static_cast<const void*>(&des), sizeof(T));
			return true;
		}
		std::memcpy(static_cast<void*>(&expected),
		            static_cast<const void*>(address), sizeof(T));
		return false;
	}
};

/// 构造/赋值入口的值归一化（非原生类型清填充；原生标量无填充，直接返回）。
template <typename T>
inline T atomic_normalized(T value)
{
	clear_padding(value);
	return value;
}

/* ======================================================================
 * 4c. 原生/锁路选择器与 difference_type 基类
 * ====================================================================== */

/// 按“是否原生”选择原语表。原生 = 整型（含 bool），走三后端标量原语；
/// 其余平凡可拷贝类型走锁路。
template <typename T, bool Native>
struct atomic_backend_selector;

template <typename T>
struct atomic_backend_selector<T, true>
{
	typedef atomic_ops<selected_backend<T>::value, T> type;
};

template <typename T>
struct atomic_backend_selector<T, false>
{
	typedef atomic_generic_ops<T> type;
};

/**
 * @brief 空基类承载 `difference_type`，EBO 保证 sizeof(atomic<T>) 不变。
 *
 * C++14 [atomics.types.integral]：整型特化在 value_type 之外**额外**给出
 * difference_type（= value_type）；bool 与主模板没有 difference_type。
 * 整型（非 bool）落 true 档。
 */
template <typename T,
          bool = is_integral<T>::value && !is_same<T, bool>::value>
struct atomic_difference_base
{
};

template <typename T>
struct atomic_difference_base<T, true>
{
	typedef T difference_type;
};

} // namespace detail

/* ======================================================================
 * 5. atomic<T> 主模板（C++14 [atomics.types.generic]）
 * ====================================================================== */

/**
 * @brief C++98 版 std::atomic<T>。
 *
 * 原生路（整型，含 bool）：直接落在三后端的标量原语上；fetch_* 与复合赋值/
 * ++/-- 只对“整型且非 bool”开放（std 的整型特化集合），对 bool/非整型在
 * 成员模板的返回类型上 SFINAE 掉（“用即失败”，与 std“没有该成员”同构）。
 * 锁路（浮点/枚举/POD 聚合等平凡可拷贝类型）：memcpy/memcmp + 自旋锁池，
 * is_lock_free() 恒 false（std 允许锁实现）。
 *
 * 语义要点（与 C++14 对齐）：
 *  - compare_exchange_* 失败时把“当前值”写回 expected，返回 false；
 *  - 单序实参 CAS 的失败序按 [atomics.types.operations.req] 推导（acq_rel →
 *    acquire，release → relaxed，其余同成功序）；
 *  - fetch_* 返回**旧值**；++/-- 前缀返回新值、后缀返回旧值；复合赋值返回新值；
 *  - weak 版本允许伪失败，本实现不主动制造伪失败（合法）；
 *  - compare_exchange 的失败序不得为 release/acq_rel（C++14 前置条件），本实现
 *    不做运行期断言；
 *  - 默认构造**零初始化**（std 为未初始化；见文件头“形制差异”）。
 *  - 对象不可拷贝（私有未定义拷贝构造 + 私有未定义 volatile 拷贝赋值）。
 */
template <typename T>
class atomic : public detail::atomic_difference_base<T>
{
private:
	/* C++14 [atomics.types.generic]：T 必须非 cv 限定。C++98 无 static_assert，
	   用不完整类型 sizeof 的编译期断言；错误信息里可见 static_check。 */
	enum
	{
		cxx14_atomic_requires_non_cv
		= sizeof(detail::static_check<
		         detail::is_same<T,
		                         typename detail::remove_cv<T>::type>::value>)
		  - 1
	};

	typedef typename detail::atomic_backend_selector<
	    T, detail::atomic_is_native<T>::value>::type ops;

public:
	typedef T value_type;

	atomic() : _M_value() { }

	/* constexpr 在 C++98 不可表达；构造本体不抛（默认构造/值构造仅写成员）。
	   与 std 一样**非 explicit**：atomic<int> a(1) 直接初始化。 */
	atomic(T desired) : _M_value(detail::atomic_normalized(desired)) { }

	/// 隐式读：int x = a; 等价于 a.load()。
	operator T() const volatile
	{
		return load();
	}

	operator T() const
	{
		return static_cast<const volatile atomic&>(*this).operator T();
	}

	/// 隐式写：a = 1; 等价于 a.store(1)。
	T operator=(T desired) volatile
	{
		store(desired);
		return desired;
	}

	T operator=(T desired)
	{
		return static_cast<volatile atomic&>(*this).operator=(desired);
	}

	/// 是否恒定无锁（按本实现实际走的路径，见文件头“is_lock_free 口径”）。
	bool is_lock_free() const volatile
	{
		return detail::atomic_is_native<T>::value
		       && (static_cast<int>(detail::selected_backend<T>::value)
		           != static_cast<int>(detail::atomic_backend_lock));
	}

	bool is_lock_free() const
	{
		return static_cast<const volatile atomic&>(*this).is_lock_free();
	}

	void store(T desired,
	           memory_order order = memory_order_seq_cst) volatile
	{
		ops::store(const_cast<T*>(&_M_value),
		           detail::atomic_normalized(desired), order);
	}

	void store(T desired, memory_order order = memory_order_seq_cst)
	{
		static_cast<volatile atomic&>(*this).store(desired, order);
	}

	T load(memory_order order = memory_order_seq_cst) const volatile
	{
		return ops::load(const_cast<const T*>(&_M_value), order);
	}

	T load(memory_order order = memory_order_seq_cst) const
	{
		return static_cast<const volatile atomic&>(*this).load(order);
	}

	T exchange(T desired,
	           memory_order order = memory_order_seq_cst) volatile
	{
		return ops::exchange(const_cast<T*>(&_M_value),
		                     detail::atomic_normalized(desired), order);
	}

	T exchange(T desired, memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).exchange(desired, order);
	}

	bool compare_exchange_weak(T& expected, T desired,
	                           memory_order order = memory_order_seq_cst)
	    volatile
	{
		return ops::compare_exchange(const_cast<T*>(&_M_value), expected,
		                             detail::atomic_normalized(desired),
		                             order,
		                             detail::cas_failure_order(order));
	}

	bool compare_exchange_weak(T& expected, T desired,
	                           memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).compare_exchange_weak(
		    expected, desired, order);
	}

	bool compare_exchange_weak(T& expected, T desired,
	                           memory_order success, memory_order failure)
	    volatile
	{
		return ops::compare_exchange(const_cast<T*>(&_M_value), expected,
		                             detail::atomic_normalized(desired),
		                             success, failure);
	}

	bool compare_exchange_weak(T& expected, T desired,
	                           memory_order success, memory_order failure)
	{
		return static_cast<volatile atomic&>(*this).compare_exchange_weak(
		    expected, desired, success, failure);
	}

	bool compare_exchange_strong(T& expected, T desired,
	                             memory_order order = memory_order_seq_cst)
	    volatile
	{
		return ops::compare_exchange(const_cast<T*>(&_M_value), expected,
		                             detail::atomic_normalized(desired),
		                             order,
		                             detail::cas_failure_order(order));
	}

	bool compare_exchange_strong(T& expected, T desired,
	                             memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).compare_exchange_strong(
		    expected, desired, order);
	}

	bool compare_exchange_strong(T& expected, T desired,
	                             memory_order success, memory_order failure)
	    volatile
	{
		return ops::compare_exchange(const_cast<T*>(&_M_value), expected,
		                             detail::atomic_normalized(desired),
		                             success, failure);
	}

	bool compare_exchange_strong(T& expected, T desired,
	                             memory_order success, memory_order failure)
	{
		return static_cast<volatile atomic&>(*this).compare_exchange_strong(
		    expected, desired, success, failure);
	}

	/* 整型算术族：只对“整型且非 bool”开放（std 的整型特化集合）。返回
	   enable_if 的 type；条件为假时替换失败 → “无匹配函数”（软失败）。 */
	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_add(A arg, memory_order order = memory_order_seq_cst) volatile
	{
		return ops::fetch_add(const_cast<T*>(&_M_value),
		                      static_cast<T>(arg), order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_add(A arg, memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).fetch_add(arg, order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_sub(A arg, memory_order order = memory_order_seq_cst) volatile
	{
		return ops::fetch_sub(const_cast<T*>(&_M_value),
		                      static_cast<T>(arg), order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_sub(A arg, memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).fetch_sub(arg, order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_and(A arg, memory_order order = memory_order_seq_cst) volatile
	{
		return ops::fetch_and(const_cast<T*>(&_M_value),
		                      static_cast<T>(arg), order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_and(A arg, memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).fetch_and(arg, order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_or(A arg, memory_order order = memory_order_seq_cst) volatile
	{
		return ops::fetch_or(const_cast<T*>(&_M_value),
		                     static_cast<T>(arg), order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_or(A arg, memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).fetch_or(arg, order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_xor(A arg, memory_order order = memory_order_seq_cst) volatile
	{
		return ops::fetch_xor(const_cast<T*>(&_M_value),
		                      static_cast<T>(arg), order);
	}

	template <typename A>
	typename detail::enable_if<
	    detail::atomic_arith_enabled<T, A>::value, T>::type
	fetch_xor(A arg, memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).fetch_xor(arg, order);
	}

	/* 复合赋值 / ++ / --：std 只给整型（非 bool）。C++98 不能给非模板成员加
	   SFINAE，故在实体里做硬断言：bool/浮点/UDT 上“用即编译失败”，与 std
	   “没有该成员”在可观察行为上同为编译错误（错误文字不同，属文档化差异）。 */
	T operator+=(T arg) volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(
		    ops::fetch_add(const_cast<T*>(&_M_value), arg,
		                   memory_order_seq_cst)
		    + arg);
	}

	T operator+=(T arg)
	{
		return static_cast<volatile atomic&>(*this).operator+=(arg);
	}

	T operator-=(T arg) volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(
		    ops::fetch_sub(const_cast<T*>(&_M_value), arg,
		                   memory_order_seq_cst)
		    - arg);
	}

	T operator-=(T arg)
	{
		return static_cast<volatile atomic&>(*this).operator-=(arg);
	}

	T operator&=(T arg) volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(
		    ops::fetch_and(const_cast<T*>(&_M_value), arg,
		                   memory_order_seq_cst)
		    & arg);
	}

	T operator&=(T arg)
	{
		return static_cast<volatile atomic&>(*this).operator&=(arg);
	}

	T operator|=(T arg) volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(
		    ops::fetch_or(const_cast<T*>(&_M_value), arg,
		                  memory_order_seq_cst)
		    | arg);
	}

	T operator|=(T arg)
	{
		return static_cast<volatile atomic&>(*this).operator|=(arg);
	}

	T operator^=(T arg) volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(
		    ops::fetch_xor(const_cast<T*>(&_M_value), arg,
		                   memory_order_seq_cst)
		    ^ arg);
	}

	T operator^=(T arg)
	{
		return static_cast<volatile atomic&>(*this).operator^=(arg);
	}

	T operator++() volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(
		    ops::fetch_add(const_cast<T*>(&_M_value), static_cast<T>(1),
		                   memory_order_seq_cst)
		    + static_cast<T>(1));
	}

	T operator++()
	{
		return static_cast<volatile atomic&>(*this).operator++();
	}

	T operator++(int) volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(ops::fetch_add(
		    const_cast<T*>(&_M_value), static_cast<T>(1),
		    memory_order_seq_cst));
	}

	T operator++(int)
	{
		return static_cast<volatile atomic&>(*this).operator++(0);
	}

	T operator--() volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(
		    ops::fetch_sub(const_cast<T*>(&_M_value), static_cast<T>(1),
		                   memory_order_seq_cst)
		    - static_cast<T>(1));
	}

	T operator--()
	{
		return static_cast<volatile atomic&>(*this).operator--();
	}

	T operator--(int) volatile
	{
		enum
		{
			cxx14_atomic_compound_ops_require_integral_except_bool
			= sizeof(detail::static_check<
			         detail::atomic_arith_enabled<T, T>::value>)
			  - 1
		};
		return static_cast<T>(ops::fetch_sub(
		    const_cast<T*>(&_M_value), static_cast<T>(1),
		    memory_order_seq_cst));
	}

	T operator--(int)
	{
		return static_cast<volatile atomic&>(*this).operator--(0);
	}

private:
	/* 拷贝封印（C++98 无 =delete）：私有未定义拷贝构造 + 私有未定义拷贝赋值
	   （C++14 同样声明非 volatile 与 volatile 两个 = delete 的拷贝赋值）。
	   两套都声明是为了让重载决议稳定落到“私有”而不是“与 operator=(T) 二义”：
	   非 volatile 对象上，非 volatile 拷贝赋值（对象/实参都精确匹配）优先。 */
	atomic(const atomic&);
	atomic& operator=(const atomic&);
	atomic& operator=(const atomic&) volatile;

	T _M_value;
};

/* ======================================================================
 * 6. atomic<T*> 特化（C++14 [atomics.types.pointer]）
 * ====================================================================== */

/**
 * @brief C++98 版 std::atomic<T*>。
 *
 * value_type / difference_type 同 std：T* / std::ptrdiff_t。load/store/
 * exchange/CAS 走统一后端；fetch_add/fetch_sub（以及 ++/--/+=/-=）按元素
 * 大小缩放，采用 CAS 循环实现（避免各后端对“指针加法”的支持差异）。
 * atomic<void*> 的算术成员在 use 处编译失败（void 元素尺寸无定义），与 std
 * 同属 ill-formed（本库用 static_check 给出稳定诊断）。
 */
template <typename T>
class atomic<T*>
{
private:
	typedef detail::atomic_ops<detail::selected_backend<T*>::value, T*> ops;

	/// 指针算术；void 元素类型在这里以编译期断言拒绝（跨编译器诊断稳定）。
	static T* add_offset(T* address, std::ptrdiff_t delta)
	{
		enum
		{
			cxx14_atomic_pointer_arithmetic_requires_complete_object_type
			= sizeof(detail::static_check<
			         detail::is_complete_object_type<T>::value>)
			  - 1
		};
		return address + delta;
	}

public:
	typedef T* value_type;
	typedef std::ptrdiff_t difference_type;

	atomic() : _M_value(0) { }

	atomic(T* desired) : _M_value(desired) { }

	operator T*() const volatile
	{
		return load();
	}

	operator T*() const
	{
		return static_cast<const volatile atomic&>(*this).operator T*();
	}

	T* operator=(T* desired) volatile
	{
		store(desired);
		return desired;
	}

	T* operator=(T* desired)
	{
		return static_cast<volatile atomic&>(*this).operator=(desired);
	}

	bool is_lock_free() const volatile
	{
		return static_cast<int>(detail::selected_backend<T*>::value)
		       != static_cast<int>(detail::atomic_backend_lock);
	}

	bool is_lock_free() const
	{
		return static_cast<const volatile atomic&>(*this).is_lock_free();
	}

	void store(T* desired,
	           memory_order order = memory_order_seq_cst) volatile
	{
		ops::store(const_cast<T**>(&_M_value), desired, order);
	}

	void store(T* desired, memory_order order = memory_order_seq_cst)
	{
		static_cast<volatile atomic&>(*this).store(desired, order);
	}

	T* load(memory_order order = memory_order_seq_cst) const volatile
	{
		return ops::load(const_cast<T* const*>(&_M_value), order);
	}

	T* load(memory_order order = memory_order_seq_cst) const
	{
		return static_cast<const volatile atomic&>(*this).load(order);
	}

	T* exchange(T* desired,
	            memory_order order = memory_order_seq_cst) volatile
	{
		return ops::exchange(const_cast<T**>(&_M_value), desired, order);
	}

	T* exchange(T* desired, memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).exchange(desired, order);
	}

	bool compare_exchange_weak(T*& expected, T* desired,
	                           memory_order order = memory_order_seq_cst)
	    volatile
	{
		return ops::compare_exchange(const_cast<T**>(&_M_value), expected,
		                             desired, order,
		                             detail::cas_failure_order(order));
	}

	bool compare_exchange_weak(T*& expected, T* desired,
	                           memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).compare_exchange_weak(
		    expected, desired, order);
	}

	bool compare_exchange_weak(T*& expected, T* desired,
	                           memory_order success, memory_order failure)
	    volatile
	{
		return ops::compare_exchange(const_cast<T**>(&_M_value), expected,
		                             desired, success, failure);
	}

	bool compare_exchange_weak(T*& expected, T* desired,
	                           memory_order success, memory_order failure)
	{
		return static_cast<volatile atomic&>(*this).compare_exchange_weak(
		    expected, desired, success, failure);
	}

	bool compare_exchange_strong(T*& expected, T* desired,
	                             memory_order order = memory_order_seq_cst)
	    volatile
	{
		return ops::compare_exchange(const_cast<T**>(&_M_value), expected,
		                             desired, order,
		                             detail::cas_failure_order(order));
	}

	bool compare_exchange_strong(T*& expected, T* desired,
	                             memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).compare_exchange_strong(
		    expected, desired, order);
	}

	bool compare_exchange_strong(T*& expected, T* desired,
	                             memory_order success, memory_order failure)
	    volatile
	{
		return ops::compare_exchange(const_cast<T**>(&_M_value), expected,
		                             desired, success, failure);
	}

	bool compare_exchange_strong(T*& expected, T* desired,
	                             memory_order success, memory_order failure)
	{
		return static_cast<volatile atomic&>(*this).compare_exchange_strong(
		    expected, desired, success, failure);
	}

	T* fetch_add(std::ptrdiff_t arg,
	             memory_order order = memory_order_seq_cst) volatile
	{
		T* old = load(memory_order_relaxed);
		while (!compare_exchange_weak(old, add_offset(old, arg), order,
		                              memory_order_relaxed))
		{
			// 失败时 expected 已写回最新指针，直接重试。
		}
		return old;
	}

	T* fetch_add(std::ptrdiff_t arg,
	             memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).fetch_add(arg, order);
	}

	T* fetch_sub(std::ptrdiff_t arg,
	             memory_order order = memory_order_seq_cst) volatile
	{
		T* old = load(memory_order_relaxed);
		while (!compare_exchange_weak(old, add_offset(old, -arg), order,
		                              memory_order_relaxed))
		{
		}
		return old;
	}

	T* fetch_sub(std::ptrdiff_t arg,
	             memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic&>(*this).fetch_sub(arg, order);
	}

	T* operator+=(std::ptrdiff_t arg) volatile
	{
		return fetch_add(arg) + arg;
	}

	T* operator+=(std::ptrdiff_t arg)
	{
		return static_cast<volatile atomic&>(*this).operator+=(arg);
	}

	T* operator-=(std::ptrdiff_t arg) volatile
	{
		return fetch_sub(arg) - arg;
	}

	T* operator-=(std::ptrdiff_t arg)
	{
		return static_cast<volatile atomic&>(*this).operator-=(arg);
	}

	T* operator++() volatile
	{
		return fetch_add(1) + 1;
	}

	T* operator++()
	{
		return static_cast<volatile atomic&>(*this).operator++();
	}

	T* operator++(int) volatile
	{
		return fetch_add(1);
	}

	T* operator++(int)
	{
		return static_cast<volatile atomic&>(*this).operator++(0);
	}

	T* operator--() volatile
	{
		return fetch_sub(1) - 1;
	}

	T* operator--()
	{
		return static_cast<volatile atomic&>(*this).operator--();
	}

	T* operator--(int) volatile
	{
		return fetch_sub(1);
	}

	T* operator--(int)
	{
		return static_cast<volatile atomic&>(*this).operator--(0);
	}

private:
	atomic(const atomic&);
	atomic& operator=(const atomic&);
	atomic& operator=(const atomic&) volatile;

	T* _M_value;
};

/* ======================================================================
 * 7. atomic_flag（C++14 [atomics.flag]）
 * ====================================================================== */

/**
 * @brief C++98 版 std::atomic_flag。
 *
 * 不可拷贝；默认构造**零初始化**（std 为未初始化，本库选择更安全且确定；
 * 属文档化差异）。直接使用最底层原语（__atomic_test_and_set/__atomic_clear
 * 优先，__sync_* 全栅栏退化），与 atomic<T> 的锁后端选择无关——自旋锁本身
 * 也依赖这一原语。
 *
 * ATOMIC_FLAG_INIT：C++98 没有花括号初始化非聚合类的规则，故宏展开为 0L 并由
 * 本类的 bool 构造接住，**必须用直接初始化**：
 *     cxx14::atomic_flag f(cxx14::ATOMIC_FLAG_INIT);
 * `= ATOMIC_FLAG_INIT` 形制需要 C++11 列表初始化，本档不提供（文档化差异）。
 */
class atomic_flag
{
public:
	atomic_flag() : _M_flag(0) { }

	/// 接住 ATOMIC_FLAG_INIT（0L/false 清零；true 置位）。
	atomic_flag(bool initial) : _M_flag(initial ? 1 : 0) { }

	/// 置位并返回旧值（true 表示原来已置位）。默认 seq_cst。
	bool test_and_set(memory_order order = memory_order_seq_cst) volatile
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		return __atomic_test_and_set(
		    const_cast<unsigned char*>(&_M_flag),
		    detail::to_builtin_order(order));
#else
		(void)order;
		__sync_synchronize();
		unsigned char old = __sync_lock_test_and_set(
		    const_cast<unsigned char*>(&_M_flag),
		    static_cast<unsigned char>(1));
		__sync_synchronize();
		return old != 0;
#endif
	}

	bool test_and_set(memory_order order = memory_order_seq_cst)
	{
		return static_cast<volatile atomic_flag&>(*this).test_and_set(order);
	}

	/// 清零（release 语义）。
	void clear(memory_order order = memory_order_seq_cst) volatile
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		__atomic_clear(const_cast<unsigned char*>(&_M_flag),
		               detail::to_builtin_order(order));
#else
		(void)order;
		__sync_synchronize();
		*const_cast<unsigned char*>(&_M_flag) = 0;
		__sync_synchronize();
#endif
	}

	void clear(memory_order order = memory_order_seq_cst)
	{
		static_cast<volatile atomic_flag&>(*this).clear(order);
	}

private:
	atomic_flag(const atomic_flag&);
	atomic_flag& operator=(const atomic_flag&);
	atomic_flag& operator=(const atomic_flag&) volatile;

	unsigned char _M_flag;
};

/* ======================================================================
 * 7b. 标准初始化宏（C++14 [atomics.types.operations] 同族）
 *
 * 标准把 ATOMIC_VAR_INIT(v) 写成 `{ v }`、ATOMIC_FLAG_INIT 写成 `{ 0 }`；
 * C++98 没有“非聚合类用花括号初始化”的规则，且 atomic 的拷贝被封印，故本档
 * 改成 (v) / 0L 并靠构造接住。**用法必须是直接初始化**：
 *     cxx14::atomic<int> a(cxx14::ATOMIC_VAR_INIT(1));
 *     cxx14::atomic_flag f(cxx14::ATOMIC_FLAG_INIT);
 * 这是文档化的形制差异，不假装支持 `= ATOMIC_VAR_INIT(...)`。
 * ====================================================================== */

#ifndef ATOMIC_VAR_INIT
# define ATOMIC_VAR_INIT(value) (value)
#endif

#ifndef ATOMIC_FLAG_INIT
# define ATOMIC_FLAG_INIT 0L
#endif

/* ======================================================================
 * 8. 栅栏（C++14 [atomics.fences]）
 * ====================================================================== */

/**
 * @brief 线程间内存栅栏（相当于 std::atomic_thread_fence）。
 *
 * __atomic_* 后端逐档映射；__sync_* 后端只能用全栅栏 __sync_synchronize，
 * 因此任何记忆序实参都会得到不弱于 seq_cst 的栅栏。
 */
inline void atomic_thread_fence(memory_order order = memory_order_seq_cst)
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
inline void atomic_signal_fence(memory_order order = memory_order_seq_cst)
{
#if CXX14_HAS_ATOMIC_BUILTINS
	__atomic_signal_fence(detail::to_builtin_order(order));
#else
	(void)order;
	__asm__ __volatile__("" ::: "memory");
#endif
}

/* ======================================================================
 * 9. 原子自由函数（C++14 [atomics.types.operations]/[atomics.flag] 全族）
 *
 * std 对每个成员/自由函数同时声明 volatile 与非 volatile 两套指针形参；
 * 两套都给，调用方才不必依赖“加限定转换”，且 volatile atomic 对象能直接传。
 * ====================================================================== */

template <typename T>
inline bool atomic_is_lock_free(const atomic<T>* object)
{
	return object->is_lock_free();
}

template <typename T>
inline bool atomic_is_lock_free(const volatile atomic<T>* object)
{
	return object->is_lock_free();
}

/// 初始化（非原子；仅用于对象发布前）。std 规定等价于 relaxed store。
template <typename T>
inline void atomic_init(atomic<T>* object, T desired)
{
	object->store(desired, memory_order_relaxed);
}

template <typename T>
inline void atomic_init(volatile atomic<T>* object, T desired)
{
	object->store(desired, memory_order_relaxed);
}

template <typename T>
inline void atomic_store(atomic<T>* object, T desired)
{
	object->store(desired);
}

template <typename T>
inline void atomic_store(volatile atomic<T>* object, T desired)
{
	object->store(desired);
}

template <typename T>
inline void atomic_store_explicit(atomic<T>* object, T desired,
                                  memory_order order)
{
	object->store(desired, order);
}

template <typename T>
inline void atomic_store_explicit(volatile atomic<T>* object, T desired,
                                  memory_order order)
{
	object->store(desired, order);
}

template <typename T>
inline T atomic_load(const atomic<T>* object)
{
	return object->load();
}

template <typename T>
inline T atomic_load(const volatile atomic<T>* object)
{
	return object->load();
}

template <typename T>
inline T atomic_load_explicit(const atomic<T>* object, memory_order order)
{
	return object->load(order);
}

template <typename T>
inline T atomic_load_explicit(const volatile atomic<T>* object,
                              memory_order order)
{
	return object->load(order);
}

template <typename T>
inline T atomic_exchange(atomic<T>* object, T desired)
{
	return object->exchange(desired);
}

template <typename T>
inline T atomic_exchange(volatile atomic<T>* object, T desired)
{
	return object->exchange(desired);
}

template <typename T>
inline T atomic_exchange_explicit(atomic<T>* object, T desired,
                                  memory_order order)
{
	return object->exchange(desired, order);
}

template <typename T>
inline T atomic_exchange_explicit(volatile atomic<T>* object, T desired,
                                  memory_order order)
{
	return object->exchange(desired, order);
}

template <typename T>
inline bool atomic_compare_exchange_weak(atomic<T>* object, T* expected,
                                         T desired)
{
	return object->compare_exchange_weak(*expected, desired);
}

template <typename T>
inline bool atomic_compare_exchange_weak(volatile atomic<T>* object,
                                         T* expected, T desired)
{
	return object->compare_exchange_weak(*expected, desired);
}

template <typename T>
inline bool atomic_compare_exchange_weak_explicit(atomic<T>* object,
                                                  T* expected, T desired,
                                                  memory_order success,
                                                  memory_order failure)
{
	return object->compare_exchange_weak(*expected, desired, success,
	                                     failure);
}

template <typename T>
inline bool atomic_compare_exchange_weak_explicit(volatile atomic<T>* object,
                                                  T* expected, T desired,
                                                  memory_order success,
                                                  memory_order failure)
{
	return object->compare_exchange_weak(*expected, desired, success,
	                                     failure);
}

template <typename T>
inline bool atomic_compare_exchange_strong(atomic<T>* object, T* expected,
                                           T desired)
{
	return object->compare_exchange_strong(*expected, desired);
}

template <typename T>
inline bool atomic_compare_exchange_strong(volatile atomic<T>* object,
                                           T* expected, T desired)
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
inline bool atomic_compare_exchange_strong_explicit(
    volatile atomic<T>* object, T* expected, T desired, memory_order success,
    memory_order failure)
{
	return object->compare_exchange_strong(*expected, desired, success,
	                                       failure);
}

/* fetch 族自由函数的形制逐字对齐 std：add/sub 的第二形参是
   atomic<T>::difference_type（整型特化为 value_type；指针特化为 ptrdiff_t），
   and/or/xor 用 value_type。bool/浮点/UDT 没有 difference_type → add/sub 的
   调用在替换阶段软失败（与 std 的“无匹配函数”同构）。 */

template <typename T>
inline T atomic_fetch_add(atomic<T>* object,
                          typename atomic<T>::difference_type arg)
{
	return object->fetch_add(arg);
}

template <typename T>
inline T atomic_fetch_add(volatile atomic<T>* object,
                          typename atomic<T>::difference_type arg)
{
	return object->fetch_add(arg);
}

template <typename T>
inline T atomic_fetch_add_explicit(atomic<T>* object,
                                   typename atomic<T>::difference_type arg,
                                   memory_order order)
{
	return object->fetch_add(arg, order);
}

template <typename T>
inline T atomic_fetch_add_explicit(volatile atomic<T>* object,
                                   typename atomic<T>::difference_type arg,
                                   memory_order order)
{
	return object->fetch_add(arg, order);
}

template <typename T>
inline T atomic_fetch_sub(atomic<T>* object,
                          typename atomic<T>::difference_type arg)
{
	return object->fetch_sub(arg);
}

template <typename T>
inline T atomic_fetch_sub(volatile atomic<T>* object,
                          typename atomic<T>::difference_type arg)
{
	return object->fetch_sub(arg);
}

template <typename T>
inline T atomic_fetch_sub_explicit(atomic<T>* object,
                                   typename atomic<T>::difference_type arg,
                                   memory_order order)
{
	return object->fetch_sub(arg, order);
}

template <typename T>
inline T atomic_fetch_sub_explicit(volatile atomic<T>* object,
                                   typename atomic<T>::difference_type arg,
                                   memory_order order)
{
	return object->fetch_sub(arg, order);
}

template <typename T>
inline T atomic_fetch_and(atomic<T>* object,
                          typename atomic<T>::value_type arg)
{
	return object->fetch_and(arg);
}

template <typename T>
inline T atomic_fetch_and(volatile atomic<T>* object,
                          typename atomic<T>::value_type arg)
{
	return object->fetch_and(arg);
}

template <typename T>
inline T atomic_fetch_and_explicit(atomic<T>* object,
                                   typename atomic<T>::value_type arg,
                                   memory_order order)
{
	return object->fetch_and(arg, order);
}

template <typename T>
inline T atomic_fetch_and_explicit(volatile atomic<T>* object,
                                   typename atomic<T>::value_type arg,
                                   memory_order order)
{
	return object->fetch_and(arg, order);
}

template <typename T>
inline T atomic_fetch_or(atomic<T>* object,
                         typename atomic<T>::value_type arg)
{
	return object->fetch_or(arg);
}

template <typename T>
inline T atomic_fetch_or(volatile atomic<T>* object,
                         typename atomic<T>::value_type arg)
{
	return object->fetch_or(arg);
}

template <typename T>
inline T atomic_fetch_or_explicit(atomic<T>* object,
                                  typename atomic<T>::value_type arg,
                                  memory_order order)
{
	return object->fetch_or(arg, order);
}

template <typename T>
inline T atomic_fetch_or_explicit(volatile atomic<T>* object,
                                  typename atomic<T>::value_type arg,
                                  memory_order order)
{
	return object->fetch_or(arg, order);
}

template <typename T>
inline T atomic_fetch_xor(atomic<T>* object,
                          typename atomic<T>::value_type arg)
{
	return object->fetch_xor(arg);
}

template <typename T>
inline T atomic_fetch_xor(volatile atomic<T>* object,
                          typename atomic<T>::value_type arg)
{
	return object->fetch_xor(arg);
}

template <typename T>
inline T atomic_fetch_xor_explicit(atomic<T>* object,
                                   typename atomic<T>::value_type arg,
                                   memory_order order)
{
	return object->fetch_xor(arg, order);
}

template <typename T>
inline T atomic_fetch_xor_explicit(volatile atomic<T>* object,
                                   typename atomic<T>::value_type arg,
                                   memory_order order)
{
	return object->fetch_xor(arg, order);
}

/* atomic_flag 的自由函数：std 同样给 volatile/非 volatile 两套指针形参。 */
inline bool atomic_flag_test_and_set(atomic_flag* object)
{
	return object->test_and_set(memory_order_seq_cst);
}

inline bool atomic_flag_test_and_set(volatile atomic_flag* object)
{
	return object->test_and_set(memory_order_seq_cst);
}

inline bool atomic_flag_test_and_set_explicit(atomic_flag* object,
                                              memory_order order)
{
	return object->test_and_set(order);
}

inline bool atomic_flag_test_and_set_explicit(volatile atomic_flag* object,
                                              memory_order order)
{
	return object->test_and_set(order);
}

inline void atomic_flag_clear(atomic_flag* object)
{
	object->clear(memory_order_seq_cst);
}

inline void atomic_flag_clear(volatile atomic_flag* object)
{
	object->clear(memory_order_seq_cst);
}

inline void atomic_flag_clear_explicit(atomic_flag* object,
                                       memory_order order)
{
	object->clear(order);
}

inline void atomic_flag_clear_explicit(volatile atomic_flag* object,
                                       memory_order order)
{
	object->clear(order);
}

/**
 * @brief kill_dependency：纯类型变换、运行时零开销（C++14 [atomics.fences]/2）。
 *
 * C++98 无依赖序（consume 已退化为 acquire 实现），语义上只需把值搬一次。
 */
template <typename T>
inline T kill_dependency(T value)
{
	T result(value);
	return result;
}

/* ======================================================================
 * 10. 类型别名（C++14 [atomics.typedefs]）
 *
 * 标准别名都是 `atomic<T>` 的别名（不是新类型）。char16_t/char32_t 在 C++98
 * 没有独立类型，退化为 __CHAR16_TYPE__/__CHAR32_TYPE__（通常是 unsigned
 * short/int），因此 atomic_char16_t / atomic_char32_t 可能与 atomic_ushort /
 * atomic_uint 是同一类型——属文档化近似（见 docs/原子模块_C++14对齐.md）。
 * long long 是 C++98 扩展，用 detail::cxx14_long_long（__extension__ 别名）
 * 避开 -pedantic 告警。
 * ====================================================================== */

typedef atomic<bool> atomic_bool;
typedef atomic<char> atomic_char;
typedef atomic<signed char> atomic_schar;
typedef atomic<unsigned char> atomic_uchar;
typedef atomic<short> atomic_short;
typedef atomic<unsigned short> atomic_ushort;
typedef atomic<int> atomic_int;
typedef atomic<unsigned int> atomic_uint;
typedef atomic<long> atomic_long;
typedef atomic<unsigned long> atomic_ulong;
typedef atomic<detail::cxx14_long_long> atomic_llong;
typedef atomic<detail::cxx14_unsigned_long_long> atomic_ullong;
typedef atomic<wchar_t> atomic_wchar_t;

#if defined(__CHAR16_TYPE__)
typedef atomic<__CHAR16_TYPE__> atomic_char16_t;
#else
typedef atomic<unsigned short> atomic_char16_t;
#endif

#if defined(__CHAR32_TYPE__)
typedef atomic<__CHAR32_TYPE__> atomic_char32_t;
#else
typedef atomic<unsigned int> atomic_char32_t;
#endif

typedef atomic<int_least8_t> atomic_int_least8_t;
typedef atomic<uint_least8_t> atomic_uint_least8_t;
typedef atomic<int_least16_t> atomic_int_least16_t;
typedef atomic<uint_least16_t> atomic_uint_least16_t;
typedef atomic<int_least32_t> atomic_int_least32_t;
typedef atomic<uint_least32_t> atomic_uint_least32_t;
typedef atomic<int_least64_t> atomic_int_least64_t;
typedef atomic<uint_least64_t> atomic_uint_least64_t;

typedef atomic<int_fast8_t> atomic_int_fast8_t;
typedef atomic<uint_fast8_t> atomic_uint_fast8_t;
typedef atomic<int_fast16_t> atomic_int_fast16_t;
typedef atomic<uint_fast16_t> atomic_uint_fast16_t;
typedef atomic<int_fast32_t> atomic_int_fast32_t;
typedef atomic<uint_fast32_t> atomic_uint_fast32_t;
typedef atomic<int_fast64_t> atomic_int_fast64_t;
typedef atomic<uint_fast64_t> atomic_uint_fast64_t;

typedef atomic<intptr_t> atomic_intptr_t;
typedef atomic<uintptr_t> atomic_uintptr_t;
typedef atomic<std::size_t> atomic_size_t;
typedef atomic<std::ptrdiff_t> atomic_ptrdiff_t;
typedef atomic<intmax_t> atomic_intmax_t;
typedef atomic<uintmax_t> atomic_uintmax_t;

/* ======================================================================
 * 11. shared_ptr 控制块底层接口（detail；保持向后兼容，勿改签名）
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

// 内部宏清理（F7）：CXX14_DETAIL_CPU_RELAX 仅在本头内展开。
#undef CXX14_DETAIL_CPU_RELAX

#endif // CXX14_ATOMIC_HPP
