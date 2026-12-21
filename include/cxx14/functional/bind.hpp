// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <functional>（_Placeholder / placeholders / is_placeholder / is_bind_expression / _Mu / bind 族）（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2001-2016 Free Software Foundation, Inc.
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
// cxx14/functional/bind.hpp —— C++98 版 bind / _Bind / 占位符
//
// 来源：third_party/gcc-6.4/include/c++/6/functional（C++14 分支）的
// _Placeholder / placeholders / is_placeholder / is_bind_expression / _Mu /
// _Maybe_wrap_member_pointer / _Bind / _Bind_result / bind 重载逐段改造。
// C++98 词汇替换：变参 bind -> 0~8 元定长重载；_Bind 变参签名 -> 0~8 元偏特化
// （_M_f/_M_bound_args 语义保留，tuple 存储 -> _B0.._B(N-1) 直接成员）；转发
// 引用/decltype 结果类型 -> _Weak_result_type_or_void；_Mu 的变参 operator() ->
// 按元数 0~8 的 _bind_mu 自由函数重载。
// 1.1.4（explicit/safe-bool/隐式转换版）：`_Bind` / `_Bind_result` 的取值构造
// （`_Functor` 形参族及 `_Bind` 的 `tag<_Functor>` 形参族）补 `explicit` ——
// 对齐 C++14 libstdc++（`functional:968/973/1144/1149` 的 `explicit _Bind(...)` /
// `explicit _Bind_result(...)`）：可调用体/绑定实参到 binder 的隐式转换被禁止；
// `bind()`/`bind<R>()` 内部 direct-init 与拷贝/移动构造（`tag<__self_type>` 载体，
// 对齐 C++14 非 explicit 的 move ctor）不变。
// 1.1.1（const/volatile/mutable 属性版）：`_Bind` / `_Bind_result` 的 const
// operator() 由「const_cast 转发非 const 版本」改为 const 调用路径 —— 可调用体
// 只按 const `operator()` 调用、普通绑定实参按 const 左值传递、嵌套 bind 走
// `_bind_mu(const _Bind<_Sig>&, ...)`；修复 const 绑定对象在真 const 对象上
// 调用非 const 可调用体的 UB，与 C++14 libstdc++ const 档可调用面一致。
// 1.1.3（特殊成员/访问控制版）：`_Bind` / `_Bind_result` 的数据成员
// （`_M_f` / `_M_bN`）改为 private —— 对齐 C++14 libstdc++（class 声明、成员
// 私有；本库为 struct，此前默认公开）。同时二者拷贝赋值改为 **private 未定义
// 声明**：C++14 参考中 move 构造存在使拷贝赋值被隐式删除，不允许 `b1 = b2`；
// C++98 档用 private 未定义近似（错误形态为访问错误而非 "deleted function"，
// 登记 P2）。缓存区成员仅由本类模板自身（含 tag 移动构造）访问。
// 1.1.2（ref 限定属性版）：`_Bind` / `_Bind_result` 的 operator() 在既有
// `_A&` 实参族之外补 `const _A&` 实参族（0~8 元 × 非 const/const 对象档）：
// 右值实参与显式 const 左值实参按 const& 近似绑定（C++98 无转发引用/移动语义，
// 登记 B）；非 const 左值实参仍选 `_A&` 族以保持可写引用语义。嵌套 bind 对应
// 补 `_bind_mu(..., const _A&...)` 重载；返回类型里的调用实参 typelist 写
// `typelist<const _A1, ...>`，使成员数据指针等弱结果类型的引用 const 性正确。
// 移动入口：bind() 的 0~8 元 `const tag<_Func>&` 形参重载（std::bind(std::move(f),
// ...) 的 C++98 等价），_Bind(const tag<_Functor>&) 就地移动存储；该族返回
// cxx14::rvalue<_Bind<...>> 载体（C++98 无移动构造），调用点 direct-init 消费：
//     cxx14::_Bind<F(_Placeholder<1>)> b(cxx14::bind(cxx14::move(f), _1));
// 纯拷贝可调用体无 tag 移动构造时由 _Bind_tag_init 退化为拷贝；**绑定实参**
// 没有 tag 形参入口（C++98 无完美转发，bind(f, move(x)) 仍按值拷贝 x）。
//
// reference_wrapper 解包原语复用 detail/callable_store.hpp 的
// callable::_Unwrap_arg；bind 的占位符/子表达式/_Bind 公开 API 语义独立保留。
#ifndef CXX14_FUNCTIONAL_BIND_HPP
#define CXX14_FUNCTIONAL_BIND_HPP 1

#include <cstddef>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/reference_wrapper.hpp>
#include <cxx14/functional/mem_fn.hpp>
#include <cxx14/functional/detail/arity_macros.hpp>
#include <cxx14/functional/detail/callable_store_include.hpp>

/* 旧 GCC（4.4/4.5）不支持 #pragma GCC diagnostic push/pop；这两类告警
 * 在实例化点触发、无法用 push/pop 限定作用域 → 对包含本头的 TU 关闭
 * 该单类告警（仅 GCC<4.6；gcc5+/clang/MSVC 不受影响）。来源：_Bind 构造函数内联 fntest::widget 数组的 -Wuninitialized 假阳性 */
#if CXX14_COMPILER_GNU_BEFORE_4006
# pragma GCC diagnostic ignored "-Wuninitialized"
#endif
namespace cxx14
{

// GCC functional 中这些内部名字位于 std 命名空间；C++98 版把公共类放 cxx14，
// 内部机制放 detail::functional，这里 using 引入公共/内部名（结构等价）。
using detail::functional::_Mem_fn;
using detail::functional::_Weak_result_type;
using detail::functional::_Weak_result_type_or_void;

template <typename _Signature>
struct _Bind;

template <typename _Result, typename _Signature>
struct _Bind_result;

template <int _Num>
struct _Placeholder
{
};

namespace placeholders
{
const _Placeholder<1> _1 = _Placeholder<1>();
const _Placeholder<2> _2 = _Placeholder<2>();
const _Placeholder<3> _3 = _Placeholder<3>();
const _Placeholder<4> _4 = _Placeholder<4>();
const _Placeholder<5> _5 = _Placeholder<5>();
const _Placeholder<6> _6 = _Placeholder<6>();
const _Placeholder<7> _7 = _Placeholder<7>();
const _Placeholder<8> _8 = _Placeholder<8>();
const _Placeholder<9> _9 = _Placeholder<9>();
const _Placeholder<10> _10 = _Placeholder<10>();
const _Placeholder<11> _11 = _Placeholder<11>();
const _Placeholder<12> _12 = _Placeholder<12>();
const _Placeholder<13> _13 = _Placeholder<13>();
const _Placeholder<14> _14 = _Placeholder<14>();
const _Placeholder<15> _15 = _Placeholder<15>();
const _Placeholder<16> _16 = _Placeholder<16>();
const _Placeholder<17> _17 = _Placeholder<17>();
const _Placeholder<18> _18 = _Placeholder<18>();
const _Placeholder<19> _19 = _Placeholder<19>();
const _Placeholder<20> _20 = _Placeholder<20>();
const _Placeholder<21> _21 = _Placeholder<21>();
const _Placeholder<22> _22 = _Placeholder<22>();
const _Placeholder<23> _23 = _Placeholder<23>();
const _Placeholder<24> _24 = _Placeholder<24>();
const _Placeholder<25> _25 = _Placeholder<25>();
const _Placeholder<26> _26 = _Placeholder<26>();
const _Placeholder<27> _27 = _Placeholder<27>();
const _Placeholder<28> _28 = _Placeholder<28>();
const _Placeholder<29> _29 = _Placeholder<29>();
} // namespace placeholders

template <typename _Tp>
struct is_placeholder : public integral_constant<int, 0>
{
};

template <int _Num>
struct is_placeholder<_Placeholder<_Num> >
    : public integral_constant<int, _Num>
{
};

template <int _Num>
struct is_placeholder<const _Placeholder<_Num> >
    : public integral_constant<int, _Num>
{
};

template <typename _Tp>
struct is_bind_expression : public false_type
{
};

// is_reference_wrapper（_Mu 分派需要；GCC 6.4 functional 内部用 traits 判断）
template <typename _Tp>
struct is_reference_wrapper : public false_type
{
};

template <typename _Tp>
struct is_reference_wrapper<reference_wrapper<_Tp> > : public true_type
{
};

#if CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA
/* C4180 说明：标准 [dcl.fct]/7 规定函数类型上的 cv 限定被忽略（合法）；
 * MSVC /W4 仍对此给信息性告警。本段模板按标准显式支持函数类型实参，
 * 故定点抑制（仅 MSVC、仅本段，非全局关告警）。 */
# pragma warning(push)
# pragma warning(disable: 4180)
#endif
template <typename _Tp>
struct _Maybe_wrap_member_pointer
{
  typedef _Tp type;

  static const _Tp&
  __do_wrap(const _Tp& __x)
  {
    return __x;
  }
};

#if CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA
# pragma warning(pop)
#endif
template <typename _Tp, typename _Class>
struct _Maybe_wrap_member_pointer<_Tp _Class::*>
{
  typedef _Mem_fn<_Tp _Class::*> type;

  static type
  __do_wrap(_Tp _Class::*__pm)
  {
    return type(__pm);
  }
};

template <>
struct _Maybe_wrap_member_pointer<void>
{
  typedef void type;
};

// bind 的返回类型按 INVOKE 结果静态推导。C++98 无 decltype，故先求“第 1 个绑定
// 实参经 _bind_mu 后的对象值类型”，再按成员指针形态分派：成员数据指针按对象
// const 性得到 R& / const R&；成员函数指针与普通函数对象沿用 TR1 弱结果类型。
template <typename _B0, typename _CallTL>
struct _Bind_mu_obj
{
  typedef _B0 type;
};

template <typename _Tp, typename _CallTL>
struct _Bind_mu_obj<reference_wrapper<_Tp>, _CallTL>
{
  typedef _Tp type;
};

template <int _N, typename _CallTL>
struct _Bind_mu_obj<_Placeholder<_N>, _CallTL>
{
  typedef typename tuple_element<_N - 1, _CallTL>::type type;
};

// 嵌套 bind：_bind_mu 以“值/引用”返回其结果类型。引用结果保持原 cv（非 const
// 左值可写）；值结果按临时量补 const（[func.require]/1 的 prvalue 绑定）。
template <typename _Tp>
struct _Bind_mu_obj_ref
{
  typedef const _Tp type;
};

template <typename _Tp>
struct _Bind_mu_obj_ref<_Tp&>
{
  typedef _Tp type;
};

template <typename _Sig, typename _CallTL>
struct _Bind_mu_obj<_Bind<_Sig>, _CallTL>
{
  typedef typename _Bind_mu_obj_ref<
      typename _Weak_result_type_or_void<_Bind<_Sig> >::type>::type type;
};

template <bool, typename _MemPtr, typename _Obj>
struct _Bind_invoke_result
{
};

template <typename _MemPtr, typename _Obj>
struct _Bind_invoke_result<false, _MemPtr, _Obj>
{
  typedef typename _Weak_result_type_or_void<_MemPtr>::type type;
};

template <typename _MemPtr, typename _Obj>
struct _Bind_invoke_result<true, _MemPtr, _Obj>
{
  typedef typename detail::functional::_Memobj_ref_result<_MemPtr, _Obj>::type type;
};

template <typename _Functor, typename _B0, typename _CallTL>
struct _Bind_result_of
{
  typedef typename _Weak_result_type_or_void<_Functor>::type type;
};

template <typename _MemPtr, typename _B0, typename _CallTL>
struct _Bind_result_of<_Mem_fn<_MemPtr>, _B0, _CallTL>
{
  typedef typename _Bind_invoke_result<
      is_member_object_pointer<_MemPtr>::value, _MemPtr,
      typename _Bind_mu_obj<_B0, _CallTL>::type>::type type;
};

// 0 元调用（无调用实参）：占位符无从取值，只有“绑定实参为 reference_wrapper”
// 的形态能静态得知对象 const 性（其余沿用弱结果类型，0 元调用非法时本就不可用）。
template <typename _Functor, typename _B0>
struct _Bind_result_nocall
{
  typedef typename _Weak_result_type_or_void<_Functor>::type type;
};

template <typename _MemPtr, typename _Tp>
struct _Bind_result_nocall<_Mem_fn<_MemPtr>, reference_wrapper<_Tp> >
{
  typedef typename _Bind_invoke_result<
      is_member_object_pointer<_MemPtr>::value, _MemPtr, _Tp>::type type;
};

// _bind_mu(_Bind<Sig>&, 调用实参...) 的返回类型：等于嵌套 bind 以该实参调用
// 的返回类型（按 _Bind 的绑定元数取第 1 个绑定实参推导）。
template <typename _BindT, typename _CallTL>
struct _Bind_applied_result;

template <typename _Functor, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor()>, _CallTL>
{
  typedef typename _Weak_result_type_or_void<_Functor>::type type;
};

template <typename _Functor, typename _B0, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor(_B0)>, _CallTL>
{
  typedef typename _Bind_result_of<_Functor, _B0, _CallTL>::type type;
};

template <typename _Functor, typename _B0, typename _B1, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor(_B0, _B1)>, _CallTL>
{
  typedef typename _Bind_result_of<_Functor, _B0, _CallTL>::type type;
};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor(_B0, _B1, _B2)>, _CallTL>
{
  typedef typename _Bind_result_of<_Functor, _B0, _CallTL>::type type;
};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor(_B0, _B1, _B2, _B3)>, _CallTL>
{
  typedef typename _Bind_result_of<_Functor, _B0, _CallTL>::type type;
};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor(_B0, _B1, _B2, _B3, _B4)>, _CallTL>
{
  typedef typename _Bind_result_of<_Functor, _B0, _CallTL>::type type;
};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5)>, _CallTL>
{
  typedef typename _Bind_result_of<_Functor, _B0, _CallTL>::type type;
};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6)>, _CallTL>
{
  typedef typename _Bind_result_of<_Functor, _B0, _CallTL>::type type;
};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7, typename _CallTL>
struct _Bind_applied_result<_Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7)>, _CallTL>
{
  typedef typename _Bind_result_of<_Functor, _B0, _CallTL>::type type;
};

// _bind_mu：GCC <functional> 中 _Mu 的 C++98 定长自由函数形态。
// 分派规则 [func.bind.bind]/10：
//   1. reference_wrapper<T> -> T&；
//   2. bind 表达式 -> 以全部调用实参调用；
//   3. 占位符 _N -> 第 N 个调用实参；
//   4. 其它 -> 绑定值本身。

template <typename _B>
_B& _bind_mu(_B& __b)
{ return __b; }

template <typename _T>
_T& _bind_mu(reference_wrapper<_T> __r)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _Sig>
  typename _Bind_applied_result<_Bind<_Sig>, null_type >::type
_bind_mu(_Bind<_Sig>& __b)
{ return __b(); }

template <typename _R, typename _Sig>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b)
{ return __b(); }

template <typename _B, typename _A1>
_B& _bind_mu(_B& __b, _A1&)
{ return __b; }

template <typename _T, typename _A1>
_T& _bind_mu(reference_wrapper<_T> __r, _A1&)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _A1>
_A1& _bind_mu(_Placeholder<1>, _A1& __a1)
{ return __a1; }

template <typename _Sig, typename _A1>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, null_type > >::type
_bind_mu(_Bind<_Sig>& __b, _A1& __a1)
{ return __b(__a1); }

template <typename _R, typename _Sig, typename _A1>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, _A1& __a1)
{ return __b(__a1); }

template <typename _B, typename _A1, typename _A2>
_B& _bind_mu(_B& __b, _A1&, _A2&)
{ return __b; }

template <typename _T, typename _A1, typename _A2>
_T& _bind_mu(reference_wrapper<_T> __r, _A1&, _A2&)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _A1, typename _A2>
_A1& _bind_mu(_Placeholder<1>, _A1& __a1, _A2&)
{ return __a1; }

template <typename _A1, typename _A2>
_A2& _bind_mu(_Placeholder<2>, _A1&, _A2& __a2)
{ return __a2; }

template <typename _Sig, typename _A1, typename _A2>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, null_type > > >::type
_bind_mu(_Bind<_Sig>& __b, _A1& __a1, _A2& __a2)
{ return __b(__a1, __a2); }

template <typename _R, typename _Sig, typename _A1, typename _A2>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2)
{ return __b(__a1, __a2); }

template <typename _B, typename _A1, typename _A2, typename _A3>
_B& _bind_mu(_B& __b, _A1&, _A2&, _A3&)
{ return __b; }

template <typename _T, typename _A1, typename _A2, typename _A3>
_T& _bind_mu(reference_wrapper<_T> __r, _A1&, _A2&, _A3&)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _A1, typename _A2, typename _A3>
_A1& _bind_mu(_Placeholder<1>, _A1& __a1, _A2&, _A3&)
{ return __a1; }

template <typename _A1, typename _A2, typename _A3>
_A2& _bind_mu(_Placeholder<2>, _A1&, _A2& __a2, _A3&)
{ return __a2; }

template <typename _A1, typename _A2, typename _A3>
_A3& _bind_mu(_Placeholder<3>, _A1&, _A2&, _A3& __a3)
{ return __a3; }

template <typename _Sig, typename _A1, typename _A2, typename _A3>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
_bind_mu(_Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3)
{ return __b(__a1, __a2, __a3); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3)
{ return __b(__a1, __a2, __a3); }

template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4>
_B& _bind_mu(_B& __b, _A1&, _A2&, _A3&, _A4&)
{ return __b; }

template <typename _T, typename _A1, typename _A2, typename _A3, typename _A4>
_T& _bind_mu(reference_wrapper<_T> __r, _A1&, _A2&, _A3&, _A4&)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _A1, typename _A2, typename _A3, typename _A4>
_A1& _bind_mu(_Placeholder<1>, _A1& __a1, _A2&, _A3&, _A4&)
{ return __a1; }

template <typename _A1, typename _A2, typename _A3, typename _A4>
_A2& _bind_mu(_Placeholder<2>, _A1&, _A2& __a2, _A3&, _A4&)
{ return __a2; }

template <typename _A1, typename _A2, typename _A3, typename _A4>
_A3& _bind_mu(_Placeholder<3>, _A1&, _A2&, _A3& __a3, _A4&)
{ return __a3; }

template <typename _A1, typename _A2, typename _A3, typename _A4>
_A4& _bind_mu(_Placeholder<4>, _A1&, _A2&, _A3&, _A4& __a4)
{ return __a4; }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
_bind_mu(_Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{ return __b(__a1, __a2, __a3, __a4); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{ return __b(__a1, __a2, __a3, __a4); }

template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_B& _bind_mu(_B& __b, _A1&, _A2&, _A3&, _A4&, _A5&)
{ return __b; }

template <typename _T, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_T& _bind_mu(reference_wrapper<_T> __r, _A1&, _A2&, _A3&, _A4&, _A5&)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_A1& _bind_mu(_Placeholder<1>, _A1& __a1, _A2&, _A3&, _A4&, _A5&)
{ return __a1; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_A2& _bind_mu(_Placeholder<2>, _A1&, _A2& __a2, _A3&, _A4&, _A5&)
{ return __a2; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_A3& _bind_mu(_Placeholder<3>, _A1&, _A2&, _A3& __a3, _A4&, _A5&)
{ return __a3; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_A4& _bind_mu(_Placeholder<4>, _A1&, _A2&, _A3&, _A4& __a4, _A5&)
{ return __a4; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_A5& _bind_mu(_Placeholder<5>, _A1&, _A2&, _A3&, _A4&, _A5& __a5)
{ return __a5; }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
_bind_mu(_Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{ return __b(__a1, __a2, __a3, __a4, __a5); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{ return __b(__a1, __a2, __a3, __a4, __a5); }

template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_B& _bind_mu(_B& __b, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&)
{ return __b; }

template <typename _T, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_T& _bind_mu(reference_wrapper<_T> __r, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_A1& _bind_mu(_Placeholder<1>, _A1& __a1, _A2&, _A3&, _A4&, _A5&, _A6&)
{ return __a1; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_A2& _bind_mu(_Placeholder<2>, _A1&, _A2& __a2, _A3&, _A4&, _A5&, _A6&)
{ return __a2; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_A3& _bind_mu(_Placeholder<3>, _A1&, _A2&, _A3& __a3, _A4&, _A5&, _A6&)
{ return __a3; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_A4& _bind_mu(_Placeholder<4>, _A1&, _A2&, _A3&, _A4& __a4, _A5&, _A6&)
{ return __a4; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_A5& _bind_mu(_Placeholder<5>, _A1&, _A2&, _A3&, _A4&, _A5& __a5, _A6&)
{ return __a5; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_A6& _bind_mu(_Placeholder<6>, _A1&, _A2&, _A3&, _A4&, _A5&, _A6& __a6)
{ return __a6; }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
_bind_mu(_Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6); }

template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_B& _bind_mu(_B& __b, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&)
{ return __b; }

template <typename _T, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_T& _bind_mu(reference_wrapper<_T> __r, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_A1& _bind_mu(_Placeholder<1>, _A1& __a1, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&)
{ return __a1; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_A2& _bind_mu(_Placeholder<2>, _A1&, _A2& __a2, _A3&, _A4&, _A5&, _A6&, _A7&)
{ return __a2; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_A3& _bind_mu(_Placeholder<3>, _A1&, _A2&, _A3& __a3, _A4&, _A5&, _A6&, _A7&)
{ return __a3; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_A4& _bind_mu(_Placeholder<4>, _A1&, _A2&, _A3&, _A4& __a4, _A5&, _A6&, _A7&)
{ return __a4; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_A5& _bind_mu(_Placeholder<5>, _A1&, _A2&, _A3&, _A4&, _A5& __a5, _A6&, _A7&)
{ return __a5; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_A6& _bind_mu(_Placeholder<6>, _A1&, _A2&, _A3&, _A4&, _A5&, _A6& __a6, _A7&)
{ return __a6; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_A7& _bind_mu(_Placeholder<7>, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7& __a7)
{ return __a7; }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
_bind_mu(_Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

template <typename _B, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_B& _bind_mu(_B& __b, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&)
{ return __b; }

template <typename _T, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_T& _bind_mu(reference_wrapper<_T> __r, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&)
{ return cxx14::detail::callable::_Unwrap_arg<reference_wrapper<_T> >::_M_get(__r); }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_A1& _bind_mu(_Placeholder<1>, _A1& __a1, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&)
{ return __a1; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_A2& _bind_mu(_Placeholder<2>, _A1&, _A2& __a2, _A3&, _A4&, _A5&, _A6&, _A7&, _A8&)
{ return __a2; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_A3& _bind_mu(_Placeholder<3>, _A1&, _A2&, _A3& __a3, _A4&, _A5&, _A6&, _A7&, _A8&)
{ return __a3; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_A4& _bind_mu(_Placeholder<4>, _A1&, _A2&, _A3&, _A4& __a4, _A5&, _A6&, _A7&, _A8&)
{ return __a4; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_A5& _bind_mu(_Placeholder<5>, _A1&, _A2&, _A3&, _A4&, _A5& __a5, _A6&, _A7&, _A8&)
{ return __a5; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_A6& _bind_mu(_Placeholder<6>, _A1&, _A2&, _A3&, _A4&, _A5&, _A6& __a6, _A7&, _A8&)
{ return __a6; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_A7& _bind_mu(_Placeholder<7>, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7& __a7, _A8&)
{ return __a7; }

template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_A8& _bind_mu(_Placeholder<8>, _A1&, _A2&, _A3&, _A4&, _A5&, _A6&, _A7&, _A8& __a8)
{ return __a8; }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
_bind_mu(_Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

template <typename _Sig>
  typename _Bind_applied_result<_Bind<_Sig>, null_type >::type
_bind_mu(const _Bind<_Sig>& __b)
{ return __b(); }
template <typename _R, typename _Sig>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b)
{ return __b(); }
template <typename _Sig, typename _A1>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, null_type > >::type
_bind_mu(const _Bind<_Sig>& __b, _A1& __a1)
{ return __b(__a1); }
template <typename _R, typename _Sig, typename _A1>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, _A1& __a1)
{ return __b(__a1); }
template <typename _Sig, typename _A1, typename _A2>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, null_type > > >::type
_bind_mu(const _Bind<_Sig>& __b, _A1& __a1, _A2& __a2)
{ return __b(__a1, __a2); }
template <typename _R, typename _Sig, typename _A1, typename _A2>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2)
{ return __b(__a1, __a2); }
template <typename _Sig, typename _A1, typename _A2, typename _A3>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
_bind_mu(const _Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3)
{ return __b(__a1, __a2, __a3); }
template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3)
{ return __b(__a1, __a2, __a3); }
template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{ return __b(__a1, __a2, __a3, __a4); }
template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{ return __b(__a1, __a2, __a3, __a4); }
template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{ return __b(__a1, __a2, __a3, __a4, __a5); }
template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{ return __b(__a1, __a2, __a3, __a4, __a5); }
template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6); }
template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6); }
template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }
template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }
template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }
template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }
template <typename _Sig, typename _A1>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, null_type > >::type
_bind_mu(const _Bind<_Sig>& __b, const _A1& __a1)
{ return __b(__a1); }

template <typename _Sig, typename _A1>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, null_type > >::type
_bind_mu(_Bind<_Sig>& __b, const _A1& __a1)
{ return __b(__a1); }

template <typename _R, typename _Sig, typename _A1>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, const _A1& __a1)
{ return __b(__a1); }

template <typename _R, typename _Sig, typename _A1>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, const _A1& __a1)
{ return __b(__a1); }

template <typename _Sig, typename _A1, typename _A2>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, null_type > > >::type
_bind_mu(const _Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2)
{ return __b(__a1, __a2); }

template <typename _Sig, typename _A1, typename _A2>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, null_type > > >::type
_bind_mu(_Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2)
{ return __b(__a1, __a2); }

template <typename _R, typename _Sig, typename _A1, typename _A2>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2)
{ return __b(__a1, __a2); }

template <typename _R, typename _Sig, typename _A1, typename _A2>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2)
{ return __b(__a1, __a2); }

template <typename _Sig, typename _A1, typename _A2, typename _A3>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
_bind_mu(const _Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3)
{ return __b(__a1, __a2, __a3); }

template <typename _Sig, typename _A1, typename _A2, typename _A3>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
_bind_mu(_Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3)
{ return __b(__a1, __a2, __a3); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3)
{ return __b(__a1, __a2, __a3); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3)
{ return __b(__a1, __a2, __a3); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
{ return __b(__a1, __a2, __a3, __a4); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
_bind_mu(_Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
{ return __b(__a1, __a2, __a3, __a4); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
{ return __b(__a1, __a2, __a3, __a4); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
{ return __b(__a1, __a2, __a3, __a4); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
{ return __b(__a1, __a2, __a3, __a4, __a5); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
_bind_mu(_Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
{ return __b(__a1, __a2, __a3, __a4, __a5); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
{ return __b(__a1, __a2, __a3, __a4, __a5); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
{ return __b(__a1, __a2, __a3, __a4, __a5); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
_bind_mu(_Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
_bind_mu(_Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
_bind_mu(const _Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

template <typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_applied_result<_Bind<_Sig>, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
_bind_mu(_Bind<_Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_R
_bind_mu(const _Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }

template <typename _R, typename _Sig, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
_R
_bind_mu(_Bind_result<_R, _Sig>& __b, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
{ return __b(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8); }


template <typename _Functor>
struct _Bind<_Functor()>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor()> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f)
  {
  }
  explicit _Bind(_Functor __f)
      : _M_f(__f)
  {
  }

  // 自移动（rvalue<_Bind> 载体/显式 tag 载体消费入口）：可调用体按
  // _Bind_tag_init 分派就地移动（无 tag 移动构造则拷贝），绑定实参拷贝。
  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f)))
  {
  }

  // 可调用体的 tag 形参入口（std::bind 的 bind(std::move(f), ...) 形态）。
  // 纯拷贝可调用体无 tag 移动构造时由 _Bind_tag_init 退化为拷贝。
  explicit _Bind(const cxx14::tag<_Functor>& __f)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f))
  {
  }

  typename _Weak_result_type_or_void<_Functor>::type
  operator()()
  {
    return this->_M_f();
  }

  template <typename _A1>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f();
  }

  template <typename _A1, typename _A2>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f();
  }

  // const 对象调用（std::bind 返回类型提供 const operator()）。1.1.1 起 const 档
  // 走真正的 const 调用路径（不再 const_cast 转发到非 const 版本）：
  //   * 可调用体按 `const _Functor&` 调用 —— 只有 const `operator()` 可用；
  //   * 普通绑定实参在 const 成员里是 const 左值，`_bind_mu(_B&)` 推导
  //     `_B = const B` 后以 `const B&` 传入；
  //   * reference_wrapper / 占位符沿用按值 `_bind_mu` 重载（从 const 成员拷贝）；
  //   * 嵌套 bind 由 `_bind_mu(const _Bind<_Sig>&, ...)` 重载按 const 档调用。
  // 语义对齐 C++14 libstdc++ 参考实现：const 绑定对象**不能**调用非 const
  // 可调用体（修复前经 const_cast 调用，真 const 对象上是 UB）。
  typename _Weak_result_type_or_void<_Functor>::type
  operator()() const
  {
    return this->_M_f();
  }

  template <typename _A1>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f();
  }

  template <typename _A1, typename _A2>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f();
  }

  template <typename _A1>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f();
  }

  template <typename _A1, typename _A2>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f();
  }

  template <typename _A1>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f();
  }

  template <typename _A1, typename _A2>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f();
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Weak_result_type_or_void<_Functor>::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f();
  }

};

template <typename _Functor, typename _B0>
struct _Bind<_Functor(_B0)>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor(_B0)> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0)
  {
  }
  explicit _Bind(_Functor __f, const _B0& __b0)
      : _M_f(__f), _M_b0(__b0)
  {
  }

  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f))), _M_b0(__o.get()._M_b0)
  {
  }

  explicit _Bind(const cxx14::tag<_Functor>& __f, const _B0& __b0)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f)), _M_b0(__b0)
  {
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()()
  {
    return this->_M_f(_bind_mu(_M_b0));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()() const
  {
    return this->_M_f(_bind_mu(_M_b0));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

};

template <typename _Functor, typename _B0, typename _B1>
struct _Bind<_Functor(_B0, _B1)>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor(_B0, _B1)> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1)
  {
  }
  explicit _Bind(_Functor __f, const _B0& __b0, const _B1& __b1)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1)
  {
  }

  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f))), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1)
  {
  }

  explicit _Bind(const cxx14::tag<_Functor>& __f, const _B0& __b0, const _B1& __b1)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f)), _M_b0(__b0), _M_b1(__b1)
  {
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()()
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()() const
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

};

template <typename _Functor, typename _B0, typename _B1, typename _B2>
struct _Bind<_Functor(_B0, _B1, _B2)>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor(_B0, _B1, _B2)> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2)
  {
  }
  explicit _Bind(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2)
  {
  }

  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f))), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2)
  {
  }

  explicit _Bind(const cxx14::tag<_Functor>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f)), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2)
  {
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()()
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()() const
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3>
struct _Bind<_Functor(_B0, _B1, _B2, _B3)>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor(_B0, _B1, _B2, _B3)> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3)
  {
  }
  explicit _Bind(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3)
  {
  }

  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f))), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3)
  {
  }

  explicit _Bind(const cxx14::tag<_Functor>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f)), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3)
  {
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()()
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()() const
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
struct _Bind<_Functor(_B0, _B1, _B2, _B3, _B4)>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor(_B0, _B1, _B2, _B3, _B4)> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;
  _B4 _M_b4;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3), _M_b4(__o._M_b4)
  {
  }
  explicit _Bind(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4)
  {
  }

  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f))), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3), _M_b4(__o.get()._M_b4)
  {
  }

  explicit _Bind(const cxx14::tag<_Functor>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f)), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4)
  {
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()()
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()() const
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
struct _Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5)>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5)> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;
  _B4 _M_b4;
  _B5 _M_b5;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3), _M_b4(__o._M_b4), _M_b5(__o._M_b5)
  {
  }
  explicit _Bind(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5)
  {
  }

  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f))), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3), _M_b4(__o.get()._M_b4), _M_b5(__o.get()._M_b5)
  {
  }

  explicit _Bind(const cxx14::tag<_Functor>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f)), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5)
  {
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()()
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()() const
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
struct _Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6)>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6)> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;
  _B4 _M_b4;
  _B5 _M_b5;
  _B6 _M_b6;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3), _M_b4(__o._M_b4), _M_b5(__o._M_b5), _M_b6(__o._M_b6)
  {
  }
  explicit _Bind(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5), _M_b6(__b6)
  {
  }

  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f))), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3), _M_b4(__o.get()._M_b4), _M_b5(__o.get()._M_b5), _M_b6(__o.get()._M_b6)
  {
  }

  explicit _Bind(const cxx14::tag<_Functor>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f)), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5), _M_b6(__b6)
  {
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()()
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5), _bind_mu(_M_b6));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()() const
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5), _bind_mu(_M_b6));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

};

template <typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
struct _Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7)>
    : public _Weak_result_type<_Functor>
{
  typedef _Bind<_Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7)> __self_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;
  _B4 _M_b4;
  _B5 _M_b5;
  _B6 _M_b6;
  _B7 _M_b7;

public:

  _Bind(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3), _M_b4(__o._M_b4), _M_b5(__o._M_b5), _M_b6(__o._M_b6), _M_b7(__o._M_b7)
  {
  }
  explicit _Bind(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6, const _B7& __b7)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5), _M_b6(__b6), _M_b7(__b7)
  {
  }

  _Bind(const cxx14::tag<__self_type>& __o)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(
          cxx14::tag<_Functor>(__o.get()._M_f))), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3), _M_b4(__o.get()._M_b4), _M_b5(__o.get()._M_b5), _M_b6(__o.get()._M_b6), _M_b7(__o.get()._M_b7)
  {
  }

  explicit _Bind(const cxx14::tag<_Functor>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6, const _B7& __b7)
      : _M_f(detail::callable::_Bind_tag_init<_Functor>::_M_get(__f)), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5), _M_b6(__b6), _M_b7(__b7)
  {
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()()
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5), _bind_mu(_M_b6), _bind_mu(_M_b7));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1), _bind_mu(_M_b7, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2), _bind_mu(_M_b7, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3), _bind_mu(_M_b7, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4), _bind_mu(_M_b7, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  typename _Bind_result_nocall<_Functor, _B0>::type
  operator()() const
  {
    return this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5), _bind_mu(_M_b6), _bind_mu(_M_b7));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, null_type > >::type
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1), _bind_mu(_M_b7, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, null_type > > >::type
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2), _bind_mu(_M_b7, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3), _bind_mu(_M_b7, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4), _bind_mu(_M_b7, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, typelist<_A8, null_type > > > > > > > > >::type
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1), _bind_mu(_M_b7, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2), _bind_mu(_M_b7, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3), _bind_mu(_M_b7, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4), _bind_mu(_M_b7, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

  template <typename _A1>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, null_type > >::type
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1), _bind_mu(_M_b7, __a1));
  }

  template <typename _A1, typename _A2>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, null_type > > >::type
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2), _bind_mu(_M_b7, __a1, __a2));
  }

  template <typename _A1, typename _A2, typename _A3>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, null_type > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3), _bind_mu(_M_b7, __a1, __a2, __a3));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, null_type > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4), _bind_mu(_M_b7, __a1, __a2, __a3, __a4));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, null_type > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, null_type > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, null_type > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  typename _Bind_result_of<_Functor, _B0, typelist<const _A1, typelist<const _A2, typelist<const _A3, typelist<const _A4, typelist<const _A5, typelist<const _A6, typelist<const _A7, typelist<const _A8, null_type > > > > > > > > >::type
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8));
  }

};

// 显式 bind<R> 的结果转换统一写 `static_cast<_Result>(...)`——R=void 时即
// `static_cast<void>(expr)`，合法丢弃返回值（对齐 libstdc++ `_Bind_result`
// 的 `__invoke_r<void>` 语义）。
template <typename _Result, typename _Functor>
struct _Bind_result<_Result, _Functor()>
{
  typedef _Bind_result<_Result, _Functor()> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f)
  {
  }
  explicit _Bind_result(_Functor __f)
      : _M_f(__f)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f());
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f());
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f());
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f());
  }

};

template <typename _Result, typename _Functor, typename _B0>
struct _Bind_result<_Result, _Functor(_B0)>
{
  typedef _Bind_result<_Result, _Functor(_B0)> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0)
  {
  }
  explicit _Bind_result(_Functor __f, const _B0& __b0)
      : _M_f(__f), _M_b0(__b0)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f), _M_b0(__o.get()._M_b0)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

};

template <typename _Result, typename _Functor, typename _B0, typename _B1>
struct _Bind_result<_Result, _Functor(_B0, _B1)>
{
  typedef _Bind_result<_Result, _Functor(_B0, _B1)> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1)
  {
  }
  explicit _Bind_result(_Functor __f, const _B0& __b0, const _B1& __b1)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

};

template <typename _Result, typename _Functor, typename _B0, typename _B1, typename _B2>
struct _Bind_result<_Result, _Functor(_B0, _B1, _B2)>
{
  typedef _Bind_result<_Result, _Functor(_B0, _B1, _B2)> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2)
  {
  }
  explicit _Bind_result(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

};

template <typename _Result, typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3>
struct _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3)>
{
  typedef _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3)> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3)
  {
  }
  explicit _Bind_result(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

};

template <typename _Result, typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
struct _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3, _B4)>
{
  typedef _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3, _B4)> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;
  _B4 _M_b4;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3), _M_b4(__o._M_b4)
  {
  }
  explicit _Bind_result(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3), _M_b4(__o.get()._M_b4)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

};

template <typename _Result, typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
struct _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3, _B4, _B5)>
{
  typedef _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3, _B4, _B5)> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;
  _B4 _M_b4;
  _B5 _M_b5;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3), _M_b4(__o._M_b4), _M_b5(__o._M_b5)
  {
  }
  explicit _Bind_result(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3), _M_b4(__o.get()._M_b4), _M_b5(__o.get()._M_b5)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

};

template <typename _Result, typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
struct _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6)>
{
  typedef _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6)> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;
  _B4 _M_b4;
  _B5 _M_b5;
  _B6 _M_b6;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3), _M_b4(__o._M_b4), _M_b5(__o._M_b5), _M_b6(__o._M_b6)
  {
  }
  explicit _Bind_result(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5), _M_b6(__b6)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3), _M_b4(__o.get()._M_b4), _M_b5(__o.get()._M_b5), _M_b6(__o.get()._M_b6)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5), _bind_mu(_M_b6)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5), _bind_mu(_M_b6)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

};

template <typename _Result, typename _Functor, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
struct _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7)>
{
  typedef _Bind_result<_Result, _Functor(_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7)> __self_type;
  typedef _Result result_type;

private:
  /* 1.1.3：C++14 libstdc++ 的 _Bind/_Bind_result 以 class 声明，
     `_M_f`/`_M_bound_args` 为私有；且其 move 构造使拷贝赋值被隐式
     删除。C++98 档用 private 未定义声明近似（错误形态为访问错误，
     与 =delete 的「deleted function」诊断不同，登记 P2）。缓存区
     内部实现只由本类模板自身（含 tag 移动构造）访问。 */
  __self_type& operator=(const __self_type&);
  _Functor _M_f;
  _B0 _M_b0;
  _B1 _M_b1;
  _B2 _M_b2;
  _B3 _M_b3;
  _B4 _M_b4;
  _B5 _M_b5;
  _B6 _M_b6;
  _B7 _M_b7;

public:

  _Bind_result(const __self_type& __o)
      : _M_f(__o._M_f), _M_b0(__o._M_b0), _M_b1(__o._M_b1), _M_b2(__o._M_b2), _M_b3(__o._M_b3), _M_b4(__o._M_b4), _M_b5(__o._M_b5), _M_b6(__o._M_b6), _M_b7(__o._M_b7)
  {
  }
  explicit _Bind_result(_Functor __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6, const _B7& __b7)
      : _M_f(__f), _M_b0(__b0), _M_b1(__b1), _M_b2(__b2), _M_b3(__b3), _M_b4(__b4), _M_b5(__b5), _M_b6(__b6), _M_b7(__b7)
  {
  }

  _Bind_result(const cxx14::tag<__self_type>& __o)
      : _M_f(__o.get()._M_f), _M_b0(__o.get()._M_b0), _M_b1(__o.get()._M_b1), _M_b2(__o.get()._M_b2), _M_b3(__o.get()._M_b3), _M_b4(__o.get()._M_b4), _M_b5(__o.get()._M_b5), _M_b6(__o.get()._M_b6), _M_b7(__o.get()._M_b7)
  {
  }

  _Result
  operator()()
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5), _bind_mu(_M_b6), _bind_mu(_M_b7)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1), _bind_mu(_M_b7, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2), _bind_mu(_M_b7, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3), _bind_mu(_M_b7, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4), _bind_mu(_M_b7, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  _Result
  operator()() const
  {
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0), _bind_mu(_M_b1), _bind_mu(_M_b2), _bind_mu(_M_b3), _bind_mu(_M_b4), _bind_mu(_M_b5), _bind_mu(_M_b6), _bind_mu(_M_b7)));
  }

  template <typename _A1>
  _Result
  operator()(_A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1), _bind_mu(_M_b7, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(_A1& __a1, _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2), _bind_mu(_M_b7, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3), _bind_mu(_M_b7, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4), _bind_mu(_M_b7, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(_A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }
  template <typename _A1>
  _Result
  operator()(const _A1& __a1)
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1), _bind_mu(_M_b7, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2)
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2), _bind_mu(_M_b7, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3), _bind_mu(_M_b7, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4), _bind_mu(_M_b7, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8)
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

  template <typename _A1>
  _Result
  operator()(const _A1& __a1) const
  {
    (void)__a1;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1), _bind_mu(_M_b1, __a1), _bind_mu(_M_b2, __a1), _bind_mu(_M_b3, __a1), _bind_mu(_M_b4, __a1), _bind_mu(_M_b5, __a1), _bind_mu(_M_b6, __a1), _bind_mu(_M_b7, __a1)));
  }

  template <typename _A1, typename _A2>
  _Result
  operator()(const _A1& __a1, const _A2& __a2) const
  {
    (void)__a1;
    (void)__a2;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2), _bind_mu(_M_b1, __a1, __a2), _bind_mu(_M_b2, __a1, __a2), _bind_mu(_M_b3, __a1, __a2), _bind_mu(_M_b4, __a1, __a2), _bind_mu(_M_b5, __a1, __a2), _bind_mu(_M_b6, __a1, __a2), _bind_mu(_M_b7, __a1, __a2)));
  }

  template <typename _A1, typename _A2, typename _A3>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3), _bind_mu(_M_b1, __a1, __a2, __a3), _bind_mu(_M_b2, __a1, __a2, __a3), _bind_mu(_M_b3, __a1, __a2, __a3), _bind_mu(_M_b4, __a1, __a2, __a3), _bind_mu(_M_b5, __a1, __a2, __a3), _bind_mu(_M_b6, __a1, __a2, __a3), _bind_mu(_M_b7, __a1, __a2, __a3)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4), _bind_mu(_M_b1, __a1, __a2, __a3, __a4), _bind_mu(_M_b2, __a1, __a2, __a3, __a4), _bind_mu(_M_b3, __a1, __a2, __a3, __a4), _bind_mu(_M_b4, __a1, __a2, __a3, __a4), _bind_mu(_M_b5, __a1, __a2, __a3, __a4), _bind_mu(_M_b6, __a1, __a2, __a3, __a4), _bind_mu(_M_b7, __a1, __a2, __a3, __a4)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7)));
  }

  template <typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  _Result
  operator()(const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8) const
  {
    (void)__a1;
    (void)__a2;
    (void)__a3;
    (void)__a4;
    (void)__a5;
    (void)__a6;
    (void)__a7;
    (void)__a8;
    return static_cast<_Result>(this->_M_f(_bind_mu(_M_b0, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b1, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b2, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b3, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b4, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b5, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b6, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8), _bind_mu(_M_b7, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8)));
  }

};


template <typename _Signature>
struct is_bind_expression<_Bind<_Signature> >
    : public true_type
{
};

template <typename _Result, typename _Signature>
struct is_bind_expression<_Bind_result<_Result, _Signature> >
    : public true_type
{
};

template <typename _Signature>
struct is_bind_expression<const _Bind<_Signature> >
    : public true_type
{
};

template <typename _Result, typename _Signature>
struct is_bind_expression<const _Bind_result<_Result, _Signature> >
    : public true_type
{
};

template <typename _Signature>
struct is_bind_expression<volatile _Bind<_Signature> >
    : public true_type
{
};

template <typename _Result, typename _Signature>
struct is_bind_expression<volatile _Bind_result<_Result, _Signature> >
    : public true_type
{
};

template <typename _Signature>
struct is_bind_expression<const volatile _Bind<_Signature> >
    : public true_type
{
};

template <typename _Result, typename _Signature>
struct is_bind_expression<const volatile _Bind_result<_Result, _Signature> >
    : public true_type
{
};

template <typename _Func>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type()>
bind(const _Func& __f)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type()>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f));
}

template <typename _Func, typename _B0>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type)>
bind(const _Func& __f, const _B0& __b0)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0);
}

template <typename _Func, typename _B0, typename _B1>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1);
}

template <typename _Func, typename _B0, typename _B1, typename _B2>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3, __b4);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3, __b4, __b5);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3, __b4, __b5, __b6);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type, typename decay<const _B7&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6, const _B7& __b7)
{
  return _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type, typename decay<const _B7&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3, __b4, __b5, __b6, __b7);
}

// tag<_Func> 形参族——std::bind(std::move(f), ...) 的 C++98 等价入口
// （move-only 可调用体）。返回 cxx14::rvalue<_Bind<...>> 载体（C++98 无移动
// 构造，见头注释），调用点 direct-init 消费；绑定**实参**仍按值存储、无 tag
// 入口（C++98 无完美转发）。
template <typename _Func>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type()> >
bind(const cxx14::tag<_Func>& __f)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type()> __bind_type;
  __bind_type __bind(__f);
  return cxx14::rvalue<__bind_type>(__bind);
}

template <typename _Func, typename _B0>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type)> >
bind(const cxx14::tag<_Func>& __f, const _B0& __b0)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type)> __bind_type;
  __bind_type __bind(__f, __b0);
  return cxx14::rvalue<__bind_type>(__bind);
}

template <typename _Func, typename _B0, typename _B1>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type)> >
bind(const cxx14::tag<_Func>& __f, const _B0& __b0, const _B1& __b1)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type)> __bind_type;
  __bind_type __bind(__f, __b0, __b1);
  return cxx14::rvalue<__bind_type>(__bind);
}

template <typename _Func, typename _B0, typename _B1, typename _B2>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type)> >
bind(const cxx14::tag<_Func>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type)> __bind_type;
  __bind_type __bind(__f, __b0, __b1, __b2);
  return cxx14::rvalue<__bind_type>(__bind);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type)> >
bind(const cxx14::tag<_Func>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type)> __bind_type;
  __bind_type __bind(__f, __b0, __b1, __b2, __b3);
  return cxx14::rvalue<__bind_type>(__bind);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type)> >
bind(const cxx14::tag<_Func>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type)> __bind_type;
  __bind_type __bind(__f, __b0, __b1, __b2, __b3, __b4);
  return cxx14::rvalue<__bind_type>(__bind);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type)> >
bind(const cxx14::tag<_Func>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type)> __bind_type;
  __bind_type __bind(__f, __b0, __b1, __b2, __b3, __b4, __b5);
  return cxx14::rvalue<__bind_type>(__bind);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type)> >
bind(const cxx14::tag<_Func>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type)> __bind_type;
  __bind_type __bind(__f, __b0, __b1, __b2, __b3, __b4, __b5, __b6);
  return cxx14::rvalue<__bind_type>(__bind);
}

template <typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
cxx14::rvalue<_Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type, typename decay<const _B7&>::type)> >
bind(const cxx14::tag<_Func>& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6, const _B7& __b7)
{
  typedef _Bind<typename _Maybe_wrap_member_pointer<typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type, typename decay<const _B7&>::type)> __bind_type;
  __bind_type __bind(__f, __b0, __b1, __b2, __b3, __b4, __b5, __b6, __b7);
  return cxx14::rvalue<__bind_type>(__bind);
}

// bind<R>() 兼容重载（显式指定结果类型；TR1 起为 libstdc++ 扩展）。
template <typename _Result, typename _Func>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type()>
bind(const _Func& __f)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor()>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f));
}
template <typename _Result, typename _Func, typename _B0>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type(typename decay<const _B0&>::type)>
bind(const _Func& __f, const _B0& __b0)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor(typename decay<const _B0&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0);
}
template <typename _Result, typename _Func, typename _B0, typename _B1>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor(typename decay<const _B0&>::type, typename decay<const _B1&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1);
}
template <typename _Result, typename _Func, typename _B0, typename _B1, typename _B2>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2);
}
template <typename _Result, typename _Func, typename _B0, typename _B1, typename _B2, typename _B3>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3);
}
template <typename _Result, typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3, __b4);
}
template <typename _Result, typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3, __b4, __b5);
}
template <typename _Result, typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3, __b4, __b5, __b6);
}
template <typename _Result, typename _Func, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
_Bind_result<_Result,
             typename _Maybe_wrap_member_pointer<
                 typename decay<_Func>::type>::type(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type, typename decay<const _B7&>::type)>
bind(const _Func& __f, const _B0& __b0, const _B1& __b1, const _B2& __b2, const _B3& __b3, const _B4& __b4, const _B5& __b5, const _B6& __b6, const _B7& __b7)
{
  typedef typename _Maybe_wrap_member_pointer<
      typename decay<_Func>::type>::type _Functor;
  return _Bind_result<_Result, _Functor(typename decay<const _B0&>::type, typename decay<const _B1&>::type, typename decay<const _B2&>::type, typename decay<const _B3&>::type, typename decay<const _B4&>::type, typename decay<const _B5&>::type, typename decay<const _B6&>::type, typename decay<const _B7&>::type)>(
      _Maybe_wrap_member_pointer<_Func>::__do_wrap(__f), __b0, __b1, __b2, __b3, __b4, __b5, __b6, __b7);
}

} // namespace cxx14

#endif // CXX14_FUNCTIONAL_BIND_HPP
