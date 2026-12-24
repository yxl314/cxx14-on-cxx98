// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <functional>（_Mem_fn_traits / _Mem_fn_base / _Mem_fn / mem_fn）（third_party 只读参考），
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
// cxx14/functional/mem_fn.hpp —— C++98 版 mem_fn / _Mem_fn
//
// 来源：GCC 6.4 libstdc++ functional（C++14 分支）_Mem_fn_traits /
// _Mem_fn_base / _Mem_fn / mem_fn 的逐段改造。
// 1.1.4（explicit 版）：`_Mem_fn<_Res _Class::*>` 构造补 `explicit` —— 对齐
// C++14 libstdc++（`_Mem_fn` 继承 `_Mem_fn_base` 的 explicit 构造，
// `functional:595/620/1368`）：成员指针到 `_Mem_fn` 的隐式转换被禁止；
// `mem_fn(pm)` 内部 direct-init 与拷贝/移动不变。
// C++98 词汇替换：变参 _ArgTypes... -> 0~8 元定长特化（>8 元为文档化边界）；
// _Mem_fn_traits_base 改为 <_Res, _Class, _Arity, _Vararg> 四参形态
// （result_type/arity/vararg 语义等价；unary/binary_function 继承无 C++98
// 消费者，按「不可模拟项」跳过，见 docs/cxx14差分-02-STL.md）；引用限定符
// &/&& 的成员函数指针只生成无/const/volatile/const volatile 四种 cv 形态；
// auto/decltype 返回类型 -> _Mem_fn_traits::__result_type；
// std::__invoke -> cxx14::invoke；constexpr 删除。
// 1.1.5（noexcept/异常规范版）：`_Mem_fn_base` 两个构造、`_Mem_fn` explicit
// 构造、`mem_fn` 以 C++98 `CXX14_DETAIL_NOEXCEPT` 恢复无条件 noexcept（GCC 6.4
// functional:596/621/647）；`operator()` 的 `noexcept(noexcept(__invoke(...)))`
// 是条件规范且 GCC 6.4 `__invoke` 无 noexcept，C++98 不可表达，保留空缺并登记 B。
// operator() 的实参不匹配按 SFINAE 处理（A5）：返回类型的门禁 = 对象形态 +
// 元数 + 调用表达式探针，detection idiom（decltype(declval<Fn&>()(Args...))）
// 与 std::mem_fn 一致判不可调用。
#ifndef CXX14_FUNCTIONAL_MEM_FN_HPP
#define CXX14_FUNCTIONAL_MEM_FN_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/detail/arity_macros.hpp>

namespace cxx14
{
namespace detail
{
namespace functional
{

// _Mem_fn 前置声明
template <typename _MemberPointer>
class _Mem_fn;

template <typename _Tp, typename _Class>
_Mem_fn<_Tp _Class::*>
mem_fn(_Tp _Class::*);

// 形参位列表：旧编译器保守档的实参可转换性检查用；缺省位为「不校验」哨兵
// （变参成员函数的变参位、以及元数超出定长 traits 的位）。
struct _Memfn_no_check
{
};

template <typename _A1 = _Memfn_no_check, typename _A2 = _Memfn_no_check,
          typename _A3 = _Memfn_no_check, typename _A4 = _Memfn_no_check,
          typename _A5 = _Memfn_no_check, typename _A6 = _Memfn_no_check,
          typename _A7 = _Memfn_no_check, typename _A8 = _Memfn_no_check>
struct _Memfn_arg_list
{
  typedef _A1 _1;
  typedef _A2 _2;
  typedef _A3 _3;
  typedef _A4 _4;
  typedef _A5 _5;
  typedef _A6 _6;
  typedef _A7 _7;
  typedef _A8 _8;
};

// _Mem_fn_traits_base 的 C++98 定长形态。_Cv 记录成员函数指针 cv 位
// （1=const、2=volatile），_Args 记录形参类型列表。
template <typename _Res, typename _Class, typename _Arity, typename _Vararg,
          int _Cv, typename _Args>
struct _Mem_fn_traits_base
{
  typedef _Res __result_type;
  // 1.1.10（类型/成员属性）：成员函数指针 → 公开嵌套 typedef 所需的类类型。
  typedef _Class __class;
  typedef _Arity __arity;
  typedef _Vararg __vararg;
  typedef integral_constant<int, _Cv> __cv;
  typedef _Args __args;
};

template <typename _Signature>
struct _Mem_fn_traits;

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)()>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type, 0,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type, 0,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type, 0,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type, 0,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type, 0,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type, 0,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type, 1,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type, 1,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type, 1,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type, 1,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type, 1,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type, 1,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type, 2,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type, 2,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type, 2,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type, 2,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type, 2,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type, 2,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)() const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, false_type, 3,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class>
struct _Mem_fn_traits<_Res (_Class::*)(...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 0>, true_type, 3,
          _Memfn_arg_list<> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, false_type, 3,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 1>, true_type, 3,
          _Memfn_arg_list<_A1> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, false_type, 3,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 2>, true_type, 3,
          _Memfn_arg_list<_A1, _A2> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 3>, true_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, ...) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 4>, true_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4> >
{
};

// 成员函数指针 traits 的 5~8 元定长补齐（bind/mem_fn 的 0~8 元公开上限需要完整覆盖）。
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 5>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 6>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 7>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8)>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type, 0,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type, 1,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type, 2,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8> >
{
};
template <typename _Res, typename _Class, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
struct _Mem_fn_traits<_Res (_Class::*)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile>
    : public _Mem_fn_traits_base<_Res, _Class,
          integral_constant<size_t, 8>, false_type, 3,
          _Memfn_arg_list<_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8> >
{
};

// ── 1.1.10（类型/成员属性）：_Mem_fn 的公开嵌套 typedef ───────────────────
// C++14 [func.memfn]/2-3 强制（N4140 20.9.10）：
//   - 无参成员函数指针：argument_type = cv T*、result_type = Ret；
//   - 单参成员函数指针：first_argument_type = cv T*、second_argument_type = T1、
//     result_type = Ret；
//   - 其余（多参/变参/成员数据指针）：不要求 argument_type/first_argument_type/
//     second_argument_type（成员函数 result_type 由 [func.memfn]/1 要求；
//     成员数据指针无 typedef 要求，本库 result_type 为 1.1.5/1.1.9 登记 B）。
// GCC 6.4 经 `_Maybe_unary_or_binary_function<_Res, _CV _Class*, _ArgTypes...>`
// 继承 unary_function/binary_function 暴露同一组 typedef；本库无 unary_function/
// binary_function（D 类不提供），在此按公开嵌套 typedef 直接还原，按**固定形参数**
// 判 arity（`(...)` 变参 0 元 → argument_type；`(_A1, ...)` → first/second；≥2 元
// 仅 result_type），与 GCC 6.4 的 `_ArgTypes...` 列表长度一致。
template <typename _Class, typename _CvConst>
struct _Memfn_class_pointer;

template <typename _Class>
struct _Memfn_class_pointer<_Class, integral_constant<int, 0> >
{
  typedef _Class *type;
};

template <typename _Class>
struct _Memfn_class_pointer<_Class, integral_constant<int, 1> >
{
  typedef const _Class *type;
};

template <typename _Class>
struct _Memfn_class_pointer<_Class, integral_constant<int, 2> >
{
  typedef volatile _Class *type;
};

template <typename _Class>
struct _Memfn_class_pointer<_Class, integral_constant<int, 3> >
{
  typedef const volatile _Class *type;
};

template <typename _Class, typename _Arity, typename _CvConst, typename _Args>
struct _Memfn_public_typedefs
{
};

template <typename _Class, typename _CvConst, typename _Args>
struct _Memfn_public_typedefs<_Class, integral_constant<size_t, 0>, _CvConst,
                             _Args>
{
  typedef typename _Memfn_class_pointer<_Class, _CvConst>::type argument_type;
};

template <typename _Class, typename _CvConst, typename _Args>
struct _Memfn_public_typedefs<_Class, integral_constant<size_t, 1>, _CvConst,
                             _Args>
{
  typedef typename _Memfn_class_pointer<_Class, _CvConst>::type
      first_argument_type;
  typedef typename _Args::_1 second_argument_type;
};

template <typename _MemFunPtr>
struct _Memfn_typedefs_holder
    : public _Memfn_public_typedefs<
          typename _Mem_fn_traits<_MemFunPtr>::__class,
          typename _Mem_fn_traits<_MemFunPtr>::__arity,
          typename _Mem_fn_traits<_MemFunPtr>::__cv,
          typename _Mem_fn_traits<_MemFunPtr>::__args>
{
};

// 临时/const 对象族（const _Obj&）只接受类对象；指针对象与 reference_wrapper
// 对象分别由既有 `_Obj*` / `reference_wrapper<T>` 重载族处理，否则 const 引用
// 绑定会在重载决议中抢走它们并在 _Invoke_obj_get 内硬错。
template <typename _Tp>
struct _Memfn_temp_obj_ok
    : public integral_constant<
          bool,
          !is_pointer<typename remove_cv<_Tp>::type>::value &&
              !_Invoke_is_refwrap<typename remove_cv<_Tp>::type>::value>
{
};

// ── A5：operator() 的 SFINAE 门禁 ─────────────────────────────────────────
//
// std::mem_fn 的 operator() 返回类型由 INVOKE 调用表达式推导，实参不匹配时该
// 候选在重载决议阶段被剔除；本库 C++98 无 decltype，原 operator() 返回
// _Traits::__result_type（与实参无关）→ 任意对象/实参组合都声明良构，
// detection idiom（decltype(declval<Fn&>()(declval<Args>()...))）得到 false
// positive，污染消费方的检测式重载选择（例：成员指针比较器被误判为投影器）。
//
// 门禁 = 对象形态（_Memfn_form_ok）+ 元数（_Memfn_arity_ok，成员函数指针
// traits 精确给出）+ 额外判据（_Memfn_extra_ok_*）+ 调用表达式探针
// （_Memfn_gate_*）。对象形态与元数是 C++98 可判定的必要条件、全平台一致；
// 表达式探针把 `(对象 .* 成员指针)(实参...)` 放进 sizeof 未求值上下文，精确
// 判定转换/cv/引用绑定，但只在 CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE 档可靠
// （GCC>=5 / Clang；老 GCC 硬错、MSVC 误判，见 detail/platform/compiler/traits.hpp）。
// 不可用档（g++ 4.4~4.8 / MSVC）的额外判据用纯类型级条件补齐同一批必要条件：
// 对象（INVOKE 归一后）cv 必须包含成员函数指针 cv，且每个实参从调用形参类型
// 到成员函数形参类型必须可隐式转换（变参成员函数的变参位不校验）；否则旧 g++
// 会在检测式上下文里实例化非法成员函数体（`invalid conversion from
// 'const Widget*' to 'Widget*'`）。判定结果落进返回类型的 enable_if，失败是
// SFINAE 而不是硬错误。

// 带 element_type 的对象（本库智能指针）判定。
template <typename _Tp>
struct _Memfn_has_element_type
{
  template <typename _U>
  static char _S_test(char (*)[sizeof(typename _U::element_type *)]);

  template <typename _U>
  static char (&_S_test(...))[2];

  static const bool value = sizeof(_S_test<_Tp>(0)) == 1;
};

// 对象类别：0=同类/派生类（直接 .*）、1=指针、2=带 element_type 的智能指针、
// 3=reference_wrapper、-1=不能按 INVOKE 归一的对象。
template <typename _Class, typename _Obj>
struct _Memfn_obj_cat
{
  typedef typename remove_cv<_Obj>::type _U;

  static const bool _direct =
      is_same<_U, _Class>::value || is_base_of<_Class, _U>::value;
  static const bool _pointer = is_pointer<_U>::value;
  static const bool _refwrap = _Invoke_is_refwrap<_U>::value;
  static const bool _element = _Memfn_has_element_type<_U>::value;

  enum
  {
    value = _direct ? 0 : _pointer ? 1 : _refwrap ? 3 : _element ? 2 : -1
  };
};

// INVOKE 归一后的对象左值类型（缺失即该对象形态不可 INVOKE）。
template <typename _Class, typename _Obj, int _Cat>
struct _Memfn_obj_access
{
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access<_Class, _Obj, 0>
{
  typedef _Obj type; // 直接对象：cv 原样保留
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access<_Class, _Obj, 1>
{
  typedef typename remove_pointer<typename remove_cv<_Obj>::type>::type type;
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access<_Class, _Obj, 2>
{
  typedef typename remove_cv<_Obj>::type _U;
  typedef typename _U::element_type type;
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access<_Class, _Obj, 3>
{
  typedef typename remove_cv<_Obj>::type _U;
  typedef typename _U::type type;
};

// const/临时对象重载族（形参 const _Obj&）的对象左值类型：只有直接对象可用。
// 智能指针对象经 const 引用时 _Invoke_obj_get 的 deref 回退需要非 const 左值，
// 属既有硬错边界，门禁按不可 INVOKE 处理（失败是 SFINAE）。
template <typename _Class, typename _Obj, int _Cat>
struct _Memfn_obj_access_const
{
};

template <typename _Class, typename _Obj>
struct _Memfn_obj_access_const<_Class, _Obj, 0>
{
  typedef const _Obj type;
};

// 对象归一的可用性：指针/智能指针/包装器最终解引用出的对象不能是 void
// （否则 `declval<void&>` 是硬错误而不是替换失败）。
template <int _Cat, typename _Obj>
struct _Memfn_obj_usable
{
  static const bool value = true;
};

template <typename _Obj>
struct _Memfn_obj_usable<1, _Obj>
{
  static const bool value = !is_void<typename remove_pointer<
      typename remove_cv<_Obj>::type>::type>::value;
};

template <typename _Obj>
struct _Memfn_obj_usable<2, _Obj>
{
  typedef typename remove_cv<_Obj>::type _U;
  static const bool value = !is_void<typename _U::element_type>::value;
};

template <typename _Obj>
struct _Memfn_obj_usable<3, _Obj>
{
  typedef typename remove_cv<_Obj>::type _U;
  static const bool value = !is_void<typename _U::type>::value;
};

// 智能指针对象的 cv 约束：deref 回退按非 const 左值接收对象，带顶层 cv 的
// 智能指针左值不可 INVOKE。
template <int _Cat, typename _Obj>
struct _Memfn_obj_cv_ok
{
  static const bool value = true;
};

template <typename _Obj>
struct _Memfn_obj_cv_ok<2, _Obj>
{
  static const bool value =
      !is_const<_Obj>::value && !is_volatile<_Obj>::value;
};

// 各 operator() 重载族的对象形态是否可接受：
//   0 = _Obj&（直接对象 / 指针 / 智能指针 / reference_wrapper 左值）
//   1 = _Obj*（指针对象）
//   2 = reference_wrapper<_Tp>（按值）
//   3 = const _Obj&（临时/const 对象，仅直接对象）
template <int _Form, typename _MemFunPtr, typename _ObjT>
struct _Memfn_form_ok
{
  typedef typename _Memobj_class<_MemFunPtr>::type _Class;
  typedef _Memfn_obj_cat<_Class, _ObjT> _Cat;

  static const bool value =
      (_Form == 0 && _Cat::value >= 0 &&
       _Memfn_obj_usable<_Cat::value, _ObjT>::value &&
       _Memfn_obj_cv_ok<_Cat::value, _ObjT>::value) ||
      ((_Form == 1 || _Form == 2) && _Cat::value == 0) ||
      (_Form == 3 && _Memfn_temp_obj_ok<_ObjT>::value && _Cat::value == 0);
};

// 调用元数是否可能匹配：成员函数指针由 _Mem_fn_traits 精确给出（变参成员函数
// 按 <= 近似，实参逐个由表达式探针校验）；成员数据指针只接受对象 1 个实参。
template <typename _MemPtr, int _N,
          bool = is_member_function_pointer<_MemPtr>::value>
struct _Memfn_arity_ok
{
  static const bool value = (_N == 0);
};

template <typename _MemPtr, int _N>
struct _Memfn_arity_ok<_MemPtr, _N, true>
{
  static const bool value =
      _Mem_fn_traits<_MemPtr>::__vararg::value
          ? (static_cast<int>(_Mem_fn_traits<_MemPtr>::__arity::value) <= _N)
          : (static_cast<int>(_Mem_fn_traits<_MemPtr>::__arity::value) == _N);
};

// 对象归一类型（对象形态不可接受时无 type）。
template <int _Form, typename _MemFunPtr, typename _ObjT,
          bool = _Memfn_form_ok<_Form, _MemFunPtr, _ObjT>::value>
struct _Memfn_access
{
};

template <typename _MemFunPtr, typename _ObjT>
struct _Memfn_access<0, _MemFunPtr, _ObjT, true>
{
  typedef typename _Memobj_class<_MemFunPtr>::type _Class;
  typedef typename _Memfn_obj_access<
      _Class, _ObjT, _Memfn_obj_cat<_Class, _ObjT>::value>::type type;
};

template <typename _MemFunPtr, typename _ObjT>
struct _Memfn_access<1, _MemFunPtr, _ObjT, true>
{
  typedef _ObjT type; // 指针所指对象
};

template <typename _MemFunPtr, typename _ObjT>
struct _Memfn_access<2, _MemFunPtr, _ObjT, true>
{
  typedef _ObjT type; // reference_wrapper 底层对象
};

template <typename _MemFunPtr, typename _ObjT>
struct _Memfn_access<3, _MemFunPtr, _ObjT, true>
{
  typedef typename _Memobj_class<_MemFunPtr>::type _Class;
  typedef typename _Memfn_obj_access_const<
      _Class, _ObjT, _Memfn_obj_cat<_Class, _ObjT>::value>::type type;
};

// 实参转发形态：0 = _A&（非 const 左值引用）、1 = const _A&（含右值实参）。
template <int _ArgForm, typename _A>
struct _Memfn_arg_ref;

template <typename _A>
struct _Memfn_arg_ref<0, _A>
{
  typedef _A& type;
};

template <typename _A>
struct _Memfn_arg_ref<1, _A>
{
  typedef const _A& type;
};

#if CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

#define CXX14_MEMFN_PROBE_ARGS_1 \
  declval<typename _Memfn_arg_ref<_ArgForm, _A1>::type>()
#define CXX14_MEMFN_PROBE_ARGS_2 \
  CXX14_MEMFN_PROBE_ARGS_1,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A2>::type>()
#define CXX14_MEMFN_PROBE_ARGS_3 \
  CXX14_MEMFN_PROBE_ARGS_2,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A3>::type>()
#define CXX14_MEMFN_PROBE_ARGS_4 \
  CXX14_MEMFN_PROBE_ARGS_3,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A4>::type>()
#define CXX14_MEMFN_PROBE_ARGS_5 \
  CXX14_MEMFN_PROBE_ARGS_4,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A5>::type>()
#define CXX14_MEMFN_PROBE_ARGS_6 \
  CXX14_MEMFN_PROBE_ARGS_5,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A6>::type>()
#define CXX14_MEMFN_PROBE_ARGS_7 \
  CXX14_MEMFN_PROBE_ARGS_6,     \
      declval<typename _Memfn_arg_ref<_ArgForm, _A7>::type>()

// 成员函数调用探针：`(对象 .* 成员指针)(实参...)` 良构 → true。
#define CXX14_MEMFN_DEFINE_PROBE(n)                                           \
  template <int _ArgForm, typename _MemFunPtr, typename _Obj,                 \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_probe_call_##n                                                \
  {                                                                           \
    template <typename _P>                                                    \
    static char _S_test(char (*)[sizeof(                                      \
        ((declval<_Obj &>() .* declval<_P &>())(                              \
             CXX14_MEMFN_PROBE_ARGS_##n),                                     \
         0))]);                                                               \
                                                                              \
    template <typename _P>                                                    \
    static char (&_S_test(...))[2];                                           \
                                                                              \
    static const bool value = sizeof(_S_test<_MemFunPtr>(0)) == 1;            \
  };

CXX14_MEMFN_DEFINE_PROBE(1)
CXX14_MEMFN_DEFINE_PROBE(2)
CXX14_MEMFN_DEFINE_PROBE(3)
CXX14_MEMFN_DEFINE_PROBE(4)
CXX14_MEMFN_DEFINE_PROBE(5)
CXX14_MEMFN_DEFINE_PROBE(6)
CXX14_MEMFN_DEFINE_PROBE(7)

#undef CXX14_MEMFN_DEFINE_PROBE
#undef CXX14_MEMFN_PROBE_ARGS_7
#undef CXX14_MEMFN_PROBE_ARGS_6
#undef CXX14_MEMFN_PROBE_ARGS_5
#undef CXX14_MEMFN_PROBE_ARGS_4
#undef CXX14_MEMFN_PROBE_ARGS_3
#undef CXX14_MEMFN_PROBE_ARGS_2
#undef CXX14_MEMFN_PROBE_ARGS_1

template <int _ArgForm, typename _MemFunPtr, typename _Obj>
struct _Memfn_probe_call_0
{
  template <typename _P>
  static char _S_test(
      char (*)[sizeof(((declval<_Obj &>() .* declval<_P &>())(), 0))]);

  template <typename _P>
  static char (&_S_test(...))[2];

  static const bool value = sizeof(_S_test<_MemFunPtr>(0)) == 1;
};

// 成员数据指针访问探针：`对象 .* 成员指针` 良构 → true。
template <typename _MemObjPtr, typename _Obj>
struct _Memfn_probe_data
{
  template <typename _P>
  static char _S_test(
      /* 取地址使被丢弃的表达式是“指针 prvalue”而不是 volatile 左值：
         旧 clang（3.4）对“丢弃 volatile 左值”报 -Wunused-volatile-lvalue，
         严格档 -Werror 下会编译失败；`&(obj .* pmd)` 仍在不求值上下文完成
         成员指针适用性检查，SFINAE 语义不变。 */
      char (*)[sizeof((&(declval<_Obj &>() .* declval<_P &>()), 0))]);

  template <typename _P>
  static char (&_S_test(...))[2];

  static const bool value = sizeof(_S_test<_MemObjPtr>(0)) == 1;
};

#endif // CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

// 门禁实现：_Gate 为假时短路（不实例化对象归一/探针）；为真时（表达式探针
// 可用档）用探针精确判定，不可用档则 _Gate 即结论。
template <bool _IsMemFun, int _Form, bool _Gate, typename _MemPtr,
          typename _ObjT>
struct _Memfn_gate_0
{
  static const bool value = _Gate;
};

#define CXX14_MEMFN_DEFINE_GATE(n)                                            \
  template <int _Form, int _ArgForm, bool _Gate, typename _MemFunPtr,         \
            typename _ObjT, CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>             \
  struct _Memfn_gate_##n                                                      \
  {                                                                           \
    static const bool value = _Gate;                                          \
  };

CXX14_MEMFN_DEFINE_GATE(1)
CXX14_MEMFN_DEFINE_GATE(2)
CXX14_MEMFN_DEFINE_GATE(3)
CXX14_MEMFN_DEFINE_GATE(4)
CXX14_MEMFN_DEFINE_GATE(5)
CXX14_MEMFN_DEFINE_GATE(6)
CXX14_MEMFN_DEFINE_GATE(7)

#if CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

// 表达式探针可用档：_Gate 为真时继续交给表达式探针。
template <int _Form, typename _MemFunPtr, typename _ObjT>
struct _Memfn_gate_0<true, _Form, true, _MemFunPtr, _ObjT>
{
  static const bool value =
      _Memfn_probe_call_0<
          0, _MemFunPtr,
          typename _Memfn_access<_Form, _MemFunPtr, _ObjT>::type>::value;
};

template <int _Form, typename _MemObjPtr, typename _ObjT>
struct _Memfn_gate_0<false, _Form, true, _MemObjPtr, _ObjT>
{
  static const bool value =
      _Memfn_probe_data<
          _MemObjPtr,
          typename _Memfn_access<_Form, _MemObjPtr, _ObjT>::type>::value;
};

#define CXX14_MEMFN_GATE_IMPL(n)                                              \
  template <int _Form, int _ArgForm, typename _MemFunPtr, typename _ObjT,     \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_gate_##n<                                                     \
      _Form, _ArgForm, true, _MemFunPtr, _ObjT,                               \
      CXX14_FUNCTIONAL_TYPE_PARAMS_##n>                                       \
  {                                                                           \
    static const bool value =                                                 \
        _Memfn_probe_call_##n<                                                \
            _ArgForm, _MemFunPtr,                                             \
            typename _Memfn_access<_Form, _MemFunPtr, _ObjT>::type,           \
            CXX14_FUNCTIONAL_TYPE_PARAMS_##n>::value;                         \
  };

CXX14_MEMFN_GATE_IMPL(1)
CXX14_MEMFN_GATE_IMPL(2)
CXX14_MEMFN_GATE_IMPL(3)
CXX14_MEMFN_GATE_IMPL(4)
CXX14_MEMFN_GATE_IMPL(5)
CXX14_MEMFN_GATE_IMPL(6)
CXX14_MEMFN_GATE_IMPL(7)

#undef CXX14_MEMFN_GATE_IMPL

#endif // CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

#undef CXX14_MEMFN_DEFINE_GATE

// 旧编译器保守档的纯类型级判据（只在表达式探针不可用档参与；探针档为空条件，
// 保持 gate 表达式与消歧语义不变）。
//
// 背景：g++ 4.4 上 `(对象 .* 成员指针)(实参...)` 不能放进 sizeof 做表达式
// SFINAE。若 gate 只判「对象类别 + 元数」，cv 不匹配/实参不可转换的调用会被
// 判为可用；旧 g++ 还会在检测式上下文里实例化被选中的成员函数体，直接硬错
// （invalid conversion from 'const Widget*' to 'Widget*'）。这里用 C++98
// 类型级必要条件补齐：
//   * 对象（INVOKE 归一后）的 cv 必须包含成员函数指针的 cv（cv 只能加不能减）；
//   * 每个实参从调用形参（`_A&` / `const _A&`）到成员函数形参必须可隐式转换
//     （变参成员函数的变参位不校验，C++98 无法命名 "..." 形参）。
#if CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

template <int _Form, int _ArgForm, typename _MemPtr, typename _ObjT>
struct _Memfn_extra_ok_0 : public true_type
{
};

#define CXX14_MEMFN_DEFINE_EXTRA_OK(n)                                        \
  template <int _Form, int _ArgForm, typename _MemFunPtr, typename _ObjT,     \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_extra_ok_##n : public true_type                               \
  {                                                                           \
  };

#else // !CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

// 对象 cv 位：1 = const、2 = volatile。
template <typename _Obj>
struct _Memfn_cv_bits
    : public integral_constant<int, (is_const<_Obj>::value ? 1 : 0) |
                                       (is_volatile<_Obj>::value ? 2 : 0)>
{
};

// 形参位取用；超出定长 traits 的位（变参成员函数的变参位）取不校验哨兵。
template <int _I, typename _List>
struct _Memfn_arg_at
{
  typedef _Memfn_no_check type;
};

template <typename _List>
struct _Memfn_arg_at<1, _List>
{
  typedef typename _List::_1 type;
};

template <typename _List>
struct _Memfn_arg_at<2, _List>
{
  typedef typename _List::_2 type;
};

template <typename _List>
struct _Memfn_arg_at<3, _List>
{
  typedef typename _List::_3 type;
};

template <typename _List>
struct _Memfn_arg_at<4, _List>
{
  typedef typename _List::_4 type;
};

template <typename _List>
struct _Memfn_arg_at<5, _List>
{
  typedef typename _List::_5 type;
};

template <typename _List>
struct _Memfn_arg_at<6, _List>
{
  typedef typename _List::_6 type;
};

template <typename _List>
struct _Memfn_arg_at<7, _List>
{
  typedef typename _List::_7 type;
};

template <typename _List>
struct _Memfn_arg_at<8, _List>
{
  typedef typename _List::_8 type;
};

// 实参 -> 形参可隐式转换（不校验哨兵位恒真）。
template <typename _ArgRef, typename _Param>
struct _Memfn_conv_ok
    : public integral_constant<bool, is_convertible<_ArgRef, _Param>::value>
{
};

template <typename _ArgRef>
struct _Memfn_conv_ok<_ArgRef, _Memfn_no_check> : public true_type
{
};

#define CXX14_MEMFN_CONV_OK(I, A)                                             \
  _Memfn_conv_ok<                                                             \
      typename _Memfn_arg_ref<_ArgForm, A>::type,                             \
      typename _Memfn_arg_at<I, typename _Traits::__args>::type>::value

#define CXX14_MEMFN_DEFINE_ARGS_OK(n)                                         \
  template <typename _MemFunPtr, int _ArgForm,                                \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_args_ok_##n                                                   \
  {                                                                           \
    typedef _Mem_fn_traits<_MemFunPtr> _Traits;                               \
    static const bool value = CXX14_MEMFN_ARGS_EXPR_##n;                      \
  };

#define CXX14_MEMFN_ARGS_EXPR_1 CXX14_MEMFN_CONV_OK(1, _A1)
#define CXX14_MEMFN_ARGS_EXPR_2 \
  CXX14_MEMFN_ARGS_EXPR_1 && CXX14_MEMFN_CONV_OK(2, _A2)
#define CXX14_MEMFN_ARGS_EXPR_3 \
  CXX14_MEMFN_ARGS_EXPR_2 && CXX14_MEMFN_CONV_OK(3, _A3)
#define CXX14_MEMFN_ARGS_EXPR_4 \
  CXX14_MEMFN_ARGS_EXPR_3 && CXX14_MEMFN_CONV_OK(4, _A4)
#define CXX14_MEMFN_ARGS_EXPR_5 \
  CXX14_MEMFN_ARGS_EXPR_4 && CXX14_MEMFN_CONV_OK(5, _A5)
#define CXX14_MEMFN_ARGS_EXPR_6 \
  CXX14_MEMFN_ARGS_EXPR_5 && CXX14_MEMFN_CONV_OK(6, _A6)
#define CXX14_MEMFN_ARGS_EXPR_7 \
  CXX14_MEMFN_ARGS_EXPR_6 && CXX14_MEMFN_CONV_OK(7, _A7)

CXX14_MEMFN_DEFINE_ARGS_OK(1)
CXX14_MEMFN_DEFINE_ARGS_OK(2)
CXX14_MEMFN_DEFINE_ARGS_OK(3)
CXX14_MEMFN_DEFINE_ARGS_OK(4)
CXX14_MEMFN_DEFINE_ARGS_OK(5)
CXX14_MEMFN_DEFINE_ARGS_OK(6)
CXX14_MEMFN_DEFINE_ARGS_OK(7)

#undef CXX14_MEMFN_ARGS_EXPR_7
#undef CXX14_MEMFN_ARGS_EXPR_6
#undef CXX14_MEMFN_ARGS_EXPR_5
#undef CXX14_MEMFN_ARGS_EXPR_4
#undef CXX14_MEMFN_ARGS_EXPR_3
#undef CXX14_MEMFN_ARGS_EXPR_2
#undef CXX14_MEMFN_ARGS_EXPR_1
#undef CXX14_MEMFN_DEFINE_ARGS_OK
#undef CXX14_MEMFN_CONV_OK

// 对象（INVOKE 归一后）cv 必须包含成员函数指针的 cv。
template <int _Form, typename _MemFunPtr, typename _ObjT,
          bool = _Memfn_form_ok<_Form, _MemFunPtr, _ObjT>::value>
struct _Memfn_object_cv_ok
{
  static const bool value = false;
};

template <int _Form, typename _MemFunPtr, typename _ObjT>
struct _Memfn_object_cv_ok<_Form, _MemFunPtr, _ObjT, true>
{
  typedef typename _Memfn_access<_Form, _MemFunPtr, _ObjT>::type _Access;
  typedef _Memfn_cv_bits<_Access> _ObjCv;
  static const bool value =
      ((_ObjCv::value & _Mem_fn_traits<_MemFunPtr>::__cv::value) ==
       _ObjCv::value);
};

// 对象判据：成员函数指针走 cv 检查；成员数据指针只判对象形态。
template <bool _IsMemFun, int _Form, typename _MemPtr, typename _ObjT>
struct _Memfn_obj_ok
    : public integral_constant<bool,
          _Memfn_form_ok<_Form, _MemPtr, _ObjT>::value>
{
};

template <int _Form, typename _MemFunPtr, typename _ObjT>
struct _Memfn_obj_ok<true, _Form, _MemFunPtr, _ObjT>
    : public _Memfn_object_cv_ok<_Form, _MemFunPtr, _ObjT>
{
};

// 0 元（仅对象实参）：对象判据。
template <int _Form, int _ArgForm, typename _MemPtr, typename _ObjT>
struct _Memfn_extra_ok_0
    : public _Memfn_obj_ok<is_member_function_pointer<_MemPtr>::value, _Form,
                           _MemPtr, _ObjT>
{
};

// 1~7 元：对象 cv + 各实参可转换性（本分支只用于成员函数指针）。
#define CXX14_MEMFN_DEFINE_EXTRA_OK(n)                                        \
  template <int _Form, int _ArgForm, typename _MemFunPtr, typename _ObjT,     \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_extra_ok_##n                                                  \
      : public integral_constant<                                             \
            bool,                                                             \
            _Memfn_object_cv_ok<_Form, _MemFunPtr, _ObjT>::value &&           \
                _Memfn_args_ok_##n<_MemFunPtr, _ArgForm,                      \
                                   CXX14_FUNCTIONAL_TYPE_PARAMS_##n>::value>  \
  {                                                                           \
  };

#endif // CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE

CXX14_MEMFN_DEFINE_EXTRA_OK(1)
CXX14_MEMFN_DEFINE_EXTRA_OK(2)
CXX14_MEMFN_DEFINE_EXTRA_OK(3)
CXX14_MEMFN_DEFINE_EXTRA_OK(4)
CXX14_MEMFN_DEFINE_EXTRA_OK(5)
CXX14_MEMFN_DEFINE_EXTRA_OK(6)
CXX14_MEMFN_DEFINE_EXTRA_OK(7)

#undef CXX14_MEMFN_DEFINE_EXTRA_OK

// 0 元入口：成员函数 0 元调用 / 成员数据指针访问。
template <int _Form, int _ArgForm, typename _MemPtr, typename _ObjT>
struct _Memfn_callable_0
    : public _Memfn_gate_0<
          is_member_function_pointer<_MemPtr>::value, _Form,
          _Memfn_form_ok<_Form, _MemPtr, _ObjT>::value &&
              _Memfn_arity_ok<_MemPtr, 0>::value &&
              _Memfn_extra_ok_0<_Form, _ArgForm, _MemPtr, _ObjT>::value,
          _MemPtr, _ObjT>
{
};

// 1~7 元入口（对象 + N 个调用实参）。
#define CXX14_MEMFN_DEFINE_CALLABLE(n)                                        \
  template <int _Form, int _ArgForm, typename _MemFunPtr, typename _ObjT,     \
            CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  struct _Memfn_callable_##n                                                  \
      : public _Memfn_gate_##n<                                               \
            _Form, _ArgForm,                                                  \
            _Memfn_form_ok<_Form, _MemFunPtr, _ObjT>::value &&                \
                _Memfn_arity_ok<_MemFunPtr, n>::value &&                      \
                _Memfn_extra_ok_##n<_Form, _ArgForm, _MemFunPtr, _ObjT,        \
                                    CXX14_FUNCTIONAL_TYPE_PARAMS_##n>::value, \
            _MemFunPtr, _ObjT, CXX14_FUNCTIONAL_TYPE_PARAMS_##n>              \
  {                                                                           \
  };

CXX14_MEMFN_DEFINE_CALLABLE(1)
CXX14_MEMFN_DEFINE_CALLABLE(2)
CXX14_MEMFN_DEFINE_CALLABLE(3)
CXX14_MEMFN_DEFINE_CALLABLE(4)
CXX14_MEMFN_DEFINE_CALLABLE(5)
CXX14_MEMFN_DEFINE_CALLABLE(6)
CXX14_MEMFN_DEFINE_CALLABLE(7)

#undef CXX14_MEMFN_DEFINE_CALLABLE

// operator() 返回类型门禁：_Memfn_callable_N<对象形态, 实参形态, 成员指针,
// 对象类型, 实参类型...>::value。
#define CXX14_MEMFN_CALLABLE(FORM, ARG_FORM, MEMPTR, OBJ, n)                  \
  _Memfn_callable_##n<FORM, ARG_FORM, MEMPTR, OBJ,                            \
                      CXX14_FUNCTIONAL_TYPE_PARAMS_##n>::value
#define CXX14_MEMFN_CALLABLE_0(FORM, ARG_FORM, MEMPTR, OBJ)                   \
  _Memfn_callable_0<FORM, ARG_FORM, MEMPTR, OBJ>::value

// 直接对象族（第一个形参即对象，无独立 _Obj 名）的返回类型门禁：对象为 _A1，
// 调用实参为 _A2.._An。
#define CXX14_MEMFN_DIRECT_1                                                  \
  typename enable_if<_Memfn_callable_0<0, 0, _MemFunPtr, _A1>::value,         \
                     typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_2                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_1<0, 0, _MemFunPtr, _A1, _A2>::value,                   \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_3                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_2<0, 0, _MemFunPtr, _A1, _A2, _A3>::value,              \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_4                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_3<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4>::value,         \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_5                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_4<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4, _A5>::value,    \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_6                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_5<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4, _A5,            \
                        _A6>::value,                                          \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_7                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_6<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4, _A5, _A6,       \
                        _A7>::value,                                          \
      typename _Traits::__result_type>::type
#define CXX14_MEMFN_DIRECT_8                                                  \
  typename enable_if<                                                         \
      _Memfn_callable_7<0, 0, _MemFunPtr, _A1, _A2, _A3, _A4, _A5, _A6,       \
                        _A7, _A8>::value,                                     \
      typename _Traits::__result_type>::type

// _Mem_fn_base：成员函数指针形态。
template <typename _MemFunPtr,
          bool __is_mem_fn = is_member_function_pointer<_MemFunPtr>::value>
class _Mem_fn_base : public _Memfn_typedefs_holder<_MemFunPtr>
{
  typedef _Mem_fn_traits<_MemFunPtr> _Traits;

public:
  typedef typename _Traits::__result_type result_type;

  explicit _Mem_fn_base(_MemFunPtr __pmf) CXX14_DETAIL_NOEXCEPT : _M_pmf(__pmf) { }

#define CXX14_FUNCTIONAL_MEMFN_OP(n)                                          \
  template <CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  CXX14_MEMFN_DIRECT_##n                                                      \
  operator()(CXX14_FUNCTIONAL_REF_PARAMS_##n) const                          \
  {                                                                           \
    return ::cxx14::invoke(_M_pmf, CXX14_FUNCTIONAL_ARG_NAMES_##n);           \
  }

  CXX14_FUNCTIONAL_MEMFN_OP(1)
  CXX14_FUNCTIONAL_MEMFN_OP(2)
  CXX14_FUNCTIONAL_MEMFN_OP(3)
  CXX14_FUNCTIONAL_MEMFN_OP(4)
  CXX14_FUNCTIONAL_MEMFN_OP(5)
  CXX14_FUNCTIONAL_MEMFN_OP(6)
  CXX14_FUNCTIONAL_MEMFN_OP(7)
  CXX14_FUNCTIONAL_MEMFN_OP(8)

#undef CXX14_FUNCTIONAL_MEMFN_OP

// 对象为指针（右值 &obj 也可）时的重载：C++98 无转发引用，指针对象单独
// 提供按值形参（GCC 原文靠 _Args&& 转发统一处理）。
#define CXX14_FUNCTIONAL_MEMFN_PTR_OP(n)                                      \
  template <typename _Obj, CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>              \
  typename enable_if<                                                         \
      CXX14_MEMFN_CALLABLE(1, 0, _MemFunPtr, _Obj, n),                        \
      typename _Traits::__result_type>::type                                  \
  operator()(_Obj* __o, CXX14_FUNCTIONAL_REF_PARAMS_##n) const                \
  {                                                                           \
    return ::cxx14::invoke(_M_pmf, __o, CXX14_FUNCTIONAL_ARG_NAMES_##n);      \
  }

  template <typename _Obj>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(1, 0, _MemFunPtr, _Obj),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o) const
  {
    return ::cxx14::invoke(_M_pmf, __o);
  }

  CXX14_FUNCTIONAL_MEMFN_PTR_OP(1)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(2)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(3)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(4)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(5)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(6)
  CXX14_FUNCTIONAL_MEMFN_PTR_OP(7)

#undef CXX14_FUNCTIONAL_MEMFN_PTR_OP

// 对象为 reference_wrapper（std::ref/cref，含**临时** wrapper）时的重载：
// C++98 无转发引用，prvalue wrapper 绑不到 _A1&，故按值单列。
#define CXX14_FUNCTIONAL_MEMFN_REF_OP(n)                                        template <typename _Tp, CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                 typename enable_if<CXX14_MEMFN_CALLABLE(2, 0, _MemFunPtr, _Tp, n), typename _Traits::__result_type>::type                                               operator()(reference_wrapper<_Tp> __o, CXX14_FUNCTIONAL_REF_PARAMS_##n)           const                                                                     {                                                                               return ::cxx14::invoke(_M_pmf, __o, CXX14_FUNCTIONAL_ARG_NAMES_##n);        }

  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(2, 0, _MemFunPtr, _Tp),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o) const
  {
    return ::cxx14::invoke(_M_pmf, __o);
  }

  CXX14_FUNCTIONAL_MEMFN_REF_OP(1)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(2)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(3)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(4)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(5)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(6)
  CXX14_FUNCTIONAL_MEMFN_REF_OP(7)

#undef CXX14_FUNCTIONAL_MEMFN_REF_OP

// mem_fn 右值/临时量实参重载（const 左值引用族）
//
// C++14 std::mem_fn 的 operator() 用转发引用（_Args&&...）接收实参，右值/临时量
// 实参合法：`mem_fn(&C::m)(sp, 5)`、`mem_fn(&C::add)(C(), 2)`。C++98 无完美
// 转发，原实现只有 `_A&` 形参 → 右值实参无法绑定。
//
// 本组补 const 左值引用族（0~8 元，成员函数分支全部对象形态 + 数据分支临时对象），
// 与 call_once 的修法同形：非 const 左值实参由原 `_A&` 重载精确匹配（引用语义
// 不变），只有含 const 左值/右值实参的调用落到本组；对象侧补 `const _Obj&`
// （临时/const 对象）与 const 引用实参族。**非 const 成员函数作用于临时对象**
// 因 C++98 无法在重载决议区分“const 左值 vs 右值”而仍是边界（std C++14 允许）。
// 实参直接按成员函数形参绑定，不引入额外拷贝/转换，也不改 invoke 重载集
// （对象归一化复用 invoke.hpp 的 _Invoke_obj_get，语义与 `obj.*pmf` 一致）。
//
// 族：A = 对象左值/智能指针左值 + const 引用实参（右值实参可用）；
//     B = 对象指针 + const 引用实参；C = reference_wrapper 对象 + const 引用实参；
//     D = const/临时对象 + 非 const 左值引用实参（保持引用语义）；
//     E = const/临时对象 + const 引用实参。

  template <typename _Obj, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 1),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Obj, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 1),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Tp, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 1),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Obj, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 1),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Obj, typename _A1>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 1),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1);
  }

  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 2),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 2),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Tp, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 2),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 2),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Obj, typename _A1, typename _A2>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 2),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 3),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 3),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 3),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 3),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 3),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 4),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 4),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 4),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 4),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 4),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 5),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 5),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 5),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 5),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 5),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 6),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 6),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 6),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 6),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 6),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(0, 1, _MemFunPtr, _Obj, 7),
      typename _Traits::__result_type>::type
  operator()(_Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<_Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(1, 1, _MemFunPtr, _Obj, 7),
      typename _Traits::__result_type>::type
  operator()(_Obj* __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<_Obj*, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(2, 1, _MemFunPtr, _Tp, 7),
      typename _Traits::__result_type>::type
  operator()(reference_wrapper<_Tp> __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<reference_wrapper<_Tp>, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 0, _MemFunPtr, _Obj, 7),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  template <typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  typename enable_if<
      CXX14_MEMFN_CALLABLE(3, 1, _MemFunPtr, _Obj, 7),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o, const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4, const _A5& __a5, const _A6& __a6, const _A7& __a7) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }

  // 族 D/E 的对象-only 形态：const/临时对象、无调用实参（const 成员函数可用）
  template <typename _Obj>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(3, 0, _MemFunPtr, _Obj),
      typename _Traits::__result_type>::type
  operator()(const _Obj& __o) const
  {
    return ((_Invoke_obj_get<const _Obj, typename _Memobj_class<_MemFunPtr>::type>::__get(__o)).*_M_pmf)();
  }

private:
  _MemFunPtr _M_pmf;
};

// 数据成员分支的“临时/const 类对象”标签：仅当对象不是指针/reference_wrapper
// 时提供 type（惰性求值，避免为不适用对象实例化 _Memobj_ref_result 而硬错）。
template <typename _MemObjPtr, typename _Obj,
          bool = _Memfn_temp_obj_ok<_Obj>::value>
struct _Memfn_data_temp_result
{
};

template <typename _MemObjPtr, typename _Obj>
struct _Memfn_data_temp_result<_MemObjPtr, _Obj, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr, const _Obj>::type type;
};

// 成员数据指针分支的返回类型：对象形态非法时无 type（SFINAE 而不是实例化
// _Memobj_ref_result 的硬错误），合法时按 INVOKE 语义给出 R& / const R&。
template <int _Form, typename _MemObjPtr, typename _Tp,
          bool = _Memfn_form_ok<_Form, _MemObjPtr, _Tp>::value>
struct _Memfn_data_result
{
};

template <typename _MemObjPtr, typename _Tp>
struct _Memfn_data_result<0, _MemObjPtr, _Tp, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr, _Tp>::type type;
};

template <typename _MemObjPtr, typename _Tp>
struct _Memfn_data_result<1, _MemObjPtr, _Tp, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr, _Tp>::type type;
};

template <typename _MemObjPtr, typename _Tp>
struct _Memfn_data_result<2, _MemObjPtr, _Tp, true>
{
  typedef typename _Memobj_ref_result<_MemObjPtr,
                                      reference_wrapper<_Tp> >::type type;
};

template <typename _MemObjPtr, typename _Tp>
struct _Memfn_data_result<3, _MemObjPtr, _Tp, true>
{
  typedef typename _Memfn_data_temp_result<_MemObjPtr, _Tp>::type type;
};

// 成员对象指针形态。
// C++98 无 auto/decltype：_Memobj_ref/_Memobj_ref_result（invoke.hpp）从
// 成员指针类型 + 对象形态（含 const / 智能指针）推导引用类型。
template <typename _MemObjPtr>
class _Mem_fn_base<_MemObjPtr, false>
{
  typedef integral_constant<size_t, 0> _Arity;
  typedef false_type _Varargs;

public:
  // GCC 的 _Mem_fn 数据分支无 result_type，而其 C++14 版 operator() 用 decltype
  // 推导返回类型，故 std::bind(&C::m, _1)(obj) 返回 R&。C++98 无法按调用推导弱
  // 结果类型，这里补充 R& 让 bind 可用；代价：const 对象调用需 const R&
  // （此时返回类型不符，属已知限制）。
  typedef typename _Memobj_result<_MemObjPtr>::type result_type;

  explicit _Mem_fn_base(_MemObjPtr __pm) CXX14_DETAIL_NOEXCEPT : _M_pm(__pm) { }

  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(0, 0, _MemObjPtr, _Tp),
      typename _Memfn_data_result<0, _MemObjPtr, _Tp>::type>::type
  operator()(_Tp& __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(1, 0, _MemObjPtr, _Tp),
      typename _Memfn_data_result<1, _MemObjPtr, _Tp>::type>::type
  operator()(_Tp* __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  // 临时 reference_wrapper 对象
  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(2, 0, _MemObjPtr, _Tp),
      typename _Memfn_data_result<2, _MemObjPtr, _Tp>::type>::type
  operator()(reference_wrapper<_Tp> __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

  // 临时/const 对象（std::mem_fn(&C::m)(C()) 合法）：对象按 const 左值绑定，
  // 返回 const R&（std C++14 对右值对象为 R&&；值语义一致，引用 const 性更严格）。
  template <typename _Tp>
  typename enable_if<
      CXX14_MEMFN_CALLABLE_0(3, 0, _MemObjPtr, _Tp),
      typename _Memfn_data_result<3, _MemObjPtr, _Tp>::type>::type
  operator()(const _Tp& __obj) const
  {
    return ::cxx14::invoke(_M_pm, __obj);
  }

private:
  _MemObjPtr _M_pm;
};

template <typename _Res, typename _Class>
class _Mem_fn<_Res _Class::*> : public _Mem_fn_base<_Res _Class::*>
{
 public:
  // 1.1.4（explicit）：C++14 `_Mem_fn` 继承 `_Mem_fn_base` 的 explicit 构造
  // （GCC 6.4 `functional:595/620/1368`），成员指针到 `_Mem_fn` 的隐式转换被
  // 禁止；`mem_fn(pm)` 内部 direct-init 不受影响。
  explicit _Mem_fn(_Res _Class::*__pm) CXX14_DETAIL_NOEXCEPT
      : _Mem_fn_base<_Res _Class::*>(__pm) { }
};

#undef CXX14_MEMFN_CALLABLE_0
#undef CXX14_MEMFN_CALLABLE
#undef CXX14_MEMFN_DIRECT_1
#undef CXX14_MEMFN_DIRECT_2
#undef CXX14_MEMFN_DIRECT_3
#undef CXX14_MEMFN_DIRECT_4
#undef CXX14_MEMFN_DIRECT_5
#undef CXX14_MEMFN_DIRECT_6
#undef CXX14_MEMFN_DIRECT_7
#undef CXX14_MEMFN_DIRECT_8

} // namespace functional
} // namespace detail

template <typename _Tp, typename _Class>
inline detail::functional::_Mem_fn<_Tp _Class::*>
mem_fn(_Tp _Class::*__pm) CXX14_DETAIL_NOEXCEPT
{
  return detail::functional::_Mem_fn<_Tp _Class::*>(__pm);
}

} // namespace cxx14

#endif // CXX14_FUNCTIONAL_MEM_FN_HPP
