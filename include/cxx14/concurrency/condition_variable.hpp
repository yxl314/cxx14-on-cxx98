// -*- C++ -*-
// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cxx14/concurrency/condition_variable.hpp —— <condition_variable> 的 C++98 改造版
// （GCC 6.4 <condition_variable> + bits/std_mutex.h 的 gthread 用法移植）。
//
// 覆盖：enum class cv_status（C++98 用 struct + 未命名 enum 模拟 scoped 拼写）；
//   condition_variable（notify_*/wait(lock)/wait(lock,pred)/wait_until 4 形态/wait_for 2 形态/
//   native_handle）；condition_variable_any（shared_ptr<mutex> + 显式解锁/重取用户锁）；
//   notify_all_at_thread_exit（C++98 用 pthread key 析构器实现）。
// C++98 词汇替换：namespace std→cxx14；noexcept/constexpr 去除；`= delete`→私有声明；
//   超时用本库 cxx14::chrono、锁用 cxx14::mutex/unique_lock、共享状态用 cxx14::shared_ptr；
//   GCC 在 src/c++11/condition_variable.cc 的 out-of-line 定义按同版本逐段补 inline。
// B 边界：条件变量原语与平台差异经 detail/concurrency 后端收口，本头不写平台 #if；
//   wait_for 用 steady 语义（无单调时钟后端诚实降级 system_clock），wait_until 按传入 Clock 计算；
//   后端 cond_timedwait 按 CLOCK_REALTIME 绝对时刻判定，系统时间调整会影响实际等待长度；
//   SINGLE 无 notify 者 → 忙等到截止时间后按 timeout 返回；notify_all_at_thread_exit 在 SINGLE
//   退化为立即解锁并通知（POSIX/Win32 为真实线程退出时通知）。
#ifndef CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP
#define CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <ctime>
#include <exception>

/* 平台差异收敛到 detail/concurrency/concurrency_backend.hpp；本头不含系统头、不写平台能力分支。 */
#include <cxx14/concurrency/detail/native_ops_include.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

// 本头使用 mutex/unique_lock（同模块细头）；显式包含以保持单头自足。
#include <cxx14/concurrency/mutex.hpp>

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

  // 值初始化口径同 GCC 6.4 `enum class cv_status`：`cv_status()`/`cv_status{}`/
  // 默认初始化均为值 0（no_timeout）；带值构造只接受 _enum。
  CXX14_DETAIL_CONSTEXPR cv_status() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR cv_status(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

  _enum _M_e;
};

/* P3：cond 的初始化/销毁差异（POSIX pthread_cond_init/destroy、Win32 无状态、
 * SINGLE 无操作）已由 detail::concurrency::native_backend 统一兑现
 * （三套 OS 后端的 gthread 层都提供 __gthread_cond_init_function/destroy）。 */
inline void
__cond_init(detail::concurrency::native_cond_t *__cond)
{
  detail::concurrency::native_backend::cond_init(__cond);
}

inline void
__cond_destroy(detail::concurrency::native_cond_t *__cond)
{
  detail::concurrency::native_backend::cond_destroy(__cond);
}

} // namespace __cv_detail

/**
 * @defgroup condition_variables Condition Variables
 * @ingroup concurrency
 *
 * Classes for condition_variable support.
 * @{
 */

typedef __cv_detail::cv_status cv_status;

class condition_variable
{
  // P1：wait_for 的相对超时基准——优先单调时钟（steady 语义）；无单调时钟后端
  // （SINGLE 诚实降级）退 system_clock 墙钟（B 边界，与 thread.hpp 同口径）。
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock		__wait_for_clock_t;
#else
  typedef chrono::system_clock		__wait_for_clock_t;
#endif
  typedef detail::concurrency::native_cond_t	__native_type;

  __native_type				_M_cond;

public:
  typedef __native_type* 		native_handle_type;

  condition_variable() CXX14_DETAIL_NOEXCEPT;
  ~condition_variable() CXX14_DETAIL_NOEXCEPT;

  void
  notify_one() CXX14_DETAIL_NOEXCEPT;

  void
  notify_all() CXX14_DETAIL_NOEXCEPT;

  void
  wait(unique_lock<mutex>& __lock) CXX14_DETAIL_NOEXCEPT;

  template<typename _Predicate>
    void
    wait(unique_lock<mutex>& __lock, _Predicate __p)
    {
      while (!__p())
	wait(__lock);
    }

  // 带超时的 wait 族常驻提供：POSIX/Win32 调后端 cond_timedwait；SINGLE 忙等到截止时间后按超时返回。
  // wait_until 按传入 Clock 计算；绝对时间换算在胶水（to_backend_abs_ns）完成。
  template<typename _Clock, typename _Duration>
    cv_status
    wait_until(unique_lock<mutex>& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime)
    { return __wait_until_impl(__lock, __atime); }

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

  // 相对超时先在胶水内饱和为纳秒并钳到时钟表示空间余量，再折成绝对时刻：
  // 极值相对时长（nanoseconds::max()、数百万小时）不会在 now()+rel 处 int64
  // 溢出而立即返回超时；负/零相对量仍在到点时立即按 timeout 返回。
  template<typename _Rep, typename _Period>
    cv_status
    wait_for(unique_lock<mutex>& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime)
    {
      return wait_until(__lock,
	  detail::concurrency::native_backend::
	    to_backend_deadline_from_now<__wait_for_clock_t>(__rtime));
    }

  template<typename _Rep, typename _Period, typename _Predicate>
    bool
    wait_for(unique_lock<mutex>& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime,
	     _Predicate __p)
    {
      return wait_until(__lock,
	  detail::concurrency::native_backend::
	    to_backend_deadline_from_now<__wait_for_clock_t>(__rtime), __p);
    }

  native_handle_type
  native_handle()
  { return &_M_cond; }

private:
  // GCC: condition_variable(const condition_variable&) = delete;
  //      condition_variable& operator=(const condition_variable&) = delete;
  // C++98：私有声明（不可拷贝，编译期拒绝）。
  condition_variable(const condition_variable&);
  condition_variable& operator=(const condition_variable&);

  template<typename _Clock, typename _Duration>
    cv_status
    __wait_until_impl(unique_lock<mutex>& __lock,
		      const chrono::time_point<_Clock, _Duration>& __atime)
    {
      // P1：唯一时间换算入口在胶水（to_backend_abs_ns）；本头只传 chrono 时间点，
      // 不把纳秒/绝对时间暴露给公开实现。超时判定用**该 Clock 自己的 now()**与
      // atime 比较（按传入 Clock 计算，跨时钟语义正确）。
      const bool __timed_out =
	detail::concurrency::native_backend::cond_timedwait_until(
	    &_M_cond, __lock.mutex()->native_handle(), __atime);

      /* 后端确认超时 → 必须报 timeout（仅用事后时钟比较会在 Win32 毫秒取整下把
       * 真超时误判成 no_timeout）；时钟比较保留为边界兜底。 */
      if (__timed_out || !(_Clock::now() < __atime))
	return cv_status::timeout;
      return cv_status::no_timeout;
    }
};

// condition_variable 成员定义（GCC: src/c++11/condition_variable.cc；参考树
// 未收录 .cc，按 GCC 6.4 同版本实现逐段补 inline 定义）
inline
condition_variable::condition_variable() CXX14_DETAIL_NOEXCEPT
{
  // GCC: 在 pthread/Win32 原生后端 _M_cond 用静态初始化（类内初始化器为
  // C++11 语法），C++98 改为构造期初始化，语义等价（见 __cv_detail 注释）。
  __cv_detail::__cond_init(&_M_cond);
}

inline
condition_variable::~condition_variable() CXX14_DETAIL_NOEXCEPT
{
  __cv_detail::__cond_destroy(&_M_cond);
}

inline void
condition_variable::notify_one() CXX14_DETAIL_NOEXCEPT
{
  int __e = detail::concurrency::native_cond_signal(&_M_cond);
  if (__e)
    __throw_system_error(__e);
}

inline void
condition_variable::notify_all() CXX14_DETAIL_NOEXCEPT
{
  int __e = detail::concurrency::native_cond_broadcast(&_M_cond);
  if (__e)
    __throw_system_error(__e);
}

inline void
condition_variable::wait(unique_lock<mutex>& __lock) CXX14_DETAIL_NOEXCEPT
{
  int __e = detail::concurrency::native_cond_wait(
    &_M_cond, __lock.mutex()->native_handle());
  if (__e)
    __throw_system_error(__e);
}

// notify_all_at_thread_exit（GCC: condition_variable + thread 的 __at_thread_exit_elt 链）：
// 用 pthread key 析构器等价实现（不依赖 thread 模块）：每线程一条链（TLS，无需加锁）；
// 线程退出时按链序回调，先 unlock 传入的 unique_lock 再 notify_all。
// SINGLE 无"线程退出"概念 → 退化为立即通知；主线程进程退出的析构行为依赖 libc。
struct __at_thread_exit_elt
{
  __at_thread_exit_elt* _M_next;
  void (*_M_cb)(void*);
};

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

/* 平台中立：线程专有数据的创建/读写与 once 都经 detail::concurrency::native_*
 * 垫片（pthread 后端 = pthread_once/pthread_key_*；Win32 后端 = 三态 once +
 * FLS 实现，见 win32_thread.hpp）。公共头不直接出现平台 API（红线 §12-6）。 */
inline detail::concurrency::native_once_t&
__cv_at_exit_once()
{
  static detail::concurrency::native_once_t __once
    = CXX14_GTHREAD_ONCE_INIT;
  return __once;
}

inline detail::concurrency::native_key_t&
__cv_at_exit_key_slot()
{
  static detail::concurrency::native_key_t __key;
  return __key;
}

inline void
__cv_at_exit_key_init()
{
  detail::concurrency::native_key_create(&__cv_at_exit_key_slot(),
					    &__cv_at_exit_run);
}

inline detail::concurrency::native_key_t
__cv_at_exit_key()
{
  detail::concurrency::native_once(&__cv_at_exit_once(),
				      &__cv_at_exit_key_init);
  return __cv_at_exit_key_slot();
}

inline void
__cv_at_exit_push(__cv_at_exit_arg* __a)
{
  detail::concurrency::native_key_t __key = __cv_at_exit_key();
  __a->_M_next = static_cast<__at_thread_exit_elt*>(
    detail::concurrency::native_getspecific(__key));
  __a->_M_cb = &__cv_at_exit_cb;
  detail::concurrency::native_setspecific(__key, static_cast<void*>(__a));
}

} // namespace __cv_detail

void
notify_all_at_thread_exit(condition_variable&, unique_lock<mutex>);

// 额外提供 tag 重载：本库 move 载体是 tag<unique_lock>，g++ 4.4 在按值传参的
// 拷贝初始化里不会选 unique_lock(const tag&) 转换构造（直接初始化才会）。
void
notify_all_at_thread_exit(condition_variable&,
			  const cxx14::tag<unique_lock<mutex> >&);

// @} group condition_variables

// Like above, but mutex is not required to have try_lock.
class condition_variable_any
{
  // P1：与 condition_variable 同一口径（wait_for 用 steady 语义；无单调时钟后端
  // 诚实降级 system_clock 墙钟，B 边界）。
#if CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock		__wait_for_clock_t;
#else
  typedef chrono::system_clock		__wait_for_clock_t;
#endif
  condition_variable			_M_cond;
  shared_ptr<mutex>			_M_mutex;

public:
  condition_variable_any() : _M_mutex(make_shared<mutex>()) { }
  ~condition_variable_any() { }

  void
  notify_one() CXX14_DETAIL_NOEXCEPT
  {
    lock_guard<mutex> __lock(*_M_mutex);
    _M_cond.notify_one();
  }

  void
  notify_all() CXX14_DETAIL_NOEXCEPT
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
      // 先把内部互斥量所有权交给生命周期更短的 __my_lock2，再释放用户锁：
      // 保持“持有内部互斥量时释放用户锁”的次序（与 GCC 6.4 _Unlock 一致）。
      // 这样持用户锁置状态后 notify_one 的唤醒方会阻塞在内部互斥量上，直到
      // 本线程进入 _M_cond.wait 将其释放，不会丢失唤醒。
      // C++14: unique_lock<mutex> __my_lock2(std::move(__my_lock));
      unique_lock<mutex> __my_lock2(cxx14::move(__my_lock));
      __lock.unlock();
      try
	{
	  _M_cond.wait(__my_lock2);
	}
      catch (...)
	{
	  // 异常路径：先释放内部互斥量，再重取用户锁；lock() 失败需吞掉以保留
	  // 原异常（GCC 6.4 ~_Unlock noexcept(false) 在展开路径 catch(...) 吞掉）。
	  __my_lock2.unlock();
	  try
	  { __lock.lock(); }
	  catch (...)
	  { }
	  throw;
	}
      // 正常路径：先释放内部互斥量再重取用户锁（与 GCC 6.4 析构次序一致）；
      // lock() 失败时异常向外传播（标准要求 wait 可抛；GCC 6.4 ~_Unlock
      // noexcept(false) 同样传播）。显式重取而非放进析构函数：C++14 档析构
      // 函数默认隐式 noexcept(true)，析构中抛异常会直接 terminate，与
      // std::condition_variable_any（GCC/标准实现）行为不一致（1.1.5 P0）。
      __my_lock2.unlock();
      __lock.lock();
    }

  template<typename _Lock, typename _Predicate>
    void
    wait(_Lock& __lock, _Predicate __p)
    {
      while (!__p())
	wait(__lock);
    }

  template<typename _Lock, typename _Clock, typename _Duration>
    cv_status
    wait_until(_Lock& __lock,
	       const chrono::time_point<_Clock, _Duration>& __atime)
    {
      shared_ptr<mutex> __mutex = _M_mutex;
      unique_lock<mutex> __my_lock(*__mutex);
      // 同 wait：先移交内部互斥量所有权再释放用户锁，避免丢失唤醒。
      unique_lock<mutex> __my_lock2(cxx14::move(__my_lock));
      __lock.unlock();
      cv_status __status;
      try
	{
	  __status = _M_cond.wait_until(__my_lock2, __atime);
	}
      catch (...)
	{
	  // 同 wait：异常路径先释放内部互斥量，吞掉重取用户锁的失败，保留原异常。
	  __my_lock2.unlock();
	  try
	  { __lock.lock(); }
	  catch (...)
	  { }
	  throw;
	}
      // 同 wait：先释放内部互斥量再显式重取用户锁，lock() 失败异常向外传播
      // （不经过 C++14 隐式 noexcept(true) 的析构函数，避免 terminate）。
      __my_lock2.unlock();
      __lock.lock();
      return __status;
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

  // 与 condition_variable::wait_for 同一时间口径：相对量经胶水饱和/钳制后再
  // 折成绝对时刻，极值相对时长不会因 int64 溢出立即超时。
  template<typename _Lock, typename _Rep, typename _Period>
    cv_status
    wait_for(_Lock& __lock, const chrono::duration<_Rep, _Period>& __rtime)
    {
      return wait_until(__lock,
	  detail::concurrency::native_backend::
	    to_backend_deadline_from_now<__wait_for_clock_t>(__rtime));
    }

  template<typename _Lock, typename _Rep,
	   typename _Period, typename _Predicate>
    bool
    wait_for(_Lock& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime, _Predicate __p)
    {
      return wait_until(__lock,
	  detail::concurrency::native_backend::
	    to_backend_deadline_from_now<__wait_for_clock_t>(__rtime), __p);
    }

private:
  // GCC: condition_variable_any(const condition_variable_any&) = delete;
  //      condition_variable_any& operator=(const condition_variable_any&) = delete;
  condition_variable_any(const condition_variable_any&);
  condition_variable_any& operator=(const condition_variable_any&);
};

// @} group condition_variables

// notify_all_at_thread_exit 定义（C++98 等价实现，见上方挂接注释）
inline void
notify_all_at_thread_exit(condition_variable& __cond, unique_lock<mutex> __lk)
{
  // P3：是否具备“线程退出时通知”的真实机制由胶水的编译期能力常量决定
  // （POSIX/Win32 有；SINGLE 无“线程退出”概念 → 立即解锁+广播，文档化差异）。
  if (detail::platform::current_concurrency_capabilities::
	has_native_at_thread_exit)
    {
      namespace __d = __cv_detail;
      // 把传入的 unique_lock 以 O(1) 的 tag 移动放入堆节点（线程退出前一直持有）。
      __d::__cv_at_exit_arg* __arg = new __d::__cv_at_exit_arg;
      __arg->_M_cond = &__cond;
      __arg->_M_lock = new unique_lock<mutex>(cxx14::move(__lk));
      __d::__cv_at_exit_push(__arg);
    }
  else
    {
      __lk.unlock();
      __cond.notify_all();
    }
}

inline void
notify_all_at_thread_exit(condition_variable& __cond,
			  const cxx14::tag<unique_lock<mutex> >& __lk)
{
  // 直接初始化（O(1) 接管），避免 g++ 4.4 的按值拷贝初始化不选 tag 构造。
  unique_lock<mutex> __lock(__lk);
  if (detail::platform::current_concurrency_capabilities::
	has_native_at_thread_exit)
    {
      namespace __d = __cv_detail;
      __d::__cv_at_exit_arg* __arg = new __d::__cv_at_exit_arg;
      __arg->_M_cond = &__cond;
      __arg->_M_lock = new unique_lock<mutex>(cxx14::move(__lock));
      __d::__cv_at_exit_push(__arg);
    }
  else
    {
      __lock.unlock();
      __cond.notify_all();
    }
}

} // namespace cxx14

#endif // CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP
