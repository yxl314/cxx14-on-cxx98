// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <functional>（__inv_unwrap / __invoke_impl / __invoke）（third_party 只读参考），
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
// cxx14/functional/invoke.hpp —— C++98 版 invoke / __invoke
//
// 来源：GCC 6.4 libstdc++ functional（C++14 分支）的 __inv_unwrap /
// __invoke_impl / __invoke；本库把内部 __invoke 提升为公开 cxx14::invoke（供
// thread/async/bind/refwrap 使用），类名/调用分派标签逐字保留。
// C++98 词汇替换（见 docs/cxx14差分-02-STL.md）：变参 _Args&&... -> 0~8 元定长
// 重载；转发引用 -> 可调用对象按 _Fn& / const _Fn& 两种引用形态，实参按左值引用
// （C++98 无完美转发，无法绑定右值实参；需要移动时由调用方显式用
// cxx14::tag/rvalue）；decltype/result_of 返回类型 -> _Weak_result_type（函数对象
// 需 result_type，函数/成员函数指针由类型本身推导）；noexcept 删除。
#ifndef CXX14_FUNCTIONAL_INVOKE_HPP
#define CXX14_FUNCTIONAL_INVOKE_HPP 1

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/result_of.hpp>

namespace cxx14
{

// reference_wrapper 的前置声明（定义见 reference_wrapper.hpp）
template <typename _Tp>
class reference_wrapper;

namespace detail
{
namespace functional
{

// GCC 6.4 bits/invoke.h / type_traits 的调用类型标签（同名保留）。
struct __invoke_memfun_ref
{
};
struct __invoke_memfun_deref
{
};
struct __invoke_memobj_ref
{
};
struct __invoke_memobj_deref
{
};

// C++11 的 __inv_unwrap（reference_wrapper -> 左值引用）；C++98 用偏特化。
template <typename _Tp>
struct __inv_unwrap
{
  typedef _Tp type;
};

template <typename _Tp>
struct __inv_unwrap<reference_wrapper<_Tp> >
{
  typedef _Tp& type;
};

// 对象形态归一化（GCC 6.4 type_traits 中 __invoke 的 __invoke_memfun_ref /
// __invoke_memfun_deref / __invoke_memobj_ref / __invoke_memobj_deref 分派，
// C++98 用 traits 显式化）：
//   1) 对象是成员指针的类 T 或 T 的派生类（含 cv）      -> (t1.*f)
//      —— 对应 [func.require]/1 第 1 条；
//   2) 对象是 T* / reference_wrapper<T>                 -> (*t1).*f / t1.get()
//   3) 其它“指针型”类对象（shared_ptr/unique_ptr/auto_ptr 等带 element_type
//      的智能指针）                                    -> ((*t1).*f)
//      —— C++14 INVOKE 的 deref 回退（mem_fn/bind 支持 shared_ptr 对象）。
//      GCC 6.4 靠表达式 SFINAE + decltype 选择 memfun_ref
//      还是 memfun_deref；C++98 无 decltype，故用 is_same/is_base_of 判定 1)，
//      其余走 3)（指针型对象必须带 element_type，否则与 std 一样是硬错误）。
template <typename _Tp, typename _C>
struct _Invoke_obj_direct
    : public integral_constant<
          bool, is_same<typename remove_cv<_Tp>::type, _C>::value ||
                    is_base_of<_C, typename remove_cv<_Tp>::type>::value>
{
};

// 解引用档（deref 回退）：指针 / reference_wrapper / 带 element_type 的智能指针。
template <typename _Tp>
struct _Invoke_obj_deref
{
  typedef typename _Tp::element_type& type;

  static type
  __get(_Tp& __t)
  {
    return *__t;
  }
};

template <typename _Tp>
struct _Invoke_obj_deref<_Tp*>
{
  typedef _Tp& type;

  static type
  __get(_Tp* __t)
  {
    return *__t;
  }
};

template <typename _Tp>
struct _Invoke_obj_deref<reference_wrapper<_Tp> >
{
  typedef _Tp& type;

  static type
  __get(reference_wrapper<_Tp> __t)
  {
    return __t.get();
  }
};

// 对象到“参与 .* / ->* 的左值”的归一：
//   true  档：对象本身（T/派生类，含 cv）——直接 .*
//   false 档：按 C++14 INVOKE 回退解引用（*t1）
template <typename _Tp, typename _C, bool = _Invoke_obj_direct<_Tp, _C>::value>
struct _Invoke_obj_get
    : public _Invoke_obj_deref<typename remove_cv<_Tp>::type>
{
  /* call_once（以及直接 invoke）的实参经 const 转发后，指针/reference_wrapper
     对象会带**顶层 const**（如 `C* const`）。_Invoke_obj_deref 的偏特化 `_Tp*` /
     `reference_wrapper<_Tp>` 不匹配 cv 限定形态（顶层 const 使 `C* const`
     不匹配 `_Tp*`），会落到主模板的 `_Tp::element_type` 分支并报
     “‘C* const’ is not a class, struct, or union type”。这里先 remove_cv
     去掉**顶层** cv（指针所指对象的 const 保留：`const C* const` ->
     `const C*` -> `const C&`），再做 deref 分派。 */
  typedef typename remove_cv<_Tp>::type _Tp_nc;
  typedef typename _Invoke_obj_deref<_Tp_nc>::type type;
  using _Invoke_obj_deref<_Tp_nc>::__get;
};

template <typename _Tp, typename _C>
struct _Invoke_obj_get<_Tp, _C, true>
{
  typedef _Tp& type;

  static type
  __get(_Tp& __t)
  {
    return __t;
  }
};

// 成员数据指针：由“对象形态”计算访问结果类型（_R& / const _R& /
// volatile _R& / const volatile _R&）。
template <typename _MemObjPtr>
struct _Memobj_class;

template <typename _R, typename _C>
struct _Memobj_class<_R _C::*>
{
  typedef _C type;
};

template <typename _MemObjPtr, typename _Obj>
struct _Memobj_ref;

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, _Obj>
{
  typedef _R& type;
};

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, const _Obj>
{
  typedef const _R& type;
};

// C++14 [func.require]/1 中 INVOKE(PMD, obj) 的结果类型是“成员类型 cv + 对象
// cv”限定的 _Res 左值引用——volatile 对象与 const volatile 对象分别得
// volatile _R& / const volatile _R&；缺这两个分支时它们落到无 type 的主模板
// → invoke/mem_fn/ref 硬错。`const volatile _Obj` 比 `const _Obj` /
// `volatile _Obj` 都更特化，偏序唯一。
template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, volatile _Obj>
{
  typedef volatile _R& type;
};

template <typename _R, typename _C, typename _Obj>
struct _Memobj_ref<_R _C::*, const volatile _Obj>
{
  typedef const volatile _R& type;
};

template <typename _MemObjPtr>
struct _Memobj_result;

template <typename _R, typename _C>
struct _Memobj_result<_R _C::*>
{
  typedef _R& type;
};

// 成员数据指针访问结果类型：先按对象形态取到实际对象左值类型，再按 const
// 性得到 _R& / const _R&（也用于 mem_fn 的成员数据分支返回类型）。
// 门禁：仅成员**数据**指针提供 type（成员函数指针令本重载 SFINAE 退出，
// 避免与成员函数重载产生硬错误/歧义）。
template <typename _MemObjPtr, typename _Obj,
          bool = is_member_object_pointer<_MemObjPtr>::value>
struct _Memobj_ref_result
{
};

template <typename _MemObjPtr, typename _Obj>
struct _Memobj_ref_result<_MemObjPtr, _Obj, true>
{
  typedef typename _Memobj_class<_MemObjPtr>::type _Class;
  typedef typename remove_reference<
      typename _Invoke_obj_get<_Obj, _Class>::type>::type _Objval;
  typedef typename _Memobj_ref<_MemObjPtr, _Objval>::type type;
};

// 通用“成员函数指针”分派重载的返回类型门禁：仅当 _MemPtr 是成员函数指针时
// 提供 type（SFINAE 友好；C++98 无 decltype，用 result_of 弱结果类型取 _Res）。
template <bool, typename _MemPtr>
struct _Memfn_result_if
{
};

template <typename _MemPtr>
struct _Memfn_result_if<true, _MemPtr>
{
  typedef typename _Weak_result_type_or_void<_MemPtr>::type type;
};

// reference_wrapper 判定（避免显式定长成员函数重载与“临时 wrapper”通用重载
// 在具名 wrapper 左值上产生偏序歧义；具名 wrapper 交给通用 _Obj& 重载）。
template <typename _Tp>
struct _Invoke_is_refwrap : public false_type
{
};

template <typename _Tp>
struct _Invoke_is_refwrap<reference_wrapper<_Tp> > : public true_type
{
};

/* 弱结果返回适配（1.0.8 B 收口）：_Res 为 void 时只调用、丢弃结果（契约
   functional.md #13/#17 的弱结果边界）；否则原样返回。C++98 无 decltype /
   if constexpr，“return 非 void 调用”在 void 返回函数里是硬错误，故按 _Res
   做类模板分派。方法模板的 _Fn 形参以 _Fn& 推导：const 可调用体由
   invoke(const _Fn&) 传入时推导为 _Fn = const F，故 const / non-const 两组
   invoke 重载共用同一组辅助函数。 */
template <bool _Void, typename _Res>
struct _Invoke_weak_return;

template <typename _Res>
struct _Invoke_weak_return<false, _Res>
{
  template <typename _Fn>
  static _Res call0(_Fn& __f)
  {
    return __f();
  }
  template <typename _Fn, typename _A1>
  static _Res call1(_Fn& __f, _A1& __a1)
  {
    return __f(__a1);
  }
  template <typename _Fn, typename _A1, typename _A2>
  static _Res call2(_Fn& __f, _A1& __a1, _A2& __a2)
  {
    return __f(__a1, __a2);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3>
  static _Res call3(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
  {
    return __f(__a1, __a2, __a3);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
  static _Res call4(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    return __f(__a1, __a2, __a3, __a4);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  static _Res call5(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    return __f(__a1, __a2, __a3, __a4, __a5);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  static _Res call6(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    return __f(__a1, __a2, __a3, __a4, __a5, __a6);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  static _Res call7(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    return __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  static _Res call8(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    return __f(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }
};

template <typename _Res>
struct _Invoke_weak_return<true, _Res>
{
  template <typename _Fn>
  static void call0(_Fn& __f)
  {
    (void)__f();
  }
  template <typename _Fn, typename _A1>
  static void call1(_Fn& __f, _A1& __a1)
  {
    (void)__f(__a1);
  }
  template <typename _Fn, typename _A1, typename _A2>
  static void call2(_Fn& __f, _A1& __a1, _A2& __a2)
  {
    (void)__f(__a1, __a2);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3>
  static void call3(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
  {
    (void)__f(__a1, __a2, __a3);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
  static void call4(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
  {
    (void)__f(__a1, __a2, __a3, __a4);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
  static void call5(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
  {
    (void)__f(__a1, __a2, __a3, __a4, __a5);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
  static void call6(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
  {
    (void)__f(__a1, __a2, __a3, __a4, __a5, __a6);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
  static void call7(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
  {
    (void)__f(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
  }
  template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
  static void call8(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
  {
    (void)__f(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
  }
};

/// Invoke a callable object.
template <typename _Fn>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call0(__f);
}

template <typename _Fn, typename _A1>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call1(__f, __a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call2(__f, __a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call3(__f, __a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call4(__f, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call5(__f, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call6(__f, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call7(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call8(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _Fn>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call0(__f);
}

template <typename _Fn, typename _A1>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call1(__f, __a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call2(__f, __a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call3(__f, __a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call4(__f, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call5(__f, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call6(__f, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call7(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename enable_if<
    !is_member_pointer<_Fn>::value,
    typename _Weak_result_type_or_void<_Fn>::type>::type
invoke(const _Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  typedef typename _Weak_result_type_or_void<_Fn>::type _Res;
  return _Invoke_weak_return<is_void<_Res>::value, _Res>::call8(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(), _Obj& __o)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)(), _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1), _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1), _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2), _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2), _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8), _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)() const, _Obj& __o)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() const, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1) const, _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) const, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2) const, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) const, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)() volatile, _Obj& __o)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() volatile, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1) volatile, _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) volatile, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2) volatile, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) volatile, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)() const volatile, _Obj& __o)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)();
}

template <typename _R, typename _C, typename _Obj>
_R invoke(_R (_C::*__f)() const volatile, _Obj* __o)
{
  return ((*__o).*__f)();
}

template <typename _R, typename _C, typename _A1, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1) const volatile, _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _Obj>
_R invoke(_R (_C::*__f)(_A1) const volatile, _Obj* __o, _A1& __a1)
{
  return ((*__o).*__f)(__a1);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2) const volatile, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2) const volatile, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((*__o).*__f)(__a1, __a2);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((*__o).*__f)(__a1, __a2, __a3);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
typename enable_if<
    !_Invoke_is_refwrap<typename remove_cv<_Obj>::type>::value,
    _R>::type
invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj, _C>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _R, typename _C, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8, typename _Obj>
_R invoke(_R (_C::*__f)(_A1, _A2, _A3, _A4, _A5, _A6, _A7, _A8) const volatile, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((*__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

// 成员函数指针：通用分派重载（不区分 cv / 变参，按“调用实参个数” 0~8 展开）。
// 显式 cv 形态重载优先；本组覆盖 GCC 6.4 __invoke 能处理而显式定长形态覆盖
// 不到的场合（变参成员函数 R (C::*)(A..., ...)），以及临时 reference_wrapper
// 对象。
// 返回类型经 _Memfn_result_if 做 SFINAE 门禁（非成员函数指针 -> 无 type）。

template <typename _MemPtr, typename _Obj>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)();
}

template <typename _MemPtr, typename _Obj>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o)
{
  return ((__o->*__f))();
}

template <typename _MemPtr, typename _Tp>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o)
{
  return ((__o.get().*__f))();
}

template <typename _MemPtr, typename _Obj, typename _A1>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1);
}

template <typename _MemPtr, typename _Obj, typename _A1>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1)
{
  return ((__o->*__f))(__a1);
}

template <typename _MemPtr, typename _Tp, typename _A1>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1)
{
  return ((__o.get().*__f))(__a1);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2)
{
  return ((__o->*__f))(__a1, __a2);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2)
{
  return ((__o.get().*__f))(__a1, __a2);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((__o->*__f))(__a1, __a2, __a3);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return ((__o.get().*__f))(__a1, __a2, __a3);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4, __a5);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4, __a5);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj& __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return (_Invoke_obj_get<_Obj,
          typename _Memobj_class<_MemPtr>::type>::__get(__o).*__f)(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _MemPtr, typename _Obj, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, _Obj* __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((__o->*__f))(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

template <typename _MemPtr, typename _Tp, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename detail::functional::_Memfn_result_if<
    is_member_function_pointer<_MemPtr>::value, _MemPtr>::type
invoke(_MemPtr __f, reference_wrapper<_Tp> __o, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return ((__o.get().*__f))(__a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}

// 成员数据指针（INVOKE 的 memobj_ref / memobj_deref）：
//   * 直接对象 / 指针型对象 -> 结果 _R& / const _R&（对象 const 感知：
//     const T* 应返回 const R&）；
//   * 指针对象按 (*t1).*f；临时 reference_wrapper 走按值重载。
// 指针型智能指针对象（shared_ptr 等）见 _Invoke_obj_get 的 element_type 回退。
template <typename _R, typename _C, typename _Obj>
typename _Memobj_ref_result<_R _C::*, _Obj>::type
invoke(_R _C::*__f, _Obj& __o)
{
  return _Invoke_obj_get<_Obj, _C>::__get(__o).*__f;
}

template <typename _R, typename _C, typename _Obj>
typename _Memobj_ref_result<_R _C::*, _Obj>::type
invoke(_R _C::*__f, _Obj* __o)
{
  return (*__o).*__f;
}

template <typename _R, typename _C, typename _Tp>
typename _Memobj_ref_result<_R _C::*, reference_wrapper<_Tp> >::type
invoke(_R _C::*__f, reference_wrapper<_Tp> __o)
{
  return __o.get().*__f;
}

template <typename _Fn>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f)
{
  return invoke(__f);
}

template <typename _Fn, typename _A1>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1)
{
  return invoke(__f, __a1);
}

template <typename _Fn, typename _A1, typename _A2>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2)
{
  return invoke(__f, __a1, __a2);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3)
{
  return invoke(__f, __a1, __a2, __a3);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4)
{
  return invoke(__f, __a1, __a2, __a3, __a4);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

template <typename _Fn, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7, typename _A8>
typename _Weak_result_type_or_void<_Fn>::type
__invoke(_Fn& __f, _A1& __a1, _A2& __a2, _A3& __a3, _A4& __a4, _A5& __a5, _A6& __a6, _A7& __a7, _A8& __a8)
{
  return invoke(__f, __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8);
}


} // namespace functional
} // namespace detail

/// Invoke a callable object.
using detail::functional::invoke;

} // namespace cxx14

#endif // CXX14_FUNCTIONAL_INVOKE_HPP
