// -*- C++ -*-
// cxx14/detail/concurrency/concurrency_backend.hpp —— 并发公开层的后端胶水（P3）
//
// 平台层 P3：`concurrency/` 下公开头（mutex / condition_variable / shared_mutex /
// thread / once）原本散落的平台条件分支集中到这里，公开头只消费本头的
// 「原生类型 + 差异操作 + 能力常量」，不再出现平台宏/系统头/能力 #if。
//
// 本头提供三部分：
//
// 1. concurrency_native_types —— 三套 OS 后端 `__gthread_*` 类型同名同形
//    （SINGLE 为 int 桩），统一 typedef；公开头用 current_concurrency_backend::
//    native_*。
//
// 2. concurrency_ops（按 CXX14_PLATFORM_ID 选一次）—— 差异操作：
//      * recursive_mutex 初始化（SINGLE 后端没有 init 函数：gthr-single 语义
//        无需初始化）；
//      * 绝对超时原语：mutex/recursive_mutex 的 timedlock、condition_variable
//        的 timedwait、rwlock 的 timedrd/wrlock。POSIX/Win32 调各自后端；
//        SINGLE 给出**诚实降级**（单线程无竞争 → 加锁即刻成功；cond 等待忙等到
//        绝对截止时间后按超时返回，不伪造“立即返回”）；
//      * 时间口径（P1 收口）：公开头只传 chrono::time_point（任意 Clock），
//        本头用唯一入口 concurrency_ops::to_backend_abs_ns() 换算成后端 timed
//        原语需要的绝对 CLOCK_REALTIME 纳秒；公开层不再出现纳秒/绝对时间，
//        try_lock_for 的相对量在调用点用 steady_clock 计算（无单调时钟后端
//        诚实降级 system_clock），try_lock_until 按传入 Clock 计算；
//      * 运行期毫秒级等待的容量：错误码/超时返回语义与 gthread 后端一致。
//
// 3. concurrency_capabilities（platform_id 非类型模板参数 + 特化）——
//      * has_native_at_thread_exit：POSIX/Win32 有为真，SINGLE 无“线程退出”概念，
//        notify_all_at_thread_exit 退化为立即解锁+广播（公开头按编译期常量二选一）。
//
// 为什么差异操作不用模板特化：操作体里的 `::sysconf`/`__gthread_mutex_timedlock`
// 等是**非依赖名**，C++ 两阶段查找在定义处就要求可见，模板特化并不延迟检查
// （P3 实测：SINGLE 构建会编译到 POSIX 专有函数而报错）。因此与
// `detail/concurrency/gthread.hpp` 薄转发层、`detail/platform/os/backend.hpp`
// 同一纪律：**按归一化宏在实现体内 #if**，公开头零分支。
//
// 时间类型：对外统一 `cxx14::chrono::nanoseconds`（其 rep 用库内 int64_t
// typedef，C++98 -pedantic 下无 -Wlong-long 告警）；内部换算为后端
// __gthread_time_t（POSIX/Win32 都是 struct timespec）。
//
// 归属：本头是 P3 的 detail/concurrency 胶水；P6b 可把这里的 typedef/操作逐项
// 收进 `select/backend.hpp` 的 `platform_backend<id>`（P5 已在该处补
// clock/wait_address typedef；P3 不改该文件以免与 P5 冲突）。本头不出现原始平台
// 宏/系统头（只消费归一化宏与 gthread 后端；平台差异仍在 detail/platform/os/）。

#ifndef _CXX14_DETAIL_CONCURRENCY_CONCURRENCY_BACKEND_HPP
#define _CXX14_DETAIL_CONCURRENCY_CONCURRENCY_BACKEND_HPP 1

#include <cstddef>
#include <ctime>

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/os/backend.hpp>	/* backend_clock（P5 glue） */
#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/chrono/chrono.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

// ---------------------------------------------------------------------------
// 1. 原生类型集合（三套后端同名同形；SINGLE 是 int 桩）
// ---------------------------------------------------------------------------
struct concurrency_native_types
{
  typedef ::cxx14::detail::concurrency::__gthread_mutex_t native_mutex_type;
  typedef ::cxx14::detail::concurrency::__gthread_recursive_mutex_t
      native_recursive_mutex_type;
  typedef ::cxx14::detail::concurrency::__gthread_cond_t native_cond_type;
  typedef ::cxx14::detail::concurrency::__gthread_once_t native_once_type;
  typedef ::cxx14::detail::concurrency::__gthread_rwlock_t native_rwlock_type;
  typedef ::cxx14::detail::concurrency::__gthread_t native_thread_type;
  typedef ::cxx14::detail::concurrency::__gthread_key_t native_key_type;
  typedef ::cxx14::detail::concurrency::__gthread_time_t native_time_type;
};

// ---------------------------------------------------------------------------
// 2. 差异操作（当前构建选中的一套；实现体按归一化宏收口）
// ---------------------------------------------------------------------------
struct concurrency_ops : public concurrency_native_types
{
  /* -----------------------------------------------------------------------
   * P1：唯一「chrono 时间点 → 后端绝对时间」转换入口（chrono ↔ 平台边界）
   *
   * 公开头（mutex / recursive_mutex / timed_mutex / recursive_timed_mutex /
   *        condition_variable / shared_mutex）
   * 只传 chrono::time_point（可以是 system_clock / steady_clock / 自定义
   * Clock）；本入口把「距该 Clock 现在的剩余量」换算到后端 timed 原语需要的
   * 绝对 CLOCK_REALTIME 纳秒（POSIX pthread_*_timed* 直接吃该绝对时刻，
   * Win32 gthread 后端再换算为相对毫秒）：
   *
   *     abs = backend_now_realtime_ns + (atime - Clock::now())
   *
   * 语义：
   *   * steady / 自定义 Clock：以该时钟的剩余量为准，**不再**把其它时钟的
   *     time_since_epoch 直接当 CLOCK_REALTIME（P3 时各公开头各写一遍 DR887
   *     同步，现已删除）；
   *   * atime 已过（剩余量 <= 0）：返回后端当前时刻，后端按“立即超时”处理，
   *     不会误等（try_lock 语义仍由后端 trylock 快速路径保证）；
   *   * 只有本入口知道“纳秒/绝对时间”，公开层与平台后端之间不再暴露该表示。
   *
   * B 边界（与 pthread timed* 同口径）：后端原语按 CLOCK_REALTIME 绝对时刻
   * 判定，等待期间系统时间被调整仍会改变实际等待长度；try_lock_for 的相对量
   * 在公开层调用点用 steady 时钟计算，保证“请求时长”按单调时钟度量。
   * ----------------------------------------------------------------------- */
  template<typename _Clock, typename _Duration>
  static ::cxx14::chrono::nanoseconds
  to_backend_abs_ns (const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
    const ::cxx14::chrono::nanoseconds __rel
      = ::cxx14::chrono::duration_cast< ::cxx14::chrono::nanoseconds>(
	  __atime - _Clock::now ());
    const ::cxx14::chrono::nanoseconds __now = _M_now_realtime_ns ();
    return __rel <= __rel.zero () ? __now : __now + __rel;
  }

  // -------------------------------------------------------------------------
  // 初始化/销毁（统一 C API；仅 recursive_mutex 的 init 在 SINGLE 有差异）
  // -------------------------------------------------------------------------
  static void
  mutex_init (native_mutex_type *__m)
  {
    ::cxx14::detail::concurrency::__gthread_mutex_init_function (__m);
  }

  static void
  mutex_destroy (native_mutex_type *__m)
  {
    ::cxx14::detail::concurrency::__gthread_mutex_destroy (__m);
  }

  static void
  recursive_mutex_init (native_recursive_mutex_type *__m)
  {
#if defined(CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION)
    /* 函数式初始化：Win32/SINGLE 的宏是（限定）函数名或 do{}while(0)，
     * macOS 等 POSIX 的宏是未限定函数名——用 using-directive 让两种拼写都
     * 解析（旧 mutex.hpp 的同一处理）。 */
    using namespace ::cxx14::detail::concurrency;
    CXX14_GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION (__m);
    (void) __m;
#elif defined(CXX14_GTHREAD_RECURSIVE_MUTEX_INIT)
    /* 只有静态初始化宏的后端（如 glibc 的 PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP，
     * Linux 走这里）：用一份静态初始化副本完成运行期初始化；等价于 gthr-posix
     * 在 INIT_FUNCTION 平台的 pthread_mutexattr_settype(PTHREAD_MUTEX_RECURSIVE)
     * （副本刚从初始化器拷出、尚未加锁，是合法初始化序列）。 */
    native_recursive_mutex_type __init = CXX14_GTHREAD_RECURSIVE_MUTEX_INIT;
    *__m = __init;
#else
    /* gthr-single 形状：__gthread_recursive_mutex_t 是 int，无需初始化。 */
    (void) __m;
#endif
  }

  static void
  recursive_mutex_destroy (native_recursive_mutex_type *__m)
  {
    ::cxx14::detail::concurrency::__gthread_recursive_mutex_destroy (__m);
  }

  static void
  cond_init (native_cond_type *__c)
  {
    ::cxx14::detail::concurrency::__gthread_cond_init_function (__c);
  }

  static void
  cond_destroy (native_cond_type *__c)
  {
    ::cxx14::detail::concurrency::__gthread_cond_destroy (__c);
  }

  // -------------------------------------------------------------------------
  // 加锁/等待（P1：输入统一为 chrono::time_point，返回值语义不变：
  //   true = 取得/被唤醒，false = 超时；SINGLE 为诚实降级，见各成员注释）
  // -------------------------------------------------------------------------
  template<typename _Clock, typename _Duration>
  static bool
  mutex_timedlock_until (native_mutex_type *__m,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return !::cxx14::detail::concurrency::__gthread_mutex_timedlock (__m,
								     &__ts);
#else
    /* 单线程无竞争：加锁即刻成功（语义诚实，不是伪造超时）。 */
    (void) __atime;
    ::cxx14::detail::concurrency::__gthread_mutex_lock (__m);
    return true;
#endif
  }

  template<typename _Clock, typename _Duration>
  static bool
  recursive_mutex_timedlock_until (native_recursive_mutex_type *__m,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return !::cxx14::detail::concurrency::__gthread_recursive_mutex_timedlock (
	__m, &__ts);
#else
    (void) __atime;
    ::cxx14::detail::concurrency::__gthread_recursive_mutex_lock (__m);
    return true;
#endif
  }

  /// 返回值：true = 后端确认超时；false = 被唤醒（含虚假唤醒）。
  template<typename _Clock, typename _Duration>
  static bool
  cond_timedwait_until (native_cond_type *__c, native_mutex_type *__m,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return ::cxx14::detail::concurrency::__gthread_cond_timedwait (
	__c, __m, &__ts) == ETIMEDOUT;
#else
    /* 单线程：没有其它线程能 notify，唯一诚实的结果是“等到截止时间后按超时
     * 返回”。忙等退化（SINGLE clock 为秒级墙钟，P2b 契约口径）；公开头随后用
     * 该时间点对应 Clock 的 now() 与 atime 比较判定 timeout，不会被谎报为
     * 立即成功。 */
    (void) __c;
    (void) __m;
    const ::cxx14::chrono::nanoseconds __abs = to_backend_abs_ns (__atime);
    while (_M_now_realtime_ns () < __abs)
      ::cxx14::detail::concurrency::__gthread_yield ();
    return true;
#endif
  }

  template<typename _Clock, typename _Duration>
  static bool
  rwlock_timedrdlock_until (native_rwlock_type *__r,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
# if CXX14_GTHREAD_HAS_RWLOCK_TIMED
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return !::cxx14::detail::concurrency::__gthread_rwlock_timedrdlock (__r,
									&__ts);
# else
    /* B 边界：没有 timed rwlock 的 pthread 平台退化为 trylock + 让出 CPU 轮询到
     * 绝对截止时间（不保证精确阻塞，只保证不早于 deadline 放弃）。 */
    const ::cxx14::chrono::nanoseconds __abs = to_backend_abs_ns (__atime);
    for (;;)
      {
	if (!::cxx14::detail::concurrency::__gthread_rwlock_tryrdlock (__r))
	  return true;
	if (_M_now_realtime_ns () >= __abs)
	  return false;
	::cxx14::detail::concurrency::__gthread_yield ();
      }
# endif
#else
    /* 单线程无竞争：读写锁恒可获得（既有“立即成功”语义）。 */
    (void) __atime;
    return !::cxx14::detail::concurrency::__gthread_rwlock_rdlock (__r);
#endif
  }

  template<typename _Clock, typename _Duration>
  static bool
  rwlock_timedwrlock_until (native_rwlock_type *__r,
      const ::cxx14::chrono::time_point<_Clock, _Duration> &__atime)
  {
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
# if CXX14_GTHREAD_HAS_RWLOCK_TIMED
    native_time_type __ts;
    make_abs_time (&__ts, to_backend_abs_ns (__atime));
    return !::cxx14::detail::concurrency::__gthread_rwlock_timedwrlock (__r,
									&__ts);
# else
    const ::cxx14::chrono::nanoseconds __abs = to_backend_abs_ns (__atime);
    for (;;)
      {
	if (!::cxx14::detail::concurrency::__gthread_rwlock_trywrlock (__r))
	  return true;
	if (_M_now_realtime_ns () >= __abs)
	  return false;
	::cxx14::detail::concurrency::__gthread_yield ();
      }
# endif
#else
    (void) __atime;
    return !::cxx14::detail::concurrency::__gthread_rwlock_wrlock (__r);
#endif
  }

private:
  /* 后端内部时钟口径：绝对 CLOCK_REALTIME 墙钟纳秒（P1 起公开层不再调用；
   * 所有公开换算经上面的 to_backend_abs_ns 唯一入口）。SINGLE 忙等/无 timed
   * rwlock 平台的轮询回退也用它（后端内部实现细节）。 */
  static ::cxx14::chrono::nanoseconds
  _M_now_realtime_ns ()
  {
    return ::cxx14::chrono::nanoseconds (backend_clock::now_realtime_ns ());
  }

  /* 绝对纳秒 → 后端 __gthread_time_t（POSIX/Win32 都是 struct timespec；
   * SINGLE 的 __gthread_time_t 是 int，本成员模板不会被实例化——成员类型
   * 依赖模板参数，故字段访问延迟到实际选中的后端检查）。 */
  template<typename _Time>
  static void
  make_abs_time (_Time *__ts, ::cxx14::chrono::nanoseconds __abs_ns)
  {
    typedef ::cxx14::chrono::nanoseconds::rep __rep;
    const __rep __n = __abs_ns.count ();
    /* 正负分开取模：负纳秒（理论上只会出现在“已过期”换算边界）也能落到
     * timespec 规范形式，避免负数 % 的符号歧义。 */
    __rep __sec = __n / (__rep)1000000000;
    __rep __rem = __n % (__rep)1000000000;
    if (__rem < 0)
      {
	__rem += (__rep)1000000000;
	--__sec;
      }
    __ts->tv_sec = static_cast< ::std::time_t> (__sec);
    __ts->tv_nsec = static_cast<long> (__rem);
  }
};

// ---------------------------------------------------------------------------
// 3. 能力常量（platform_id 非类型模板参数 + 特化；主模板不定义 = 未特化 ID 编译期
//    错误。只含 enum，不引用任何平台专有符号，故任意后端构建都能编译。）
// ---------------------------------------------------------------------------
template<platform_id P, typename _Enable = void>
struct concurrency_capabilities;

template<typename _Enable>
struct concurrency_capabilities<id_posix, _Enable>
{
  enum
  {
    has_native_at_thread_exit = 1
  };
};

template<typename _Enable>
struct concurrency_capabilities<id_win32, _Enable>
{
  enum
  {
    has_native_at_thread_exit = 1
  };
};

template<typename _Enable>
struct concurrency_capabilities<id_single, _Enable>
{
  enum
  {
    has_native_at_thread_exit = 0
  };
};

/* 当前构建选中的并发后端胶水（P1/D9：唯一选择表是 select/backend.hpp 的
 * platform_backend<id>::concurrency；本 typedef 只保留公开头既有拼写）。 */
typedef ::cxx14::detail::platform::current_platform_backend::concurrency
    current_concurrency_backend;
typedef concurrency_capabilities<CXX14_PLATFORM_ID>
    current_concurrency_capabilities;

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_CONCURRENCY_CONCURRENCY_BACKEND_HPP
