#ifndef _CXX14_CONCURRENCY_FUTURE_HPP
#define _CXX14_CONCURRENCY_FUTURE_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <future>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2009-2016 Free Software Foundation, Inc.
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//

// ===========================================================================
// cxx14/concurrency/future.hpp —— future / shared_future / promise /
//                                 packaged_task / async（GCC 6.4 <future> 改造）
//
// 来源（third_party/gcc-6.4/include/c++/6/future，按 __cplusplus == 201402L
// 取 C++14 分支；共享状态底层另用 bits/atomic_futex.h 的 CXX14_ATOMIC_FUTEX_UNSIGNED）：
//   _Result_base / _Result<T>/<T&>/<void> / _State_baseV2 / __basic_future /
//   future / shared_future / promise / _Task_setter / _Task_state_base /
//   _Task_state / packaged_task / _Deferred_state / _Async_state_commonV2 /
//   _Async_state_impl / async / future_error / future_errc / future_category /
//   launch / future_status。
//
// C++98 词汇替换（其余逐段保留）：
//   - 变参模板/完美转发 -> 0~8 元定长重载 + cxx14::tag/rvalue/move/fwd；
//     `_Args&&...` 形参统一为 `_A0..` 值形参（引用形参按 `_A&` 绑定）；
//   - `noexcept/constexpr/=delete/=default/using/auto/decltype` -> C++98 写法；
//   - `std::thread` 变参构造 -> cxx14::thread 定长重载；`std::bind_simple`
//     -> detail/callable_invoke.hpp 的 _Bound_call/_Bound_result（D1 统一
//        0~8 元存储/解包/调用框架），本文件 detail::_Bind_simple 只做适配；
//   - `std::call_once` 成员指针调用 -> 本地小函数对象（见 _State_baseV2）；
//   - `*_at_thread_exit` 系列（promise::set_value_at_thread_exit /
//     set_exception_at_thread_exit、packaged_task::make_ready_at_thread_exit）
//     属 **C 类**：C++98 无线程退出钩子，退化为「立即就绪」即语义谎言，故
//     **整体不提供**（docs/cxx14差分-04 §5、docs/cxx14模拟-04 §3；负向用例
//     neg_future_at_thread_exit 固化）。注：<condition_variable> 的
//     notify_all_at_thread_exit 有 pthread key 析构器等价实现，按 B 类保留。
//     `std::__at_thread_exit` 相关的内部机械（_M_run_delayed/
//     _M_set_delayed_result）随之删除。
//   - `std::__forced_unwind`/`__cxxabiv1` -> 省略；`std::allocator` 扩展构造
//     （allocator_arg_t/promise 分配器重载/uses_allocator）跳过；
//   - `initializer_list`/C++17 扩展不实现。
//   - move-only 可调用体（C++14 的 F MoveConstructible；A-R4-COMPOSITE-002/003）：
//     packaged_task 增加 tag<_Fn> 构造（0~8 元），async 增加 tag<_Fn> 载体
//     重载（0~8 元，显式策略与默认策略各一族）。tag 就地移动进共享状态携带的
//     _Bind_simple（tag 构造），不拷贝；packaged_task::reset() 也以
//     cxx14::move 重建共享状态（与 GCC 6.4 C++14 的 std::move(_M_impl._M_fn)
//     同口径）。**类函数对象仍要求 result_type**（C++98 result_of 弱结果类型
//     B 边界，文档见 test-contract/concurrency.md #18/#19）。
//
// 共享状态：shared_ptr<_State_baseV2> + CXX14_ATOMIC_FUTEX_UNSIGNED + atomic_flag
// + once_flag（GCC 源结构）；condition_variable 仅作为 CXX14_ATOMIC_FUTEX_UNSIGNED
// 无 futex 平台的内部回退使用，本文件不直接依赖 <condition_variable>。
//
// D11（P3）状态管理收敛：promise 值/引用/void 三形态共用 detail::_Promise_ops；
// packaged_task 0~8 元签名共用 detail::_Packaged_task_ops；future/shared_future
// 的引用/void 特化并回主模板，get 形态差异收进 detail::_Future_get_result /
// _Shared_future_get_result。公开 API、sizeof/alignof、标准布局特征与异常语义不变。
//
// B 边界（平台层/时钟前提/单线程退化，docs/cxx14兼容说明.md §10、模拟-04 §2）：
//   * 平台层：线程创建经 cxx14::thread（→ detail/concurrency/gthread.hpp 的
//     pthread 后端：POSIX / MinGW winpthreads）；共享状态等待经
//     detail/atomic/atomic_futex.hpp（Linux futex / pthread cond / 忙等三级
//     退化，见该头 B 边界注释）；本文件不直接写平台 API。
//   * 单线程退化后端（CXX14_GTHREAD_SINGLE）必须可编译：async(launch::async)
//     的线程创建失败按 thread 构造的异常传播（抛 system_error，不伪造后台
//     执行）；deferred 语义不依赖线程；wait_for/wait_until 走 atomic_futex 的
//     忙等退化。此档没有真实并行，但接口可编译、语义不谎报。
//   * 时钟前提：wait_for/wait_until 用 cxx14::chrono；wait_until 接受任意时钟，
//     内部换算成相对纳秒交给 atomic_futex（其绝对接口是 CLOCK_REALTIME 纳秒），
//     因此**不要求 chrono::steady_clock 存在**（CXX14_CHRONO_HAS_STEADY_CLOCK==0
//     的平台照样可编译；B 边界：系统时间调整会影响 wait_until 的实际等待）。
//   * exception_ptr 依赖 Itanium C++ ABI：CXX14_HAS_ITANIUM_EH==0 时本头直接
//     #error（见下），属诚实不提供（C 类），不在本文件内降级。
// ===========================================================================

#include <cstddef>
#include <stdexcept>
#include <string>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/concurrency/abi_select_include.hpp>
#include <cxx14/concurrency/concurrency.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/concurrency/detail/callable_store_include.hpp>
#include <cxx14/concurrency/detail/callable_invoke_include.hpp>

// future/promise/async 的异常传播以 exception_ptr 为载体（set_exception /
// current_exception / make_exception_ptr / rethrow_exception）。exception_ptr
// 建立在 Itanium C++ ABI 的 __cxa_* 运行库上（见
// docs/cxx14差分-02-STL.md）；非 Itanium ABI 平台
// （CXX14_HAS_ITANIUM_EH == 0）不提供该设施，故 future 模块不可用。
#if !CXX14_ABI_ITANIUM_EH_AVAILABLE && !CXX14_ABI_MSVC_EH_AVAILABLE
# error "cxx14/concurrency/future 依赖异常 ABI（exception_ptr）；当前平台无可用的 Itanium/MSVC EH ABI，future 不可用（error 模块仍可用，见 docs/cxx14差分-02-STL.md）"
#endif

namespace cxx14
{

// ===========================================================================
// GCC 6.4 <future> L74-190：future_errc / future_category / future_error /
//                             launch / future_status / __async_result_of
// ===========================================================================
/// Error code for futures
struct future_errc
{
  enum _enum
  {
    future_already_retrieved = 1,
    promise_already_satisfied,
    no_state,
    broken_promise
  };

  future_errc(_enum __e = future_already_retrieved) : _M_e(__e) { }
  operator _enum() const { return _M_e; }

  _enum _M_e;
};

/// Specialization.
template <>
struct is_error_code_enum<future_errc> : public true_type
{
};

/// Points to a statically-allocated object derived from error_category.
const error_category &future_category() throw();

namespace __future_category_detail
{
class __future_category : public cxx14::error_category
{
public:
  __future_category() throw() { }

  virtual const char *name() const throw() { return "future"; }

  virtual cxx14::string message(int __i) const
  {
    switch (__i)
      {
      case 1:
	return "future already retrieved";
      case 2:
	return "promise already satisfied";
      case 3:
	return "no state";
      case 4:
	return "broken promise";
      default:
	return "unknown future error";
      }
  }
};
} // namespace __future_category_detail

inline const error_category &future_category() throw()
{
  static __future_category_detail::__future_category __cat;
  return __cat;
}

/// Overload for make_error_code.
inline error_code make_error_code(future_errc __errc) throw()
{
  return error_code(static_cast<int>(__errc._M_e), future_category());
}

/// Overload for make_error_condition.
inline error_condition make_error_condition(future_errc __errc) throw()
{
  return error_condition(static_cast<int>(__errc._M_e), future_category());
}

/// 异常类型（GCC: class future_error : public logic_error）
class future_error : public ::std::logic_error
{
  error_code _M_code;

public:
  explicit future_error(error_code __ec)
      : ::std::logic_error("std::future_error: " + __ec.message()), _M_code(__ec)
  {
  }

  virtual ~future_error() throw() { }

  virtual const char *what() const throw()
  {
    return ::std::logic_error::what();
  }

  const error_code &code() const throw() { return _M_code; }
};

// GCC: enum class launch : int
struct launch
{
  enum _enum
  {
    async = 1,
    deferred = 2,
    any = 3
  };

  launch(_enum __e = async) : _M_e(__e) { }
  operator _enum() const { return _M_e; }

  _enum _M_e;
};

inline launch operator&(launch __x, launch __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) &
                                           static_cast<int>(__y._M_e)));
}

inline launch operator|(launch __x, launch __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) |
                                           static_cast<int>(__y._M_e)));
}

inline launch operator^(launch __x, launch __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) ^
                                           static_cast<int>(__y._M_e)));
}

inline launch operator~(launch __x)
{
  return launch(static_cast<launch::_enum>(~static_cast<int>(__x._M_e)));
}

inline launch &operator&=(launch &__x, launch __y)
{
  return __x = __x & __y;
}

inline launch &operator|=(launch &__x, launch __y)
{
  return __x = __x | __y;
}

inline launch &operator^=(launch &__x, launch __y)
{
  return __x = __x ^ __y;
}

// C++98：launch::async 等是 struct 内未命名 enum 值，与内建 int 运算会二义；
// 追加 _enum 参与的定长重载，保住 `launch::async | launch::deferred` 拼写。
inline launch operator&(launch __x, launch::_enum __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e)
                                           & static_cast<int>(__y)));
}

inline launch operator|(launch __x, launch::_enum __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e)
                                           | static_cast<int>(__y)));
}

inline launch operator&(launch::_enum __x, launch::_enum __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x)
                                           & static_cast<int>(__y)));
}

inline launch operator|(launch::_enum __x, launch::_enum __y)
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x)
                                           | static_cast<int>(__y)));
}

/// Status code for futures（GCC: enum class future_status）
struct future_status
{
  enum _enum
  {
    ready,
    timeout,
    deferred
  };

  future_status(_enum __e = ready) : _M_e(__e) { }
  operator _enum() const { return _M_e; }

  _enum _M_e;
};

namespace detail
{

// __decay_arg（含 tag<X> 归一）已收进 detail/callable_store.hpp（D1 统一）。
// GCC: template<typename _Fn, typename... _Args>
//       using __async_result_of = ::cxx14::functional_contract::result_of<decay<_Fn>(decay<_Args>...)>::type;
// C++98：以 typelist 编码参数包，0~8 元特化。
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 5000
/* GCC 4.4 对“带默认 bool 的偏特化基类 + 嵌套 typelist”会误实例化
   __async_result_of<_Fn, int>；这里用「显式 bool 实参的辅助模板」条件给出
   type（A-R4-COMPOSITE-003）：弱结果类型缺省时 __async_result_base 没有
   type，async 重载决议里的 tag 候选可被干净 SFINAE 丢弃，旧编译器不再在
   返回类型替换阶段硬错。有效类型走 true 特化，语义与 GCC>=5 分支一致。 */
template <bool _Has, typename _Fn, typename _Signature>
struct __async_result_base_impl
{
};

template <typename _Fn, typename _Signature>
struct __async_result_base_impl<true, _Fn, _Signature>
{
  typedef typename ::cxx14::functional_contract::result_of<_Signature>::type type;
};

template <typename _Fn, typename _Signature>
struct __async_result_base
    : __async_result_base_impl<
          ::cxx14::detail::functional::_Weak_has<typename decay<_Fn>::type>::value,
          _Fn, _Signature>
{
};
#else
template <typename _Fn, typename _Signature,
          bool = ::cxx14::functional_contract::_Weak_has<
              typename decay<_Fn>::type>::value>
struct __async_result_base
{
};

template <typename _Fn, typename _Signature>
struct __async_result_base<_Fn, _Signature, true>
{
  typedef typename ::cxx14::functional_contract::result_of<_Signature>::type type;
};
#endif

template <typename _Fn, typename _TL>
struct __async_result_of_impl;

template <typename _Fn>
struct __async_result_of_impl<_Fn, null_type>
  : __async_result_base<_Fn, typename decay<_Fn>::type()>
{
};


template <typename _Fn, typename _A0>
struct __async_result_of_impl<_Fn, typelist<_A0, null_type > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, null_type > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type)>
{
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct __async_result_of_impl<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >
  : __async_result_base<_Fn, typename decay<_Fn>::type(typename __decay_arg<_A0>::type, typename __decay_arg<_A1>::type, typename __decay_arg<_A2>::type, typename __decay_arg<_A3>::type, typename __decay_arg<_A4>::type, typename __decay_arg<_A5>::type, typename __decay_arg<_A6>::type, typename __decay_arg<_A7>::type)>
{
};

} // namespace detail

/// GCC 源码里的 __async_result_of 别名（C++98 用 detail 模板）。
template <typename _Fn, typename _TL>
struct __async_result_of : detail::__async_result_of_impl<_Fn, _TL>
{
};

// GCC 里 async 的 launch 参数是 enum class，不会与无 policy 重载（首参为
// callable）混淆；C++98 用 struct 模拟 enum class 后，launch/launch::_enum
// 会精确匹配无 policy 重载。故用该 trait 把无 policy 重载对 launch 形参
// 关掉（SFINAE），保证 `async(launch::async, fn, ...)` 选中 policy 重载。
template <typename _Tp>
struct __is_launch_policy : public false_type
{
};

template <>
struct __is_launch_policy<launch> : public true_type
{
};

template <>
struct __is_launch_policy<launch::_enum> : public true_type
{
};

/* clang 3.4/3.8 在“返回类型里的 enable_if”上做重载决议时会把
   async(AddOne(), 9) 误配到 async(launch, _Fn) 并推出 _Fn=int；
   改成默认函数参数的 SFINAE 后旧 clang 也能正确处理（C++98 没有函数模板
   默认模板实参，不能用默认模板参数绕）。 */
template <typename _Fn>
struct __async_enable_policy_less
  : enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value>
{
};

template <typename _Fn, typename _TL,
          bool = __is_launch_policy<typename decay<_Fn>::type>::value>
struct __async_result_or_void : public __async_result_of<_Fn, _TL>
{
};

template <typename _Fn, typename _TL>
struct __async_result_or_void<_Fn, _TL, true>
{
  typedef void type;
};

/* GCC 4.4 在函数模板返回类型里解析“嵌套 typelist 的 > >::type”有缺陷
   （会把 _TL 误算成 int）；抽成类模板后签名只出现一层模板实参。
   A-R4-COMPOSITE-003：该类模板也必须对“无弱结果类型”的实参保持 SFINAE
   友好（async 重载决议中作为候选被实例化的 tag 载体即属此类），故用 bool
   分发的辅助基类条件给出 type，避免在类体内硬错误。 */
template <typename _Fn, typename _A0,
          bool = ::cxx14::detail::functional::_Weak_has<
              typename decay<_Fn>::type>::value>
struct __async_res_2_impl
{
};

template <typename _Fn, typename _A0>
struct __async_res_2_impl<_Fn, _A0, true>
{
  typedef typename __async_result_or_void<
      _Fn, typelist<_A0, null_type > >::type type;
};

template <typename _Fn, typename _A0>
struct __async_res_2 : __async_res_2_impl<_Fn, _A0>
{
};


// Forward declarations.
template <typename _Res>
class future;

template <typename _Res>
class shared_future;

template <typename _Signature>
class packaged_task;

template <typename _Res>
class promise;

// GCC: template<typename _Fn, typename... _Args> future<...> async(launch,...)

template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch __policy, const _Fn &__fn);

template <typename _Fn>
future<typename __async_result_or_void<_Fn, null_type >::type>
async(const _Fn &__fn, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0);

#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 5000
template <typename _Fn, typename _A0>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, null_type > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0);
#else
template <typename _Fn, typename _A0>
future<typename __async_res_2<_Fn, _A0>::type>
async(const _Fn &__fn, const _A0 &__a0, typename __async_enable_policy_less<_Fn>::type * = 0);
#endif

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1);

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2);

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7);

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7, typename __async_enable_policy_less<_Fn>::type * = 0);

inline void __throw_future_error(int __err);

// ===========================================================================
// GCC 6.4 <future> L189-615：__future_base（_Result / _State_baseV2 /
//   _Task_state_base / _Deferred_state / _Async_state_* / _S_make_*）
// ===========================================================================
struct __future_base
{
  /// Base class for results.
  struct _Result_base
  {
    exception_ptr _M_error;

    // GCC: _Result_base(const _Result_base&) = delete;
    _Result_base() { }

    // _M_destroy() allows derived classes to control deallocation.
    // C++98 用 shared_ptr 管理结果对象，故 _M_destroy 保留为虚函数占位。
    virtual void _M_destroy() = 0;

    virtual ~_Result_base() { }
  };

  /// A result object that has storage for an object of type _Res.
  template <typename _Res>
  struct _Result : _Result_base
  {
  private:
    union _Bulk
    {
      char _M_bytes[sizeof(_Res)];
      long double _M_align_ld;
      void *_M_align_p;
    } _M_storage;
    bool _M_initialized;

  public:
    typedef _Res result_type;

    _Result() : _M_initialized(false) { }

    ~_Result()
    {
      if (_M_initialized)
	_M_value().~_Res();
    }

    // Return lvalue, future will add const or rvalue-reference.
    _Res &_M_value() throw()
    {
      return *reinterpret_cast<_Res *>(&_M_storage);
    }

    const _Res &_M_value() const throw()
    {
      return *reinterpret_cast<const _Res *>(&_M_storage);
    }

    void _M_set(const _Res &__res)
    {
      ::new (static_cast<void *>(&_M_storage)) _Res(__res);
      _M_initialized = true;
    }

    void _M_set(const tag<_Res> &__res)
    {
      ::new (static_cast<void *>(&_M_storage))
	  _Res(cxx14::move_if_noexcept(__res.get()));
      _M_initialized = true;
    }

  private:
    void _M_destroy() { }
  };

  typedef shared_ptr<_Result_base> _Ptr_type;

  /// 共享状态：GCC _State_baseV2（C++14 分支）逐段保留。
  class _State_baseV2
  {
  public:
    enum _Status
    {
      __not_ready,
      __ready
    };

  private:
    _Ptr_type _M_result;
    ::cxx14::atomic_contract::CXX14_ATOMIC_FUTEX_UNSIGNED<> _M_status;
    atomic_flag _M_retrieved;
    once_flag _M_once;

  public:
    _State_baseV2() throw()
	: _M_result(), _M_status(__not_ready), _M_retrieved(), _M_once()
    {
      _M_retrieved.clear();
    }

    virtual ~_State_baseV2() { }

    _Result_base &wait()
    {
      // Run any deferred function or join any asynchronous thread.
      _M_complete_async();
      _M_status._M_load_when_equal(__ready);
      return *_M_result;
    }

    template <typename _Rep, typename _Period>
    future_status wait_for(const chrono::duration<_Rep, _Period> &__rel)
    {
      if (_M_status._M_load() == __ready)
	return future_status::ready;
      if (_M_is_deferred_future())
	return future_status::deferred;
      __cxx14_futex_ll __rel_ns =
	  static_cast<__cxx14_futex_ll>(
	      chrono::duration_cast<chrono::nanoseconds>(__rel).count());
      if (_M_status._M_load_when_equal_for(__ready,
					   __rel_ns))
	{
	  _M_complete_async();
	  return future_status::ready;
	}
      return future_status::timeout;
    }

    template <typename _Clock, typename _Duration>
    future_status wait_until(const chrono::time_point<_Clock, _Duration> &__abs)
    {
      if (_M_status._M_load() == __ready)
	return future_status::ready;
      if (_M_is_deferred_future())
	return future_status::deferred;
      // C++98 适配：把任意时钟的绝对时间转成相对纳秒（atomic_futex 的
      // 绝对接口是 CLOCK_REALTIME 纳秒；跨时钟用相对量最稳）。
      chrono::nanoseconds __left =
	  chrono::duration_cast<chrono::nanoseconds>(__abs - _Clock::now());
      if (_M_status._M_load_when_equal_for(
	      __ready,
	      static_cast<__cxx14_futex_ll>(__left.count())))
	{
	  _M_complete_async();
	  return future_status::ready;
	}
      return future_status::timeout;
    }

    // Provide a result to the shared state and make it ready.
    template <typename _Setter>
    void _M_set_result(_Setter __res, bool __ignore_failure = false)
    {
      bool __did_set = false;
      _Set_result_op<_Setter> __op(this, &__res, &__did_set);
      call_once(_M_once, __op);
      if (__did_set)
	_M_status._M_store_notify_all(__ready);
      else if (!__ignore_failure)
	__throw_future_error(static_cast<int>(future_errc::promise_already_satisfied));
    }

    // Abandon this shared state.
    void _M_break_promise(_Ptr_type __res)
    {
      if (static_cast<bool>(__res))
	{
	  error_code __ec(make_error_code(future_errc::broken_promise));
	  __res->_M_error = ::cxx14::make_exception_ptr(future_error(__ec));
	  // This function is only called when the last asynchronous result
	  // provider is abandoning this shared state.
	  _M_result.swap(__res);
	  _M_status._M_store_notify_all(__ready);
	}
    }

    // Called when this object is first passed to a future.
    void _M_set_retrieved_flag()
    {
      if (_M_retrieved.test_and_set())
	__throw_future_error(static_cast<int>(future_errc::future_already_retrieved));
    }

    template <typename _Tp>
    static void _S_check(const shared_ptr<_Tp> &__p)
    {
      if (!static_cast<bool>(__p))
	__throw_future_error(static_cast<int>(future_errc::no_state));
    }

  private:
    template <typename _Setter>
    struct _Set_result_op
    {
      _State_baseV2 *_M_this;
      _Setter *_M_setter;
      bool *_M_did_set;

      _Set_result_op(_State_baseV2 *__t, _Setter *__s, bool *__d)
	  : _M_this(__t), _M_setter(__s), _M_did_set(__d)
      {
      }

      void operator()()
      {
	_Ptr_type __res = (*_M_setter)();
	*_M_did_set = true;
	_M_this->_M_result.swap(__res);
      }
    };

    // Wait for completion of async function.
    virtual void _M_complete_async() { }

    // Return true if state corresponds to a deferred function.
    virtual bool _M_is_deferred_future() const { return false; }
  };

  typedef _State_baseV2 _State_base;

public:
  // ---------------------------------------------------------------------
  // _Task_setter：运行 callable 并把结果/异常写入 _M_result。
  // ---------------------------------------------------------------------
  template <typename _PtrTp, typename _Fn, typename _Res>
  struct _Task_setter
  {
    _PtrTp operator()() const
    {
      try
	{
	  (*_M_result)->_M_set((*_M_fn)());
	}
      catch (...)
	{
	  (*_M_result)->_M_error = current_exception();
	}
      // GCC 原文：return std::move(*_M_result); —— 必须移出预分配结果，否则
      // packaged_task 析构时 _M_result 非空 → 误判未就绪 → 覆盖为 broken_promise。
      return cxx14::move(*_M_result);
    }
    _PtrTp *_M_result;
    _Fn *_M_fn;
  };

  template <typename _Res_ptr, typename _Fn>
  static _Task_setter<_Res_ptr, _Fn, typename _Res_ptr::element_type::result_type>
  _S_task_setter(_Res_ptr &__ptr, _Fn &__call)
  {
    _Task_setter<_Res_ptr, _Fn, typename _Res_ptr::element_type::result_type> __s;
    __s._M_result = &__ptr;
    __s._M_fn = &__call;
    return __s;
  }

  // ---------------------------------------------------------------------
  // _Task_state_base / _Task_state（packaged_task 的共享状态）
  // ---------------------------------------------------------------------
  template <typename _Signature>
  class _Task_state_base;

  template <typename _Fn, typename _Alloc, typename _Signature>
  class _Task_state;

  // ---------------------------------------------------------------------
  // _Deferred_state / _Async_state_commonV2 / _Async_state_impl
  // ---------------------------------------------------------------------
  template <typename _BoundFn, typename _Res>
  class _Deferred_state;

  class _Async_state_commonV2;

  template <typename _BoundFn, typename _Res>
  class _Async_state_impl;

  template <typename _BoundFn>
  static shared_ptr<_State_base>
  _S_make_deferred_state(const _BoundFn &__fn);

  template <typename _BoundFn>
  static shared_ptr<_State_base>
  _S_make_async_state(const _BoundFn &__fn);
};
// GCC: __future_base::_Result 的引用/void 特化（C++98 不能在类内显式特化，
// 故与 GCC 一样放命名空间作用域定义）。
template <typename _Res>
struct __future_base::_Result<_Res &> : __future_base::_Result_base
{
  typedef _Res &result_type;

  _Result() throw() : _M_value_ptr() { }

  void _M_set(_Res &__res) throw() { _M_value_ptr = &__res; }

  _Res &_M_get() throw() { return *_M_value_ptr; }

private:
  _Res *_M_value_ptr;

  void _M_destroy() { }
};

template <>
struct __future_base::_Result<void> : __future_base::_Result_base
{
  typedef void result_type;

private:
  void _M_destroy() { }
};

template <typename _PtrTp, typename _Fn>
struct __future_base::_Task_setter<_PtrTp, _Fn, void>
{
  _PtrTp operator()() const
  {
    try
      {
	(*_M_fn)();
      }
    catch (...)
      {
	(*_M_result)->_M_error = current_exception();
      }
    // GCC 原文：return std::move(*_M_result);（void 特化，同非 void 特化）
    return cxx14::move(*_M_result);
  }
  _PtrTp *_M_result;
  _Fn *_M_fn;
};


// ===========================================================================
// detail::_Bind_simple —— 0~8 元绑定调用（复用 D1 统一 callable 框架）
//
// GCC std::__bind_simple 的 C++98 定长等价。存储规则、reference_wrapper 解包、
// 0~8 元调用展开的唯一实现位于 detail/callable_invoke.hpp：
//   * _Bound_call<_Fn, _TL>     存储 callable/实参 + _M_invoke_result<_Result>()
//   * _Bound_result<_Fn, _TL>   同一实参表上的 result_type（result_of 公式）
// 本适配类只把两者组合成 future 需要的 _Bind_simple<Fn, typelist<...> >，保留
// 原来的 0~8 元构造签名与 operator()，async/packaged_task 的源码逐字不变。
// ===========================================================================
namespace detail
{

template <typename _Fn, typename _TL = null_type>
struct _Bind_simple;

// 调用元数 = 0
template <typename _Fn>
struct _Bind_simple<_Fn, null_type>
    : public cxx14::detail::callable::_Bound_call<_Fn, null_type>,
      public cxx14::detail::callable::_Bound_result<_Fn, null_type>
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, null_type> _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, null_type>::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t)
      : _Base(__t) { }

  explicit _Bind_simple(const _Fn &__fn) : _Base(__fn) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// 调用元数 = 1
template <typename _Fn, typename _A0>
struct _Bind_simple<_Fn, typelist<_A0, null_type> >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, null_type> >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, null_type> >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, null_type> > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, null_type> >::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0)
      : _Base(__t, __a0) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0)
      : _Base(__fn, __a0) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// 调用元数 = 2
template <typename _Fn, typename _A0, typename _A1>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, null_type> > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, null_type> > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, null_type> > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, null_type> > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, null_type> > >::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1)
      : _Base(__t, __a0, __a1) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1)
      : _Base(__fn, __a0, __a1) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// 调用元数 = 3
template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2)
      : _Base(__t, __a0, __a1, __a2) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2)
      : _Base(__fn, __a0, __a1, __a2) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// 调用元数 = 4
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3)
      : _Base(__t, __a0, __a1, __a2, __a3) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3)
      : _Base(__fn, __a0, __a1, __a2, __a3) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// 调用元数 = 5
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// 调用元数 = 6
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// 调用元数 = 7
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// 调用元数 = 8
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >::result_type result_type;

  // A-R4-COMPOSITE-003：tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6, typename cxx14::detail::callable::_Bind_store<_A7>::param __a7)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6, typename cxx14::detail::callable::_Bind_store<_A7>::param __a7)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};


// ---------------------------------------------------------------------------
// _Task_call_holder：packaged_task 任务体的「可调用体形态归一」（v8.1 P1）
//
// _Task_functor 走「直接调用」路径（不依赖可调用体的 result_type），但成员
// 函数指针（PMF）/成员数据指针（PMD）的调用点不是 `f(args...)` 而是 C++14
// INVOKE 语义；这类形态在 C++98 统一经 cxx14::mem_fn 适配为普通函数对象
// （_Mem_fn 带 result_type），再交给 _Task_functor 直接调用。
// 其余可调用体（类函数对象、函数指针、reference_wrapper）原样引用透传，
// 不拷贝 —— move-only 任务体（tag 载体路径）零额外拷贝。
// ---------------------------------------------------------------------------
template <typename _Fn, bool = is_member_pointer<_Fn>::value>
struct _Task_call_holder
{
  typedef _Fn type;

  explicit _Task_call_holder(_Fn &__f) : _M_ref(__f) { }

  type &_M_get() { return _M_ref; }

private:
  _Fn &_M_ref;
};

template <typename _Fn>
struct _Task_call_holder<_Fn, true>
{
  typedef _Mem_fn<_Fn> type;

  explicit _Task_call_holder(_Fn &__f) : _M_fn(cxx14::mem_fn(__f)) { }

  type &_M_get() { return _M_fn; }

private:
  type _M_fn;
};

// ---------------------------------------------------------------------------
// _Task_functor：packaged_task 的「已知结果类型 R」直接调用适配器（v8.1 P1）
//
// 背景（CXX14 参考项目吸收 + 未来改进清单 #1「去 result_type 依赖」）：
//   旧 _Task_state::_M_run 用 _Bind_simple<reference_wrapper<_Fn>, TL> 适配，
//   其 result_type 经 _Bound_result（TR1 弱结果类型）推导 —— 类函数对象没有
//   result_type 时（C++14 已移除该要求）packaged_task<R(Args...)> 无法构造，
//   即使 R 已由签名给出、调用结果无需推导。
//
// 修复：把存储的任务包成 _Task_functor<_Res, _Fn, TL>：
//   * 对外提供 result_type = _Res（**签名已知**，不再探测可调用体）；
//   * operator() 直接调用被包装的 _Fn（result = void 时丢弃返回值，对齐
//     INVOKE<R> 的 void 口径），用模板形参承接 _Bind_store 归一后的实参形态；
//   * 仍复用 _Bind_call 的 0~8 元存储/解包/调用框架与 _Task_setter 的异常捕获。
// 因此 packaged_task 不再要求可调用体提供 result_type；async 的返回类型在
// C++98 无 decltype 下仍必须由弱结果类型推导（B 边界，见文件头注释）。
// ---------------------------------------------------------------------------
template <typename _Res, typename _Fn, typename _TL = null_type>
struct _Task_functor;

template <typename _Res, typename _Fn>
struct _Task_functor<_Res, _Fn, null_type>
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  _Res operator()() const
  { return _M_call(typename is_void<_Res>::type()); }

private:
  _Res _M_call(cxx14::false_type) const { return (*_M_fn)(); }
  void _M_call(cxx14::true_type) const { (*_M_fn)(); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1>
struct _Task_functor<_Res, _Fn, typelist<_A1, null_type > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1>
  _Res operator()(_T1 &__a1) const
  { return _M_call(typename is_void<_Res>::type(), __a1); }

private:
  template <typename _T1>
  _Res _M_call(cxx14::false_type, _T1 &__a1) const
  { return (*_M_fn)(__a1); }

  template <typename _T1>
  void _M_call(cxx14::true_type, _T1 &__a1) const
  { (*_M_fn)(__a1); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, null_type > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2>
  _Res operator()(_T1 &__a1, _T2 &__a2) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2); }

private:
  template <typename _T1, typename _T2>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2) const
  { return (*_M_fn)(__a1, __a2); }

  template <typename _T1, typename _T2>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2) const
  { (*_M_fn)(__a1, __a2); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3); }

private:
  template <typename _T1, typename _T2, typename _T3>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3) const
  { return (*_M_fn)(__a1, __a2, __a3); }

  template <typename _T1, typename _T2, typename _T3>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3) const
  { (*_M_fn)(__a1, __a2, __a3); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4); }

  template <typename _T1, typename _T2, typename _T3, typename _T4>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) const
  { (*_M_fn)(__a1, __a2, __a3, __a4); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4, __a5); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4, __a5); }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) const
  { (*_M_fn)(__a1, __a2, __a3, __a4, __a5); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4, __a5, __a6); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6); }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) const
  { (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4, __a5, __a6, __a7); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) const
  { (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

  _Fn *_M_fn;
};

template <typename _Res, typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Task_functor<_Res, _Fn, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >
{
  typedef _Res result_type;

  explicit _Task_functor(_Fn &__f) : _M_fn(&__f) { }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7, typename _T8>
  _Res operator()(_T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7, _T8 &__a8) const
  { return _M_call(typename is_void<_Res>::type(), __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

private:
  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7, typename _T8>
  _Res _M_call(cxx14::false_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7, _T8 &__a8) const
  { return (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

  template <typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7, typename _T8>
  void _M_call(cxx14::true_type, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7, _T8 &__a8) const
  { (*_M_fn)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

  _Fn *_M_fn;
};

} // namespace detail

// ===========================================================================
// GCC 6.4 <future> L1366-1588：_Task_state_base / _Task_state（0~8 元定长）
// ===========================================================================

template <typename _Res>
class __future_base::_Task_state_base<_Res()>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run() = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res>
class __future_base::_Task_state<_Fn, _Alloc, _Res()>
    : public __future_base::_Task_state_base<_Res()>
{
  typedef __future_base::_Task_state_base<_Res()> _Base;

public:

  // [BUG-CONCURRENCY-001 修复] GCC 6.4 原文 _M_run 用
  //   std::__bind_simple(std::ref(_M_impl._M_fn), ...)
  // 按引用调用**存储的任务**；移植早期改成按值拷贝 _M_fn，导致有状态函数对象
  // 的状态在每次调用后丢失（reset() 后结果错误）。C++98 等价写法：
  //   _Bind_simple<reference_wrapper<_Fn>, ...>(cxx14::ref(_M_fn), ...)
  // （_Bound_call 按值持有 reference_wrapper，_Unwrap_arg/cxx14::invoke 在调用时
  // 还原为 _M_fn 本体；8 个元数同形）。
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run()
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, null_type > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, null_type> __boundfn((_Direct_fn(__call._M_get())));
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, null_type>, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res()> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res()>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0>
class __future_base::_Task_state_base<_Res(_A0)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0)>
    : public __future_base::_Task_state_base<_Res(_A0)>
{
  typedef __future_base::_Task_state_base<_Res(_A0)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run(_A0 __a0)
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, null_type > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, null_type > > __boundfn((_Direct_fn(__call._M_get())), __a0);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, null_type > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0)>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1>
class __future_base::_Task_state_base<_Res(_A0, _A1)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1)
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, null_type > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, null_type > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, null_type > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1)>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2)
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2)>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3)
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3)>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4)
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3, __a4);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4)>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5)
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3, __a4, __a5);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6)
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3, __a4, __a5, __a6);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // Invoke the stored task and make the state ready.
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn) { }

  // A-R4-COMPOSITE-002：tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)) { }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7)
  {
    typedef detail::_Task_call_holder<_Fn> _Call_holder;
    typedef typename _Call_holder::type _Task_call_type;
    _Call_holder __call(_M_fn);
    typedef detail::_Task_functor<_Res, _Task_call_type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > _Direct_fn;
    detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __boundfn((_Direct_fn(__call._M_get())), __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
    __future_base::_Task_setter<shared_ptr<_Result<_Res> >, 
        detail::_Bind_simple<_Direct_fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >, _Res> __set;
    __set._M_result = &this->_M_result;
    __set._M_fn = &__boundfn;
    this->_M_set_result(__set);
  }

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> > _M_reset()
  {
    return shared_ptr<_Base>(
        new _Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(cxx14::move(_M_fn)));
  }

  _Fn _M_fn;
};


// ===========================================================================
// GCC 6.4 <future> L1588-1760：_Deferred_state / _Async_state_commonV2 /
//                               _Async_state_impl / _S_make_*_state
// ===========================================================================
namespace detail
{
struct _Join_thread
{
  thread *_M_thread;
  void operator()()
  {
    if (_M_thread->joinable())
      _M_thread->join();
  }
};
} // namespace detail

template <typename _BoundFn, typename _Res>
class __future_base::_Deferred_state : public __future_base::_State_base
{
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

public:
  explicit _Deferred_state(const _BoundFn &__fn)
      : _M_result(new _Result<_Res>()), _M_fn(__fn)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t)
      : _M_result(new _Result<_Res>()), _M_fn(__t)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6)
  {
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)
  {
  }

private:
  _Ptr_type _M_result;
  _BoundFn _M_fn;

  // Run the deferred function.
  virtual void _M_complete_async()
  {
    __future_base::_Task_setter<_Ptr_type, _BoundFn, _Res> __set;
    __set._M_result = &_M_result;
    __set._M_fn = &_M_fn;
    _M_set_result(__set, true);
  }

  virtual bool _M_is_deferred_future() const { return true; }
};

// Common functionality hoisted out of the _Async_state_impl template.
class __future_base::_Async_state_commonV2 : public __future_base::_State_base
{
protected:
  virtual ~_Async_state_commonV2() { }

  virtual void _M_complete_async() { _M_join(); }

  void _M_join()
  {
    detail::_Join_thread __op;
    __op._M_thread = &_M_thread;
    call_once(_M_once, __op);
  }

  thread _M_thread;
  once_flag _M_once;
};

template <typename _BoundFn, typename _Res>
class __future_base::_Async_state_impl : public __future_base::_Async_state_commonV2
{
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  struct _Runner
  {
    _Async_state_impl *_M_p;
    void operator()() { _M_p->_M_run_async(); }
  };

  _Ptr_type _M_result;
  _BoundFn _M_fn;

  void _M_run_async()
  {
    __future_base::_Task_setter<_Ptr_type, _BoundFn, _Res> __set;
    __set._M_result = &_M_result;
    __set._M_fn = &_M_fn;
    _M_set_result(__set);
  }

public:
  explicit _Async_state_impl(const _BoundFn &__fn)
      : _M_result(new _Result<_Res>()), _M_fn(__fn)
  {
    _Runner __r;
    __r._M_p = this;
    thread __t(__r);
    _M_thread = cxx14::move(__t);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t)
      : _M_result(new _Result<_Res>()), _M_fn(__t)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // A-R4-COMPOSITE-003：tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  // Must not destroy _M_result and _M_fn until the thread finishes.
  ~_Async_state_impl()
  {
    if (_M_thread.joinable())
      _M_thread.join();
  }
};

template <typename _BoundFn>
shared_ptr<__future_base::_State_base>
__future_base::_S_make_deferred_state(const _BoundFn &__fn)
{
  typedef typename _BoundFn::result_type __res_type;
  typedef _Deferred_state<_BoundFn, __res_type> __state_type;
  return shared_ptr<_State_base>(new __state_type(__fn));
}

template <typename _BoundFn>
shared_ptr<__future_base::_State_base>
__future_base::_S_make_async_state(const _BoundFn &__fn)
{
  typedef typename _BoundFn::result_type __res_type;
  typedef _Async_state_impl<_BoundFn, __res_type> __state_type;
  return shared_ptr<_State_base>(new __state_type(__fn));
}

// ===========================================================================
// GCC 6.4 <future> L659-1030：__basic_future / future / shared_future
// ===========================================================================
template <typename _Res>
class __basic_future : public __future_base
{
protected:
  typedef shared_ptr<_State_base> __state_type;
  typedef __future_base::_Result<_Res> &__result_type;

private:
  __state_type _M_state;

public:
  bool valid() const throw() { return static_cast<bool>(_M_state); }

  void wait() const
  {
    _State_base::_S_check(_M_state);
    _M_state->wait();
  }

  template <typename _Rep, typename _Period>
  future_status wait_for(const chrono::duration<_Rep, _Period> &__rel) const
  {
    _State_base::_S_check(_M_state);
    return _M_state->wait_for(__rel);
  }

  template <typename _Clock, typename _Duration>
  future_status wait_until(const chrono::time_point<_Clock, _Duration> &__abs) const
  {
    _State_base::_S_check(_M_state);
    return _M_state->wait_until(__abs);
  }

protected:
  // Wait for the state to be ready and rethrow any stored exception.
  __result_type _M_get_result() const
  {
    _State_base::_S_check(_M_state);
    _Result_base &__res = _M_state->wait();
    if (__res._M_error != exception_ptr())
      rethrow_exception(__res._M_error);
    return static_cast<__result_type>(__res);
  }

  void _M_swap(__basic_future &__that) throw()
  {
    _M_state.swap(__that._M_state);
  }

  // Construction of a future by promise::get_future().
  explicit __basic_future(const __state_type &__state) : _M_state(__state)
  {
    _State_base::_S_check(_M_state);
    _M_state->_M_set_retrieved_flag();
  }

  // C++98：future 拷贝构造/赋值用“共享状态 + 源清空”模拟移动（见 future）。
  __basic_future(const __basic_future &__that) throw() : _M_state(__that._M_state) { }

  void _M_clear_state() throw() { _M_state.reset(); }

  // Copy construction from a shared_future.
  explicit __basic_future(const shared_future<_Res> &) throw();

  // Move construction from a shared_future.
  explicit __basic_future(const tag<shared_future<_Res> > &) throw();

  // Move construction from a future.
  explicit __basic_future(const tag<future<_Res> > &) throw();

  __basic_future() throw() : _M_state() { }

  struct _Reset
  {
    explicit _Reset(__basic_future &__fut) throw() : _M_fut(__fut) { }
    ~_Reset() { _M_fut._M_state.reset(); }
    __basic_future &_M_fut;
  };
};

// ===========================================================================
// future / shared_future（值/引用/void 统一主模板 + get 形态 traits）
// ===========================================================================
namespace detail
{
// ---------------------------------------------------------------------------
// D11：future / shared_future 的 get() 三形态（值 / 引用 / void）返回语义。
//
// 原实现为 future<_Res&>、future<void>、shared_future<_Res&>、shared_future<void>
// 各写一份特化样板（构造/赋值/swap/get 基本重复）；这里把“与结果形态相关”
// 的唯一差异（get 的返回形态）收进 traits，公开类模板只保留一份实现：
//   * 公开 API/布局不变：future<_Res&>/future<void>/shared_future<_Res&>/
//     shared_future<void> 仍是同样的实例化类型，sizeof/offset 与特化版一致；
//   * __basic_future<_Res> 的状态管理（_M_state/_M_get_result/三形态的
//     _Result<_Res> 特化）本来就是公共的，本次把外层样板也并回主模板。
// ---------------------------------------------------------------------------
template <typename _Res>
struct _Future_get_result
{
  typedef _Res type;
  static type _M_get(__future_base::_Result<_Res> &__r) { return __r._M_value(); }
};

template <typename _Res>
struct _Future_get_result<_Res &>
{
  typedef _Res &type;
  static type _M_get(__future_base::_Result<_Res &> &__r) { return __r._M_get(); }
};

template <>
struct _Future_get_result<void>
{
  typedef void type;
  static void _M_get(__future_base::_Result<void> &__r) { (void) __r; }
};

template <typename _Res>
struct _Shared_future_get_result
{
  typedef const _Res &type;
  static type _M_get(__future_base::_Result<_Res> &__r) { return __r._M_value(); }
};

template <typename _Res>
struct _Shared_future_get_result<_Res &>
{
  typedef _Res &type;
  static type _M_get(__future_base::_Result<_Res &> &__r) { return __r._M_get(); }
};

template <>
struct _Shared_future_get_result<void>
{
  typedef void type;
  static void _M_get(__future_base::_Result<void> &__r) { (void) __r; }
};
} // namespace detail

// ===========================================================================
// future / shared_future（值/引用/void 统一主模板 + detail get traits）
// ===========================================================================
template <typename _Res>
class future : public __basic_future<_Res>
{
  friend class promise<_Res>;
  template <typename _Signature>
  friend class packaged_task;
  /* 这里曾有 libstdc++ 式 friend 声明
       template <typename _Fn, typename _TL>
       friend future<typename __async_result_of<_Fn, _TL>::type> async(
           launch, const _Fn &);
     它把 async 声明成**两个模板形参**（_Fn/_TL），而真正的
     async(launch, const _Fn&) 只有一个模板形参。C++98 没有可变参数模板，
     照抄 C++14 的 `template<typename _Fn, typename... _Args>` friend 只能退化成
     这个多余 _TL 的形态；两个形参的模板一旦遇到调用方写显式模板实参
     `async<_Fn, _A0>(...)`（本头 GCC<5 分支的默认策略转发），旧 GCC
     （4.4.7/4.8.5 实测）会把 _A0 当作 _TL 代入 friend 声明的返回类型
     `__async_result_of<_Fn,_TL>`，实例化出不存在的
     `__async_result_of_impl<_Fn, int>` → 硬编译错误（task-34 C1；矩阵
     centos6/centos7 gcc 共 16 组 BUILD-FAIL 实测）。
     本移植的 future 状态构造 `future(const __state_type&)` 是 public（见下），
     async 实现只需该公开构造，不需要友元，故删掉此声明（友元关系不是可观测
     行为）。 */

  typedef __basic_future<_Res> _Base_type;
  typedef typename _Base_type::__state_type __state_type;

public:
  explicit future(const __state_type &__state) : _Base_type(__state) { }

public:
  future() throw() : _Base_type() { }

  // GCC: future(future&&) noexcept
  future(const tag<future> &__uf) throw() : _Base_type(__uf) { }

  future &operator=(const tag<future> &__uf) throw()
  {
    future(cxx14::move(__uf.get())).swap(*this);
    return *this;
  }

  // GCC: future(const future&) = delete;
  // C++98：return-by-value 需要可访问拷贝构造；按 auto_ptr 风格“转移共享
  // 状态”（源自 C++11 future 的移动语义），文档化差异。
  future(const future &__uf) throw() : _Base_type(__uf)
  {
    const_cast<future &>(__uf)._M_clear_state();
  }

  future &operator=(const future &__uf) throw()
  {
    future __tmp(__uf);
    this->swap(__tmp);
    return *this;
  }

  typename detail::_Future_get_result<_Res>::type get()
  {
    typename _Base_type::_Reset __reset(*this);
    return detail::_Future_get_result<_Res>::_M_get(this->_M_get_result());
  }

  shared_future<_Res> share();

  void swap(future &__other) throw() { this->_M_swap(__other); }
};

template <typename _Res>
class shared_future : public __basic_future<_Res>
{
  typedef __basic_future<_Res> _Base_type;

public:
  shared_future() throw() : _Base_type() { }

  shared_future(const tag<future<_Res> > &__uf) throw() : _Base_type(__uf) { }

  // GCC: shared_future(const shared_future&) = default;
  shared_future(const shared_future &__sf) throw() : _Base_type(__sf) { }

  // GCC: shared_future(shared_future&&) noexcept
  shared_future(const tag<shared_future> &__sf) throw() : _Base_type(__sf) { }

  shared_future &operator=(const tag<shared_future> &__sf) throw()
  {
    shared_future __tmp(cxx14::move(__sf.get()));
    this->swap(__tmp);
    return *this;
  }

  // GCC: explicit shared_future(future<_Res>&&) noexcept
  typename detail::_Shared_future_get_result<_Res>::type get() const
  {
    return detail::_Shared_future_get_result<_Res>::_M_get(
        this->_M_get_result());
  }

  void swap(shared_future &__other) throw() { this->_M_swap(__other); }
};

// ===========================================================================
// promise（值/引用/void 三形态）
// ===========================================================================
namespace detail
{
template <typename _Res, typename _Ptr>
struct _Promise_value_setter
{
  _Ptr *_M_storage;
  const _Res *_M_value;
  _Ptr operator()() const
  {
    (*_M_storage)->_M_set(*_M_value);
    return cxx14::move(*_M_storage);  // GCC 原文 std::move(_M_promise->_M_storage)
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_ref_setter
{
  _Ptr *_M_storage;
  _Res *_M_value;
  _Ptr operator()() const
  {
    (*_M_storage)->_M_set(*_M_value);
    return cxx14::move(*_M_storage);  // GCC 原文 std::move(_M_promise->_M_storage)
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_tag_setter
{
  _Ptr *_M_storage;
  const tag<_Res> *_M_value;
  _Ptr operator()() const
  {
    (*_M_storage)->_M_set(*_M_value);
    return cxx14::move(*_M_storage);  // GCC 原文 std::move(_M_promise->_M_storage)
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_exception_setter
{
  _Ptr *_M_storage;
  const exception_ptr *_M_error;
  _Ptr operator()() const
  {
    (*_M_storage)->_M_error = *_M_error;
    return cxx14::move(*_M_storage);  // GCC 原文 std::move(_M_promise->_M_storage)
  }
};

template <typename _Res, typename _Ptr>
struct _Promise_void_setter
{
  _Ptr *_M_storage;
  _Ptr operator()() const { return cxx14::move(*_M_storage); }  // GCC 原文 std::move(_M_promise->_M_storage)
};
} // namespace detail

namespace detail
{
// ---------------------------------------------------------------------------
// D11：promise 三形态（值/引用/void）共用的“与结果形态无关”的状态管理。
//
// 无数据 CRTP 基类：共享状态（_M_future）与结果存储（_M_storage）仍由派生类
// 声明，公开类布局 / 标准布局特征 / sizeof 不变；三个 promise 特化只保留
// 形态相关部分（默认构造、tag 移动构造、析构转发、get_future、
// set_value/set_exception），其余检查/交换/tag 赋值/析构中断语义只有一份。
//
// 异常安全：与 GCC 原文一致——_M_check_state 在状态已失效时抛
// future_error(broken_promise)；_M_break_promise 只在析构路径调用且不抛。
// ---------------------------------------------------------------------------
template <typename _Derived, typename _State_ptr, typename _Storage_ptr>
class _Promise_ops
{
protected:
  _Derived &_M_self() throw() { return static_cast<_Derived &>(*this); }
  const _Derived &_M_self() const throw()
  { return static_cast<const _Derived &>(*this); }

  void _M_check_state() const
  { __future_base::_State_base::_S_check(_M_self()._M_future); }

  // GCC promise::~promise：共享状态还有其它持有者（future 尚未取走）时，
  // 把尚未就绪的结果标记为 broken_promise。由派生类析构函数转发调用
  // （此时派生类成员仍存活，不能放进基类析构）。
  void _M_break_promise() throw()
  {
    if (static_cast<bool>(_M_self()._M_future)
        && _M_self()._M_future.use_count() != 1)
      _M_self()._M_future->_M_break_promise(_M_self()._M_storage);
  }

public:
  _Derived &operator=(const tag<_Derived> &__rhs) throw()
  {
    _Derived __tmp(cxx14::move(__rhs.get()));
    _M_self().swap(__tmp);
    return _M_self();
  }

  void swap(_Derived &__rhs) throw()
  {
    _M_self()._M_future.swap(__rhs._M_future);
    _M_self()._M_storage.swap(__rhs._M_storage);
  }
};
} // namespace detail

template <typename _Res>
class promise
    : public detail::_Promise_ops<promise<_Res>,
          shared_ptr<__future_base::_State_base>,
          shared_ptr<__future_base::_Result<_Res> > >
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<_Res> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;
  typedef detail::_Promise_ops<promise, shared_ptr<_State>, _Ptr_type> _Ops;
  template <typename, typename, typename>
  friend class detail::_Promise_ops;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~promise()
  { this->_M_break_promise(); }

  future<_Res> get_future() { return future<_Res>(_M_future); }

  void set_value(const _Res &__r)
  {
    this->_M_check_state();
    detail::_Promise_value_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_value(const tag<_Res> &__r)
  {
    this->_M_check_state();
    detail::_Promise_tag_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    this->_M_check_state();
    detail::_Promise_exception_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

};

template <typename _Res>
inline void swap(promise<_Res> &__x, promise<_Res> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res>
class promise<_Res &>
    : public detail::_Promise_ops<promise<_Res &>,
          shared_ptr<__future_base::_State_base>,
          shared_ptr<__future_base::_Result<_Res &> > >
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<_Res &> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;
  typedef detail::_Promise_ops<promise, shared_ptr<_State>, _Ptr_type> _Ops;
  template <typename, typename, typename>
  friend class detail::_Promise_ops;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);

public:
  using _Ops::operator=;

  ~promise()
  { this->_M_break_promise(); }

  future<_Res &> get_future() { return future<_Res &>(_M_future); }

  void set_value(_Res &__r)
  {
    this->_M_check_state();
    detail::_Promise_ref_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_value = &__r;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    this->_M_check_state();
    detail::_Promise_exception_setter<_Res, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

};

template <typename _Res>
inline void swap(promise<_Res &> &__x, promise<_Res &> &__y) throw()
{
  __x.swap(__y);
}

template <>
class promise<void>
    : public detail::_Promise_ops<promise<void>,
          shared_ptr<__future_base::_State_base>,
          shared_ptr<__future_base::_Result<void> > >
{
  typedef __future_base::_State_base _State;
  typedef __future_base::_Result<void> _Res_type;
  typedef shared_ptr<_Res_type> _Ptr_type;
  typedef detail::_Promise_ops<promise, shared_ptr<_State>, _Ptr_type> _Ops;
  template <typename, typename, typename>
  friend class detail::_Promise_ops;

  shared_ptr<_State> _M_future;
  _Ptr_type _M_storage;

public:
  promise() : _M_future(new _State()), _M_storage(new _Res_type()) { }

  promise(const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);

public:
  using _Ops::operator=;

  ~promise()
  { this->_M_break_promise(); }

  future<void> get_future() { return future<void>(_M_future); }

  void set_value()
  {
    this->_M_check_state();
    detail::_Promise_void_setter<void, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    _M_future->_M_set_result(__set);
  }

  void set_exception(exception_ptr __p)
  {
    this->_M_check_state();
    detail::_Promise_exception_setter<void, _Ptr_type> __set;
    __set._M_storage = &_M_storage;
    __set._M_error = &__p;
    _M_future->_M_set_result(__set);
  }

};

inline void swap(promise<void> &__x, promise<void> &__y) throw()
{
  __x.swap(__y);
}

// ===========================================================================
// GCC 6.4 <future> L1473-1588：packaged_task（0~8 元定长）
// ===========================================================================

namespace detail
{
// ---------------------------------------------------------------------------
// D11：packaged_task 的“与结果类型/调用元数无关”的状态管理（0~8 元签名共用）。
//
// 无数据 CRTP 基类：shared_ptr 状态仍在派生类中声明，公开类布局 / 标准布局
// 特征 / sizeof 不变；派生类只保留 typedef、默认/可调用/tag 移动构造、
// 析构转发与 operator()(args) 执行，其余（tag 赋值、swap、valid、get_future、
// reset、析构中断）只有一份实现。
//
// 异常安全与 GCC 原文一致：_M_check 在状态失效时抛 future_error；
// 析构中断只在析构路径调用且不抛；reset 先取旧状态（临时对象析构时按
// use_count 决定是否中断），保持原实现的两阶段顺序。
// ---------------------------------------------------------------------------
template <typename _Derived, typename _Res, typename _Task_state_base>
class _Packaged_task_ops
{
protected:
  _Derived &_M_self() throw() { return static_cast<_Derived &>(*this); }
  const _Derived &_M_self() const throw()
  { return static_cast<const _Derived &>(*this); }

  void _M_check() const
  { __future_base::_State_base::_S_check(_M_self()._M_state); }

  // 析构语义：还有其它持有者（future 尚未取走）时标记 broken_promise。
  // 由派生类析构函数转发调用（派生成员此时仍存活）。
  void _M_break_promise() throw()
  {
    if (static_cast<bool>(_M_self()._M_state)
        && _M_self()._M_state.use_count() != 1)
      _M_self()._M_state->_M_break_promise(_M_self()._M_state->_M_result);
  }

public:
  _Derived &operator=(const tag<_Derived> &__t) throw()
  {
    _Derived __tmp(cxx14::move(__t.get()));
    _M_self().swap(__tmp);
    return _M_self();
  }

  void swap(_Derived &__t) throw()
  { _M_self()._M_state.swap(__t._M_state); }

  bool valid() const throw() { return static_cast<bool>(_M_self()._M_state); }

  future<_Res> get_future()
  {
    _M_check();
    return future<_Res>(
        shared_ptr<__future_base::_State_base>(_M_self()._M_state));
  }

  void reset()
  {
    _M_check();
    _Derived __tmp;
    __tmp._M_state = _M_self()._M_state;
    _M_self()._M_state = _M_self()._M_state->_M_reset();
  }
};
} // namespace detail

// ===========================================================================
// GCC 6.4 <future> L1473-1588：packaged_task（0~8 元定长，状态管理见
// detail::_Packaged_task_ops；公开 API/布局不变）
// ===========================================================================

template <typename _Res>
class packaged_task<_Res()>
    : public detail::_Packaged_task_ops<packaged_task<_Res()>, _Res,
          __future_base::_Task_state_base<_Res()> >
{
  typedef __future_base::_Task_state_base<_Res()> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res()>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res()>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()()
  {
    this->_M_check();
    _M_state->_M_run();
  }
};

template <typename _Res>
inline void swap(packaged_task<_Res()> &__x,
               packaged_task<_Res()> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0>
class packaged_task<_Res(_A0)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0)>, _Res,
          __future_base::_Task_state_base<_Res(_A0)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0)>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0)
  {
    this->_M_check();
    _M_state->_M_run(__a0);
  }
};

template <typename _Res, typename _A0>
inline void swap(packaged_task<_Res(_A0)> &__x,
               packaged_task<_Res(_A0)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1>
class packaged_task<_Res(_A0, _A1)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1)>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1);
  }
};

template <typename _Res, typename _A0, typename _A1>
inline void swap(packaged_task<_Res(_A0, _A1)> &__x,
               packaged_task<_Res(_A0, _A1)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2>
class packaged_task<_Res(_A0, _A1, _A2)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2)>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2>
inline void swap(packaged_task<_Res(_A0, _A1, _A2)> &__x,
               packaged_task<_Res(_A0, _A1, _A2)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class packaged_task<_Res(_A0, _A1, _A2, _A3)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3)>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4)>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5, __a6);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> &__y) throw()
{
  __x.swap(__y);
}

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public detail::_Packaged_task_ops<packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>, _Res,
          __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> >
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> _Task_state_base;
  typedef detail::_Packaged_task_ops<packaged_task, _Res, _Task_state_base> _Ops;
  template <typename> friend class future;
  template <typename, typename, typename>
  friend class detail::_Packaged_task_ops;

  shared_ptr<_Task_state_base> _M_state;

public:
  packaged_task() throw() : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn))
  {
  }

  // A-R4-COMPOSITE-002：tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn))
  {
  }

  // GCC: packaged_task(packaged_task&&) noexcept
  packaged_task(const tag<packaged_task> &__t) throw()
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);

public:
  // 基类的 tag 赋值会被隐式拷贝赋值遮蔽，显式引入（公开 API 不变）。
  using _Ops::operator=;

  ~packaged_task()
  { this->_M_break_promise(); }

  void operator()(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7)
  {
    this->_M_check();
    _M_state->_M_run(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
inline void swap(packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> &__x,
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> &__y) throw()
{
  __x.swap(__y);
}


// ===========================================================================
// __basic_future 的跨类型构造（GCC L990-1030）
// ===========================================================================
template <typename _Res>
__basic_future<_Res>::__basic_future(const shared_future<_Res> &__sf) throw()
    : _M_state(__sf._M_state)
{
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const tag<shared_future<_Res> > &__sf) throw()
    : _M_state(cxx14::move(__sf.get()._M_state))
{
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const tag<future<_Res> > &__uf) throw()
    : _M_state(cxx14::move(__uf.get()._M_state))
{
}

template <typename _Res>
shared_future<_Res> future<_Res>::share()
{
  return shared_future<_Res>(cxx14::move(*this));
}

template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch::_enum __policy, const _Fn &__fn)
{
  return async(launch(__policy), __fn);
}

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0)
{
  return async(launch(__policy), __fn, __a0);
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1)
{
  return async(launch(__policy), __fn, __a0, __a1);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch::_enum __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  return async(launch(__policy), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

// ===========================================================================
// GCC 6.4 <future> L1706-1760：async（0~8 元定长）
// ===========================================================================

template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch __policy, const _Fn &__fn)
{
  typedef typename __async_result_of<_Fn, null_type >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, null_type > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

template <typename _Fn>
future<typename __async_result_or_void<_Fn, null_type >::type>
async(const _Fn &__fn, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn);
}

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, null_type > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, null_type > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn, __a0);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn, __a0);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 5000
template <typename _Fn, typename _A0>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, null_type > >::type> >::type
async(const _Fn &__fn, const _A0 &__a0)
{
  return async(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0);
}
#else
template <typename _Fn, typename _A0>
future<typename __async_res_2<_Fn, _A0>::type>
async(const _Fn &__fn, const _A0 &__a0, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0);
}
#endif

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, null_type > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn, __a0, __a1);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn, __a0, __a1);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn, __a0, __a1, __a2);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  typedef typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type __res_type;
  typedef detail::_Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __bound_type;
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
	  __state = __future_base::_S_make_async_state(__bound_fn);
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    {
      __bound_type __bound_fn(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
      __state = __future_base::_S_make_deferred_state(__bound_fn);
    }
  return future<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}



// ===========================================================================
// A-R4-COMPOSITE-003：async 的 tag<_Fn> 载体重载（0~8 元，move-only 任务体）
//
// C++14 std::async 对 F 的要求是 MoveConstructible；C++98 用 cxx14 移动协议
// （F(const cxx14::tag<F>&)）表达移动。原 async 全族只有 const _Fn& 入口，
// cxx14::move(move_only_f)（tag 载体）无匹配重载。本块补齐：
//   * async(launch, tag<_Fn>, args...)          0~8 元
//   * async(tag<_Fn>, args...)                  0~8 元（默认策略）
// tag 就地移动进共享状态携带的绑定对象（_Bind_simple 的 tag 构造），不拷贝。
//
// 实现复用：策略判定 + 「先 async、线程创建失败按策略回退 deferred」只有一份
// （detail::__async_run）；detail::_Async_tag_maker 按元数持有 tag 与实参引用，
// 每次创建状态就地移动构造任务体（与 GCC 6.4 async 为两个分支各构造一次绑定
// 对象同口径，不影响 move-only 可调用体）。
// ===========================================================================
namespace detail
{

// 策略判定 + 状态创建（tag 版本的唯一实现；_Maker 提供两个状态工厂）。
template <typename _Res, typename _Maker>
future<_Res>
__async_run(launch __policy, const _Maker &__maker)
{
  shared_ptr<__future_base::_State_base> __state;
  if ((static_cast<int>(__policy._M_e) & static_cast<int>(launch::async)) == static_cast<int>(launch::async))
    {
      try
	{
	  __state = __maker._M_make_async();
	}
      catch (const system_error &__e)
	{
	  if (__e.code() != errc::resource_unavailable_try_again
	      || (static_cast<int>(__policy._M_e) & static_cast<int>(launch::deferred)) != static_cast<int>(launch::deferred))
	    throw;
	}
    }
  if (!__state)
    __state = __maker._M_make_deferred();
  return future<_Res>(__state);
}

// 0~8 元 tag 载体工厂：就地构造 _Bound_call（tag 移动 callable），再交给
// _Async_state_impl / _Deferred_state 的 tag 构造，不经过绑定对象的拷贝。
template <typename _Fn, typename _Term = null_type>
struct _Async_tag_maker;

// 调用元数 = 0
template <typename _Fn>
struct _Async_tag_maker<_Fn, null_type >
{
  const cxx14::tag<_Fn> &_M_fn;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn)
      : _M_fn(__fn) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, null_type> __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, null_type> __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn));
  }
};

// 调用元数 = 1
template <typename _Fn, typename _A0>
struct _Async_tag_maker<_Fn, typelist<_A0, null_type > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0)
      : _M_fn(__fn), _M_a0(__a0) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, null_type > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, null_type > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0));
  }
};

// 调用元数 = 2
template <typename _Fn, typename _A0, typename _A1>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, null_type > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, null_type > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, null_type > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1));
  }
};

// 调用元数 = 3
template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2));
  }
};

// 调用元数 = 4
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3));
  }
};

// 调用元数 = 5
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;
  const _A4 &_M_a4;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4));
  }
};

// 调用元数 = 6
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;
  const _A4 &_M_a4;
  const _A5 &_M_a5;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5));
  }
};

// 调用元数 = 7
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;
  const _A4 &_M_a4;
  const _A5 &_M_a5;
  const _A6 &_M_a6;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6));
  }
};

// 调用元数 = 8
template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >
{
  const cxx14::tag<_Fn> &_M_fn;
  const _A0 &_M_a0;
  const _A1 &_M_a1;
  const _A2 &_M_a2;
  const _A3 &_M_a3;
  const _A4 &_M_a4;
  const _A5 &_M_a5;
  const _A6 &_M_a6;
  const _A7 &_M_a7;

  explicit _Async_tag_maker(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
      : _M_fn(__fn), _M_a0(__a0), _M_a1(__a1), _M_a2(__a2), _M_a3(__a3), _M_a4(__a4), _M_a5(__a5), _M_a6(__a6), _M_a7(__a7) { }

  shared_ptr<__future_base::_State_base> _M_make_async() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Async_state_impl<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7));
  }

  shared_ptr<__future_base::_State_base> _M_make_deferred() const
  {
    typedef _Bind_simple<typename decay<_Fn>::type, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > > __bound_type;
    typedef typename __bound_type::result_type __res_type;
    return shared_ptr<__future_base::_State_base>(
        new __future_base::_Deferred_state<__bound_type, __res_type>(_M_fn, _M_a0, _M_a1, _M_a2, _M_a3, _M_a4, _M_a5, _M_a6, _M_a7));
  }
};

} // namespace detail
// async(launch, tag<_Fn>, args...)：显式策略的 move-only 任务体
template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn)
{
  return detail::__async_run<typename __async_result_of<_Fn, null_type >::type>(
      __policy, detail::_Async_tag_maker<_Fn, null_type >(__fn));
}

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, null_type > >(__fn, __a0));
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, null_type > > >(__fn, __a0, __a1));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >(__fn, __a0, __a1, __a2));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >(__fn, __a0, __a1, __a2, __a3));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >(__fn, __a0, __a1, __a2, __a3, __a4));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >(__fn, __a0, __a1, __a2, __a3, __a4, __a5));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6));
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(launch __policy, const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
{
  return detail::__async_run<typename __async_result_of<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>(
      __policy, detail::_Async_tag_maker<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
}

// async(tag<_Fn>, args...)：默认策略的 move-only 任务体
template <typename _Fn>
future<typename __async_result_or_void<_Fn, null_type >::type>
async(const cxx14::tag<_Fn> &__fn,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn);
}

#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 5000
// 旧 GCC 在返回类型的嵌套 typelist 上沿用非 tag 版本同款写法
// （enable_if 返回类型）；现代分支与非 tag arity>=2 一致。
template <typename _Fn, typename _A0>
typename enable_if<!__is_launch_policy<typename decay<_Fn>::type>::value,
    future<typename __async_result_or_void<_Fn, typelist<_A0, null_type > >::type> >::type
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0)
#else
template <typename _Fn, typename _A0>
future<typename __async_res_2<_Fn, _A0>::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0,
      typename __async_enable_policy_less<_Fn>::type * = 0)
#endif
{
  return async<_Fn, _A0>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0);
}

template <typename _Fn, typename _A0, typename _A1>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, null_type > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(const cxx14::tag<_Fn> &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

// ===========================================================================
// 辅助：future_error 抛出（GCC bits/functexcept.h __throw_future_error）
// ===========================================================================
inline void __throw_future_error(int __err)
{
  throw future_error(error_code(__err, future_category()));
}

} // namespace cxx14

#endif // _CXX14_CONCURRENCY_FUTURE_HPP
