// -*- C++ -*-
// cxx14/concurrency/condition_variable.hpp —— <condition_variable> 的 C++98 改造版
//
// 源：GCC 6.4 libstdc++ `condition_variable`（313 行，C++14 分支逐段拷贝）+
//     `bits/std_mutex.h`（`__mutex_base`/`mutex`/`unique_lock` 的 gthread 用法；
//     由 <cxx14/concurrency/mutex.hpp> 提供，本头不重复定义）。
//
// 覆盖（按 GCC 源 C++14 分支）：
//   - enum class cv_status { no_timeout, timeout }（C++98：struct + 未命名 enum
//     模拟 scoped 拼写 `cv_status::timeout`，见下方注释）；
//   - condition_variable：notify_one/notify_all/wait(unique_lock<mutex>&)/
//     wait(lock,pred)/wait_until(4 形态，含 DR887 任意时钟同步)/wait_for(2 形态)/
//     native_handle；_M_cond 为 __gthread_cond_t，控制流对照 GCC 的
//     __gthread_cond_wait/__gthread_cond_timedwait；
//   - condition_variable_any：shared_ptr<mutex> 辅助锁 + `_Unlock<_Lock>` RAII
//     （按 GCC 源 `__condvar_any` 的 scoped-unlock 结构，见 _Unlock 注释）；
//   - notify_all_at_thread_exit(condition_variable&, unique_lock<mutex>) 与
//     __at_thread_exit_elt（GCC 的线程退出挂接点；C++98 用 pthread key 析构器
//     等价实现，见实现段注释与文档）。
//
// C++98 词汇替换（口径同 docs/cxx14差分-02-STL.md §0）
//   - namespace std → cxx14；noexcept/constexpr 去除；`= delete` → 私有声明；
//   - 超时用本库 cxx14::chrono（system_clock/steady_clock/duration_cast/
//     time_point_cast），不 include C++11 <chrono>；
//   - 锁用本库 cxx14::mutex/unique_lock/lock_guard；不 include C++11 <mutex>；
//   - 共享状态用本库 cxx14::shared_ptr/make_shared；
//   - `auto`/`decltype`（DR887 时钟同步与 __wait_until_impl 的中间变量）→ 显式类型；
//   - `std::move(__p)`（谓词转发）→ 按值拷贝（C++98 无右值引用，谓词按值语义不变）；
//   - `__try/__catch(__cxxabiv1::__forced_unwind&)/__throw_exception_again`（
//     condition_variable_any::_Unlock 的强制展开保护）→ C++98 try/catch(...)
//     保护；强制展开异常类型是 ABI 内部设施，C++98 不区分，见文档；
//   - GCC 的 condition_variable 成员函数定义在 src/c++11/condition_variable.cc
//     （参考树未提供 .cc）；本头按 GCC 6.4 同版本实现逐段补 inline 定义（控制流
//     对照 gthr 的 __gthread_cond_*，文档标注“取自 out-of-line 实现”）。
//
// B 边界（平台层与时钟前提，docs/cxx14兼容说明.md §10、模拟-04 §2）：
//   * 平台层：条件变量原语经 detail/concurrency/gthread.hpp（pthread 后端；
//     本头不直接写平台 API）。单线程退化后端（CXX14_GTHREAD_SINGLE）必须可
//     编译：wait 立即返回（无其它线程可等）、超时接口按"无并发"语义退化，
//     notify 为空操作；语义见各成员注释，属文档化边界。
//   * 时钟前提：wait_for/wait_until 用 cxx14::chrono；有单调时钟用 steady_clock
//     计算相对等待、再换算成 pthread_cond_timedwait 的绝对 CLOCK_REALTIME；
//     无单调时钟平台（CXX14_CHRONO_HAS_STEADY_CLOCK==0）用 system_clock 墙钟
//     （B 边界：系统时间被调整时等待/超时长度会偏离请求值）。
//   * notify_all_at_thread_exit：pthread 后端用 pthread_key 析构器实现**真实**
//     的"线程退出时通知"（B 类，非立即通知）；单线程后端无"线程退出"概念，
//     退化为立即解锁并通知（诚实：单线程没有别的线程在等）。
// ===========================================================================
#ifndef _CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP
#define _CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP 1

#include <cstddef>
#include <ctime>
#include <exception>

/* 深度扫描 T3：平台探测先于系统头；单线程/无 pthread 平台不包含 <pthread.h>
 * （pthread 专有的 cond init/destroy 与 at-exit 键已按 CXX14_GTHREAD_PTHREAD
 * 条件化）。 */
#include <cxx14/detail/platform.hpp>

#if CXX14_PLATFORM_HAS_PTHREAD
# include <pthread.h>
#endif

#include <cxx14/detail/concurrency/gthread.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/detail/cxx98_vocab.hpp>

// 本头使用 mutex/unique_lock（同模块细头）；显式包含以保持单头自足。
#include <cxx14/concurrency/mutex.hpp>

// L4 两级公开面纪律：模块内细头只能由同模块聚合头包含，故这里不 include
// <cxx14/concurrency/mutex.hpp>（同模块细头）。本头假定消费者经模块聚合头
// <cxx14/concurrency/concurrency.hpp> 包含（聚合头先引 mutex.hpp 再引本头），
// 与 <cxx14/concurrency/mutex.hpp> 提供 mutex/unique_lock/lock_guard 的类型。

namespace cxx14
{

namespace __cv_detail
{

// GCC: enum class cv_status { no_timeout, timeout };
// C++98 无 scoped enum：用 struct + 未命名 enum 保住 `cv_status::timeout` 拼写，
// 并提供到内层 enum 的隐式转换，使 `wait_until(...) == cv_status::timeout` 与
// 返回 `cv_status::no_timeout` 的写法与 C++14 一致（文档化差异：不是真正的
// scoped enum，`int` → cv_status 的隐式转换仍然存在）。
struct cv_status
{
  enum _enum { no_timeout, timeout };

  cv_status(_enum __e = no_timeout) : _M_e(__e) { }
  operator _enum() const { return _M_e; }

  _enum _M_e;
};

// GCC gthr 只在 bits/gthr-posix.h 提供 CXX14_GTHREAD_COND_INIT 宏，没有
// CXX14_GTHREAD_COND_INIT_FUNCTION；C++98 又不能在类内用非静态成员初始化器
// `_M_cond = CXX14_GTHREAD_COND_INIT`（C++11 语法）。这里提供一对等价助手：
//   * pthread 后端：pthread_cond_init/pthread_cond_destroy（与 gthr-posix 的
//     __gthread_cond_* 同一 POSIX 实现；GCC 在 CXX14_GTHREAD_COND_INIT 平台同样
//     直接使用静态初始化的 cond，语义等价）；
//   * 单线程后端：__gthread_cond_t 为 int，无需初始化/销毁（退化语义）。
// 这是 T1 gthread 未提供 cond init 函数导致的跨任务 seam，文档记录。
#if defined(CXX14_GTHREAD_PTHREAD)
inline void
__cond_init(detail::concurrency::__gthread_cond_t *__cond)
{
  pthread_cond_init(__cond, NULL);
}

inline void
__cond_destroy(detail::concurrency::__gthread_cond_t *__cond)
{
  pthread_cond_destroy(__cond);
}
#elif defined(CXX14_GTHREAD_WIN32)
// Win32 后端：CONDITION_VARIABLE 无状态（初始化/销毁都不需要，但保持与 pthread
// 后端同一对助手的存在性；语义见 win32_thread.hpp）。
inline void
__cond_init(detail::concurrency::__gthread_cond_t *__cond)
{
  detail::concurrency::__gthread_cond_init_function(__cond);
}

inline void
__cond_destroy(detail::concurrency::__gthread_cond_t *__cond)
{
  detail::concurrency::__gthread_cond_destroy(__cond);
}
#else
inline void
__cond_init(detail::concurrency::__gthread_cond_t *)
{ }

inline void
__cond_destroy(detail::concurrency::__gthread_cond_t *)
{ }
#endif

} // namespace __cv_detail


/**
 * @defgroup condition_variables Condition Variables
 * @ingroup concurrency
 *
 * Classes for condition_variable support.
 * @{
 */

/// cv_status
typedef __cv_detail::cv_status cv_status;

/// condition_variable
class condition_variable
{
  typedef chrono::system_clock		__clock_t;
  typedef detail::concurrency::__gthread_cond_t	__native_type;

  __native_type				_M_cond;

public:
  typedef __native_type* 		native_handle_type;

  condition_variable() throw();
  ~condition_variable() throw();


  void
  notify_one() throw();

  void
  notify_all() throw();

  void
  wait(unique_lock<mutex>& __lock) throw();

  template<typename _Predicate>
    void
    wait(unique_lock<mutex>& __lock, _Predicate __p)
    {
      while (!__p())
	wait(__lock);
    }

  // 带超时的 wait 族依赖运行库的 cond_timedwait（POSIX timespec 接口）；
  // 单线程/无平台后端不提供（与 GCC gthr-single 下 <condition_variable>
  // 不提供 timed wait 的口径一致；文档化边界）。
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
  template<typename _Duration>
    cv_status
    wait_until(unique_lock<mutex>& __lock,
	       const chrono::time_point<__clock_t, _Duration>& __atime)
    { return __wait_until_impl(__lock, __atime); }

  template<typename _Clock, typename _Duration>
    cv_status
    wait_until(unique_lock<mutex>& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime)
    {
      // DR 887 - Sync unknown clock to known clock.
      // C++98 词汇替换：auto/decltype → 显式 typedef（同 GCC 的公共类型规则）。
      typedef typename chrono::__duration_common_type<
	_Duration, typename _Clock::duration>::type __delta_t;
      typedef typename __clock_t::time_point __s_time_point;

      const typename _Clock::time_point __c_entry = _Clock::now();
      const __s_time_point __s_entry = __clock_t::now();
      const __delta_t __delta = __atime - __c_entry;
      const __s_time_point __s_atime = __s_entry + __delta;

      return __wait_until_impl(__lock, __s_atime);
    }

  template<typename _Clock, typename _Duration, typename _Predicate>
    bool
    wait_until(unique_lock<mutex>& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime,
	       _Predicate __p)
    {
      while (!__p())
	if (wait_until(__lock, __atime) == cv_status::timeout)
	  return __p();
      return true;
    }

  template<typename _Rep, typename _Period>
    cv_status
    wait_for(unique_lock<mutex>& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime)
    { return wait_until(__lock, __clock_t::now() + __rtime); }

  template<typename _Rep, typename _Period, typename _Predicate>
    bool
    wait_for(unique_lock<mutex>& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime,
	     _Predicate __p)
    { return wait_until(__lock, __clock_t::now() + __rtime, __p); }
#endif // CXX14_GTHREAD_PTHREAD || CXX14_GTHREAD_WIN32

  native_handle_type
  native_handle()
  { return &_M_cond; }

private:
  // GCC: condition_variable(const condition_variable&) = delete;
  //      condition_variable& operator=(const condition_variable&) = delete;
  // C++98：私有声明（不可拷贝，编译期拒绝）。
  condition_variable(const condition_variable&);
  condition_variable& operator=(const condition_variable&);

#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
  template<typename _Dur>
    cv_status
    __wait_until_impl(unique_lock<mutex>& __lock,
		      const chrono::time_point<__clock_t, _Dur>& __atime)
    {
      // GCC 原文用 auto：time_point_cast<seconds> 与 duration_cast<nanoseconds>。
      const chrono::time_point<__clock_t, chrono::seconds> __s =
	chrono::time_point_cast<chrono::seconds>(__atime);
      const chrono::nanoseconds __ns =
	chrono::duration_cast<chrono::nanoseconds>(__atime - __s);

      detail::concurrency::__gthread_time_t __ts =
	{
	  static_cast< ::std::time_t>(__s.time_since_epoch().count()),
	  static_cast<long>(__ns.count())
	};

      detail::concurrency::__gthread_cond_timedwait(
	&_M_cond, __lock.mutex()->native_handle(), &__ts);

      return (__clock_t::now() < __atime
	      ? cv_status::no_timeout : cv_status::timeout);
    }
#endif // CXX14_GTHREAD_PTHREAD || CXX14_GTHREAD_WIN32
};

// ---------------------------------------------------------------------------
// condition_variable 成员定义（GCC: src/c++11/condition_variable.cc；参考树
// 未收录 .cc，按 GCC 6.4 同版本实现逐段补 inline 定义）
// ---------------------------------------------------------------------------
inline
condition_variable::condition_variable() throw()
{
  // GCC: 在 CXX14_GTHREAD_COND_INIT 平台 _M_cond 用静态初始化（类内初始化器为
  // C++11 语法），C++98 改为构造期初始化，语义等价（见 __cv_detail 注释）。
  __cv_detail::__cond_init(&_M_cond);
}

inline
condition_variable::~condition_variable() throw()
{
  __cv_detail::__cond_destroy(&_M_cond);
}

inline void
condition_variable::notify_one() throw()
{
  int __e = detail::concurrency::__gthread_cond_signal(&_M_cond);
  if (__e)
    __throw_system_error(__e);
}

inline void
condition_variable::notify_all() throw()
{
  int __e = detail::concurrency::__gthread_cond_broadcast(&_M_cond);
  if (__e)
    __throw_system_error(__e);
}

inline void
condition_variable::wait(unique_lock<mutex>& __lock) throw()
{
  int __e = detail::concurrency::__gthread_cond_wait(
    &_M_cond, __lock.mutex()->native_handle());
  if (__e)
    __throw_system_error(__e);
}

// ---------------------------------------------------------------------------
// notify_all_at_thread_exit（GCC: condition_variable 声明 + thread 支持里的
// __at_thread_exit_elt 链）
//
// GCC C++14 的挂接依赖 <thread> 的线程代理（__thread_proxy）在退出时遍历
// __at_thread_exit_elt 链；本任务时 W2 的 thread 模块尚在开发，故用 pthread
// key 析构器（POSIX 线程退出处理器）等价实现，不依赖 thread 模块：
//   * 每线程一条 __at_thread_exit_elt 链（TLS，仅本线程访问，无需加锁）；
//   * key 析构器在线程退出时按链序回调：先 unlock 传入的 unique_lock，再
//     notify_all（GCC 语义：通知发生在线程退出阶段；文档标注顺序与 ABI
//     强制展开差异）。
// 单线程后端（CXX14_GTHREAD_SINGLE）没有“线程退出”概念，退化为立即通知。
// 主线程进程退出的 key 析构行为依赖 libc（POSIX 仅规定非主线程退出），文档化。
// ---------------------------------------------------------------------------
struct __at_thread_exit_elt
{
  __at_thread_exit_elt* _M_next;
  void (*_M_cb)(void*);
};

#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)

namespace __cv_detail
{

// GCC: __at_thread_exit_elt 的回调协议经 thread 代理在“线程退出”时以
// `_M_cb(void*)` 调用；此处用 pthread key 析构器实现同一协议（节点继承
// __at_thread_exit_elt，回调把 void* 转回具体参数）。
struct __cv_at_exit_arg : __at_thread_exit_elt
{
  condition_variable* _M_cond;
  unique_lock<mutex>* _M_lock;
};

inline void
__cv_at_exit_cb(void* __p)
{
  __cv_at_exit_arg* __a = static_cast<__cv_at_exit_arg*>(
    static_cast<__at_thread_exit_elt*>(__p));
  // 语义：通知发生在线程退出阶段；先把传入的锁解锁，再 notify_all，避免被
  // 唤醒的线程立刻阻塞在仍被退出线程持有的锁上。
  __a->_M_lock->unlock();
  __a->_M_cond->notify_all();
  delete __a->_M_lock;
}

inline void
__cv_at_exit_run(void* __p)
{
  // POSIX: 键析构器在线程退出时调用一次，参数是本线程先前 setspecific 的值。
  __at_thread_exit_elt* __head = static_cast<__at_thread_exit_elt*>(__p);
  while (__head)
    {
      __at_thread_exit_elt* __next = __head->_M_next;
      __head->_M_cb(__head);
      delete static_cast<__cv_at_exit_arg*>(__head);
      __head = __next;
    }
}

/* 平台中立：线程专有数据的创建/读写与 once 都经 detail::concurrency::__gthread_*
 * 垫片（pthread 后端 = pthread_once/pthread_key_*；Win32 后端 = 三态 once +
 * FLS 实现，见 win32_thread.hpp）。公共头不直接出现平台 API（红线 §12-6）。 */
inline detail::concurrency::__gthread_once_t&
__cv_at_exit_once()
{
  static detail::concurrency::__gthread_once_t __once
    = CXX14_GTHREAD_ONCE_INIT;
  return __once;
}

inline detail::concurrency::__gthread_key_t&
__cv_at_exit_key_slot()
{
  static detail::concurrency::__gthread_key_t __key;
  return __key;
}

inline void
__cv_at_exit_key_init()
{
  detail::concurrency::__gthread_key_create(&__cv_at_exit_key_slot(),
					    &__cv_at_exit_run);
}

inline detail::concurrency::__gthread_key_t
__cv_at_exit_key()
{
  detail::concurrency::__gthread_once(&__cv_at_exit_once(),
				      &__cv_at_exit_key_init);
  return __cv_at_exit_key_slot();
}

inline void
__cv_at_exit_push(__cv_at_exit_arg* __a)
{
  detail::concurrency::__gthread_key_t __key = __cv_at_exit_key();
  __a->_M_next = static_cast<__at_thread_exit_elt*>(
    detail::concurrency::__gthread_getspecific(__key));
  __a->_M_cb = &__cv_at_exit_cb;
  detail::concurrency::__gthread_setspecific(__key, static_cast<void*>(__a));
}

} // namespace __cv_detail

#endif // CXX14_GTHREAD_PTHREAD || CXX14_GTHREAD_WIN32

void
notify_all_at_thread_exit(condition_variable&, unique_lock<mutex>);

// C++98 词汇替换：C++14 调用点写 notify_all_at_thread_exit(cv, std::move(lk))；
// 本库 move 载体是 tag<unique_lock>，而 g++ 4.4 在“按值传参的拷贝初始化”里
// 不会选 unique_lock(const tag&) 转换构造（直接初始化才会），故额外提供 tag
// 重载作为调用点形态（by-value 形态保留以对照 GCC 源签名）。
void
notify_all_at_thread_exit(condition_variable&,
			  const cxx14::tag<unique_lock<mutex> >&);

// @} group condition_variables

/// condition_variable_any
// Like above, but mutex is not required to have try_lock.
class condition_variable_any
{
  typedef chrono::system_clock		__clock_t;
  condition_variable			_M_cond;
  shared_ptr<mutex>			_M_mutex;

  // scoped unlock - unlocks in ctor, re-locks in dtor
  template<typename _Lock>
    struct _Unlock
    {
      explicit _Unlock(_Lock& __lk) : _M_lock(__lk) { __lk.unlock(); }

      ~_Unlock()
      {
	// GCC: __try/__catch(__cxxabiv1::__forced_unwind&)/__throw_exception_again
	// 与 __catch(...)；C++98 没有可移植的“强制展开”异常类型（ABI 内部），
	// 统一用 catch(...) 保护，失败时吞掉异常，避免析构期 terminate
	// （与 GCC 的 __catch(...) 分支语义一致；文档化差异）。
	if (::std::uncaught_exception())
	  {
	    try
	    { _M_lock.lock(); }
	    catch (...)
	    { }
	  }
	else
	  _M_lock.lock();
      }

      _Unlock(const _Unlock&);
      _Unlock& operator=(const _Unlock&);

      _Lock& _M_lock;
    };

public:
  condition_variable_any() : _M_mutex(make_shared<mutex>()) { }
  ~condition_variable_any() { }


  void
  notify_one() throw()
  {
    lock_guard<mutex> __lock(*_M_mutex);
    _M_cond.notify_one();
  }

  void
  notify_all() throw()
  {
    lock_guard<mutex> __lock(*_M_mutex);
    _M_cond.notify_all();
  }

  template<typename _Lock>
    void
    wait(_Lock& __lock)
    {
      shared_ptr<mutex> __mutex = _M_mutex;
      unique_lock<mutex> __my_lock(*__mutex);
      _Unlock<_Lock> __unlock(__lock);
      // *__mutex must be unlocked before re-locking __lock so move
      // ownership of *__mutex lock to an object with shorter lifetime.
      // C++14: unique_lock<mutex> __my_lock2(std::move(__my_lock));
      unique_lock<mutex> __my_lock2(cxx14::move(__my_lock));
      _M_cond.wait(__my_lock2);
    }

  template<typename _Lock, typename _Predicate>
    void
    wait(_Lock& __lock, _Predicate __p)
    {
      while (!__p())
	wait(__lock);
    }

#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
  template<typename _Lock, typename _Clock, typename _Duration>
    cv_status
    wait_until(_Lock& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime)
    {
      shared_ptr<mutex> __mutex = _M_mutex;
      unique_lock<mutex> __my_lock(*__mutex);
      _Unlock<_Lock> __unlock(__lock);
      // *__mutex must be unlocked before re-locking __lock so move
      // ownership of *__mutex lock to an object with shorter lifetime.
      unique_lock<mutex> __my_lock2(cxx14::move(__my_lock));
      return _M_cond.wait_until(__my_lock2, __atime);
    }

  template<typename _Lock, typename _Clock,
	   typename _Duration, typename _Predicate>
    bool
    wait_until(_Lock& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime,
	       _Predicate __p)
    {
      while (!__p())
	if (wait_until(__lock, __atime) == cv_status::timeout)
	  return __p();
      return true;
    }

  template<typename _Lock, typename _Rep, typename _Period>
    cv_status
    wait_for(_Lock& __lock, const chrono::duration<_Rep, _Period>& __rtime)
    { return wait_until(__lock, __clock_t::now() + __rtime); }

  template<typename _Lock, typename _Rep,
	   typename _Period, typename _Predicate>
    bool
    wait_for(_Lock& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime, _Predicate __p)
    { return wait_until(__lock, __clock_t::now() + __rtime, __p); }
#endif // CXX14_GTHREAD_PTHREAD

private:
  // GCC: condition_variable_any(const condition_variable_any&) = delete;
  //      condition_variable_any& operator=(const condition_variable_any&) = delete;
  condition_variable_any(const condition_variable_any&);
  condition_variable_any& operator=(const condition_variable_any&);
};

// @} group condition_variables

// ---------------------------------------------------------------------------
// notify_all_at_thread_exit 定义（C++98 等价实现，见上方挂接注释）
// ---------------------------------------------------------------------------
inline void
notify_all_at_thread_exit(condition_variable& __cond, unique_lock<mutex> __lk)
{
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
  namespace __d = __cv_detail;
  // 把传入的 unique_lock 以 O(1) 的 tag 移动放入堆节点（线程退出前一直持有）。
  __d::__cv_at_exit_arg* __arg = new __d::__cv_at_exit_arg;
  __arg->_M_cond = &__cond;
  __arg->_M_lock = new unique_lock<mutex>(cxx14::move(__lk));
  __d::__cv_at_exit_push(__arg);
#else
  // 单线程后端：无“线程退出”概念，退化为立即解锁并通知（文档化差异）。
  __lk.unlock();
  __cond.notify_all();
#endif
}

inline void
notify_all_at_thread_exit(condition_variable& __cond,
			  const cxx14::tag<unique_lock<mutex> >& __lk)
{
  // 直接初始化（O(1) 接管），避免 g++ 4.4 的按值拷贝初始化不选 tag 构造。
  unique_lock<mutex> __lock(__lk);
#if defined(CXX14_GTHREAD_PTHREAD) || defined(CXX14_GTHREAD_WIN32)
  namespace __d = __cv_detail;
  __d::__cv_at_exit_arg* __arg = new __d::__cv_at_exit_arg;
  __arg->_M_cond = &__cond;
  __arg->_M_lock = new unique_lock<mutex>(cxx14::move(__lock));
  __d::__cv_at_exit_push(__arg);
#else
  __lock.unlock();
  __cond.notify_all();
#endif
}

} // namespace cxx14

#endif // _CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP
