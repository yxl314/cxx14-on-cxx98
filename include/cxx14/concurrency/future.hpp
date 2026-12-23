#ifndef CXX14_CONCURRENCY_FUTURE_HPP
#define CXX14_CONCURRENCY_FUTURE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <future>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2009-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//
//

// cxx14/concurrency/future.hpp —— future / shared_future / promise /
// packaged_task / async（GCC 6.4 <future> 的 C++14 分支改造）。
//
// C++98 词汇替换：变参模板/完美转发 -> 0~8 元定长重载 + cxx14::tag/rvalue/
// move/fwd；noexcept/constexpr/=delete/using/auto/decltype -> C++98 写法；
// std::thread 变参构造 -> cxx14::thread 定长重载；*_at_thread_exit 系列属
// C 类（C++98 无线程退出钩子），整体不提供；initializer_list/C++17 扩展不
// 实现；move-only 可调用体经 tag<_Fn> 构造就地移动，不拷贝（**类函数对象
// 仍要求 result_type**，C++98 result_of 弱结果类型 B 边界）。
//
// 共享状态：shared_ptr<_State_baseV2> + CXX14_ATOMIC_FUTEX_UNSIGNED + atomic_flag
// + once_flag；promise/packaged_task 三形态与 0~8 元签名共用 detail 的
// _Promise_ops/_Packaged_task_ops（公开 API、sizeof/alignof 与异常语义不变）。
//
// B 边界：线程创建经 cxx14::thread（pthread 后端）；等待经 detail/atomic/
// atomic_futex.hpp（futex / pthread cond / 忙等三级退化，见该头注释）；本文件
// 不直接写平台 API。CXX14_GTHREAD_SINGLE 单线程退化档必须可编译（线程创建
// 失败抛 system_error，不伪造后台执行）；wait_until 接受任意时钟，内部换算成
// 相对纳秒交给 atomic_futex（绝对接口是 CLOCK_REALTIME 纳秒），**不要求
// steady_clock 存在**；exception_ptr 依赖 Itanium/MSVC EH ABI，不可用时本头
// 直接 #error（C 类，诚实不提供）。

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
// promise/packaged_task 的 allocator-aware 构造：allocator_arg/uses_allocator/
// allocator_traits 的模块私有转发点（跨模块 detail 依赖集中处）。
#include <cxx14/concurrency/detail/allocator_include.hpp>
/* R18：MSVC /W4 的「模板实例化点 / 异常规范」专有告警面（C4702 不可达
 * 代码、C4244 同型转换、C4121 联合体成员对齐、C4290 忽略异常规范）。
 * 这些站点在 GCC/Clang 下无对应告警，且是 MSVC 的模板实例化产物而非库代码
 * 缺陷；按「库头不产生 MSVC 告警」边界，在本头作用域内定点关闭后恢复
 * （宏在非 MSVC 展开为空，公共头不含平台分支）。 */
CXX14_DIAGNOSTIC_PUSH_MSVC()
CXX14_DIAGNOSTIC_IGNORE_MSVC(4702)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4244)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4121)
CXX14_DIAGNOSTIC_IGNORE_MSVC(4290)

// future/promise/async 的异常传播以 exception_ptr 为载体（set_exception /
// current_exception / make_exception_ptr / rethrow_exception）。exception_ptr
// 建立在 Itanium C++ ABI 的 __cxa_* 运行库上（见
// docs/cxx14差分-02-STL.md）；非 Itanium ABI 平台
// （CXX14_HAS_ITANIUM_EH == 0）不提供该设施，故 future 模块不可用。
#if !CXX14_HAS_ITANIUM_EH && !CXX14_HAS_MSVC_EH
# error "cxx14/concurrency/future 依赖异常 ABI（exception_ptr）；当前平台无可用的 Itanium/MSVC EH ABI，future 不可用（error 模块仍可用，见 docs/cxx14差分-02-STL.md）"
#endif

namespace cxx14
{

struct future_errc
{
  enum _enum
  {
    future_already_retrieved = 1,
    promise_already_satisfied,
    no_state,
    broken_promise
  };

  // 值初始化口径与 GCC 6.4 `enum class future_errc` 同形：`future_errc()`、
  // `future_errc{}` 与默认初始化均得到值 0，而不是首枚举值（=1）。C++98 无
  // scoped enum，用 struct+enum 模拟时不能用「默认实参 = 首枚举值」代替值
  // 初始化；这里显式给出零值默认构造，带值构造只接受 _enum（不隐式收 int）。
  CXX14_DETAIL_CONSTEXPR future_errc() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR future_errc(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

  _enum _M_e;
};

template <>
struct is_error_code_enum<future_errc> : public true_type
{
};

// future_errc 是「struct + 未命名 enum」模拟的 scoped enum（C++98 无
// enum class），枚举值 `future_errc::xxx` 的实际类型是 **future_errc::_enum**。
// error_code 的模板枚举构造/赋值按 `is_error_code_enum<_ErrorCodeEnum>` 做
// SFINAE，只认可包装 struct 时 `error_code ec = future_errc::x;` /
// `ec == future_errc::x`（C++14 标准惯用写法）不可编译（HUNT-R1-C5-01）。
// 与 error 模块对 `errc` 的约定一致（is_error_condition_enum<errc::_enum>），
// 枚举值类型本身必须被 trait 认可。
template <>
struct is_error_code_enum<future_errc::_enum> : public true_type
{
};

const error_category &future_category() CXX14_DETAIL_NOEXCEPT;

namespace __future_category_detail
{
class __future_category : public cxx14::error_category
{
public:
  __future_category() CXX14_DETAIL_NOEXCEPT { }

  virtual const char *name() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE { return "future"; }

  virtual ::std::string message(int __i) const CXX14_DETAIL_OVERRIDE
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

inline const error_category &future_category() CXX14_DETAIL_NOEXCEPT
{
  static __future_category_detail::__future_category __cat;
  return __cat;
}

inline error_code make_error_code(future_errc __errc) CXX14_DETAIL_NOEXCEPT
{
  return error_code(static_cast<int>(__errc._M_e), future_category());
}

inline error_condition make_error_condition(future_errc __errc) CXX14_DETAIL_NOEXCEPT
{
  return error_condition(static_cast<int>(__errc._M_e), future_category());
}

class future_error : public ::std::logic_error
{
  error_code _M_code;

public:
  explicit future_error(error_code __ec)
      : ::std::logic_error("std::future_error: " + __ec.message()), _M_code(__ec)
  {
  }

  virtual ~future_error() CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE { }

  virtual const char *what() const CXX14_DETAIL_NOEXCEPT CXX14_DETAIL_OVERRIDE
  {
    return ::std::logic_error::what();
  }

  const error_code &code() const CXX14_DETAIL_NOEXCEPT { return _M_code; }
};

struct launch
{
  enum _enum
  {
    async = 1,
    deferred = 2,
    any = 3,
    // 值域补位：C++98 无 scoped enum（C++14 enum class launch 的底层类型是
    // int，可容纳 ~ 的负结果）。未命名 enum 无底层类型时值域由枚举值的最小
    // 位宽决定（{1,2,3} 的值域是 [0,3]），~async= -2 等越界值在常量求值时
    // 是 UB（clang 拒绝）。补一个负值成员把值域扩到 [-4,3]，使 `~` 的四个
    // 重载在 C++14 常量表达式中可用；语义为 int 按位取反（`~async=-2`，
    // 以本地 GCC 6.4 参考源码 future:151-152 为统一基准；测试锁 GCC 6.4
    // 常量 -2/-3/-4，不把宿主 ::std 的底层表示/掩码行为当基准）。
    _all_bits = -1
  };

  // 值初始化口径同 GCC 6.4 `enum class launch`：`launch()`/`launch{}`/默认初始
  // 化均为值 0（不是 async=1）；带值构造只接受 _enum（不隐式收 int）。
  CXX14_DETAIL_CONSTEXPR launch() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR launch(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

  _enum _M_e;
};

inline CXX14_DETAIL_CONSTEXPR launch operator&(launch __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) &
                                           static_cast<int>(__y._M_e)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator|(launch __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) |
                                           static_cast<int>(__y._M_e)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator^(launch __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e) ^
                                           static_cast<int>(__y._M_e)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator~(launch __x) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(~static_cast<int>(__x._M_e)));
}

inline launch &operator&=(launch &__x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return __x = __x & __y;
}

inline launch &operator|=(launch &__x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return __x = __x | __y;
}

inline launch &operator^=(launch &__x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return __x = __x ^ __y;
}

// C++98：launch::async 等是 struct 内未命名 enum 值，与内建 int 运算会二义；
// 追加 _enum 参与的定长重载，保住 `launch::async | launch::deferred` 拼写。
inline CXX14_DETAIL_CONSTEXPR launch operator&(launch __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e)
                                           & static_cast<int>(__y)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator|(launch __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x._M_e)
                                           | static_cast<int>(__y)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator&(launch::_enum __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x)
                                           & static_cast<int>(__y)));
}

inline CXX14_DETAIL_CONSTEXPR launch operator|(launch::_enum __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(static_cast<launch::_enum>(static_cast<int>(__x)
                                           | static_cast<int>(__y)));
}

/* 1.1.4（explicit / 隐式转换轮）：补齐 launch 位运算的枚举实参重载。
 * C++14 中 std::launch 是枚举类型，`launch::async ^ launch::deferred`、
 * `~launch::async`、`launch::async & launch(...)`、`const launch` 与枚举值
 * 混用等拼写均合法；此前缺少 `^` 的 (launch,_enum)/(_enum,launch)/(_enum,_enum)、
 * `&`/`|` 的 (_enum,launch) 与 `~(_enum)` 重载，这些拼写会因“用户定义运算 vs
 * 内建 int 位运算”二义或无匹配而编译失败（1.1.1 已登记，本轮修复）。
 * 实现复用既有 (launch,launch)/(launch) 重载，避免重复位运算逻辑。 */
inline CXX14_DETAIL_CONSTEXPR launch operator&(launch::_enum __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(__x) & __y;
}

inline CXX14_DETAIL_CONSTEXPR launch operator|(launch::_enum __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(__x) | __y;
}

inline CXX14_DETAIL_CONSTEXPR launch operator^(launch __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return __x ^ launch(__y);
}

inline CXX14_DETAIL_CONSTEXPR launch operator^(launch::_enum __x, launch __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(__x) ^ __y;
}

inline CXX14_DETAIL_CONSTEXPR launch operator^(launch::_enum __x, launch::_enum __y) CXX14_DETAIL_NOEXCEPT
{
  return launch(__x) ^ launch(__y);
}

inline CXX14_DETAIL_CONSTEXPR launch operator~(launch::_enum __x) CXX14_DETAIL_NOEXCEPT
{
  return ~launch(__x);
}

struct future_status
{
  enum _enum
  {
    ready,
    timeout,
    deferred
  };

  // 值初始化口径同 GCC 6.4 `enum class future_status`：`future_status()`/
  // `future_status{}`/默认初始化均为值 0（ready）；带值构造只接受 _enum。
  CXX14_DETAIL_CONSTEXPR future_status() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR future_status(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  CXX14_DETAIL_CONSTEXPR operator _enum() const CXX14_DETAIL_NOEXCEPT { return _M_e; }

  _enum _M_e;
};

namespace detail
{

#if CXX14_COMPILER_GNU_BEFORE_5000
/* GCC 4.4 对“带默认 bool 的偏特化基类 + 嵌套 typelist”会误实例化
   __async_result_of<_Fn, int>；这里用「显式 bool 实参的辅助模板」条件给出
   type：弱结果类型缺省时 __async_result_base 没有 type，async 重载决议里的
   tag 候选可被干净 SFINAE 丢弃，旧编译器不再在返回类型替换阶段硬错。 */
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
          ::cxx14::functional_contract::_Weak_has<typename decay<_Fn>::type>::value,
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
   （会把 _TL 误算成 int）；抽成类模板后签名只出现一层模板实参。该类模板
   也必须对“无弱结果类型”的实参保持 SFINAE 友好（async 重载决议中作为候选
   被实例化的 tag 载体即属此类），故用 bool 分发的辅助基类条件给出 type。 */
template <typename _Fn, typename _A0,
          bool = ::cxx14::functional_contract::_Weak_has<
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

template <typename _Res>
class future;

template <typename _Res>
class shared_future;

template <typename _Signature>
class packaged_task;

template <typename _Res>
class promise;

template <typename _Fn>
future<typename __async_result_of<_Fn, null_type >::type>
async(launch __policy, const _Fn &__fn);

template <typename _Fn>
future<typename __async_result_or_void<_Fn, null_type >::type>
async(const _Fn &__fn, typename __async_enable_policy_less<_Fn>::type * = 0);

template <typename _Fn, typename _A0>
future<typename __async_result_of<_Fn, typelist<_A0, null_type > >::type>
async(launch __policy, const _Fn &__fn, const _A0 &__a0);

#if CXX14_COMPILER_GNU_BEFORE_5000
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

// 1.1.8 标准属性审查（A 类）：私有异常助手是「抛 future_error」的唯一入口，
// 不返回（GCC 6.4：bits/functexcept.h:101 的 __throw_future_error 带
// __attribute__((__noreturn__))；本库 error 模块的 __throw_system_error 同形）。
// C++14 档 CXX14_NORETURN 映射为标准 [[noreturn]]（放声明说明符前缀）。
CXX14_NORETURN inline void __throw_future_error(int __err);

struct __future_base
{
  struct _Result_base
  {
    exception_ptr _M_error;

    _Result_base() { }

    // _M_destroy() allows derived classes to control deallocation.
    // C++98 用 shared_ptr 管理结果对象，故 _M_destroy 保留为虚函数占位。
    virtual void _M_destroy() = 0;

    virtual ~_Result_base() { }
  };

  template <typename _Res>
  struct _Result : _Result_base
  {
  private:
    // 1.1.8 对齐审查（B 类：对齐存储）：结果存储改走库内 aligned_buffer
    // （底层为规范 aligned_storage<sizeof(_Res), alignof(_Res)>），与 GCC 6.4
    // 的 __gnu_cxx::__aligned_buffer（future:221）同形；smart_ptr 的
    // allocate_shared 控制块早已用同一 aligned_buffer 存放用户对象。
    // 原手写 union { char[sizeof]; long double; void*; } 的对齐上限只有
    // max(alignof(long double), alignof(void*))：i386 上仅 4，对 alignas(16)
    // 的基本对齐结果类型会静默错位；allocator-aware 路径下 over-aligned 结果
    // 类型也无法跟随对齐分配器（GCC 6.4 两处均正确）。对齐 > 256 时由
    // aligned_storage 主模板在实例化时编译期诚实拒绝（不静默错位）。
    ::cxx14::detail::aligned_buffer<_Res> _M_storage;
    bool _M_initialized;

  public:
    typedef _Res result_type;

    _Result() : _M_initialized(false) { }

    ~_Result() CXX14_DETAIL_OVERRIDE
    {
      if (_M_initialized)
	_M_value().~_Res();
    }

    // Return lvalue, future will add const or rvalue-reference.
    _Res &_M_value() CXX14_DETAIL_NOEXCEPT
    {
      return *_M_storage._M_ptr();
    }

    const _Res &_M_value() const CXX14_DETAIL_NOEXCEPT
    {
      return *_M_storage._M_ptr();
    }

    void _M_set(const _Res &__res)
    {
      ::new (_M_storage._M_addr()) _Res(__res);
      _M_initialized = true;
    }

    void _M_set(const tag<_Res> &__res)
    {
      ::new (_M_storage._M_addr())
	  _Res(cxx14::move_if_noexcept(__res.get()));
      _M_initialized = true;
    }

  private:
    void _M_destroy() CXX14_DETAIL_OVERRIDE { }
  };

  typedef shared_ptr<_Result_base> _Ptr_type;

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
    _State_baseV2() CXX14_DETAIL_NOEXCEPT
	: _M_result(), _M_status(__not_ready), _M_retrieved(), _M_once()
    {
      _M_retrieved.clear();
    }

    virtual ~_State_baseV2() { }

    _Result_base &wait()
    {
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
      // 相对时长经胶水饱和为纳秒：极值入参（nanoseconds::max()、数百万小时）
      // 不会在 duration_cast 内先乘后除时 int64 溢出；非正量折成 0（立即超时）。
      const __cxx14_futex_ll __rel_ns = static_cast<__cxx14_futex_ll>(
	  detail::concurrency::native_backend::to_backend_rel_ns(__rel).count());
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
      // C++98 适配：把任意时钟的绝对时间转成相对纳秒（atomic_futex 的绝对接口
      // 是 CLOCK_REALTIME 纳秒；跨时钟用相对量最稳）。换算经胶水饱和：极值
      // time_point（time_point::max()/min()）不会在相减/换算处 int64 溢出。
      const __cxx14_futex_ll __left_ns = static_cast<__cxx14_futex_ll>(
	  detail::concurrency::native_backend::
	    to_backend_rel_ns_until(__abs).count());
      if (_M_status._M_load_when_equal_for(__ready, __left_ns))
	{
	  _M_complete_async();
	  return future_status::ready;
	}
      return future_status::timeout;
    }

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

    void _M_break_promise(_Ptr_type __res)
    {
      if (static_cast<bool>(__res))
	{
	  error_code __ec(make_error_code(future_errc::broken_promise));
	  __res->_M_error = ::cxx14::make_exception_ptr(future_error(__ec));
	  _M_result.swap(__res);
	  _M_status._M_store_notify_all(__ready);
	}
    }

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

    virtual void _M_complete_async() { }

    virtual bool _M_is_deferred_future() const { return false; }
  };

  typedef _State_baseV2 _State_base;

public:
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

  template <typename _Signature>
  class _Task_state_base;

  template <typename _Fn, typename _Alloc, typename _Signature>
  class _Task_state;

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

// 1.1.8 对齐审查（B 类：over-aligned 结果存储的 allocator 路径）：
// packaged_task::reset() 重建共享状态与结果对象时必须沿用原分配器——否则
// over-aligned 结果（对齐 > max_align_t，如 alignas(64)）在 C++14 下经默认
// new 既不满足标准对齐要求，又会在严格档触发 -Waligned-new 实例化错误。
// 与 GCC 6.4 _Task_state::_M_reset()（__create_task_state 传入
// static_cast<_Alloc&>(_M_impl)）同义。_Alloc=void 的非 allocator 路径用空
// 载体，保持默认 new 与既有语义不变。
namespace detail
{
template <typename _Fn, typename _Alloc>
struct _Task_state_reset
{
  _Alloc _M_alloc;

  explicit _Task_state_reset(const _Alloc &__a) : _M_alloc(__a) { }

  template <typename _State, typename _Base>
  shared_ptr<_Base> _M_make(const cxx14::tag<_Fn> &__t) const
  {
    return cxx14::allocate_shared<_State>(_M_alloc, allocator_arg, _M_alloc, __t);
  }

  template <typename _State, typename _Base>
  shared_ptr<_Base> _M_make(const _Fn &__fn) const
  {
    return cxx14::allocate_shared<_State>(_M_alloc, allocator_arg, _M_alloc, __fn);
  }
};

template <typename _Fn>
struct _Task_state_reset<_Fn, void>
{
  template <typename _State, typename _Base>
  shared_ptr<_Base> _M_make(const cxx14::tag<_Fn> &__t) const
  {
    return shared_ptr<_Base>(new _State(__t));
  }

  template <typename _State, typename _Base>
  shared_ptr<_Base> _M_make(const _Fn &__fn) const
  {
    return shared_ptr<_Base>(new _State(__fn));
  }
};
} // namespace detail

// GCC: __future_base::_Result 的引用/void 特化（C++98 不能在类内显式特化，
// 故与 GCC 一样放命名空间作用域定义）。
template <typename _Res>
struct __future_base::_Result<_Res &> : __future_base::_Result_base
{
  typedef _Res &result_type;

  _Result() CXX14_DETAIL_NOEXCEPT : _M_value_ptr() { }

  void _M_set(_Res &__res) CXX14_DETAIL_NOEXCEPT { _M_value_ptr = &__res; }

  _Res &_M_get() CXX14_DETAIL_NOEXCEPT { return *_M_value_ptr; }

private:
  _Res *_M_value_ptr;

  void _M_destroy() CXX14_DETAIL_OVERRIDE { }
};

template <>
struct __future_base::_Result<void> : __future_base::_Result_base
{
  typedef void result_type;

private:
  void _M_destroy() CXX14_DETAIL_OVERRIDE { }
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
    return cxx14::move(*_M_result);
  }
  _PtrTp *_M_result;
  _Fn *_M_fn;
};

// detail::_Bind_simple —— 0~8 元绑定调用（GCC std::__bind_simple 的 C++98 定长
// 等价）。存储规则、reference_wrapper 解包、0~8 元调用展开的唯一实现在
// detail/callable_invoke.hpp（_Bound_call 存储 + _Bound_result 的 result_type）；
// 本适配类只把两者组合成 future 需要的 _Bind_simple<Fn, typelist<...> >。
namespace detail
{

template <typename _Fn, typename _TL = null_type>
struct _Bind_simple;

template <typename _Fn>
struct _Bind_simple<_Fn, null_type>
    : public cxx14::detail::callable::_Bound_call<_Fn, null_type>,
      public cxx14::detail::callable::_Bound_result<_Fn, null_type>
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, null_type> _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, null_type>::result_type result_type;

  // tag 载体就地移动 callable（move-only 任务体）
  explicit _Bind_simple(const cxx14::tag<_Fn> &__t)
      : _Base(__t) { }

  explicit _Bind_simple(const _Fn &__fn) : _Base(__fn) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0>
struct _Bind_simple<_Fn, typelist<_A0, null_type> >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, null_type> >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, null_type> >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, null_type> > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, null_type> >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0)
      : _Base(__t, __a0) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0)
      : _Base(__fn, __a0) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, null_type> > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, null_type> > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, null_type> > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, null_type> > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, null_type> > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1)
      : _Base(__t, __a0, __a1) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1)
      : _Base(__fn, __a0, __a1) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, null_type> > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2)
      : _Base(__t, __a0, __a1, __a2) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2)
      : _Base(__fn, __a0, __a1, __a2) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type> > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3)
      : _Base(__t, __a0, __a1, __a2, __a3) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3)
      : _Base(__fn, __a0, __a1, __a2, __a3) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type> > > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type> > > > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type> > > > > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Bind_simple<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
    : public cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >,
      public cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >
{
  typedef cxx14::detail::callable::_Bound_call<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > > _Base;
  typedef typename cxx14::detail::callable::_Bound_result<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type> > > > > > > > >::result_type result_type;

  explicit _Bind_simple(const cxx14::tag<_Fn> &__t, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6, typename cxx14::detail::callable::_Bind_store<_A7>::param __a7)
      : _Base(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7) { }

  _Bind_simple(const _Fn &__fn, typename cxx14::detail::callable::_Bind_store<_A0>::param __a0, typename cxx14::detail::callable::_Bind_store<_A1>::param __a1, typename cxx14::detail::callable::_Bind_store<_A2>::param __a2, typename cxx14::detail::callable::_Bind_store<_A3>::param __a3, typename cxx14::detail::callable::_Bind_store<_A4>::param __a4, typename cxx14::detail::callable::_Bind_store<_A5>::param __a5, typename cxx14::detail::callable::_Bind_store<_A6>::param __a6, typename cxx14::detail::callable::_Bind_store<_A7>::param __a7)
      : _Base(__fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7) { }

  result_type operator()()
  { return this->_Base::template _M_invoke_result<result_type>(); }
};

// _Task_call_holder：packaged_task 任务体的「可调用体形态归一」。
//
// _Task_functor 走「直接调用」路径（不依赖可调用体的 result_type），但成员
// 函数指针（PMF）/成员数据指针（PMD）的调用点不是 `f(args...)` 而是 C++14
// INVOKE 语义；这类形态在 C++98 统一经 cxx14::mem_fn 适配为普通函数对象后
// 再交给 _Task_functor 直接调用。其余可调用体原样引用透传，不拷贝。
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

// _Task_functor：packaged_task 的「已知结果类型 R」直接调用适配器。
//
// 把存储的任务包成 _Task_functor<_Res, _Fn, TL>：对外提供 result_type = _Res
// （签名已知，不再探测可调用体）；operator() 直接调用被包装的 _Fn（result =
// void 时丢弃返回值，对齐 INVOKE<R> 的 void 口径），复用 _Bind_call 的 0~8 元
// 存储/解包/调用框架与 _Task_setter 的异常捕获。
// 因此 packaged_task 不再要求可调用体提供 result_type；async 的返回类型在
// C++98 无 decltype 下仍必须由弱结果类型推导（B 边界）。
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

template <typename _Res>
class __future_base::_Task_state_base<_Res()>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run() = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res>
class __future_base::_Task_state<_Fn, _Alloc, _Res()> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res()>
{
  typedef __future_base::_Task_state_base<_Res()> _Base;

public:

  // 必须按引用调用**存储的任务**（_Bind_simple<reference_wrapper<_Fn>, ...>）：
  // 按值拷贝 _M_fn 会丢有状态函数对象的状态（reset() 后结果错误）；_Bound_call
  // 按值持有 reference_wrapper，调用时还原为 _M_fn 本体，8 个元数同形。
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  // tag 载体（reset() 以移动方式重建状态）；
  // _Bind_tag_init 对无 tag 移动入口的可调用体回退拷贝。
  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run() CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res()> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0>
class __future_base::_Task_state_base<_Res(_A0)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0)>
{
  typedef __future_base::_Task_state_base<_Res(_A0)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0) CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1>
class __future_base::_Task_state_base<_Res(_A0, _A1)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1) CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2) CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3) CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4) CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5) CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6) CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

template <typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public __future_base::_State_base
{
public:
  typedef _Res _Res_type;
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

  explicit _Task_state_base() : _M_result(new _Result<_Res>()) { }

  // [futures.task]（LWG 2095）：allocator-aware 构造——结果存储用 __a 分配
  // （allocate_shared 经 allocator_traits 的 rebind/construct）；与 _Task_state
  // 的 allocator 载体构造配套，语义同 GCC 6.4 的 _Result_alloc 分配路径。
  template <typename _Allocator>
  explicit _Task_state_base(allocator_arg_t, const _Allocator &__a)
      : _M_result(cxx14::allocate_shared<_Result<_Res> >(__a))
  {
  }

  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7) = 0;

  virtual shared_ptr<_Task_state_base> _M_reset() = 0;

  _Ptr_type _M_result;
};

template <typename _Fn, typename _Alloc, typename _Res, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
class __future_base::_Task_state<_Fn, _Alloc, _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> CXX14_DETAIL_FINAL
    : public __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>
{
  typedef __future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> _Base;

public:
  template <typename _Fn2>
  explicit _Task_state(const _Fn2 &__fn) : _Base(), _M_fn(__fn), _M_alloc() { }

  explicit _Task_state(const cxx14::tag<_Fn> &__t)
      : _Base(), _M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc() { }

  // [futures.task]（LWG 2095）：allocator-aware 状态构造。状态对象本身由
  // allocate_shared 用 __a 分配；_Base 用同一分配器分配结果存储。C++98 用固定
  // 签名 + tag 载体替代变参/转发引用；_Alloc=void 的非 allocator 路径不实例化。
  template <typename _Allocator>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const cxx14::tag<_Fn> &__t)
      : _Base(allocator_arg, __a),
	_M_fn(cxx14::detail::callable::_Bind_tag_init<_Fn>::_M_get(__t)),
	_M_alloc(__a)
  {
  }

  template <typename _Allocator, typename _Fn2>
  explicit _Task_state(allocator_arg_t, const _Allocator &__a,
		       const _Fn2 &__fn)
      : _Base(allocator_arg, __a), _M_fn(__fn), _M_alloc(__a)
  {
  }

private:
  virtual void _M_run(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7) CXX14_DETAIL_OVERRIDE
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

  virtual shared_ptr<__future_base::_Task_state_base<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> > _M_reset() CXX14_DETAIL_OVERRIDE
  {
    return _M_alloc.template _M_make<_Task_state, _Base>(
        cxx14::move(_M_fn));
  }

  _Fn _M_fn;
  detail::_Task_state_reset<_Fn, _Alloc> _M_alloc;
};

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
class __future_base::_Deferred_state CXX14_DETAIL_FINAL : public __future_base::_State_base
{
  typedef shared_ptr<_Result<_Res> > _Ptr_type;

public:
  explicit _Deferred_state(const _BoundFn &__fn)
      : _M_result(new _Result<_Res>()), _M_fn(__fn)
  {
  }

  // tag 载体就地移动任务体（move-only 可调用体不拷贝）
  template <typename _Fn>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t)
      : _M_result(new _Result<_Res>()), _M_fn(__t)
  {
  }

  template <typename _Fn, typename _A0>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0)
  {
  }

  template <typename _Fn, typename _A0, typename _A1>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6)
  {
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  explicit _Deferred_state(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)
  {
  }

private:
  _Ptr_type _M_result;
  _BoundFn _M_fn;

  virtual void _M_complete_async() CXX14_DETAIL_OVERRIDE
  {
    __future_base::_Task_setter<_Ptr_type, _BoundFn, _Res> __set;
    __set._M_result = &_M_result;
    __set._M_fn = &_M_fn;
    _M_set_result(__set, true);
  }

  virtual bool _M_is_deferred_future() const CXX14_DETAIL_OVERRIDE { return true; }
};

class __future_base::_Async_state_commonV2 : public __future_base::_State_base
{
protected:
  virtual ~_Async_state_commonV2() CXX14_DETAIL_OVERRIDE { }

  virtual void _M_complete_async() CXX14_DETAIL_OVERRIDE { _M_join(); }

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
class __future_base::_Async_state_impl CXX14_DETAIL_FINAL : public __future_base::_Async_state_commonV2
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

  template <typename _Fn>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t)
      : _M_result(new _Result<_Res>()), _M_fn(__t)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

  template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  explicit _Async_state_impl(const cxx14::tag<_Fn> &__t, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6)
      : _M_result(new _Result<_Res>()), _M_fn(__t, __a0, __a1, __a2, __a3, __a4, __a5, __a6)
  {
    _Runner __r;
    __r._M_p = this;
    thread __thr(__r);
    _M_thread = cxx14::move(__thr);
  }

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
  ~_Async_state_impl() CXX14_DETAIL_OVERRIDE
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

template <typename _Res>
class __basic_future : public __future_base
{
protected:
  typedef shared_ptr<_State_base> __state_type;
  typedef __future_base::_Result<_Res> &__result_type;

private:
  /* 逻辑状态：C++14 future 唯一拥有共享状态，拷贝即转移（源变 invalid）。
   * C++98 无移动构造/右值引用，return-by-value（`future<T> f = p.get_future();`）
   * 要求可访问的 const& 拷贝构造，因此“转移”只能在 const 源上清空状态。
   * 该清空属于**逻辑 const 修改**（句柄交出所有权），按 C++98 语义唯一合法写法
   * 是把共享状态声明为 mutable，再经 const 成员清空；1.1.1 前用
   * `const_cast<future&>(__uf)` 写回 const 对象，源对象为真 const 时是 UB。
   * 显式 mutable 使定义良好，语义仍为 B 类边界（std 为 = delete）。 */
  mutable __state_type _M_state;

public:
  bool valid() const CXX14_DETAIL_NOEXCEPT { return static_cast<bool>(_M_state); }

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
  __result_type _M_get_result() const
  {
    _State_base::_S_check(_M_state);
    _Result_base &__res = _M_state->wait();
    if (__res._M_error != exception_ptr())
      rethrow_exception(__res._M_error);
    return static_cast<__result_type>(__res);
  }

  void _M_swap(__basic_future &__that) CXX14_DETAIL_NOEXCEPT
  {
    _M_state.swap(__that._M_state);
  }

  explicit __basic_future(const __state_type &__state) : _M_state(__state)
  {
    _State_base::_S_check(_M_state);
    _M_state->_M_set_retrieved_flag();
  }

  // C++98：future 拷贝构造/赋值用“共享状态 + 源清空”模拟移动（见 future）。
  __basic_future(const __basic_future &__that) CXX14_DETAIL_NOEXCEPT : _M_state(__that._M_state) { }

  void _M_clear_state() const CXX14_DETAIL_NOEXCEPT { _M_state.reset(); }

  explicit __basic_future(const shared_future<_Res> &) CXX14_DETAIL_NOEXCEPT;

  explicit __basic_future(const tag<shared_future<_Res> > &) CXX14_DETAIL_NOEXCEPT;

  explicit __basic_future(const tag<future<_Res> > &) CXX14_DETAIL_NOEXCEPT;

  __basic_future() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  struct _Reset
  {
    explicit _Reset(__basic_future &__fut) CXX14_DETAIL_NOEXCEPT : _M_fut(__fut) { }
    ~_Reset() { _M_fut._M_state.reset(); }
    __basic_future &_M_fut;
  };
};

namespace detail
{
// future / shared_future 的 get() 三形态（值 / 引用 / void）返回语义：把与结果
// 形态相关的唯一差异收进 traits，公开类模板只保留一份实现。公开 API/布局不变
// （future<_Res&>/future<void>/shared_future<_Res&>/shared_future<void> 仍是
// 同样的实例化类型，sizeof/offset 与特化版一致）。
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

/* 1.1.3 访问控制：`future` 的共享状态构造在 std 中是 private
 * （[futures.unique_future]：仅 promise/packaged_task/async 等标准内部使用）。
 * C++98 无可变参数模板，无法照抄 libstdc++ 对 async 的变参友元声明；改为
 * 单一内部工厂 __make_future_from_state（future 的 friend）：promise/
 * packaged_task 是既有 friend 可直接用状态构造，async 各重载统一经本工厂。 */
template <typename _Res>
future<_Res>
__make_future_from_state(const shared_ptr<__future_base::_State_base> &__state);

template <typename _Res>
class future : public __basic_future<_Res>
{
  friend class promise<_Res>;
  template <typename _Signature>
  friend class packaged_task;

  template <typename _R>
  friend future<_R>
  __make_future_from_state(const shared_ptr<__future_base::_State_base> &__state);

  typedef __basic_future<_Res> _Base_type;
  typedef typename _Base_type::__state_type __state_type;

private:
  /* 共享状态构造：1.1.3 起收进 private（此前为 public 扩展入口，暴露内部
   * 状态类型，且用户可用伪造状态构造 future）。promise/_Res/<packaged_task>
   * 为 friend；async 实现经 __make_future_from_state 工厂。 */
  explicit future(const __state_type &__state) : _Base_type(__state) { }

public:

  /* C++98 的 return-by-value 载体（auto_ptr_ref 惯用法；libstdc++ 老 auto_ptr
   * 同法）。C++14 的 future 不可拷贝：`future(const future&) = delete`。
   * C++98 要让 `future<int> f = p.get_future();`（函数按值返回）成立。
   * 1.1.3 起 future 的**所有对象拷贝路径均封死**（与 std 的 move-only 语义
   * 对齐）：不声明 const& 拷贝构造（1.1.2），且非 const 左值拷贝构造也改为
   * private 未定义（1.1.3，原先的 auto_ptr 风格公开转移取消）；用户侧转移
   * 只保留 `cxx14::move(f)` 的 tag 载体构造/赋值。prvalue / return-by-value
   * 经本载体 _Future_ref 完成（非 const 转换运算符仅在非 const 左值/右值上
   * 可用，const 对象无转换）。 */
  class _Future_ref
  {
    friend class future;
    explicit _Future_ref(future *__p) CXX14_DETAIL_NOEXCEPT : _M_p(__p) { }
    future *_M_p;
  };

  // 仅供非 const future 提取：const future 左值/右值没有该转换。
  operator _Future_ref() CXX14_DETAIL_NOEXCEPT { return _Future_ref(this); }

  // 载体构造：return-by-value / copy-init from prvalue 的转移入口。
  future(_Future_ref __ref) CXX14_DETAIL_NOEXCEPT : _Base_type(*__ref._M_p)
  { __ref._M_p->_M_clear_state(); }

  future() CXX14_DETAIL_NOEXCEPT : _Base_type() { }

  future(const tag<future> &__uf) CXX14_DETAIL_NOEXCEPT : _Base_type(__uf) { }

  future &operator=(const tag<future> &__uf) CXX14_DETAIL_NOEXCEPT
  {
    future(cxx14::move(__uf.get())).swap(*this);
    return *this;
  }

  /* GCC: future(const future&) = delete; future(future&) = delete;
   * 1.1.1：清空源状态经 mutable 逻辑状态 + const _M_clear_state()（不再
   * const_cast 写入 const 对象）；1.1.2：不声明 const& 拷贝构造，const
   * future 的转移被拒绝；1.1.3：非 const 左值拷贝构造也改 private 未定义
   * 封印 —— future 与 std 一样不可从任何左值拷贝，转移只经 tag 载体。 */

private:
  // 1.1.3：GCC 的 `future(future&) = delete` → 私有未定义声明（C++98 无
  // = delete）。原先的公开 auto_ptr 风格转移是 B 类边界；1.1.3 收口为与
  // std 一致的 move-only（prvalue/return-by-value 改经 _Future_ref 载体）。
  future(future &__uf);

  // GCC: future& operator=(const future&) = delete;
  // C++98：private 未定义声明封印 —— 与 std 的 deleted 同为编译期拒绝
  // （1.0.8 B 收口：原公开“转移赋值”改为封印；转移请用
  // `f = cxx14::move(g)` 的 tag 赋值，见上）。
  future &operator=(const future &);

public:
  typename detail::_Future_get_result<_Res>::type get()
  {
    typename _Base_type::_Reset __reset(*this);
    return detail::_Future_get_result<_Res>::_M_get(this->_M_get_result());
  }

  shared_future<_Res> share();

  void swap(future &__other) CXX14_DETAIL_NOEXCEPT { this->_M_swap(__other); }
};

/* 1.1.3：future 状态构造的内部工厂（async 各重载与其它持有共享状态的内部
 * 实现统一入口；friend 关系在 future 内声明，用户侧不可达）。 */
template <typename _Res>
future<_Res>
__make_future_from_state(const shared_ptr<__future_base::_State_base> &__state)
{
  return future<_Res>(__state);
}

template <typename _Res>
class shared_future : public __basic_future<_Res>
{
  typedef __basic_future<_Res> _Base_type;

public:
  shared_future() CXX14_DETAIL_NOEXCEPT : _Base_type() { }

  shared_future(const tag<future<_Res> > &__uf) CXX14_DETAIL_NOEXCEPT : _Base_type(__uf) { }

  shared_future(const shared_future &__sf) CXX14_DETAIL_NOEXCEPT : _Base_type(__sf) { }

  shared_future(const tag<shared_future> &__sf) CXX14_DETAIL_NOEXCEPT : _Base_type(__sf) { }

  shared_future &operator=(const tag<shared_future> &__sf) CXX14_DETAIL_NOEXCEPT
  {
    shared_future __tmp(cxx14::move(__sf.get()));
    this->swap(__tmp);
    return *this;
  }

  typename detail::_Shared_future_get_result<_Res>::type get() const
  {
    return detail::_Shared_future_get_result<_Res>::_M_get(
        this->_M_get_result());
  }

  void swap(shared_future &__other) CXX14_DETAIL_NOEXCEPT { this->_M_swap(__other); }
};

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
// promise 三形态（值/引用/void）共用的“与结果形态无关”的状态管理。
//
// 无数据 CRTP 基类：共享状态（_M_future）与结果存储（_M_storage）仍由派生类
// 声明，公开类布局 / 标准布局特征 / sizeof 不变；三个 promise 特化只保留形态相关
// 部分，其余检查/交换/tag 赋值/析构中断语义只有一份。
// 异常安全与 GCC 原文一致：_M_check_state 在状态已失效时抛 future_error(
// broken_promise)；_M_break_promise 只在析构路径调用且不抛。
template <typename _Derived, typename _State_ptr, typename _Storage_ptr>
class _Promise_ops
{
protected:
  _Derived &_M_self() CXX14_DETAIL_NOEXCEPT { return static_cast<_Derived &>(*this); }
  const _Derived &_M_self() const CXX14_DETAIL_NOEXCEPT
  { return static_cast<const _Derived &>(*this); }

  void _M_check_state() const
  { __future_base::_State_base::_S_check(_M_self()._M_future); }

  // GCC promise::~promise：共享状态还有其它持有者（future 尚未取走）时，
  // 把尚未就绪的结果标记为 broken_promise。由派生类析构函数转发调用
  // （此时派生类成员仍存活，不能放进基类析构）。
  void _M_break_promise() CXX14_DETAIL_NOEXCEPT
  {
    if (static_cast<bool>(_M_self()._M_future)
        && _M_self()._M_future.use_count() != 1)
      _M_self()._M_future->_M_break_promise(_M_self()._M_storage);
  }

public:
  _Derived &operator=(const tag<_Derived> &__rhs) CXX14_DETAIL_NOEXCEPT
  {
    _Derived __tmp(cxx14::move(__rhs.get()));
    _M_self().swap(__tmp);
    return _M_self();
  }

  void swap(_Derived &__rhs) CXX14_DETAIL_NOEXCEPT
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

  promise(const tag<promise> &__rhs) CXX14_DETAIL_NOEXCEPT
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

  // [futures.promise]（C++14 + LWG 2095）：allocator-extended 构造——用 __a 分配
  // 共享状态与结果存储（allocate_shared 经 allocator_traits 的 rebind/construct；
  // C++98 下与 GCC 6.4 的 allocate_shared/_S_allocate_result 同义）。
  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &__a)
      : _M_future(cxx14::allocate_shared<_State>(__a)),
	_M_storage(cxx14::allocate_shared<_Res_type>(__a))
  {
  }

  // allocator-extended 移动构造：转移 __rhs 的共享状态与存储；__a 不参与
  // （标准/DR 注记 “a is not used”，与 GCC 6.4 同形）。
  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &, const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);
  // GCC: promise& operator=(const promise&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  promise &operator=(const promise &);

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
inline void swap(promise<_Res> &__x, promise<_Res> &__y) CXX14_DETAIL_NOEXCEPT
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

  promise(const tag<promise> &__rhs) CXX14_DETAIL_NOEXCEPT
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

  // [futures.promise]（C++14 + LWG 2095）：allocator-extended 构造——用 __a 分配
  // 共享状态与结果存储（allocate_shared 经 allocator_traits 的 rebind/construct；
  // C++98 下与 GCC 6.4 的 allocate_shared/_S_allocate_result 同义）。
  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &__a)
      : _M_future(cxx14::allocate_shared<_State>(__a)),
	_M_storage(cxx14::allocate_shared<_Res_type>(__a))
  {
  }

  // allocator-extended 移动构造：转移 __rhs 的共享状态与存储；__a 不参与
  // （标准/DR 注记 “a is not used”，与 GCC 6.4 同形）。
  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &, const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);
  // GCC: promise& operator=(const promise&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  promise &operator=(const promise &);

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
inline void swap(promise<_Res &> &__x, promise<_Res &> &__y) CXX14_DETAIL_NOEXCEPT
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

  promise(const tag<promise> &__rhs) CXX14_DETAIL_NOEXCEPT
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

  // [futures.promise]（C++14 + LWG 2095）：allocator-extended 构造——用 __a 分配
  // 共享状态与结果存储（allocate_shared 经 allocator_traits 的 rebind/construct；
  // C++98 下与 GCC 6.4 的 allocate_shared/_S_allocate_result 同义）。
  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &__a)
      : _M_future(cxx14::allocate_shared<_State>(__a)),
	_M_storage(cxx14::allocate_shared<_Res_type>(__a))
  {
  }

  // allocator-extended 移动构造：转移 __rhs 的共享状态与存储；__a 不参与
  // （标准/DR 注记 “a is not used”，与 GCC 6.4 同形）。
  template <typename _Allocator>
  promise(allocator_arg_t, const _Allocator &, const tag<promise> &__rhs)
      : _M_future(cxx14::move(__rhs.get()._M_future)),
	_M_storage(cxx14::move(__rhs.get()._M_storage))
  {
  }

private:
  promise(const promise &);
  // GCC: promise& operator=(const promise&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  promise &operator=(const promise &);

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

inline void swap(promise<void> &__x, promise<void> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

namespace detail
{
// packaged_task 的“与结果类型/调用元数无关”的状态管理（0~8 元签名共用）。
//
// 无数据 CRTP 基类：shared_ptr 状态仍在派生类中声明，公开类布局 / 标准布局特征 /
// sizeof 不变；派生类只保留 typedef、默认/可调用/tag 移动构造、析构转发与
// operator()(args) 执行，其余（tag 赋值、swap、valid、get_future、reset、析构
// 中断）只有一份实现。
// 异常安全与 GCC 原文一致：_M_check 在状态失效时抛 future_error；析构中断只在
// 析构路径调用且不抛；reset 先取旧状态（临时对象析构时按 use_count 决定是否
// 中断），保持两阶段顺序。
template <typename _Derived, typename _Res, typename _Task_state_base>
class _Packaged_task_ops
{
protected:
  _Derived &_M_self() CXX14_DETAIL_NOEXCEPT { return static_cast<_Derived &>(*this); }
  const _Derived &_M_self() const CXX14_DETAIL_NOEXCEPT
  { return static_cast<const _Derived &>(*this); }

  void _M_check() const
  { __future_base::_State_base::_S_check(_M_self()._M_state); }

  // 析构语义：还有其它持有者（future 尚未取走）时标记 broken_promise。
  // 由派生类析构函数转发调用（派生成员此时仍存活）。
  void _M_break_promise() CXX14_DETAIL_NOEXCEPT
  {
    if (static_cast<bool>(_M_self()._M_state)
        && _M_self()._M_state.use_count() != 1)
      _M_self()._M_state->_M_break_promise(_M_self()._M_state->_M_result);
  }

public:
  _Derived &operator=(const tag<_Derived> &__t) CXX14_DETAIL_NOEXCEPT
  {
    _Derived __tmp(cxx14::move(__t.get()));
    _M_self().swap(__tmp);
    return _M_self();
  }

  void swap(_Derived &__t) CXX14_DETAIL_NOEXCEPT
  { _M_self()._M_state.swap(__t._M_state); }

  bool valid() const CXX14_DETAIL_NOEXCEPT { return static_cast<bool>(_M_self()._M_state); }

  future<_Res> get_future()
  {
    _M_check();
    return __make_future_from_state<_Res>(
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

// [futures.task]（LWG 2095 / [futures.task]/[allocator.uses]）：allocator-extended
// 构造的共享状态工厂。用 __a 经 allocate_shared 分配状态对象，并把 __a 传给
// _Task_state → _Task_state_base 用同一分配器分配结果存储（GCC 6.4
// __create_task_state 同义）。C++98 无转发引用：可调用体按 const 左值或 tag
// 载体重载；实参按 const& 透传（allocate_shared 的 0~4 元逐字保留档）。
template <typename _Signature, typename _Fn, typename _Alloc>
inline shared_ptr<__future_base::_Task_state_base<_Signature> >
__create_task_state(const _Fn &__fn, const _Alloc &__a)
{
  typedef typename decay<_Fn>::type _Fn2;
  typedef __future_base::_Task_state<_Fn2, _Alloc, _Signature> _State;
  return cxx14::allocate_shared<_State>(__a, allocator_arg, __a, __fn);
}

template <typename _Signature, typename _Fn, typename _Alloc>
inline shared_ptr<__future_base::_Task_state_base<_Signature> >
__create_task_state(const cxx14::tag<_Fn> &__t, const _Alloc &__a)
{
  typedef __future_base::_Task_state<_Fn, _Alloc, _Signature> _State;
  return cxx14::allocate_shared<_State>(__a, allocator_arg, __a, __t);
}
} // namespace detail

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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res()>(__fn))
  {
  }

  // tag 载体（move-only 可调用体）就地移动进共享状态，
  // 对齐 C++14 packaged_task 对 F MoveConstructible 的要求（std::move(f)）。
  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res()>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res()>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res()>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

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
               packaged_task<_Res()> &__y) CXX14_DETAIL_NOEXCEPT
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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0)>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0)>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0)>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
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
               packaged_task<_Res(_A0)> &__y) CXX14_DETAIL_NOEXCEPT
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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1)>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1)>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1)>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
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
               packaged_task<_Res(_A0, _A1)> &__y) CXX14_DETAIL_NOEXCEPT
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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2)>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2)>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2)>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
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
               packaged_task<_Res(_A0, _A1, _A2)> &__y) CXX14_DETAIL_NOEXCEPT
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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3)>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3)>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3)>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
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
               packaged_task<_Res(_A0, _A1, _A2, _A3)> &__y) CXX14_DETAIL_NOEXCEPT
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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4)>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4)>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4)>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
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
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4)> &__y) CXX14_DETAIL_NOEXCEPT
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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5)>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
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
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5)> &__y) CXX14_DETAIL_NOEXCEPT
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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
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
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6)> &__y) CXX14_DETAIL_NOEXCEPT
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
  packaged_task() CXX14_DETAIL_NOEXCEPT : _M_state() { }

  template <typename _Fn>
  explicit packaged_task(const _Fn &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn))
  {
  }

  template <typename _Fn>
  explicit packaged_task(const cxx14::tag<_Fn> &__fn)
      : _M_state(new __future_base::_Task_state<typename decay<_Fn>::type, void,
                          _Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn))
  {
  }

  // [futures.task]（LWG 2095 / DR）：allocator-extended 构造。无函数形态不持有
  // 共享状态（标准注记 “a is not used”，a 不参与）；拷贝+allocator 形式在标准中
  // 是 = delete（见下方 private 封印，不属于公开可用构造）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &) CXX14_DETAIL_NOEXCEPT
      : _M_state()
  {
  }

  // 用 __a 分配共享状态/结果存储与存储任务（[futures.task]/[allocator.uses]）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a, const _Fn &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn, __a))
  {
  }

  // move-only 可调用体经 tag 载体就地移动（C++98 无转发引用；与既有构造同形）。
  template <typename _Fn, typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const cxx14::tag<_Fn> &__fn)
      : _M_state(detail::__create_task_state<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)>(__fn, __a))
  {
  }

  // [futures.task]（LWG 2095）：allocator-extended 移动构造——转移 __t 的共享
  // 状态与存储任务；__a 不参与（标准/DR 注记 “a is not used”，GCC 6.4 同形）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &,
		const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state))
  {
  }

  packaged_task(const tag<packaged_task> &__t) CXX14_DETAIL_NOEXCEPT
      : _M_state(cxx14::move(__t.get()._M_state)) { }

private:
  packaged_task(const packaged_task &);
  // GCC: packaged_task& operator=(const packaged_task&) = delete;
  // C++98：私有未定义声明封印（否则隐式拷贝赋值会静默共享状态）。
  packaged_task &operator=(const packaged_task &);

  // [futures.task]（LWG 2095）：allocator-extended 拷贝构造在标准中是
  // `= delete`；C++98 以 private 未定义声明封印（与 promise/future 的拷贝封印
  // 同口径：编译期拒绝，错误诊断形式不同）。
  template <typename _Allocator>
  packaged_task(allocator_arg_t, const _Allocator &__a,
		const packaged_task &);

public:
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
               packaged_task<_Res(_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7)> &__y) CXX14_DETAIL_NOEXCEPT
{
  __x.swap(__y);
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const shared_future<_Res> &__sf) CXX14_DETAIL_NOEXCEPT
    : _M_state(__sf._M_state)
{
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const tag<shared_future<_Res> > &__sf) CXX14_DETAIL_NOEXCEPT
    : _M_state(cxx14::move(__sf.get()._M_state))
{
}

template <typename _Res>
__basic_future<_Res>::__basic_future(const tag<future<_Res> > &__uf) CXX14_DETAIL_NOEXCEPT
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
  return __make_future_from_state<__res_type>(__state);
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
  return __make_future_from_state<__res_type>(__state);
}

#if CXX14_COMPILER_GNU_BEFORE_5000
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
  return __make_future_from_state<__res_type>(__state);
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
  return __make_future_from_state<__res_type>(__state);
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
  return __make_future_from_state<__res_type>(__state);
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
  return __make_future_from_state<__res_type>(__state);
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
  return __make_future_from_state<__res_type>(__state);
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
  return __make_future_from_state<__res_type>(__state);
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
  return __make_future_from_state<__res_type>(__state);
}

template <typename _Fn, typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
future<typename __async_result_or_void<_Fn, typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::type>
async(const _Fn &__fn, const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7, typename __async_enable_policy_less<_Fn>::type *)
{
  return async<_Fn, _A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn, __a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

// async 的 tag<_Fn> 载体重载（0~8 元，move-only 任务体）
//
// C++14 std::async 对 F 的要求是 MoveConstructible；C++98 用 cxx14 移动协议
// （F(const cxx14::tag<F>&)）表达移动。tag 就地移动进共享状态携带的绑定对象
// （_Bind_simple 的 tag 构造），不拷贝：async(launch, tag<_Fn>, args...) 与
// async(tag<_Fn>, args...) 各 0~8 元。
// 实现复用：策略判定 + 「先 async、线程创建失败按策略回退 deferred」只有一份
// （detail::__async_run）；detail::_Async_tag_maker 按元数持有 tag 与实参引用，
// 每次创建状态就地移动构造任务体。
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
  return __make_future_from_state<_Res>(__state);
}

// 0~8 元 tag 载体工厂：就地构造 _Bound_call（tag 移动 callable），再交给
// _Async_state_impl / _Deferred_state 的 tag 构造，不经过绑定对象的拷贝。
template <typename _Fn, typename _Term = null_type>
struct _Async_tag_maker;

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

template <typename _Fn>
future<typename __async_result_or_void<_Fn, null_type >::type>
async(const cxx14::tag<_Fn> &__fn,
      typename __async_enable_policy_less<_Fn>::type * = 0)
{
  return async<_Fn>(launch(static_cast<launch::_enum>(static_cast<int>(launch::async) | static_cast<int>(launch::deferred))), __fn);
}

#if CXX14_COMPILER_GNU_BEFORE_5000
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

// [futures.promise]/[futures.task]/[allocator.uses]：promise 与 packaged_task
// 是 allocator-aware 类型（GCC 6.4 future:1135/1582 同形）。偏特化必须定义在主
// 模板（detail::memory::uses_allocator）所在命名空间；cxx14::uses_allocator 是
// 同一实体的 using 转发，故特化对 cxx14::uses_allocator 同样生效。
namespace detail
{
namespace memory
{

template <typename _Res, typename _Alloc>
struct uses_allocator< ::cxx14::promise<_Res>, _Alloc>
  : ::cxx14::true_type
{
};

template <typename _Res, typename _Alloc>
struct uses_allocator< ::cxx14::packaged_task<_Res>, _Alloc>
  : ::cxx14::true_type
{
};

} // namespace memory
} // namespace detail

CXX14_NORETURN inline void __throw_future_error(int __err)
{
  throw future_error(error_code(__err, future_category()));
}

} // namespace cxx14

CXX14_DIAGNOSTIC_POP_MSVC()
#endif // CXX14_CONCURRENCY_FUTURE_HPP
