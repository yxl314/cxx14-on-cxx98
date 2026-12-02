// -*- C++ -*-
// win32 线程后端（Win32 API）—— 由 GCC 6.4 libstdc++ 的 gthr-win32 接口形状改造。
//
// 参考源（只读，C++14 分支）：
//   src/third_party/gcc-6.4/include/c++/6/bits/gthr.h
//   src/third_party/gcc-6.4/include/c++/6/bits/gthr-default.h（pthread 后端；
//   本库以 detail/concurrency/gthread.hpp 的形式提供）
//
// ===========================================================================
// 为什么需要这个后端
// ===========================================================================
// 本库的平台线程原语集中在 <cxx14/detail/concurrency/gthread.hpp>，只有两个
// 后端：pthread（POSIX / MinGW winpthreads）与单线程退化。MSVC（cl 19.51）
// 没有 <pthread.h>，平台探测会把整库判为「无 pthread」并退化为单线程
// （CXX14_GTHREAD_SINGLE）——那意味着 mutex/condition_variable/thread 全部
// 失去并发能力。本头提供**第三个真实线程后端**：用 Win32 API 实现与 pthread
// 后端同名同形的 __gthread_* 原语。
//
// ===========================================================================
// 后端选择（见 detail/platform.hpp §3）
// ===========================================================================
//   * MSVC（_MSC_VER）且未显式 -DCXX14_GTHREAD_SINGLE → CXX14_GTHREAD_WIN32=1，
//     gthread.hpp 包含本头（实现放在独立头，gthread.hpp 只做分派）；
//   * 显式 -DCXX14_GTHREAD_SINGLE → 仍走单线程退化（可在 MSVC 上验证退化路径）；
//   * 其它平台（含 MinGW）不受影响：pthread 后端优先。
//
// ===========================================================================
// 原语映射与语义边界（逐条与 pthread 对照）
// ===========================================================================
//   mutex                     SRWLOCK（**非递归**，与 pthread 默认 mutex 一致：
//                             同线程重复 lock 死锁、trylock 返回 EBUSY；零值
//                             静态初始化 ⇒ CXX14_GTHREAD_MUTEX_INIT 可用）。
//                             条件变量用 SleepConditionVariableSRW 搭配。
//   recursive_mutex           CRITICAL_SECTION（可重入，等价 pthread 的
//                             PTHREAD_MUTEX_RECURSIVE；无静态初始化器，只能
//                             走 CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION）。
//   condition_variable        CONDITION_VARIABLE + SleepConditionVariableSRW /
//                             SleepConditionVariableCS（仅递归 mutex 用）/
//                             WakeConditionVariable / WakeAllConditionVariable。
//                             等待返回时临界区按 Win32 契约重新持有（与
//                             pthread_cond_wait 一致）；可能虚假唤醒（与
//                             pthread 一致，标准允许）。
//   thread                    _beginthreadex（CRT 线程初始化：locale/TLS/exit
//                             回调）+ 句柄等待 join；detach 关闭句柄。
//                             完整 void* 返回值经**线程记录结构**（引用计数）
//                             回传：Win32 线程退出码只有 32 位，x64 的指针不能
//                             直接走退出码；join 从记录读完整指针。
//   once_flag / call_once     InitOnceExecuteOnce 的**异常语义不满足** C++14
//                             的「callable 抛异常后必须可重试」——MSDN 明确
//                             回调抛异常时初始化单元保持"进行中"，其它线程
//                             永久阻塞。故本后端**自管三态状态机**
//                             （0=未执行/1=执行中/2=已完成）+ 全局 SRWLOCK/
//                             CONDITION_VARIABLE：异常时回滚到 0、唤醒等待者
//                             并重抛，下一次调用重新执行 callable。
//   this_thread::yield        SwitchToThread（等价 sched_yield 的"让出余量"）。
//   this_thread::sleep_for    Sleep（毫秒粒度；不足 1ms 按 1ms，文档化）。
//   this_thread::get_id       GetCurrentThreadId；thread 对象保存
//                             { _beginthreadex 句柄, 线程 id }，id 相等即同一
//                             线程（与 pthread_equal 的语义等价；到期线程 id
//                             可能被系统复用，与 pthread_t 相同的边界）。
//   timedlock / timedwait     Win32 没有「带超时的临界区/条件变量」绝对时间
//                             接口：**绝对 deadline（CLOCK_REALTIME 语义 =
//                             system_clock 墙钟）→ 相对毫秒**换算后交给
//                             SleepConditionVariableSRW；timedlock 用
//                             TryAcquireSRWLockExclusive / TryEnterCriticalSection
//                             + Sleep(1) 轮询。语义
//                             「不早于 deadline 放弃、可能晚于 deadline 返回」
//                             （B 边界：系统时间被调整时等待长度会偏离请求值，
//                             与 pthread_mutex_timedlock 的 CLOCK_REALTIME
//                             前提相同）。
//   rwlock                    Win32 只有 SRWLOCK（无递归、无 timed、unlock 需
//                             区分读写模式），无法直接满映射 __gthread_rwlock_*
//                             （单 unlock 入口）。本后端用
//                             CRITICAL_SECTION + CONDITION_VARIABLE + 计数实现
//                             读写锁（写者优先，避免写者饿死）；timed 版本用
//                             绝对 deadline + SleepConditionVariableCS 轮询。
//   TLS key                   FlsAlloc（FLS 有线程退出回调；TlsAlloc 没有）。
//
// ===========================================================================
// 已知边界（docs 记录）
// ===========================================================================
//   * 未捕获异常穿出线程函数 → _endthreadex(0)（不 terminate 进程；与 pthread
//     后端不同。本库 thread 模块自己在 execute_native_thread_routine 里
//     catch(...) + std::terminate，故对外语义仍与 GCC 一致）。
//   * rwlock 无自死锁检测（EDEADLK 不返回）：同线程读锁后再写锁会死等，
//     与 pthread_rwlock 默认（非 ERRORCHECK）行为一致。
//   * condition_variable 只与普通 mutex（SRWLOCK）搭配（SleepConditionVariableSRW）；
//     __gthread_cond_wait_recursive 与递归 mutex（CRITICAL_SECTION）搭配
//     （SleepConditionVariableCS）。对递归持有的临界区，系统释放/恢复次数
//     未按递归计数承诺，属库内非公开边界（公共 condition_variable 不触发）。
//   * 全局 once 状态机锁/条件变量是**进程级**（inline 函数静态对象跨 TU 唯一），
//     只用于 __gthread_once，不同 once_flag 之间共享同一把锁（串行化开销，
//     语义正确）。
// ===========================================================================

#ifndef _CXX14_DETAIL_CONCURRENCY_WIN32_THREAD_HPP
#define _CXX14_DETAIL_CONCURRENCY_WIN32_THREAD_HPP 1

// 本头只允许在 Windows（非 Cygwin）上编译：Cygwin 有 pthread，走 pthread 后端；
// 其它平台没有 Win32 API 可调。由 gthread.hpp 的分派保证不误包含。
#if !defined(_WIN32) || defined(__CYGWIN__)
# error "cxx14/detail/concurrency/win32_thread.hpp: 仅适用于 Windows（MSVC 等无 pthread 的工具链）；其它平台请走 gthread.hpp 的 pthread/单线程后端"
#endif

// <windows.h> 的宏卫生：默认会定义 min/max 宏并包含大量无关 API。本库是
// 头文件库，必须**不把**这些宏泄漏给消费者：只在包含 <windows.h> 期间定义
// WIN32_LEAN_AND_MEAN/NOMINMAX，包含后若原本没有则恢复（不覆盖用户已有定义）。
#ifndef WIN32_LEAN_AND_MEAN
# define WIN32_LEAN_AND_MEAN 1
# define CXX14_WIN32_UNDEF_LEAN_AND_MEAN 1
#endif
#ifndef NOMINMAX
# define NOMINMAX 1
# define CXX14_WIN32_UNDEF_NOMINMAX 1
#endif
#include <windows.h>
#include <process.h>
#ifdef CXX14_WIN32_UNDEF_NOMINMAX
# undef NOMINMAX
# undef CXX14_WIN32_UNDEF_NOMINMAX
#endif
#ifdef CXX14_WIN32_UNDEF_LEAN_AND_MEAN
# undef WIN32_LEAN_AND_MEAN
# undef CXX14_WIN32_UNDEF_LEAN_AND_MEAN
#endif

#include <cstddef>
#include <new>			// std::nothrow
#include <time.h>		// struct timespec（UCRT 提供 C11 timespec）
#include <errno.h>		// EBUSY/EDEADLK/ETIMEDOUT/EAGAIN/ENOMEM/EINVAL/EPERM

namespace cxx14
{
namespace detail
{
namespace concurrency
{

// ===========================================================================
// 0. 后端能力宏（与 gthread.hpp 的 pthread 后端同名同值；公共头按这些宏
//    条件化 timed 类/读写锁的可用性）
// ===========================================================================
#define CXX14_GTHREADS 1
#define CXX14_GTHREADS_CXX0X 1

/* POSIX like conditional variables are supported.  Please look at comments
   in gthr.h for details. */
#define CXX14_GTHREAD_HAS_COND	1

// 普通 mutex 用 SRWLOCK（零值即未持有），故同时提供静态初始化器与动态初始化
// 函数；recursive_mutex 用 CRITICAL_SECTION（必须运行期初始化，只有函数）。
// CXX14_GTHREAD_*_INIT_FUNCTION 被 mutex.hpp 当**函数名**在
// cxx14::__mutex_detail 命名空间里展开，故宏必须带全限定名（pthread 后端在
// glibc 上走 PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP 静态初始化分支，不会
// 展开这个宏；Win32 后端的 recursive_mutex 必须走函数分支）。
#define CXX14_GTHREAD_MUTEX_INIT SRWLOCK_INIT
#define CXX14_GTHREAD_MUTEX_INIT_FUNCTION \
  ::cxx14::detail::concurrency::__gthread_mutex_init_function
#define CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION \
  ::cxx14::detail::concurrency::__gthread_recursive_mutex_init_function

// 条件变量是零值可用的无状态原语：静态初始化器可直用。
#define CXX14_GTHREAD_COND_INIT CONDITION_VARIABLE_INIT

// 三态状态机的静态初始化：{ 0 } = 未执行。
#define CXX14_GTHREAD_ONCE_INIT { 0 }

// __gthread_time_t = struct timespec（绝对 CLOCK_REALTIME 语义）。
typedef struct timespec __gthread_time_t;
#define CXX14_GTHREAD_TIME_INIT {0,0}

// 读写锁：本后端完整提供（见文件末尾实现），timed 版本按绝对 deadline 轮询。
#define CXX14_GTHREAD_HAS_RWLOCK 1
#define CXX14_GTHREAD_HAS_RWLOCK_TIMED 1

// ===========================================================================
// 1. 时间换算（绝对 CLOCK_REALTIME timespec ↔ Win32 FILETIME 100ns）
//
// pthread 的 timed* 接口收「绝对 CLOCK_REALTIME 时刻」；Win32 只有相对超时。
// 统一在这里换算：GetSystemTimeAsFileTime 给 1601-01-01 起的 100ns 计数，
// 减去 116444736000000000（1601→1970 的 100ns 数）得到 Unix 纪元 100ns 计数。
// B 边界：系统时间被调整（NTP 跳变/手工改表）时等待长度会偏离请求值——与
// 直接用 CLOCK_REALTIME 的 pthread 实现同口径。
// ===========================================================================
static inline unsigned long long
__gthread_now_100ns (void)
{
  FILETIME __ft;
  GetSystemTimeAsFileTime (&__ft);
  const unsigned long long __win_epoch
    = (static_cast<unsigned long long> (__ft.dwHighDateTime) << 32)
      | static_cast<unsigned long long> (__ft.dwLowDateTime);
  /* 1601-01-01 → 1970-01-01 的 100ns 数。 */
  return __win_epoch - 116444736000000000ULL;
}

static inline unsigned long long
__gthread_deadline_100ns (const __gthread_time_t *__abs_timeout)
{
  return static_cast<unsigned long long> (__abs_timeout->tv_sec) * 10000000ULL
	 + static_cast<unsigned long long> (__abs_timeout->tv_nsec) / 100ULL;
}

// 剩余毫秒（向上取整；至少 1ms，因为 Win32 超时 0 = 立即返回，不能用来
// 「等到 deadline」）。超过 INFINITE 的量分段睡眠（见 __gthread_sleep_for）。
static inline DWORD
__gthread_remaining_ms (unsigned long long __now_100ns,
			const __gthread_time_t *__abs_timeout)
{
  const unsigned long long __deadline = __gthread_deadline_100ns (__abs_timeout);
  if (__now_100ns >= __deadline)
    return 0;
  unsigned long long __ms = (__deadline - __now_100ns + 9999ULL) / 10000ULL;
  if (__ms == 0)
    __ms = 1;
  return __ms > 0xFFFFFFFEULL ? 0xFFFFFFFEUL : static_cast<DWORD> (__ms);
}

// ===========================================================================
// 2. mutex / recursive_mutex
//
// 两个类型用不同原生对象，分别对齐 pthread 的两种 mutex 语义：
//   * 普通 mutex = SRWLOCK（独占、**非递归**）：与 pthread 默认 mutex 一致
//     （同线程二次 lock 死锁、trylock 返回 EBUSY）。SRWLOCK 零值即"未持有"，
//     因此支持零值静态初始化（CXX14_GTHREAD_MUTEX_INIT = SRWLOCK_INIT）。
//   * recursive_mutex = CRITICAL_SECTION（可重入计数），等价 pthread 的
//     PTHREAD_MUTEX_RECURSIVE；没有静态初始化器 → 走 INIT_FUNCTION。
// ===========================================================================
typedef SRWLOCK __gthread_mutex_t;
typedef CRITICAL_SECTION __gthread_recursive_mutex_t;

static inline int
__gthread_active_p (void)
{
  return 1;
}

static inline int
__gthread_mutex_init_function (__gthread_mutex_t *__mutex)
{
  // SRWLOCK 零值即为未持有状态；InitializeSRWLock 显式置零，语义等价于
  // pthread_mutex_init 的"未加锁、非递归"默认属性。
  InitializeSRWLock (__mutex);
  return 0;
}

static inline int
__gthread_mutex_destroy (__gthread_mutex_t *__mutex)
{
  // SRWLOCK 不需要销毁；保持 pthread 接口形状。
  (void) __mutex;
  return 0;
}

static inline int
__gthread_mutex_lock (__gthread_mutex_t *__mutex)
{
  AcquireSRWLockExclusive (__mutex);
  return 0;
}

static inline int
__gthread_mutex_trylock (__gthread_mutex_t *__mutex)
{
  // pthread 口径：0 = 获得，EBUSY = 忙（含同线程重复 trylock：非递归语义）。
  return TryAcquireSRWLockExclusive (__mutex) ? 0 : EBUSY;
}

static inline int
__gthread_mutex_unlock (__gthread_mutex_t *__mutex)
{
  ReleaseSRWLockExclusive (__mutex);
  return 0;
}

// 绝对 CLOCK_REALTIME 超时：TryAcquireSRWLockExclusive + Sleep(1) 轮询。
// 语义：不早于 deadline 放弃；可能晚于 deadline 返回（Sleep 粒度 ~1ms，
// 系统负载高时更晚）。与 pthread_mutex_timedlock 的 CLOCK_REALTIME 前提一致。
static inline int
__gthread_mutex_timedlock (__gthread_mutex_t *__mutex,
			   const __gthread_time_t *__abs_timeout)
{
  for (;;)
    {
      if (TryAcquireSRWLockExclusive (__mutex))
	return 0;
      const unsigned long long __now = __gthread_now_100ns ();
      const DWORD __ms = __gthread_remaining_ms (__now, __abs_timeout);
      if (__ms == 0)
	return ETIMEDOUT;
      Sleep (__ms > 1 ? 1 : __ms);
    }
}

static inline int
__gthread_recursive_mutex_init_function (__gthread_recursive_mutex_t *__mutex)
{
  // 语义差异：pthread_mutex_init 失败返回 ENOMEM；InitializeCriticalSection
  // 自 Vista 起只在极低内存时抛 STATUS_NO_MEMORY 异常，没有错误返回值。
  InitializeCriticalSection (__mutex);
  return 0;
}

static inline int
__gthread_recursive_mutex_lock (__gthread_recursive_mutex_t *__mutex)
{
  EnterCriticalSection (__mutex);
  return 0;
}

static inline int
__gthread_recursive_mutex_trylock (__gthread_recursive_mutex_t *__mutex)
{
  // 递归 mutex 的 trylock 在同线程已持有时成功（pthread 递归 mutex 同语义）。
  return TryEnterCriticalSection (__mutex) ? 0 : EBUSY;
}

static inline int
__gthread_recursive_mutex_unlock (__gthread_recursive_mutex_t *__mutex)
{
  LeaveCriticalSection (__mutex);
  return 0;
}

static inline int
__gthread_recursive_mutex_destroy (__gthread_recursive_mutex_t *__mutex)
{
  // 未持有却 DeleteCriticalSection 是未定义行为；pthread 同样要求解锁后销毁。
  DeleteCriticalSection (__mutex);
  return 0;
}

static inline int
__gthread_recursive_mutex_timedlock (__gthread_recursive_mutex_t *__mutex,
				     const __gthread_time_t *__abs_timeout)
{
  for (;;)
    {
      if (TryEnterCriticalSection (__mutex))
	return 0;
      const unsigned long long __now = __gthread_now_100ns ();
      const DWORD __ms = __gthread_remaining_ms (__now, __abs_timeout);
      if (__ms == 0)
	return ETIMEDOUT;
      Sleep (__ms > 1 ? 1 : __ms);
    }
}

// ===========================================================================
// 3. condition_variable
//
// CONDITION_VARIABLE 是**无状态**（不需初始化/销毁）的 Win32 原语：
//   * 普通 mutex（SRWLOCK）搭配 SleepConditionVariableSRW；
//   * 递归 mutex（CRITICAL_SECTION）搭配 SleepConditionVariableCS（仅供
//     __gthread_cond_wait_recursive 使用）；
//   * 等待返回时被搭配的锁已重新持有（与 pthread_cond_wait 一致）；
//   * 非超时等待用 INFINITE；超时等待把绝对 deadline 换算成剩余毫秒。
// 可能虚假唤醒（标准允许；所有 wait 调用点都在谓词循环里）。
// ===========================================================================
typedef CONDITION_VARIABLE __gthread_cond_t;

static inline int
__gthread_cond_init_function (__gthread_cond_t *__cond)
{
  InitializeConditionVariable (__cond);
  return 0;
}

static inline int
__gthread_cond_destroy (__gthread_cond_t *__cond)
{
  // CONDITION_VARIABLE 没有销毁要求（文档：不需要释放）；保持 pthread 接口
  // 形状并返回 0。未销毁即释放内存与 pthread_cond_destroy 后的语义一致。
  (void) __cond;
  return 0;
}

static inline int
__gthread_cond_broadcast (__gthread_cond_t *__cond)
{
  WakeAllConditionVariable (__cond);
  return 0;
}

static inline int
__gthread_cond_signal (__gthread_cond_t *__cond)
{
  WakeConditionVariable (__cond);
  return 0;
}

static inline int
__gthread_cond_wait (__gthread_cond_t *__cond,
		     __gthread_mutex_t *__mutex)
{
  if (!SleepConditionVariableSRW (__cond, __mutex, INFINITE, 0))
    {
      // INFINITE 不会超时；失败只可能是参数/状态错误。
      return GetLastError () == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
    }
  return 0;
}

static inline int
__gthread_cond_timedwait (__gthread_cond_t *__cond,
			  __gthread_mutex_t *__mutex,
			  const __gthread_time_t *__abs_timeout)
{
  const unsigned long long __now = __gthread_now_100ns ();
  const DWORD __ms = __gthread_remaining_ms (__now, __abs_timeout);
  // deadline 已过：立即返回 ETIMEDOUT（pthread 语义：仍重新持有 mutex——
  // 调用点进来时持有，这里直接返回，锁未被释放，语义正确）。
  if (__ms == 0)
    return ETIMEDOUT;
  if (!SleepConditionVariableSRW (__cond, __mutex, __ms, 0))
    {
      // 超时返回时锁已重新持有（Win32 契约），调用方可直接用锁。
      return GetLastError () == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
    }
  return 0;
}

static inline int
__gthread_cond_wait_recursive (__gthread_cond_t *__cond,
			       __gthread_recursive_mutex_t *__mutex)
{
  if (!SleepConditionVariableCS (__cond, __mutex, INFINITE))
    return GetLastError () == ERROR_TIMEOUT ? ETIMEDOUT : EINVAL;
  return 0;
}

// ===========================================================================
// 4. once_flag / call_once 支撑（__gthread_once）
//
// 不能用 InitOnceExecuteOnce：MSDN 明确「回调抛出异常时初始化单元保持未完成
// 且不会重试」——C++14 要求 callable 抛异常后下一次 call_once 必须重新执行。
// 故自管三态状态机：
//   0 = 未执行（或上次抛异常已回滚）→ 抢占者置 1 并执行 callable
//   1 = 执行中 → 等待者阻塞在全局条件变量上
//   2 = 已完成 → 直接返回
// 异常路径：回滚 1→0 并 WakeAll，然后重抛（不吞异常）。
// 锁/条件变量是进程级（inline 函数静态对象跨 TU 唯一；C++98 7.1.2/4）。
// ===========================================================================
struct __gthread_once_t
{
  long _M_state;		// 0 = 未执行，1 = 执行中，2 = 已完成
};

static inline SRWLOCK &
__gthread_once_lock (void)
{
  static SRWLOCK __lock = SRWLOCK_INIT;
  return __lock;
}

static inline CONDITION_VARIABLE &
__gthread_once_cond (void)
{
  static CONDITION_VARIABLE __cond = CONDITION_VARIABLE_INIT;
  return __cond;
}

static inline int
__gthread_once (__gthread_once_t *__once, void (*__func) (void))
{
  AcquireSRWLockExclusive (&__gthread_once_lock ());
  while (__once->_M_state == 1)
    SleepConditionVariableSRW (&__gthread_once_cond (),
			       &__gthread_once_lock (), INFINITE, 0);
  if (__once->_M_state == 2)
    {
      ReleaseSRWLockExclusive (&__gthread_once_lock ());
      return 0;
    }
  // 0（未执行/已回滚）：本线程抢占执行权。
  __once->_M_state = 1;
  ReleaseSRWLockExclusive (&__gthread_once_lock ());

  try
    {
      __func ();
    }
  catch (...)
    {
      // 回滚到「未执行」，唤醒等待者重试，然后原样重抛。
      AcquireSRWLockExclusive (&__gthread_once_lock ());
      __once->_M_state = 0;
      WakeAllConditionVariable (&__gthread_once_cond ());
      ReleaseSRWLockExclusive (&__gthread_once_lock ());
      throw;
    }

  AcquireSRWLockExclusive (&__gthread_once_lock ());
  __once->_M_state = 2;
  WakeAllConditionVariable (&__gthread_once_cond ());
  ReleaseSRWLockExclusive (&__gthread_once_lock ());
  return 0;
}

// ===========================================================================
// 5. 线程私有数据（__gthread_key_*）
//
// (pthread_key_t, pthread_getspecific/setspecific, 析构器) 的 Win32 等价物。
// TlsAlloc 没有线程退出回调，FlsAlloc 有 → 用 FLS 实现析构语义。
//   * 值节点 __gthread_key_node 存 {用户值, 该 key 的析构器}（FLS 回调只拿到
//     值，析构器必须随值保存）；
//   * FlsSetValue 覆盖旧值时不调用旧值析构（与 pthread_setspecific 一致）；
//   * FlsFree 不触发回调（与 pthread_key_delete 一致：线程内残留值泄漏，
//     POSIX 同样不要求处理）。
// ===========================================================================
struct __gthread_key_t
{
  DWORD _M_index;		// FlsAlloc 返回的 FLS 索引
  void (*_M_dtor) (void*);	// 线程退出时对该 key 的值的析构器（可为空）
};

struct __gthread_key_node
{
  void *_M_value;
  void (*_M_dtor) (void*);
};

static VOID WINAPI
__gthread_key_callback (PVOID __p)
{
  __gthread_key_node *__node = static_cast<__gthread_key_node *> (__p);
  if (!__node)
    return;
  if (__node->_M_dtor)
    __node->_M_dtor (__node->_M_value);
  delete __node;
}

static inline int
__gthread_key_create (__gthread_key_t *__key, void (*__dtor) (void *))
{
  const DWORD __index = FlsAlloc (&__gthread_key_callback);
  if (__index == FLS_OUT_OF_INDEXES)
    return EAGAIN;
  __key->_M_index = __index;
  __key->_M_dtor = __dtor;
  return 0;
}

static inline int
__gthread_key_delete (__gthread_key_t __key)
{
  return FlsFree (__key._M_index) ? 0 : EINVAL;
}

static inline void *
__gthread_getspecific (__gthread_key_t __key)
{
  __gthread_key_node *__node
    = static_cast<__gthread_key_node *> (FlsGetValue (__key._M_index));
  return __node ? __node->_M_value : 0;
}

static inline int
__gthread_setspecific (__gthread_key_t __key, const void *__ptr)
{
  __gthread_key_node *__node
    = static_cast<__gthread_key_node *> (FlsGetValue (__key._M_index));
  if (!__node)
    {
      __node = new (std::nothrow) __gthread_key_node;
      if (!__node)
	return ENOMEM;
      __node->_M_value = 0;
      __node->_M_dtor = __key._M_dtor;
      if (!FlsSetValue (__key._M_index, __node))
	{
	  delete __node;
	  return EINVAL;
	}
    }
  __node->_M_value = const_cast<void *> (__ptr);
  return 0;
}

// ===========================================================================
// 6. thread（create / join / detach / self / equal / yield）
//
// __gthread_t 必须是**值类型**（thread::id 直接按值持有并比较）：
//   { _M_handle, _M_id } —— 句柄用于 join/detach（线程退出后句柄仍有效，
//   直到 CloseHandle 才释放），id 用于 this_thread::get_id 的相等比较
//   （GetCurrentThread() 的伪句柄与 _beginthreadex 的真实句柄值不同，不能
//   直接比较句柄，故比较线程 id）。
//   * 默认构造 = { NULL, 0 }（无线程），thread::id 的默认值语义成立；
//   * 隐式转换到 HANDLE：保持 `thread::native_handle() != 0` 这类写法可用
//     （0 是空指针常量）；hash<thread::id> 由 thread.hpp 改为哈希 _M_id。
// ===========================================================================
// 线程启动/返回记录（定义见下节）：保存 callable 参数、返回值与引用计数。
// 前向声明即可——__gthread_t 只按指针持有它。
struct __gthread_thread_record;

struct __gthread_t
{
  HANDLE _M_handle;		// 线程句柄（join/detach 负责关闭；NULL = 无线程）
  unsigned long _M_id;		// GetCurrentThreadId；0 = 无线程
  // 未 join/detach 前持有线程记录（用于取回完整 void* 返回值——Win32 线程
  // 退出码只有 32 位，x64 的指针必须经记录回传）。join/detach 后置 0。
  __gthread_thread_record *_M_state;

  __gthread_t () : _M_handle (0), _M_id (0), _M_state (0) { }
  __gthread_t (HANDLE __handle, unsigned long __id)
    : _M_handle (__handle), _M_id (__id), _M_state (0) { }

  operator HANDLE () const { return _M_handle; }
};

static inline bool
operator== (const __gthread_t &__x, const __gthread_t &__y)
{
  // 线程 id 相等 ⇔ 同一线程（pthread_equal 语义）。句柄值因 GetCurrentThread
  // 伪句柄与真实句柄不同而不能直接比较。
  return __x._M_id == __y._M_id;
}

static inline bool
operator!= (const __gthread_t &__x, const __gthread_t &__y)
{
  return !(__x == __y);
}

static inline bool
operator< (const __gthread_t &__x, const __gthread_t &__y)
{
  // pthread_t 只保证「可比较」；这里按系统线程 id 定序（同一进程内稳定）。
  return __x._M_id < __y._M_id;
}

// 线程启动状态：_beginthreadex 只接受 __stdcall 的 unsigned (*)(void*)，
// 而 gthread API 是 void* (*)(void*)，用记录结构 + 蹦床转换。
//
// 记录同时负责**回传完整 void* 返回值**：Win32 线程退出码只有 32 位，x64 上
// pthread_join 的 void* 返回值无法直接走退出码。记录用原子引用计数管理生命
// 周期（创建者 + 线程自身各一份）：join/detach 释放创建者引用，线程退出时
// 释放自身引用，最后一支负责 delete——detach 与线程退出并发也安全。
struct __gthread_thread_record
{
  void *(*_M_func) (void *);
  void *_M_arg;
  void *_M_ret;
  volatile LONG _M_refs;

  __gthread_thread_record (void *(*__func) (void *), void *__arg)
    : _M_func (__func), _M_arg (__arg), _M_ret (0), _M_refs (2)
  {
  }
};

static inline void
__gthread_thread_record_release (__gthread_thread_record *__rec)
{
  if (__rec && InterlockedDecrement (&__rec->_M_refs) == 0)
    delete __rec;
}

static inline unsigned __stdcall
__gthread_thread_trampoline (void *__arg)
{
  __gthread_thread_record *__rec
    = static_cast<__gthread_thread_record *> (__arg);
  void *__ret = 0;
  try
    {
      __ret = __rec->_M_func (__rec->_M_arg);
    }
  catch (...)
    {
      // 未捕获异常：记录返回值 0 并释放自身引用后 0 退出（不 terminate 进程——
      // thread 模块自己的 execute_native_thread_routine 已 catch(...) +
      // terminate，对外语义与 GCC 一致；这里是后端的防御性边界）。
      __rec->_M_ret = 0;
      __gthread_thread_record_release (__rec);
      _endthreadex (0);
    }
  __rec->_M_ret = __ret;
  // 线程退出码保持低 32 位（给直接用 native handle 的调用方）；完整 void*
  // 由 join 从记录读取。
  const unsigned __code
    = static_cast<unsigned> (reinterpret_cast<UINT_PTR> (__ret));
  __gthread_thread_record_release (__rec);
  return __code;
}

static inline int
__gthread_create (__gthread_t *__threadid, void *(*__func) (void *),
		  void *__args)
{
  if (!__threadid || !__func)
    return EINVAL;
  __gthread_thread_record *__rec = new (std::nothrow) __gthread_thread_record (
      __func, __args);
  if (!__rec)
    return EAGAIN;
  const UINT_PTR __handle
    = _beginthreadex (0, 0, &__gthread_thread_trampoline, __rec, 0, 0);
  if (!__handle)
    {
      const int __err = errno;
      __rec->_M_refs = 1;	// 只有创建者引用需要释放
      __gthread_thread_record_release (__rec);
      return __err ? __err : EAGAIN;
    }
  const DWORD __id = GetThreadId (reinterpret_cast<HANDLE> (__handle));
  if (__id == 0)
    {
      // GetThreadId 失败（Vista+ 不应发生）：回收句柄与记录，按失败返回。
      // 线程已开始运行并持有自身那份引用；只释放创建者引用，由线程退出时
      // 释放最后一份（此处若直接删记录会造成线程侧 use-after-free）。
      CloseHandle (reinterpret_cast<HANDLE> (__handle));
      __gthread_thread_record_release (__rec);
      return EINVAL;
    }
  *__threadid = __gthread_t (reinterpret_cast<HANDLE> (__handle), __id);
  __threadid->_M_state = __rec;
  return 0;
}

static inline int
__gthread_join (__gthread_t __threadid, void **__value_ptr)
{
  if (__threadid._M_handle == 0)
    return EINVAL;
  if (__threadid._M_id == GetCurrentThreadId ())
    return EDEADLK;		// 自 join 会永久死锁；pthread 返回 EDEADLK
  if (WaitForSingleObject (__threadid._M_handle, INFINITE) == WAIT_FAILED)
    return EINVAL;
  DWORD __code = 0;
  GetExitCodeThread (__threadid._M_handle, &__code);
  if (__value_ptr)
    {
      // 完整 void* 从记录读取（x64 指针不能经 32 位退出码回传）；无记录
      // （例如别的线程记录的 self 句柄）时退回退出码。
      *__value_ptr = __threadid._M_state
		       ? __threadid._M_state->_M_ret
		       : reinterpret_cast<void *> (
			     static_cast<UINT_PTR> (__code));
    }
  // 句柄在本线程是唯一持有者（__gthread_create 创建后只经 thread 对象传递），
  // join 即释放内核对象引用与线程记录引用。
  CloseHandle (__threadid._M_handle);
  __gthread_thread_record_release (__threadid._M_state);
  return 0;
}

static inline int
__gthread_detach (__gthread_t __threadid)
{
  if (__threadid._M_handle == 0)
    return EINVAL;
  // 关闭句柄后线程继续运行、退出时由系统回收；与 pthread_detach 语义一致。
  // 线程记录交给线程自身在退出时释放（引用计数保证不泄漏）。
  const BOOL __ok = CloseHandle (__threadid._M_handle);
  __gthread_thread_record_release (__threadid._M_state);
  return __ok ? 0 : EINVAL;
}

static inline int
__gthread_equal (__gthread_t __t1, __gthread_t __t2)
{
  return __t1._M_id == __t2._M_id;
}

static inline __gthread_t
__gthread_self (void)
{
  // GetCurrentThread() 返回伪句柄（每个进程固定值），不能与 _beginthreadex
  // 的真实句柄比较；id 才是线程身份。句柄留空（不拥有当前线程对象）。
  return __gthread_t (0, static_cast<unsigned long> (GetCurrentThreadId ()));
}

static inline int
__gthread_yield (void)
{
  // SwitchToThread 只让出给「可运行」的其它线程；无其它线程时立即返回
  // （sched_yield 语义的 Win32 对应物）。
  SwitchToThread ();
  return 0;
}

// this_thread::sleep_for 的平台原语（thread.hpp 的 __sleep_for 调用）。
// Win32 Sleep 是毫秒粒度且相对时间：向上取整到毫秒；超过 DWORD 上限的量
// 分段睡眠（Sleep(INFINITE) 是「永久等待」的特殊值，不能直接传）。
static inline void
__gthread_sleep_for (long long __nanoseconds)
{
  if (__nanoseconds <= 0)
    return;
  long long __ms = (__nanoseconds + 999999LL) / 1000000LL;
  if (__ms <= 0)
    __ms = 1;
  while (__ms > 0x7FFFFFFFLL)
    {
      Sleep (0x7FFFFFFFUL);
      __ms -= 0x7FFFFFFFLL;
    }
  Sleep (static_cast<DWORD> (__ms));
}

// ===========================================================================
// 7. 读写锁（__gthread_rwlock_*）
//
// Win32 的 SRWLOCK 无法满足本库的 __gthread_rwlock_* 形状：
//   * SRWLOCK 无 timed 获取；
//   * unlock 必须区分 ReleaseSRWLockShared/Exclusive，而 gthread 只有一个
//     __gthread_rwlock_unlock 入口（pthread_rwlock_unlock 不需要模式）。
// 故用 CRITICAL_SECTION + CONDITION_VARIABLE + 计数自实现：
//   * _M_readers > 0：读者持有（可多个）；_M_writer = 1：写者持有（互斥）；
//   * 写者优先：有写者等待时新读者阻塞（避免写者饿死；标准不要求公平性，
//     与 pthread 默认实现的读者优先不同，文档化）；
//   * unlock 按「当前线程是写者吗」判断模式——依赖调用方遵守读写锁协议
//     （pthread 同样如此，misuse 未定义）。
// ===========================================================================
struct __gthread_rwlock_t
{
  CRITICAL_SECTION _M_cs;
  CONDITION_VARIABLE _M_cv;
  unsigned long _M_readers;		// 读者计数
  unsigned long _M_writer;		// 1 = 写者持有
  unsigned long _M_waiting_writers;	// 等待中的写者数（写者优先）
};

static inline int
__gthread_rwlock_init (__gthread_rwlock_t *__rwlock)
{
  InitializeCriticalSection (&__rwlock->_M_cs);
  InitializeConditionVariable (&__rwlock->_M_cv);
  __rwlock->_M_readers = 0;
  __rwlock->_M_writer = 0;
  __rwlock->_M_waiting_writers = 0;
  return 0;
}

static inline int
__gthread_rwlock_destroy (__gthread_rwlock_t *__rwlock)
{
  DeleteCriticalSection (&__rwlock->_M_cs);
  return 0;
}

static inline int
__gthread_rwlock_rdlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  while (__rwlock->_M_writer || __rwlock->_M_waiting_writers)
    SleepConditionVariableCS (&__rwlock->_M_cv, &__rwlock->_M_cs, INFINITE);
  ++__rwlock->_M_readers;
  LeaveCriticalSection (&__rwlock->_M_cs);
  return 0;
}

static inline int
__gthread_rwlock_tryrdlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  const bool __ok = !__rwlock->_M_writer && !__rwlock->_M_waiting_writers;
  if (__ok)
    ++__rwlock->_M_readers;
  LeaveCriticalSection (&__rwlock->_M_cs);
  return __ok ? 0 : EBUSY;
}

static inline int
__gthread_rwlock_wrlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  ++__rwlock->_M_waiting_writers;
  while (__rwlock->_M_writer || __rwlock->_M_readers)
    SleepConditionVariableCS (&__rwlock->_M_cv, &__rwlock->_M_cs, INFINITE);
  --__rwlock->_M_waiting_writers;
  __rwlock->_M_writer = 1;
  LeaveCriticalSection (&__rwlock->_M_cs);
  return 0;
}

static inline int
__gthread_rwlock_trywrlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  const bool __ok = !__rwlock->_M_writer && __rwlock->_M_readers == 0;
  if (__ok)
    __rwlock->_M_writer = 1;
  LeaveCriticalSection (&__rwlock->_M_cs);
  return __ok ? 0 : EBUSY;
}

static inline int
__gthread_rwlock_unlock (__gthread_rwlock_t *__rwlock)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  int __ret = 0;
  if (__rwlock->_M_writer)
    __rwlock->_M_writer = 0;
  else if (__rwlock->_M_readers)
    --__rwlock->_M_readers;
  else
    __ret = EPERM;		// 解锁未加锁的读写锁（misuse，pthread 返回 EPERM）
  // 唤醒所有等待者（读者/写者都按条件重新竞争）。
  WakeAllConditionVariable (&__rwlock->_M_cv);
  LeaveCriticalSection (&__rwlock->_M_cs);
  return __ret;
}

// 带超时的读写锁：绝对 CLOCK_REALTIME deadline + SleepConditionVariableCS
// 轮询（不保证精确阻塞；语义「不早于 deadline 放弃」）。
static inline int
__gthread_rwlock_timedrdlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  for (;;)
    {
      if (!__rwlock->_M_writer && !__rwlock->_M_waiting_writers)
	{
	  ++__rwlock->_M_readers;
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return 0;
	}
      const DWORD __ms = __gthread_remaining_ms (__gthread_now_100ns (),
						__abs_timeout);
      if (__ms == 0)
	{
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return ETIMEDOUT;
	}
      // 返回时临界区重新持有（Win32 契约）：循环重新检查条件。
      if (!SleepConditionVariableCS (&__rwlock->_M_cv, &__rwlock->_M_cs,
				     __ms > 1 ? 1 : __ms)
	  && GetLastError () != ERROR_TIMEOUT)
	{
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return EINVAL;
	}
    }
}

static inline int
__gthread_rwlock_timedwrlock (__gthread_rwlock_t *__rwlock,
			      const __gthread_time_t *__abs_timeout)
{
  EnterCriticalSection (&__rwlock->_M_cs);
  ++__rwlock->_M_waiting_writers;
  for (;;)
    {
      if (!__rwlock->_M_writer && __rwlock->_M_readers == 0)
	{
	  --__rwlock->_M_waiting_writers;
	  __rwlock->_M_writer = 1;
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return 0;
	}
      const DWORD __ms = __gthread_remaining_ms (__gthread_now_100ns (),
						__abs_timeout);
      if (__ms == 0)
	{
	  --__rwlock->_M_waiting_writers;
	  // 可能仍有读者/写者等待：唤醒它们重新检查条件（写者优先计数已回退）。
	  WakeAllConditionVariable (&__rwlock->_M_cv);
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return ETIMEDOUT;
	}
      if (!SleepConditionVariableCS (&__rwlock->_M_cv, &__rwlock->_M_cs,
				     __ms > 1 ? 1 : __ms)
	  && GetLastError () != ERROR_TIMEOUT)
	{
	  --__rwlock->_M_waiting_writers;
	  WakeAllConditionVariable (&__rwlock->_M_cv);
	  LeaveCriticalSection (&__rwlock->_M_cs);
	  return EINVAL;
	}
    }
}

} // namespace concurrency
} // namespace detail
} // namespace cxx14

#endif /* _CXX14_DETAIL_CONCURRENCY_WIN32_THREAD_HPP */
