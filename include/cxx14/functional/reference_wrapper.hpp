// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <functional>（reference_wrapper / ref / cref / _Reference_wrapper_base）（third_party 只读参考），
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
// cxx14/functional/reference_wrapper.hpp —— C++98 版 reference_wrapper / ref / cref
//
// 来源：third_party/gcc-6.4/include/c++/6/functional（C++14 分支）的
// reference_wrapper 类、ref/cref 重载与 _Reference_wrapper_base 的弱结果类型部分。
// 1.1.4（隐式转换版）：补「包装到包装」转换构造
// `reference_wrapper(const reference_wrapper<_Up>&)`（门禁同左值构造：同型或
// 派生 + cv 只增不减）——对齐 C++14 经 `operator _Up&()` 的隐式转换路径：
// `reference_wrapper<const T> r = ref(x);`、`reference_wrapper<Base> r =
// ref(derived);`、`reference_wrapper<const Base> r = ref(derived);` 等。
// 1.1.2（ref 限定属性版）：operator() 在 `_A&` 实参族之外补 `const _A&` 实参族，
// 右值实参/const 左值实参按 const& 近似绑定（C++98 无转发引用，移动语义不模
// 拟，登记 B）；非 const 左值实参仍选 `_A&` 族。返回类型按 const 实参传播
// （成员数据指针元素对 const 对象返回 const R&）。
//
// C++98 词汇替换：构造/赋值 = default 删除 -> 普通成员；operator() 变参 +
// forward -> 0~8 元定长重载（实参按值，与 invoke 一致）；std::invoke ->
// cxx14::invoke。
// 1.1.5（noexcept/异常规范版）：无条件 noexcept 以 C++98 `throw()` 恢复——
// 左值构造、包装到包装转换构造、`operator _Tp&()`、`get()`、`ref`/`cref`
// 四个重载（GCC 6.4 functional:443/454/458/473/479/491/497）。`operator()`
// 不加异常规范：GCC 6.4 该重载无 noexcept，转发用户可调用体可能抛（加
// throw() 会 terminate）；隐式拷贝构造/拷贝赋值本已平凡不抛。
//
// 本类为全库唯一 reference_wrapper 定义（smart_ptr/functional 共享）。
//
// C++14 [refwrap] 的 `reference_wrapper(_Tp&&) = delete`（构造要求左值）与
// `reference_wrapper<T>(const T&)` 拒绝在 C++98 用「只绑定左值的 `_Up&` 形参 +
// cv 门禁」表达（C6-01，见类内构造与 detail::functional::_Refwrap_ctor_ok）。
#ifndef CXX14_FUNCTIONAL_REFERENCE_WRAPPER_HPP
#define CXX14_FUNCTIONAL_REFERENCE_WRAPPER_HPP 1

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/functional/result_of.hpp>
#include <cxx14/functional/invoke.hpp>
#include <cxx14/functional/detail/arity_macros.hpp>

namespace cxx14
{

namespace detail
{
namespace functional
{
// _Reference_wrapper_base 在 C++98 下只需
// 弱结果类型（result_type）传播；嵌套 argument_type 探测依赖表达式 SFINAE，
// C++98 无该能力，按「不可模拟项」跳过（见 docs/cxx14差分-02-STL.md）。
template <typename _Tp>
struct _Reference_wrapper_base : public _Weak_result_type<_Tp>
{
};

// operator() 返回类型：对函数模板参数 _Arg 依赖，避免类实例化时急切求值
// （C++98 无 decltype/auto 返回类型，这是 std::result_of 的等价定长形态）。

// reference_wrapper<PMD> 的 operator() 返回类型必须随**对象实参 cv** 变化
// （C++14 [func.require]/1：INVOKE(PMD, obj) 的结果类型是“成员类型 cv + 对象 cv”
// 限定的 _Res 左值引用）：对象为 const 时得 const _Res&，volatile 对象附加
// volatile，PMD 指向 const 成员时恒含 const。
// _Weak_result_type_impl<_Res _Class::*> 只有可调用体类型、看不到实参 cv，故在带
// _Arg 的 _Refwrap_result 层分派（纯 traits，无表达式 SFINAE，老平台可编译）。
template <typename _Functor>
struct _Refwrap_pmd_member;

template <typename _Res, typename _Class>
struct _Refwrap_pmd_member<_Res _Class::*>
{
  typedef _Res type;
};

// 归一“对象类型”：类/派生对象保持 cv；指针取指向物 cv（顶层 const 属指针本身）；
// reference_wrapper 取底层类型 cv。统一去引用。
template <typename _Arg>
struct _Refwrap_pmd_obj
{
  typedef _Arg type;
};

template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *const>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *volatile>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<_Tp *const volatile>
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<const reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<volatile reference_wrapper<_Tp> >
{
  typedef _Tp type;
};
template <typename _Tp>
struct _Refwrap_pmd_obj<const volatile reference_wrapper<_Tp> >
{
  typedef _Tp type;
};

// 把对象 cv 合并到 _Res 上（4 种组合全特化，避免 conditional 的引用病态）。
template <typename _Res, typename _Obj, bool _C = is_const<_Obj>::value,
          bool _V = is_volatile<_Obj>::value>
struct _Refwrap_pmd_cv;

template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, false, false>
{
  typedef _Res type;
};
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, true, false>
{
  typedef typename add_const<_Res>::type type;
};
// volatile / const volatile 对象实参的返回引用传播 volatile（C++14
// [func.require]/1；与 invoke.hpp 的 _Memobj_ref volatile 特化一致）。
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, false, true>
{
  typedef typename add_volatile<_Res>::type type;
};
template <typename _Res, typename _Obj>
struct _Refwrap_pmd_cv<_Res, _Obj, true, true>
{
  typedef typename add_cv<_Res>::type type;
};

template <typename _Res, typename _Arg>
struct _Refwrap_pmd_result
{
  typedef typename remove_reference<_Arg>::type _Arg0;
  typedef typename _Refwrap_pmd_obj<_Arg0>::type _Obj;
  typedef typename _Refwrap_pmd_cv<_Res, _Obj>::type _ResCv;
  typedef _ResCv &type;
};

// 选择器：仅“成员数据指针”走 PMD 分派，其余保持弱结果类型（PMF 等不受影响）。
template <typename _Functor, typename _Arg,
          bool = is_member_object_pointer<_Functor>::value>
struct _Refwrap_result_select
{
  typedef typename _Weak_result_type_or_void<_Functor>::type type;
};

template <typename _Functor, typename _Arg>
struct _Refwrap_result_select<_Functor, _Arg, true>
    : public _Refwrap_pmd_result<
          typename _Refwrap_pmd_member<_Functor>::type, _Arg>
{
};


template <typename _Functor, typename _Arg>
struct _Refwrap_result : public _Refwrap_result_select<_Functor, _Arg>
{
};

// reference_wrapper 构造用 addressof：
//   * 普通对象类型绕过重载 operator&（C++98 无 std::addressof，用
//     cxx14::addressof）——不能直接写 `&__r`，重载 operator& 会返回诱饵指针；
//   * const 对象类型（reference_wrapper<const T>/cref 路径）用 const_cast 只为
//     保持 `_Tp*` 返回类型（C6-01 后不再有“非 const wrapper 由 const 左值构造”
//     的 const_cast 写 const 路径）；
//   * 函数类型（reference_wrapper<R(A...)>）直接用 `&__r` 取函数指针（函数类型
//     不能 reinterpret_cast 成 char&，且函数没有重载 operator&）。
template <typename _Tp, bool = is_function<_Tp>::value,
          bool = is_const<_Tp>::value>
struct _Refwrap_addressof;

template <typename _Tp>
struct _Refwrap_addressof<_Tp, false, false>
{
  // 普通对象档调唯一实现 cxx14::addressof（绕过重载 operator&）。
  static _Tp*
  get(_Tp& __r)
  {
    return ::cxx14::addressof(__r);
  }
};

template <typename _Tp>
struct _Refwrap_addressof<_Tp, false, true>
{
  static _Tp*
  get(_Tp& __r)
  {
    // _Tp 本身已是 const 限定：addressof 返回 const 指针，const_cast 仅为匹配
    // _Tp* 返回类型（去掉的是 addressof 实现内部的 const volatile，不是对象的 const）。
    return const_cast<_Tp*>(::cxx14::addressof(__r));
  }
};

template <typename _Tp>
struct _Refwrap_addressof<_Tp, true, false>
{
  static _Tp*
  get(_Tp& __r)
  {
    return &__r;
  }
};

// C6-01 构造门禁（C++14 [refwrap] p1 的 C++98 载体）：
//  * 只接受左值：构造形参为 `_Up&`，右值无法推导/绑定 → 临时量在重载决议阶段
//    被拒绝，等价 C++14 `reference_wrapper(_Tp&&) = delete`（C++98 无右值引用，
//    不能用 = delete 表达）；
//  * 不接受比 `_Tp` 更 cv 的实参：`reference_wrapper<T>(const T&)` 会在 _Tp 非
//    const 时把 const 对象 const_cast 成可写 `T*`（写 const 对象 UB），std 同样
//    拒绝；`_Tp` 比实参更 cv 合法（`reference_wrapper<const T>` 从 `T&`/`const T&`
//    构造，cref 路径）；
//  * 派生类左值可构造基类/const 基类 wrapper（与 std 的 `_Tp&` 形参绑定规则
//    一致）。
template <typename _Tp, typename _Up,
          bool = is_class<_Tp>::value && is_class<_Up>::value>
struct _Refwrap_ctor_same_or_derived
{
  static const bool value = is_same<_Tp, _Up>::value;
};

template <typename _Tp, typename _Up>
struct _Refwrap_ctor_same_or_derived<_Tp, _Up, true>
{
  static const bool value =
      is_same<_Tp, _Up>::value || is_base_of<_Tp, _Up>::value;
};

template <typename _Tp, typename _Up>
struct _Refwrap_ctor_ok
{
  typedef typename remove_cv<_Tp>::type _Tp0;
  typedef typename remove_cv<_Up>::type _Up0;
  static const bool value =
      _Refwrap_ctor_same_or_derived<_Tp0, _Up0>::value &&
      (!is_const<_Up>::value || is_const<_Tp>::value) &&
      (!is_volatile<_Up>::value || is_volatile<_Tp>::value);
};

} // namespace functional
} // namespace detail

// 内部 allocator construct 路径（smart_ptr 的 shared_ptr(unique_ptr) 引用删除器
// 控制块）前向声明：该路径经 variadic::construct 就地构造控制块，删除器实参按
// const 引用转交，需要 reference_wrapper 的内部 const 左值构造入口（见类内
// private 构造与 friend）。只做前向声明，不引入 variadic 头依赖。
namespace variadic
{
template <typename _T, typename _TL>
struct construct;
}

template <typename _Tp>
class reference_wrapper
    : public detail::functional::_Reference_wrapper_base<typename remove_cv<_Tp>::type>
{
  _Tp* _M_data;

public:
  typedef _Tp type;

  // C6-01：左值构造入口。`_Up&` 形参只绑定左值（拒绝临时量/右值），
  // `_Refwrap_ctor_ok` 做“同型或派生 + cv 不增”门禁（拒绝 const 左值造出可写
  // wrapper）。C++14 的 `reference_wrapper(_Tp&)` + `reference_wrapper(_Tp&&) =
  // delete` 语义在此一并表达。
  template <typename _Up>
  reference_wrapper(
      _Up& __indata,
      typename enable_if<
          detail::functional::_Refwrap_ctor_ok<_Tp, _Up>::value,
          int>::type = 0) throw()
      : _M_data(detail::functional::_Refwrap_addressof<_Tp>::get(__indata))
  {
  }

  // 1.1.4（隐式转换）：C++14 允许经 `operator _Up&()` 的「包装到包装」隐式
  // 转换：`reference_wrapper<const T> r = ref(x);`、`reference_wrapper<Base> r =
  // ref(derived);`、`reference_wrapper<const Base> r = ref(derived);`（一次
  // 用户定义转换 + 标准绑定/派生转换）。上面的 `_Up&` 模板构造只精确演绎
  // 实参类型，看不到该用户定义转换路径；此处补转换构造：`_Tp`/`_Up` 满足同一
  // 门禁（同型或派生 + cv 只增不减；指针/函数/数组按指针形态）时从
  // `reference_wrapper<_Up>` 构造，指向同一对象。同型时非模板拷贝构造优先。
  template <typename _Up>
  reference_wrapper(
      const reference_wrapper<_Up>& __other,
      typename enable_if<
          detail::functional::_Refwrap_ctor_ok<_Tp, _Up>::value,
          int>::type = 0) throw()
      : _M_data(detail::functional::_Refwrap_addressof<_Tp>::get(__other.get()))
  {
  }

  // 1.1.3（特殊成员/访问控制轮）：C++14 的
  //   reference_wrapper(const reference_wrapper&) = default;
  //   reference_wrapper& operator=(const reference_wrapper&) = default;
  // 在本类改由**隐式特殊成员**承担（C++98 无 =default 语法）：不写拷贝构造/
  // 拷贝赋值，保留编译器生成的逐成员拷贝（仅一个指针成员），从而恢复与 C++14
  // 一致的平凡拷贝（trivially copyable）属性；语义与手写逐成员拷贝相同。
  // 注意：用户声明模板构造不会抑制隐式拷贝构造/拷贝赋值。

  operator _Tp&() const throw() { return this->get(); }

  _Tp&
  get() const throw()
  {
    return *_M_data;
  }

  // reference_wrapper 可调用：GCC 原文 operator() 变参 + forward -> 0~8 元定长。
  typename detail::functional::_Refwrap_result<
      typename remove_cv<_Tp>::type, _Tp>::type
  operator()() const
  {
    return ::cxx14::invoke(this->get());
  }

#define CXX14_FUNCTIONAL_REFWRAP_OP(n)                                        \
  template <CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  typename detail::functional::_Refwrap_result<                               \
      typename remove_cv<_Tp>::type, _A1>::type                               \
  operator()(CXX14_FUNCTIONAL_REF_PARAMS_##n) const                          \
  {                                                                           \
    return ::cxx14::invoke(this->get(), CXX14_FUNCTIONAL_ARG_NAMES_##n);      \
  }

  CXX14_FUNCTIONAL_REFWRAP_OP(1)
  CXX14_FUNCTIONAL_REFWRAP_OP(2)
  CXX14_FUNCTIONAL_REFWRAP_OP(3)
  CXX14_FUNCTIONAL_REFWRAP_OP(4)
  CXX14_FUNCTIONAL_REFWRAP_OP(5)
  CXX14_FUNCTIONAL_REFWRAP_OP(6)
  CXX14_FUNCTIONAL_REFWRAP_OP(7)
  CXX14_FUNCTIONAL_REFWRAP_OP(8)

  // 1.1.2 ref 轮：const 左值引用实参族。C++98 无转发引用，右值实参与显式
  // const 左值实参改由 `const _A&` 近似绑定（不引入移动语义，登记 B）；
  // 返回值类型按 const 实参传播（成员数据指针元素对 const 对象返回 const R&）。
  // 与 `_A&` 族共存：非 const 左值实参选 `_A&` 族（保持可写引用语义），
  // const 左值/右值实参落 `const _A&` 族。
#define CXX14_FUNCTIONAL_REFWRAP_OPC(n)                                       \
  template <CXX14_FUNCTIONAL_TEMPLATE_PARAMS_##n>                             \
  typename detail::functional::_Refwrap_result<                               \
      typename remove_cv<_Tp>::type, const _A1>::type                         \
  operator()(CXX14_FUNCTIONAL_CONSTREF_PARAMS_##n) const                      \
  {                                                                           \
    return ::cxx14::invoke(this->get(), CXX14_FUNCTIONAL_ARG_NAMES_##n);      \
  }

  CXX14_FUNCTIONAL_REFWRAP_OPC(1)
  CXX14_FUNCTIONAL_REFWRAP_OPC(2)
  CXX14_FUNCTIONAL_REFWRAP_OPC(3)
  CXX14_FUNCTIONAL_REFWRAP_OPC(4)
  CXX14_FUNCTIONAL_REFWRAP_OPC(5)
  CXX14_FUNCTIONAL_REFWRAP_OPC(6)
  CXX14_FUNCTIONAL_REFWRAP_OPC(7)
  CXX14_FUNCTIONAL_REFWRAP_OPC(8)

#undef CXX14_FUNCTIONAL_REFWRAP_OPC

private:
  // C6-01 门禁的受控例外（内部路径专用）：smart_ptr 的
  // shared_ptr(unique_ptr<T, D&>) 引用删除器控制块经 variadic::construct 就地
  // 构造，删除器实参在 C++98 定长 construct 里按 const 引用转交，而底层对象
  // 本身非 const（unique_ptr 持有的删除器）。该构造只在 variadic::construct 的
  // 就地构造点可用（friend）；普通用户代码的 const 左值构造会命中 private 访问
  // 错误（编译期拒绝），不会得到 const_cast 写 const 对象的入口。
  // 单独模板 + `is_const<_Up>` 约束：不与非 const 左值的公开构造形成歧义。
  template <typename _Up>
  reference_wrapper(
      _Up& __indata,
      typename enable_if<
          is_const<_Up>::value &&
              is_same<_Tp, typename remove_const<_Up>::type>::value &&
              !is_function<_Tp>::value,
          int>::type = 0)
      : _M_data(detail::functional::_Refwrap_addressof<_Tp>::get(
            const_cast<_Tp&>(__indata)))
  {
  }

  template <typename _T, typename _TL>
  friend struct ::cxx14::variadic::construct;
};

template <typename _Tp>
inline reference_wrapper<_Tp>
ref(_Tp& __t) throw()
{
  return reference_wrapper<_Tp>(__t);
}

template <typename _Tp>
inline reference_wrapper<const _Tp>
cref(const _Tp& __t) throw()
{
  return reference_wrapper<const _Tp>(__t);
}


template <typename _Tp>
inline reference_wrapper<_Tp>
ref(reference_wrapper<_Tp> __t) throw()
{
  return __t;
}


template <typename _Tp>
inline reference_wrapper<const _Tp>
cref(reference_wrapper<_Tp> __t) throw()
{
  return cref(__t.get());
}


} // namespace cxx14

#endif // CXX14_FUNCTIONAL_REFERENCE_WRAPPER_HPP
