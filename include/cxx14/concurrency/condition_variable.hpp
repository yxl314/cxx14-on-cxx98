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
//   * 平台层：条件变量原语经 detail/concurrency/gthread.hpp；平台差异
//     （cond init/destroy、timedwait、at-exit 能力）收进
//     detail/concurrency/concurrency_backend.hpp（P3 胶水）。本头不包含系统头、
//     不写平台能力 #if。
//   * 时钟前提（P1 收口）：
//     * wait_for：相对超时按 **steady 语义**计算（单调时钟 now()+相对量；无单调
//       时钟后端诚实降级 system_clock，与 thread.hpp sleep_for 同一口径）；
//     * wait_until：按**传入 Clock**计算，不再把其它时钟的 time_since_epoch 直接
//       当 CLOCK_REALTIME（删除旧的 DR887 手工同步）；
//     * 本头只构造/传入 chrono::time_point；时间点→后端绝对时间的换算统一在
//       concurrency_backend.hpp 的唯一入口 to_backend_abs_ns()，公开层不再出现
//       纳秒/绝对时间。B 边界：后端 cond_timedwait 按 CLOCK_REALTIME 绝对时刻
//       判定，等待期间系统时间被调整会影响实际等待长度（与 pthread 同口径）。
//   * SINGLE 降级口径（P3 起）：timed wait 常驻提供；没有其它线程能 notify →
//     忙等到绝对截止时间后按 timeout 返回（语义诚实，不伪造立即返回）。
//   * notify_all_at_thread_exit：POSIX/Win32 用线程专有数据析构器实现**真实**的
//     "线程退出时通知"（B 类，非立即通知）；SINGLE 无"线程退出"概念，退化为
//     立即解锁并通知（按胶水的能力常量二选一，无 #if）。
// ===========================================================================
#ifndef CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP
#define CXX14_CONCURRENCY_CONDITION_VARIABLE_HPP 1

#include <cstddef>
#include <ctime>
#include <exception>

/* P3：平台差异收敛到 detail/concurrency/concurrency_backend.hpp（原生类型 +
 * 差异操作 + 能力常量）；本头不再包含系统头、不再写平台能力分支。 */
#include <cxx14/concurrency/detail/native_ops_include.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/concurrency/detail/cxx98_vocab_include.hpp>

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

/// cv_status
typedef __cv_detail::cv_status cv_status;

/// condition_variable
class condition_variable
{
  // P1：wait_for 的相对超时基准——优先单调时钟（steady 语义）；无单调时钟后端
  // （SINGLE 诚实降级）退 system_clock 墙钟（B 边界，与 thread.hpp 同口径）。
#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock		__wait_for_clock_t;
#else
  typedef chrono::system_clock		__wait_for_clock_t;
#endif
  typedef detail::concurrency::native_cond_t	__native_type;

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

  // 带超时的 wait 族（常驻提供）：POSIX/Win32 调后端 cond_timedwait；
  // SINGLE 单线程无 notify 者 → 忙等到截止时间后按超时返回（语义诚实）。
  // P1：wait_until 按传入 Clock 计算；本头只传 chrono::time_point，绝对时间换算
  // 在胶水（to_backend_abs_ns）完成。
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

  template<typename _Rep, typename _Period>
    cv_status
    wait_for(unique_lock<mutex>& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime)
    { return wait_until(__lock, __wait_for_clock_t::now() + __rtime); }

  template<typename _Rep, typename _Period, typename _Predicate>
    bool
    wait_for(unique_lock<mutex>& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime,
	     _Predicate __p)
    { return wait_until(__lock, __wait_for_clock_t::now() + __rtime, __p); }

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

      /* 后端确认超时 → 必须报 timeout。旧实现丢弃该返回值、仅用事后时钟比较，
       * 在 Win32 的毫秒取整/时钟粒度下会把"真超时"误判成 no_timeout
       * （五机矩阵 msvc64-O3 实测）。时钟比较保留为边界兜底（例如被唤醒时
       * 恰好已过截止点）。 */
      if (__timed_out || !(_Clock::now() < __atime))
	return cv_status::timeout;
      return cv_status::no_timeout;
    }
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
  int __e = detail::concurrency::native_cond_signal(&_M_cond);
  if (__e)
    __throw_system_error(__e);
}

inline void
condition_variable::notify_all() throw()
{
  int __e = detail::concurrency::native_cond_broadcast(&_M_cond);
  if (__e)
    __throw_system_error(__e);
}

inline void
condition_variable::wait(unique_lock<mutex>& __lock) throw()
{
  int __e = detail::concurrency::native_cond_wait(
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
  // P1：与 condition_variable 同一口径（wait_for 用 steady 语义；无单调时钟后端
  // 诚实降级 system_clock 墙钟，B 边界）。
#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
  typedef chrono::steady_clock		__wait_for_clock_t;
#else
  typedef chrono::system_clock		__wait_for_clock_t;
#endif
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
	// 故按「是否正在展开」区分：
	//   * 正在展开（uncaught_exception 为真）→ catch(...) 吞掉 lock() 失败，
	//     避免析构期 terminate（对应 GCC 的 __catch(...) 分支）；
	//   * 正常返回路径 → 不吞：lock() 失败向外传播（标准 [thread.condition.
	//     condvarany] 要求传播，GCC 实现为统一 catch 吞掉，属文档化 B 差异）。
	//
	// C++17 兼容（消费者修复）：std::uncaught_exception() 在 C++17 起
	// [[deprecated]]（-Werror 下编译失败）、C++20 起被移除；C++17 宿主提供
	// std::uncaught_exceptions()（返回展开中的异常个数）。按语言版本选择入口：
	//   * C++17 及以后（含 MSVC 的 /std:c++17+，其 __cplusplus 默认滞后，
	//     平台层已归一化为 CXX14_LANG_VERSION，内部优先读 _MSVC_LANG）
	//     → std::uncaught_exceptions() > 0；
	//   * C++98/11/14 宿主没有 uncaught_exceptions() → 保持 GCC 6.4 原文入口。
	// 本库自身仍以 C++98 编译（该分支在 C++98 下就是原文），不改变语义。
#if CXX14_LANG_VERSION >= 201703L
	if (::std::uncaught_exceptions() > 0)
#else
	if (::std::uncaught_exception())
#endif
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
    { return wait_until(__lock, __wait_for_clock_t::now() + __rtime); }

  template<typename _Lock, typename _Rep,
	   typename _Period, typename _Predicate>
    bool
    wait_for(_Lock& __lock,
	     const chrono::duration<_Rep, _Period>& __rtime, _Predicate __p)
    { return wait_until(__lock, __wait_for_clock_t::now() + __rtime, __p); }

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
