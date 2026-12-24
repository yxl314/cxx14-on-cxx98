#ifndef CXX14_TUPLE_TUPLE_HPP
#define CXX14_TUPLE_TUPLE_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/detail/platform/compiler/override_spec.hpp>

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <tuple>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2007-2016 Free Software Foundation, Inc.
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

// cxx14/tuple/tuple.hpp —— tuple（GCC 6.4 <tuple> C++14 参考实现改造）
//
// 来源（third_party/gcc-6.4/include/c++/6/tuple，只读参考；按 C++14 语义落地为
// C++98）。保留 GCC 的类/成员/函数命名与结构：_Head_base / _Tuple_impl（递归继承 +
// EBO）/ tuple / tuple<> 特化 / tuple<_T1,_T2> 偏特化 / tuple_element / tuple_size /
// __get_helper / __tuple_compare / __make_tuple_impl 概念 / tuple_cat / tie /
// forward_as_tuple / _Swallow_assign(ignore) / piecewise_construct。
//
// C++98 词汇替换（其余逐段保留）：namespace std -> cxx14；`template<typename...
// _Elements> class tuple` -> 8 个默认模板形参 `tuple<T0 = null_type, ..., T7 =
// null_type>`（尾部 null_type 剥离后得到 GCC `_Elements...` 类型表，再落到递归
// `_Tuple_impl<0, 类型表>`）；`_Tuple_impl<_Idx, _Head, _Tail...>` ->
// `_Tuple_impl<_Idx, typelist<...> >`（头 + 递归尾，继承结构与 EBO 不变），0~8 元
// 定长特化；变参 ctor/赋值/make_tuple/tie/forward_as_tuple/tuple_cat -> 0~8 元定长
// 重载（>8 元为文档化边界）；`T&&`/`std::move`/`std::forward`/`std::move_if_noexcept`
// -> cxx14::tag<T> / rvalue<T> / move / fwd / move_if_noexcept；constexpr/noexcept/
// =default/=delete/using 别名/auto/decltype/变参展开按 C++98 改写；allocator-extended
// 构造（uses_allocator）跳过并在 docs/cxx14差分-02-STL.md 矩阵记录；
// initializer_list / C++17 以下新增接口不实现（矩阵记录）。
//
// 边界：tuple 元数 0~8；get 的右值形态用 `tag<tuple<...> >` 载体表达（见 get
// 重载注释）；relationship 见文档。

#include <cstddef>
#include <algorithm>	// C++98 标准头：std::swap（tuple 元素交换的 ADL 兜底）

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/container/container.hpp>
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


/* tuple 元素交换的 ADL 兜底：GCC 6.4 _Tuple_impl::_M_swap 用
   `using std::swap; swap(_M_head(...), _M_head(...))`，会命中元素类型的 ADL
   定制 swap。该 helper 必须放在 cxx14 命名空间之外——否则 unqualified 名字
   查找会先找到本库泛型 cxx14::swap，真正的 ADL 定制 swap（以及宿主 std::swap）
   会被遮蔽。 */
namespace cxx14_tuple_swap_detail
{
using ::std::swap;

template <typename _Tp>
inline void adl_swap(_Tp &__a, _Tp &__b)
{
    swap(__a, __b);
}

/* 元素交换兜底策略：供 move_detail::element_swap_dispatch 调用。apply 的
   unqualified swap 查找环境仍在本命名空间内，ADL 定制 swap 与宿主 std::swap 的
   语义与原 adl_swap 完全一致。 */
struct tuple_swap_fallback
{
    template <typename _Tp>
    static void apply(_Tp &__a, _Tp &__b) { adl_swap(__a, __b); }
};
} // namespace cxx14_tuple_swap_detail

namespace cxx14
{

// GCC 6.4 <tuple>/<utility> 的 piecewise_construct_t / piecewise_construct
// （GCC 定义在 bits/stl_pair.h；本库 tuple/utility 两模块都可见，宏守卫防重复）
#ifndef CXX14_PIECEWISE_CONSTRUCT_DEFINED
#define CXX14_PIECEWISE_CONSTRUCT_DEFINED 1
/// piecewise_construct_t
struct piecewise_construct_t
{
#if CXX14_TT_CXX11
    // C++11+：与 utility.hpp 同口径，C++14 [pair.piecewise] / GCC 6.4
    // stl_pair.h:76 为 `explicit piecewise_construct_t() = default;`：
    // 隐式 constexpr、平凡默认构造（1.1.9 F1：此前用户提供 `{}` 使默认
    // 构造非平凡，先包含 tuple 时 trait 与 std/utility-first 不一致）。
    explicit piecewise_construct_t() = default;
#else
    explicit CXX14_DETAIL_CONSTEXPR piecewise_construct_t() CXX14_DETAIL_NOEXCEPT {}
#endif
};
/// piecewise_construct
static CXX14_DETAIL_CONSTEXPR const piecewise_construct_t piecewise_construct = piecewise_construct_t();
#endif

// GCC tuple 前置声明（GCC 6.4 <tuple>: _Head_base / _Tuple_impl / tuple）
template < ::std::size_t _Idx, typename _Head, bool _IsEmptyNotFinal>
struct _Head_base;

template < ::std::size_t _Idx, typename _TL>
struct _Tuple_impl;

template <typename _T0 = null_type, typename _T1 = null_type,
          typename _T2 = null_type, typename _T3 = null_type,
          typename _T4 = null_type, typename _T5 = null_type,
          typename _T6 = null_type, typename _T7 = null_type>
class tuple;

/* make_tuple 需按 C++14 [tuple.creation]/1 解包
   reference_wrapper（__decay_and_strip 特化）；该类型由 functional 模块定义，
   本头只做前向声明（与 tag 同一手法，不引入模块依赖）。 */
template <typename _Tp>
class reference_wrapper;

namespace detail
{

/* 1.1.3：C++98 模板构造/函数 SFINAE 的默认实参防护。
 * C++14 的参与约束写在模板默认实参上（C++11 特性，C++98 不可写），本库改用
 * 「enable_if 形参」。若该形参为 `enable_if<..., int>::type* = 0`，则默认值 0
 * 是空指针常量，会让 C++14 明确禁止的多参调用（tuple<int>(1, 0)、
 * tuple_cat(t, 0) 等）静默可编译。改为**类类型默认实参**后：合法调用由默认
 * 实参 __tuple_ctor_pass() 填充，越权调用里的 0/指针/整数不能转换为空类 ->
 * 重载不可行（与 std 同样拒绝）；约束不满足时 enable_if<false, ...>::type
 * 仍缺失，在模板实参替换阶段 SFINAE 掉（GCC 4.8/15、Clang 的 C++98 档实测，
 * 见 docs/验证/1.1.3/tuple.md）。
 *
 * 1.1.10 P0（task-246）：默认构造显式化。空类默认构造公开时，C++14 下调用
 * 实参 `{}` 空花括号会值初始化该形参（`tuple<int>(1, {})`、
 * `tuple_cat(t, {})` 等越权形态被接受）；改为 `explicit __tuple_ctor_pass()` 后
 * 默认实参处的直接初始化 `detail::__tuple_ctor_pass()` 仍合法，但函数实参
 * `{}`（复制列表初始化）不参与显式默认构造，越权形态被拒（与 C++14 / GCC 6.4
 * 的 `tuple(int, ...)` 元数检查、`tuple_cat` 元数检查一致）。 */
struct __tuple_ctor_pass
{
    explicit CXX14_DETAIL_CONSTEXPR __tuple_ctor_pass() {}
};

#if CXX14_TT_CXX11
/* 1.1.10 P0（task-246）：tuple 主模板默认构造的 C++14 参与约束。
   GCC 6.4 <tuple>:555-598 的 `_TC2` 用两个默认模板实参版本约束零参构造：
   全部元素隐式默认可构造时给隐式版本；全部可默认构造但至少一个仅显式时给
   explicit 版本（`tuple<NoDef>` / `tuple<int&>` 不再声称可默认构造）。
   C++98 无函数模板默认模板实参（且旧 Clang 对默认实参实例化错误按硬错处理，
   见契约 K7-B），故约束仅在 `CXX14_TT_CXX11` 档生效，C++98 档保持无约束
   默认构造并登记 B 分档。

   隐式默认可构造探针与 GCC 6.4 `__is_implicitly_default_constructible`
   （type_traits:1365-1403）同形：`__helper<const _Up&>({})` 以 `{}` 复制
   列表初始化 `const _Up&` 形参，仅隐式默认构造可通过；显式默认构造在替换
   阶段失败、回落到 `__test(...)`。 */
struct __tuple_implicit_default_probe
{
    template <typename _Up>
    static void __helper(const _Up &);

    template <typename _Up>
    static true_type __test(const _Up &,
                            decltype(__helper<const _Up &>({})) * = 0);

    static false_type __test(...);
};

template <typename _Tp, bool = is_default_constructible<_Tp>::value>
struct __tuple_implicitly_default_constructible : false_type
{
};

template <typename _Tp>
struct __tuple_implicitly_default_constructible<_Tp, true>
    : decltype(__tuple_implicit_default_probe::__test(declval<_Tp>()))
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct __tuple_all_default_constructible
    : integral_constant<bool,
          is_default_constructible<_T0>::value &&
              is_default_constructible<_T1>::value &&
              is_default_constructible<_T2>::value &&
              is_default_constructible<_T3>::value &&
              is_default_constructible<_T4>::value &&
              is_default_constructible<_T5>::value &&
              is_default_constructible<_T6>::value &&
              is_default_constructible<_T7>::value>
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct __tuple_all_implicitly_default_constructible
    : integral_constant<bool,
          __tuple_implicitly_default_constructible<_T0>::value &&
              __tuple_implicitly_default_constructible<_T1>::value &&
              __tuple_implicitly_default_constructible<_T2>::value &&
              __tuple_implicitly_default_constructible<_T3>::value &&
              __tuple_implicitly_default_constructible<_T4>::value &&
              __tuple_implicitly_default_constructible<_T5>::value &&
              __tuple_implicitly_default_constructible<_T6>::value &&
              __tuple_implicitly_default_constructible<_T7>::value>
{
};

/* 默认构造约束判定包装：以函数模板形参 `_Dummy` 作为依赖源，使类模板实例化
   时不立即求值 `enable_if`（GCC 6.4 `_TC2<_Dummy>` 同因：零参构造参与约束
   必须延迟到重载决议/替换时）。 */
template <typename _Dummy, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
struct __tuple_default_ctor_implicit_ok
    : __tuple_all_implicitly_default_constructible<
          _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>
{
};

template <typename _Dummy, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
struct __tuple_default_ctor_explicit_ok
    : integral_constant<
          bool,
          __tuple_all_default_constructible<_T0, _T1, _T2, _T3, _T4, _T5,
                                            _T6, _T7>::value &&
              !__tuple_all_implicitly_default_constructible<
                  _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value>
{
};
#endif

/* 形参类型：一般元素 const&，引用元素按引用（C++98 无引用折叠）。
   与变参模块 construct_param / 旧 detail/tuple.hpp 同因同治。 */
template <typename _A>
struct tuple_param
{
    typedef const _A &type;
};

template <typename _A>
struct tuple_param<_A &>
{
    typedef _A &type;
};

/* get() 返回类型（引用折叠规则，见 cxx14::tuple 说明）。 */
template <typename _A>
struct tuple_ref
{
    typedef _A &type;
};

template <typename _A>
struct tuple_ref<_A &>
{
    typedef _A &type;
};

template <typename _A>
struct tuple_cref
{
    typedef const _A &type;
};

template <typename _A>
struct tuple_cref<_A &>
{
    typedef _A &type;
};

/* ------------------------------------------------------------------ */
/* 类型表裁剪：GCC `_Elements...` 在本库用 8 个模板形参 + 尾部 null_type  */
/* 表示；trim 去掉尾部 null_type，得到 GCC 的 _Elements 包。            */
/* ------------------------------------------------------------------ */
template <typename _H, typename _TailTrim>
struct tuple_trim_tail;

template <typename _TL>
struct tuple_trim;

template <>
struct tuple_trim<null_type>
{
    typedef null_type type;
};

template <typename _H, typename _T>
struct tuple_trim<typelist<_H, _T> >
{
    typedef typename tuple_trim<_T>::type _TailTrim;
    typedef typename tuple_trim_tail<_H, _TailTrim>::type type;
};

template <typename _H>
struct tuple_trim_tail<_H, null_type>
{
    typedef typelist<_H, null_type> type;
};

template <typename _H, typename _T, typename _Tail>
struct tuple_trim_tail<_H, typelist<_T, _Tail> >
{
    typedef typelist<_H, typelist<_T, _Tail> > type;
};

template <>
struct tuple_trim_tail<null_type, null_type>
{
    typedef null_type type;
};

/* 8 个模板实参 -> GCC _Elements 类型表（已裁剪尾部 null_type）。 */
template <typename _T0 = null_type, typename _T1 = null_type,
          typename _T2 = null_type, typename _T3 = null_type,
          typename _T4 = null_type, typename _T5 = null_type,
          typename _T6 = null_type, typename _T7 = null_type>
struct tuple_types
{
    typedef typename tuple_trim<
        typelist<_T0,
                 typelist<_T1,
                          typelist<_T2,
                                   typelist<_T3,
                                            typelist<_T4,
                                                     typelist<_T5,
                                                              typelist<_T6,
                                                                       typelist<_T7, null_type> > > > > > > > >::type type;
};

/* tuple 元数（= sizeof...(_Elements) 的 C++98 等价）。 */
template <typename _T0 = null_type, typename _T1 = null_type,
          typename _T2 = null_type, typename _T3 = null_type,
          typename _T4 = null_type, typename _T5 = null_type,
          typename _T6 = null_type, typename _T7 = null_type>
struct tuple_arity
    : tuple_size<typename tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                      _T7>::type>
{
};

/* ------------------------------------------------------------------ */
/* HUNT-R2-E-02：[tuple.cnstr] 逐元素 SFINAE 参与约束的 C++98 落地。     */
/*                                                                      */
/* C++14 的转换构造/赋值/转发构造按 is_constructible / is_convertible /  */
/* is_assignable 逐元素约束参与（GCC 6.4 的 _TC::_ConstructibleTuple /    */
/* _MoveConstructibleTuple 与各 operator= 的 enable_if）；C++98 无变参    */
/* 展开，这里按 typelist 递归逐元素求值。元素级判据优先复用 pair 模块    */
/* 已验证的 detail 探针（唯一实现，见 detail/container/pair.hpp）。      */
/*                                                                      */
/* 编译器能力分档（B 类近似，tuple.md 登记）：                            */
/*   * 精确档（有 __is_constructible/__is_assignable 内建：GCC 10+/新     */
/*     Clang/MSVC）：复用 pair 的直接初始化/赋值探针，trait 与 std 对齐； */
/*   * 老编译器档（无内建：GCC 4.4–9 / 老 Clang）：pair 的直接初始化表达   */
/*     式探针在“同型源 = 私有拷贝构造”形态会硬错误（pair.hpp 已登记该 B   */
/*     类风险，而 tuple 的转换构造在无关重载决议中也会被实例化），故只对  */
/*     非类目标使用库内 is_constructible / is_assignable 近似；类/联合    */
/*     目标（及引用到类、tag 赋值）退化为宽松判真（等价修复前行为，假阳  */
/*     性优先、绝不硬错误）。                                            */
/* 与 std 的差异：条件 explicit 的两套重载仍按“恒非 explicit”近似（       */
/* tuple.md T-01/T-02 已登记），本约束只做“参与/不参与”。                */
/* ------------------------------------------------------------------ */

/* 单个元素“直接初始化”探针（对应 C++14 is_constructible<_To, _Arg>）。 */
#if defined(CXX14_TT_CONSTRUCTIBLE)
template <typename _To, typename _Arg>
struct __tuple_direct_init : __pair_direct_init<_To, _Arg>
{
};
#else
/* 老编译器档的安全判定：只对**非类、非数组/函数**的（含引用）目标使用库内
   is_constructible 近似（标量/指针/枚举/内建引用目标实测与 std 一致）；
   **类/联合目标**（含指向它们的引用）不实例化近似探针——目标类若含“私有构造
   且带默认实参”形态（如 functional::reference_wrapper 的内部控权构造），
   近似探针在 GCC 4.4 上会触发访问硬错误（而 tuple 的转换构造会在无关重载
   决议中被实例化）。类目标退化为宽松判真（等价修复前行为，B 类近似）。 */
template <typename _To>
struct __tuple_safe_probe_target
    : integral_constant<
          bool,
          !is_class<typename remove_cv<
              typename remove_reference<_To>::type>::type>::value &&
              !is_array<typename remove_cv<
                  typename remove_reference<_To>::type>::type>::value &&
              !is_function<typename remove_cv<
                  typename remove_reference<_To>::type>::type>::value>
{
};

template <typename _To, typename _Arg,
          bool = __tuple_safe_probe_target<_To>::value>
struct __tuple_direct_init : true_type
{
};

template <typename _To, typename _Arg>
struct __tuple_direct_init<_To, _Arg, true> : is_constructible<_To, _Arg>
{
};
#endif

/* _To 可由 const _From& 构造（引用元素按 __pair_param 折叠，与 std 的
   is_constructible<To, const From&> 同口径）。 */
template <typename _To, typename _From>
struct __tuple_constructible_from
    : __tuple_direct_init<_To, typename __pair_param<_From>::type>
{
};

/* _To 可由 const tag<From>&（C++14 的 From&& 移动形态）直接初始化。 */
template <typename _To, typename _From>
struct __tuple_tag_constructible_from
    : __tuple_direct_init<
          _To, const tag<typename remove_reference<_From>::type> &>
{
};

/* 单个元素“可赋值”探针（对应 C++14 is_assignable<To&, const From&>）。 */
#if defined(CXX14_TT_ASSIGNABLE)
template <typename _To, typename _From>
struct __tuple_assignable_from : __pair_assignable_from<_To, _From>
{
};
#else
/* 老编译器档：只对非类（含内建引用）目标使用库内 is_assignable 近似；类/联合
   目标与引用到类的目标（tie/ignore、reference_wrapper 等）退化为宽松判真，
   避免近似探针的访问硬错误与假阴性误删（等价修复前行为，B 类近似）。 */
template <typename _To>
struct __tuple_safe_assign_target
    : integral_constant<bool,
                        __tuple_safe_probe_target<_To>::value &&
                            !is_reference<_To>::value>
{
};

template <typename _To, typename _From,
          bool = __tuple_safe_assign_target<_To>::value>
struct __tuple_assignable_from : true_type
{
};

template <typename _To, typename _From>
struct __tuple_assignable_from<_To, _From, true>
    : is_assignable<_To &, typename __pair_param<_From>::type>
{
};
#endif

/* 类型表逐元素“目标元素可由源元素构造”（长度不一致保守判假）。 */
template <typename _TargetTL, typename _SourceTL>
struct __tuple_constructible_list : false_type
{
};

template <>
struct __tuple_constructible_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_constructible_list<typelist<_TH, _TT>, typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_constructible_from<_TH, _SH>::value &&
                            __tuple_constructible_list<_TT, _ST>::value>
{
};

/* 目标元素可由 tag 载体（源元素的“右值”形态）移动构造：
     - 引用元素：tag::get() 返回源 referent 左值，按 __pair_param 折叠判定
       绑定可行性（与 C++14 is_constructible<T&, U&&> 的折叠口径对齐）；
     - 值元素：移动路径（tag<From> 直接初始化，元素有 tag 构造）或拷贝
       回退路径（const From&）任一可行；
     - const 值元素：与 pair 的 __pair_tag_ctor_ok 同口径宽松判真（老编译器
       对 const 目标的 constructible 探针会产生误判/硬错误，pair 侧已登记）。 */
template <typename _To, typename _From,
          bool _IsRef = is_reference<_To>::value>
struct __tuple_tag_constructible_elem
    : integral_constant<
          bool,
          __tuple_constructible_from<_To, _From>::value ||
              __tuple_tag_constructible_from<_To, _From>::value ||
              (is_same<typename remove_cv<_To>::type,
                       typename remove_cv<typename remove_reference<
                           _From>::type>::type>::value &&
               move_detail::has_tag_ctor<
                   typename remove_cv<_To>::type>::value) ||
              (is_const<_To>::value &&
               is_same<typename remove_cv<_To>::type,
                       typename remove_cv<typename remove_reference<
                           _From>::type>::type>::value)>
{
};

template <typename _To, typename _From>
struct __tuple_tag_constructible_elem<_To, _From, true>
    : __tuple_constructible_from<_To, _From>
{
};

/* 类型表逐元素“目标元素可由 tag 源元素移动构造”。 */
template <typename _TargetTL, typename _SourceTL>
struct __tuple_tag_constructible_list : false_type
{
};

template <>
struct __tuple_tag_constructible_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_tag_constructible_list<typelist<_TH, _TT>,
                                      typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_tag_constructible_elem<_TH, _SH>::value &&
                            __tuple_tag_constructible_list<_TT, _ST>::value>
{
};

/* 类型表逐元素“目标元素可由源元素赋值”（对应 C++14
   is_assignable<Ti&, const Ui&>）。 */
template <typename _TargetTL, typename _SourceTL>
struct __tuple_assignable_list : false_type
{
};

template <>
struct __tuple_assignable_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_assignable_list<typelist<_TH, _TT>, typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_assignable_from<_TH, _SH>::value &&
                            __tuple_assignable_list<_TT, _ST>::value>
{
};

/* 目标元素可由 tag 源元素移动赋值（对应 C++14 is_assignable<Ti&, Ui&&>）：
   move_if_noexcept 实际交付 tag<From>（可移动）或 const From&（拷贝回退），
   按两条路径均可行做宽松判定（tuple 的 tag 赋值是库内 C++11 移动赋值的
   载体，语义边界同 move.hpp）。 */
#if defined(CXX14_TT_ASSIGNABLE)
template <typename _To, typename _From, bool _IsRef = is_reference<_To>::value>
struct __tuple_tag_assignable_elem
    : integral_constant<
          bool,
          __tuple_assignable_from<_To, _From>::value ||
              (is_same<typename remove_cv<_To>::type,
                       typename remove_cv<typename remove_reference<
                           _From>::type>::type>::value &&
               __pair_tag_assign_ok<typename remove_cv<_To>::type>::value) ||
              is_assignable<
                  _To &, const tag<typename remove_reference<_From>::type>
                              &>::value>
{
};

template <typename _To, typename _From>
struct __tuple_tag_assignable_elem<_To, _From, true>
    : integral_constant<
          bool,
          __tuple_assignable_from<_To, _From>::value ||
              (is_same<typename remove_cv<
                           typename remove_reference<_To>::type>::type,
                       typename remove_cv<typename remove_reference<
                           _From>::type>::type>::value &&
               __pair_tag_assign_ok<typename remove_cv<
                   typename remove_reference<_To>::type>::type>::value) ||
              is_assignable<
                  typename remove_reference<_To>::type &,
                  const tag<typename remove_reference<_From>::type> &>::value>
{
};
#else
/* 老编译器档：is_assignable 近似对类/tag 赋值会假阴性（move-only 元素的
   tag 赋值实测被误判），误删合法 tag 赋值 -> 回退路径体内硬错。退化为宽松
   （等价修复前行为；该档 trait 精度按 B 类近似登记）。 */
template <typename _To, typename _From,
          bool _IsRef = is_reference<_To>::value>
struct __tuple_tag_assignable_elem : true_type
{
};
#endif

/* 类型表逐元素“目标元素可由 tag 源元素移动赋值”。 */
template <typename _TargetTL, typename _SourceTL>
struct __tuple_tag_assignable_list : false_type
{
};

template <>
struct __tuple_tag_assignable_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_tag_assignable_list<typelist<_TH, _TT>, typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_tag_assignable_elem<_TH, _SH>::value &&
                            __tuple_tag_assignable_list<_TT, _ST>::value>
{
};

/* 转发构造的单个实参形态：tag<X>/rvalue<X>（C++14 实参 X&& 的 C++98 载体）
   按“移动标记”判定，其余按 const 引用（tuple_forward 的归一）判定。 */
template <typename _To, typename _Arg,
          bool _IsTagForm = move_detail::is_tag_impl<_Arg>::value>
struct __tuple_forward_arg_constructible
    : __tuple_constructible_from<_To, _Arg>
{
};

template <typename _To, typename _X>
struct __tuple_forward_arg_constructible<_To, tag<_X>, true>
    : __tuple_tag_constructible_elem<_To, _X>
{
};

template <typename _To, typename _X>
struct __tuple_forward_arg_constructible<_To, rvalue<_X>, true>
    : __tuple_tag_constructible_elem<_To, _X>
{
};

/* 类型表逐元素“目标元素可由第 i 个转发实参构造”。 */
template <typename _TargetTL, typename _ArgTL>
struct __tuple_forward_constructible_list : false_type
{
};

template <>
struct __tuple_forward_constructible_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _AH, typename _AT>
struct __tuple_forward_constructible_list<typelist<_TH, _TT>,
                                          typelist<_AH, _AT> >
    : integral_constant<
          bool,
          __tuple_forward_arg_constructible<_TH, _AH>::value &&
              __tuple_forward_constructible_list<_TT, _AT>::value>
{
};

/* 1.1.4：条件 explicit 的“隐式可转换”判据（GCC 6.4 _TC::_ImplicitlyConvertibleTuple /
   _TC::_ImplicitlyMoveConvertibleTuple 的 C++98 落地）。C++14 [tuple.cnstr] 的转换
   copy/tag 构造与 pair 构造按逐元素 is_convertible 分为「非 explicit（全部隐式可转
   换）」与「explicit（可构造但至少一个元素非隐式可转换）」两套重载；本库按同形拆分。
   * copy 语义（GCC is_convertible<const From&, To>；From 为引用时 const 折叠）：
     is_convertible<__pair_param<From>::type, To>；
   * tag 移动语义（GCC is_convertible<From&&, To> 的近似）：
       - From 为引用：is_convertible<From, To>；
       - From 为值：is_convertible<const From&, To>（拷贝型隐式转换）或
         is_convertible<const tag<From>&, To>（tag 载体的隐式移动/转换构造）；
   * 转发实参（非 tag）：is_convertible<__pair_param<Arg>::type, To>；tag 实参：
     is_convertible<const X&, To> || is_convertible<const tag<X>&, To>。
   老编译器档的 is_convertible 近似精度同 type_traits 模块已登记口径。 */
template <typename _To, typename _From>
struct __tuple_implicitly_convertible_from
    : __pair_implicitly_convertible_from<_To, _From>
{
};

template <typename _TargetTL, typename _SourceTL>
struct __tuple_implicitly_convertible_list : false_type
{
};

template <>
struct __tuple_implicitly_convertible_list<null_type, null_type> : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_implicitly_convertible_list<typelist<_TH, _TT>,
                                           typelist<_SH, _ST> >
    : integral_constant<bool,
                        __tuple_implicitly_convertible_from<_TH, _SH>::value &&
                            __tuple_implicitly_convertible_list<_TT, _ST>::value>
{
};

template <typename _To, typename _From,
          bool _IsRef = is_reference<_From>::value>
struct __tuple_tag_implicitly_convertible_elem
    : integral_constant<
          bool,
          __pair_implicitly_convertible_from<_To, _From>::value ||
              __pair_tag_constructible<_To, _From>::value>
{
};

template <typename _To, typename _From>
struct __tuple_tag_implicitly_convertible_elem<_To, _From, true>
    : __pair_implicitly_convertible_from<_To, _From>
{
};

template <typename _TargetTL, typename _SourceTL>
struct __tuple_tag_implicitly_convertible_list : false_type
{
};

template <>
struct __tuple_tag_implicitly_convertible_list<null_type, null_type>
    : true_type
{
};

template <typename _TH, typename _TT, typename _SH, typename _ST>
struct __tuple_tag_implicitly_convertible_list<typelist<_TH, _TT>,
                                               typelist<_SH, _ST> >
    : integral_constant<
          bool,
          __tuple_tag_implicitly_convertible_elem<_TH, _SH>::value &&
              __tuple_tag_implicitly_convertible_list<_TT, _ST>::value>
{
};

template <typename _To, typename _Arg,
          bool _IsTagForm = move_detail::is_tag_impl<_Arg>::value>
struct __tuple_forward_arg_implicitly_convertible
    : __pair_implicitly_convertible_from<_To, _Arg>
{
};

template <typename _To, typename _X>
struct __tuple_forward_arg_implicitly_convertible<_To, tag<_X>, true>
    : integral_constant<
          bool,
          __pair_implicitly_convertible_from<_To, _X>::value ||
              __pair_tag_constructible<_To, _X>::value>
{
};

template <typename _To, typename _X>
struct __tuple_forward_arg_implicitly_convertible<_To, rvalue<_X>, true>
    : integral_constant<
          bool,
          __pair_implicitly_convertible_from<_To, _X>::value ||
              __pair_tag_constructible<_To, _X>::value>
{
};

template <typename _TargetTL, typename _ArgTL>
struct __tuple_forward_implicitly_convertible_list : false_type
{
};

template <>
struct __tuple_forward_implicitly_convertible_list<null_type, null_type>
    : true_type
{
};

template <typename _TH, typename _TT, typename _AH, typename _AT>
struct __tuple_forward_implicitly_convertible_list<typelist<_TH, _TT>,
                                                   typelist<_AH, _AT> >
    : integral_constant<
          bool,
          __tuple_forward_arg_implicitly_convertible<_TH, _AH>::value &&
              __tuple_forward_implicitly_convertible_list<_TT, _AT>::value>
{
};

/* 1.1.4：hybrid 逐元素构造的约束（第一实参按 `_A&`/`const _A&` 绑定，其余元素
   按 tuple_param 绑定）。覆盖 GCC 6.4 元素级构造（const _Elements&...）与转发
   构造（_UElements&&...）在 C++98 下的可表达交集：
   - 第一元素：可构造且隐式可转换（左值实参用 _A&，右值/const 实参用 const _A&）；
   - 其余元素：按 tuple_param<Ti>（值元素 const Ti&、引用元素 Ti&）可构造且隐式
     可转换；引用元素因而只接受左值（与 std 的非 const 左值引用绑定一致）。
   all-templated 转发构造在 hybrid 可覆盖时让位（避免二义），只承担 hybrid 无法
   覆盖的形态：tag 载体（move-only）、其余位置的显式转换（explicit 分支）。 */
template <typename _To, typename _A, bool _IsLvalue>
struct __tuple_hybrid_first_ok;

template <typename _To, typename _A>
struct __tuple_hybrid_first_ok<_To, _A, true>
    : integral_constant<
          bool,
          __tuple_direct_init<_To, _A &>::value &&
              __pair_implicitly_convertible_from<_To, _A &>::value>
{
};

template <typename _To, typename _A>
struct __tuple_hybrid_first_ok<_To, _A, false>
    : integral_constant<
          bool,
          __tuple_direct_init<_To, typename __pair_param<_A>::type>::value &&
              __pair_implicitly_convertible_from<_To, _A>::value>
{
};

/* 1.1.5（旧编译器兼容）：hybrid 其余元素的形参是 `tuple_param<T>::type`
   （值元素 `const T&`）。若 T 提供非 explicit 的 `T(const tag<T>&)` 构造，
   则 `tag<T>` 实参可经该转换绑定到临时量 T，再被 hybrid 的 `const T&` 形参
   接住；旧编译器上 `is_convertible<const T&, T>` 为乐观真（无法识别私有
   copy），会让 hybrid 误触 move-only 元素（如 tuple<move_only,move_only>
   从 tag 实参构造时先造临时量、再私拷 → 硬错误）。这里对“可隐式从 tag<T>
   绑定的类元素”关闭 hybrid 的其余位置判定，让 all-templated 路径按 tag
   原样转发（移动入口保留）。现代编译器上该形态本就由 is_convertible 判假，
   此守卫不改变既有分支。 */
/* 嵌套 tuple 元素不走 tag 绑定：旧编译器上 `is_convertible<tag<tuple>, tuple>`
   会实例化 `tuple(typename tuple_param<...>)` 的 hybrid 约束，若元素同型再
   递归回 pair 的直接初始化探针（对 GCC 4.4.7 曾触发 tuple 派生歧义/私有拷贝
   链式硬错）。tuple 元素的 hybrid 由 `__tuple_direct_init`（走 is_constructible）
   与 `__pair_implicitly_convertible_from<tuple,...>`（同型走拷贝探针）判定。 */
template <typename _T>
struct __tuple_is_cxx14_tuple : false_type
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct __tuple_is_cxx14_tuple<
    tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> > : true_type
{
};

template <typename _H, bool _IsRef = is_reference<_H>::value,
          bool _IsTuple =
              __tuple_is_cxx14_tuple<typename remove_cv<_H>::type>::value>
struct __tuple_hybrid_tag_bind : false_type
{
};

template <typename _H>
struct __tuple_hybrid_tag_bind<_H, false, false>
    : is_convertible<tag<_H>, _H>
{
};

template <typename _TL>
struct __tuple_hybrid_rest_ok : false_type
{
};

template <>
struct __tuple_hybrid_rest_ok<null_type> : true_type
{
};

template <typename _H, typename _T>
struct __tuple_hybrid_rest_ok<typelist<_H, _T> >
    : integral_constant<
          bool,
          __tuple_direct_init<_H, typename tuple_param<_H>::type>::value &&
              __pair_implicitly_convertible_from<
                  _H, typename tuple_param<_H>::type>::value &&
              !__tuple_hybrid_tag_bind<_H>::value &&
              __tuple_hybrid_rest_ok<_T>::value>
{
};

/* [tuple.elem] 20.4.2.6/4：get<T>(tuple) 要求 T 在元素类型表
   中**恰好出现一次**。GCC 6.4 用 `__find_exactly_one_t` + `static_assert` 在
   返回类型推导阶段硬错；C++98 没有 static_assert，这里用 SFINAE 在 get 的
   **返回类型**上落地（与 std 同为编译期可见错误，不是函数体里的延迟断言）：
     * T 出现 ≥2 次（歧义）或 0 次（找不到）→ __tuple_get_enable 无 type，
       该重载从重载集移除，调用点报「no matching function」；
     * 恰好 1 次 → type = tuple_ref/tuple_cref<T>::type，行为与 std 一致。
   计数必须数全（不能像 index_of 那样命中即止）。 */
template <typename _TL, typename _Tp>
struct __tuple_occurrences;

template <typename _Tp>
struct __tuple_occurrences<null_type, _Tp>
{
    static const ::std::size_t value = 0;
};

template <typename _H, typename _Tail, typename _Tp>
struct __tuple_occurrences<typelist<_H, _Tail>, _Tp>
{
    static const ::std::size_t value =
        (is_same<_H, _Tp>::value ? 1u : 0u) +
        __tuple_occurrences<_Tail, _Tp>::value;
};

/* cv 限定元素类型表：与 tuple_size/index_of 口径一致转发。 */
template <typename _TL, typename _Tp>
struct __tuple_occurrences<const _TL, _Tp> : __tuple_occurrences<_TL, _Tp>
{
};

template <typename _TL, typename _Tp>
struct __tuple_occurrences<volatile _TL, _Tp> : __tuple_occurrences<_TL, _Tp>
{
};

template <typename _TL, typename _Tp>
struct __tuple_occurrences<const volatile _TL, _Tp>
    : __tuple_occurrences<_TL, _Tp>
{
};

/* C++98 类内 static const 仅提供“常量表达式”，被 odr-use（绑引用/取地址）时
   必须有类外定义；否则 -O0 / 多 TU 链接会 undefined reference（BUG-TUPLE-010，
   1.1.9 按 type_traits BUG-TT-017 同口径补齐）。__tuple_occurrences 是内部探测
   名，不属公开契约；cv 转发偏特化无自有成员，odr-use 落到下列两个定义。 */
template <typename _Tp>
const ::std::size_t __tuple_occurrences<null_type, _Tp>::value;

template <typename _H, typename _Tail, typename _Tp>
const ::std::size_t __tuple_occurrences<typelist<_H, _Tail>, _Tp>::value;

/* get<T> 的返回类型守卫：条件在**模板实参替换**阶段求值，假分支无 type →
   SFINAE 移除 get<T> 重载（与 GCC __find_exactly_one_t 的硬错等价：都是
   编译期、且在重载决议/返回类型推导阶段可见）。 */
template <typename _TL, typename _Tp, typename _T,
          bool = (__tuple_occurrences<_TL, _Tp>::value == 1)>
struct __tuple_get_enable
{
};

template <typename _TL, typename _Tp, typename _T>
struct __tuple_get_enable<_TL, _Tp, _T, true>
{
    typedef _T type;
};

/* 丢弃类型表前 _N 个元素（_Tuple_impl 递归链的“尾类型表”）。 */
template < ::std::size_t _N, typename _TL>
struct tuple_sublist;

template <typename _H, typename _T>
struct tuple_sublist<0, typelist<_H, _T> >
{
    typedef typelist<_H, _T> type;
};

template < ::std::size_t _N, typename _H, typename _T>
struct tuple_sublist<_N, typelist<_H, _T> >
{
    typedef typename tuple_sublist<_N - 1, _T>::type type;
};

/* 第 _NU 层 _Tuple_impl 基类类型：_Tuple_impl<_NU, 从 _NU 开始的类型表>。 */
template < ::std::size_t _NU, typename _TL>
struct tuple_impl_at
{
    typedef _Tuple_impl<_NU, typename tuple_sublist<_NU, _TL>::type> type;
};

/* ------------------------------------------------------------------ */
/* EBO：GCC `__empty_not_final`/`__is_empty_non_tuple`。C++98 无 final， */
/* 且不能从引用/内建/cv 类型继承——这里对 is_class 且非 cv、非 final、   */
/* is_empty 且非 tuple 的类型启用 EBO（final 类不能作基类；T0           */
/* `CXX14_DETAIL_IS_FINAL` 在 C++98 回退 0，C++11+ 走 `__is_final`）。   */
/* ------------------------------------------------------------------ */
template <typename _Tp>
struct __is_empty_non_tuple : is_empty<_Tp>
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct __is_empty_non_tuple<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >
    : false_type
{
};

template <typename _Tp>
struct __empty_not_final
    : integral_constant<bool, is_class<_Tp>::value && !is_const<_Tp>::value &&
                    !is_volatile<_Tp>::value &&
                    !CXX14_DETAIL_IS_FINAL(_Tp) &&
                    __is_empty_non_tuple<_Tp>::value>
{
};

/* tuple 类型识别（GCC _TC::_NotSameTuple 的近似）：用于转发构造/赋值的约束。 */
template <typename _Tp>
struct is_tuple_type : false_type
{
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct is_tuple_type<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >
    : true_type
{
};

/* 转发实参：值/const 引用原样传 const&；tag<X> 载体按 tag 传递（由元素
   构造函数用 move_if_noexcept 决定移动/拷贝）。GCC 的 _UHead&& 在 C++98
   无法表达，用 tag 与 const& 两个入口等价落地。 */
template <typename _A>
struct tuple_forward
{
    typedef const _A &type;
    static CXX14_DETAIL_CONSTEXPR type get(const _A &__a) { return __a; }
};

template <typename _X>
struct tuple_forward<tag<_X> >
{
    typedef tag<_X> type;
    static CXX14_DETAIL_CONSTEXPR type get(const tag<_X> &__a) { return __a; }
};

/* 1.1.4：转发构造实参到 `_Tuple_impl` 的归一。
   - 值元素：原样传递实参（左值/const 引用），由 `_Tuple_impl` 的元素级构造
     （隐式转换）或转发构造（is_constructible 直接初始化，支持 explicit 元素构造）
     完成；
   - 引用元素：显式 `static_cast<tuple_param<To>::type>`，让 `_Tuple_impl` 的
     元素级引用绑定（而非按值转发）选中——`tuple<int&> t = x` 绑定原 referent，
     `tuple<const int&> t = x` 不再绑定到按值形参副本（修复悬垂），
     `tuple<const long&> t = x` 按 std 绑定转换临时量。 */
template <typename _To, bool _IsRef = is_reference<_To>::value>
struct __tuple_forward_arg_get
{
    template <typename _A>
    static CXX14_DETAIL_CONSTEXPR _A &get(_A &__a) { return __a; }

    template <typename _A>
    static CXX14_DETAIL_CONSTEXPR const _A &get(const _A &__a) { return __a; }
};

template <typename _To>
struct __tuple_forward_arg_get<_To, true>
{
    template <typename _A>
    static CXX14_DETAIL_CONSTEXPR typename tuple_param<_To>::type get(_A &__a)
    {
        return static_cast<typename tuple_param<_To>::type>(__a);
    }

    template <typename _A>
    static CXX14_DETAIL_CONSTEXPR typename tuple_param<_To>::type get(const _A &__a)
    {
        return static_cast<typename tuple_param<_To>::type>(__a);
    }

    /* tag 载体（如 make_tuple(ref(x)) 的 tag<reference_wrapper<T>>）原样透传给
       `_Tuple_impl` 的 tag 构造，由引用元素载体/tag 构造绑定 referent。 */
    template <typename _X>
    static CXX14_DETAIL_CONSTEXPR tag<_X> get(const tag<_X> &__a)
    {
        return __a;
    }
};

/* 元素“移动标记”归一：GCC `std::forward<_Head>(_M_head(...))` 的 C++98 等价。
   - 值元素：转发 tag<元素类型>，由 _Head_base 的 tag 构造再用 move_if_noexcept
     决定 tag 移动/拷贝回退（与 cxx14::move 的移动入口语义一致）；
   - 引用元素 _Head = T&：转发 tag<T>（tag::get 直接返回 referent 左值），
     引用成员按引用原样绑定，不搬对象（C++98 无引用折叠）。
   tag 移动构造直接 cxx14::move(_M_head(...)) 是错的：对引用元素会得到对象
   副本（平凡类型入口①）或 tag<T>，均无法初始化 T& 成员 -> 移动构造硬错误。 */
template <typename _Head>
struct tuple_move_marker
{
    template <typename _U>
    static tag<_U> make(_U &__x) { return tag<_U>(__x); }
};

/* 引用元素的移动标记载体：C++98 无引用折叠，引用成员按 referent 原样绑定，
   **不经过 tag<T> 构造**。原因：tag<T> 对 T 为函数类型（如 `void()`，对应
   元素 `void(&)()`）时，由函数左值构造 tag 同时可行「函数→函数指针」与
   「函数引用绑定」两条候选 -> 二义，tag 移动构造硬错；GCC 6.4 <tuple> 的
   移动/转换构造对函数引用元素是合法形态。载体是**类**（持 referent 指针），
   可安全穿过 _Tuple_impl 的按值转发构造（数组/函数引用不会退化为指针），
   由 _Head_base 的引用元素特化的载体构造绑定原 referent。 */
template <typename _Head>
struct tuple_ref_carrier
{
    explicit tuple_ref_carrier(_Head &__r) : _M_ref(__r) {}
    _Head &get() const { return _M_ref; }
    _Head &_M_ref;
};

template <typename _Head>
struct tuple_move_marker<_Head &>
{
    template <typename _U>
    static tuple_ref_carrier<_Head> make(_U &__x)
    {
        return tuple_ref_carrier<_Head>(__x);
    }
};

/* 单元素交换：GCC _M_swap 用 `using std::swap; swap(...)`。C++98 的 std::swap
   只有拷贝三交换、不支持不可拷贝元素，而本库对“有 tag 移动入口”的类型提供了
   等价于 C++11 move 的 tag 三交换。故按元素能力分派：
     * 元素有 ADL 定制 swap -> 无限定 `using std::swap; swap(a,b)`（C++14
       [tuple.swap] 逐元素无限定 swap 语义；HUNT-R1-C8-02：带 tag 移动构造的
       元素也必须命中 ADL 定制 swap）；
     * 有成员 swap（如本库 tuple 自身：嵌套 tuple 必须走逐元素 member swap，
       否则 tag 三交换会把引用元素写穿导致丢值）-> a.swap(b)；
     * 有 tag 移动构造且无成员 swap（本库可移动类型，含 unique_ptr）-> move_detail::swap_one
       （tag 移动三交换 + 自交换保护）；不可拷贝元素也可 swap；
     * 其余（平凡/内建/仅拷贝类型）-> ADL + std::swap，保留用户或宿主库对
       元素类型的定制 swap（与 GCC/std::tuple 一致）。
   检测器与偏特化分派在 move 模块的 move_detail::element_swap_dispatch
   （唯一实现，见 move/move.hpp）；本处只提供 tuple 专属兜底策略（ADL swap），
   tuple_swap_one 入口/语义不变。 */
template <typename _Tp>
inline void tuple_swap_one(_Tp &__a, _Tp &__b)
{
    cxx14::move_detail::element_swap_dispatch<
        _Tp, ::cxx14_tuple_swap_detail::tuple_swap_fallback>::apply(__a, __b);
}

} // namespace detail

// GCC 6.4 <tuple> L45-150：_Head_base（true=空基类优化继承 _Head；false=成员）
// 逐段保留；allocator-extended 构造（allocator_arg_t/__uses_alloc*）属 C++11
// uses_allocator 设施，跳过（矩阵记录）；`= default` 拷贝构造保留隐式声明。
template < ::std::size_t _Idx, typename _Head>
struct _Head_base<_Idx, _Head, true> : public _Head
{
    CXX14_DETAIL_CONSTEXPR _Head_base() : _Head() {}

    CXX14_DETAIL_CONSTEXPR _Head_base(const _Head &__h) : _Head(__h) {}

    /* 1.1.4：按实参类型直接初始化元素（GCC _Head_base(_UHead&&) 的 C++98 等价）。
       支持 explicit 构造/转换的元素（is_constructible 语义，如 tuple<E> 从 int
       直接初始化 E）；非模板的 _Head 构造仍优先。 */
    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const _UHead &__h) : _Head(__h)
    {
    }

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const tag<_UHead> &__h)
        : _Head(cxx14::move_if_noexcept(__h.get()))
    {
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_Head>::type _M_head(_Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b; }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_Head>::type _M_head(const _Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b; }
};

template < ::std::size_t _Idx, typename _Head>
struct _Head_base<_Idx, _Head, false>
{
    CXX14_DETAIL_CONSTEXPR _Head_base() : _M_head_impl() {}

    CXX14_DETAIL_CONSTEXPR _Head_base(typename detail::tuple_param<_Head>::type __h) : _M_head_impl(__h) {}

    /* 1.1.4：按实参类型直接初始化元素（见 EBO 特化同名注释）。 */
    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const _UHead &__h) : _M_head_impl(__h)
    {
    }

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const tag<_UHead> &__h)
        : _M_head_impl(cxx14::move_if_noexcept(__h.get()))
    {
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_Head>::type _M_head(_Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b._M_head_impl; }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_Head>::type _M_head(const _Head_base &__b) CXX14_DETAIL_NOEXCEPT
    {
        return __b._M_head_impl;
    }

    _Head _M_head_impl;
};

/* 引用元素的存储特化：C++98 无引用折叠，成员直接是引用本身（与 GCC
   _Head_base 的 false 分支同形）。引用元素不能被“移动/拷贝成对象”，
   tag 构造必须把 tag 里的 referent 按引用原样绑定；不能走
   move_if_noexcept（那会得到 const T& 或 tag<T>，绑不上 T& 成员）；
   走通用分支会让 tuple<T&> 的移动构造编译失败。 */
template < ::std::size_t _Idx, typename _Head>
struct _Head_base<_Idx, _Head &, false>
{
    CXX14_DETAIL_CONSTEXPR _Head_base(typename detail::tuple_param<_Head &>::type __h) : _M_head_impl(__h) {}

    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const tag<_UHead> &__h) : _M_head_impl(__h.get())
    {
    }

    /* 引用元素移动标记载体（数组/函数引用元素也走这里，见 tuple_ref_carrier
       说明）；按 referent 原样绑定，不搬移。 */
    template <typename _UHead>
    CXX14_DETAIL_CONSTEXPR _Head_base(const detail::tuple_ref_carrier<_UHead> &__h)
        : _M_head_impl(__h.get())
    {
    }

    static CXX14_DETAIL_CONSTEXPR _Head &_M_head(_Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b._M_head_impl; }

    static CXX14_DETAIL_CONSTEXPR _Head &_M_head(const _Head_base &__b) CXX14_DETAIL_NOEXCEPT { return __b._M_head_impl; }

    _Head &_M_head_impl;
};

template < ::std::size_t _Idx, typename _T0>
struct _Tuple_impl<_Idx, typelist<_T0, null_type > >
    : private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0)
        : _Base(__a0)
    {
    }

    /* GCC: template<typename _UHead, typename... _UTail> _Tuple_impl(
       _UHead&&, _UTail&&...)；C++98 按定长模板形参落地，实参经
       detail::tuple_forward 归一（tag 载体保留移动入口）。 */
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0)
        : _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

    // GCC: constexpr _Tuple_impl(const _Tuple_impl&) = default;（隐式拷贝）

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, null_type > > &__other)
        : _Base(_Tuple_impl<_Idx, typelist<_U0, null_type > >::_M_head(__other))
    {
    }

    template <typename _U0>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, null_type > > > &__other)
        : _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, null_type > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        return *this;
    }

    template <typename _U0>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, null_type > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, null_type > >::_M_head(__other);
        return *this;
    }

    /* GCC: _Tuple_impl& operator=(_Tuple_impl<_Idx, _UElements...>&&)
       （C++98 用 tag 载体表达；跨元素类型移动赋值）。 */
    template <typename _U0>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, null_type > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, null_type > >::_M_head(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, null_type > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, null_type > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, null_type > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1)
        : _Inherited(__a1), _Base(__a0)
    {
    }

    /* GCC: template<typename _UHead, typename... _UTail> _Tuple_impl(
       _UHead&&, _UTail&&...)；C++98 按定长模板形参落地，实参经
       detail::tuple_forward 归一（tag 载体保留移动入口）。 */
    template <typename _A0, typename _A1>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

    // GCC: constexpr _Tuple_impl(const _Tuple_impl&) = default;（隐式拷贝）

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, null_type > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, null_type > > &>(__other);
        return *this;
    }

    /* GCC: _Tuple_impl& operator=(_Tuple_impl<_Idx, _UElements...>&&)
       （C++98 用 tag 载体表达；跨元素类型移动赋值）。 */
    template <typename _U0, typename _U1>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, null_type > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, null_type > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, null_type > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, null_type > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2)
        : _Inherited(__a1, __a2), _Base(__a0)
    {
    }

    /* GCC: template<typename _UHead, typename... _UTail> _Tuple_impl(
       _UHead&&, _UTail&&...)；C++98 按定长模板形参落地，实参经
       detail::tuple_forward 归一（tag 载体保留移动入口）。 */
    template <typename _A0, typename _A1, typename _A2>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

    // GCC: constexpr _Tuple_impl(const _Tuple_impl&) = default;（隐式拷贝）

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, null_type > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, null_type > > > &>(__other);
        return *this;
    }

    /* GCC: _Tuple_impl& operator=(_Tuple_impl<_Idx, _UElements...>&&)
       （C++98 用 tag 载体表达；跨元素类型移动赋值）。 */
    template <typename _U0, typename _U1, typename _U2>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, null_type > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, null_type > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, null_type > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3)
        : _Inherited(__a1, __a2, __a3), _Base(__a0)
    {
    }

    /* GCC: template<typename _UHead, typename... _UTail> _Tuple_impl(
       _UHead&&, _UTail&&...)；C++98 按定长模板形参落地，实参经
       detail::tuple_forward 归一（tag 载体保留移动入口）。 */
    template <typename _A0, typename _A1, typename _A2, typename _A3>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

    // GCC: constexpr _Tuple_impl(const _Tuple_impl&) = default;（隐式拷贝）

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > &>(__other);
        return *this;
    }

    /* GCC: _Tuple_impl& operator=(_Tuple_impl<_Idx, _UElements...>&&)
       （C++98 用 tag 载体表达；跨元素类型移动赋值）。 */
    template <typename _U0, typename _U1, typename _U2, typename _U3>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3, typename _T4>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, null_type > > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, null_type > > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, null_type > > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4)
        : _Inherited(__a1, __a2, __a3, __a4), _Base(__a0)
    {
    }

    /* GCC: template<typename _UHead, typename... _UTail> _Tuple_impl(
       _UHead&&, _UTail&&...)；C++98 按定长模板形参落地，实参经
       detail::tuple_forward 归一（tag 载体保留移动入口）。 */
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3), detail::tuple_forward<_A4>::get(__a4)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

    // GCC: constexpr _Tuple_impl(const _Tuple_impl&) = default;（隐式拷贝）

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > &>(__other);
        return *this;
    }

    /* GCC: _Tuple_impl& operator=(_Tuple_impl<_Idx, _UElements...>&&)
       （C++98 用 tag 载体表达；跨元素类型移动赋值）。 */
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, null_type > > > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, null_type > > > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, null_type > > > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5)
        : _Inherited(__a1, __a2, __a3, __a4, __a5), _Base(__a0)
    {
    }

    /* GCC: template<typename _UHead, typename... _UTail> _Tuple_impl(
       _UHead&&, _UTail&&...)；C++98 按定长模板形参落地，实参经
       detail::tuple_forward 归一（tag 载体保留移动入口）。 */
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3), detail::tuple_forward<_A4>::get(__a4), detail::tuple_forward<_A5>::get(__a5)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

    // GCC: constexpr _Tuple_impl(const _Tuple_impl&) = default;（隐式拷贝）

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > &>(__other);
        return *this;
    }

    /* GCC: _Tuple_impl& operator=(_Tuple_impl<_Idx, _UElements...>&&)
       （C++98 用 tag 载体表达；跨元素类型移动赋值）。 */
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, null_type > > > > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, null_type > > > > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, null_type > > > > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6)
        : _Inherited(__a1, __a2, __a3, __a4, __a5, __a6), _Base(__a0)
    {
    }

    /* GCC: template<typename _UHead, typename... _UTail> _Tuple_impl(
       _UHead&&, _UTail&&...)；C++98 按定长模板形参落地，实参经
       detail::tuple_forward 归一（tag 载体保留移动入口）。 */
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3), detail::tuple_forward<_A4>::get(__a4), detail::tuple_forward<_A5>::get(__a5), detail::tuple_forward<_A6>::get(__a6)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

    // GCC: constexpr _Tuple_impl(const _Tuple_impl&) = default;（隐式拷贝）

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > &>(__other);
        return *this;
    }

    /* GCC: _Tuple_impl& operator=(_Tuple_impl<_Idx, _UElements...>&&)
       （C++98 用 tag 载体表达；跨元素类型移动赋值）。 */
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};

template < ::std::size_t _Idx, typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
struct _Tuple_impl<_Idx, typelist<_T0, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, typelist<_T7, null_type > > > > > > > > >
    : public _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, typelist<_T7, null_type > > > > > > > >,
      private _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value>
{
    typedef _Tuple_impl<_Idx + 1, typelist<_T1, typelist<_T2, typelist<_T3, typelist<_T4, typelist<_T5, typelist<_T6, typelist<_T7, null_type > > > > > > > > _Inherited;
    typedef _Head_base<_Idx, _T0, detail::__empty_not_final<_T0>::value> _Base;

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_ref<_T0>::type _M_head(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR typename detail::tuple_cref<_T0>::type _M_head(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return _Base::_M_head(__t);
    }

    static CXX14_DETAIL_CONSTEXPR _Inherited &_M_tail(_Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT { return __t; }

    static CXX14_DETAIL_CONSTEXPR const _Inherited &_M_tail(const _Tuple_impl &__t) CXX14_DETAIL_NOEXCEPT
    {
        return __t;
    }

    CXX14_DETAIL_CONSTEXPR _Tuple_impl() : _Inherited(), _Base() {}

    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(typename detail::tuple_param<_T0>::type __a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6, typename detail::tuple_param<_T7>::type __a7)
        : _Inherited(__a1, __a2, __a3, __a4, __a5, __a6, __a7), _Base(__a0)
    {
    }

    /* GCC: template<typename _UHead, typename... _UTail> _Tuple_impl(
       _UHead&&, _UTail&&...)；C++98 按定长模板形参落地，实参经
       detail::tuple_forward 归一（tag 载体保留移动入口）。 */
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(_A0 __a0, _A1 __a1, _A2 __a2, _A3 __a3, _A4 __a4, _A5 __a5, _A6 __a6, _A7 __a7)
        : _Inherited(detail::tuple_forward<_A1>::get(__a1), detail::tuple_forward<_A2>::get(__a2), detail::tuple_forward<_A3>::get(__a3), detail::tuple_forward<_A4>::get(__a4), detail::tuple_forward<_A5>::get(__a5), detail::tuple_forward<_A6>::get(__a6), detail::tuple_forward<_A7>::get(__a7)), _Base(detail::tuple_forward<_A0>::get(__a0))
    {
    }

    // GCC: constexpr _Tuple_impl(const _Tuple_impl&) = default;（隐式拷贝）

#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl&) = default;
#endif

    CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl> &__other)
        : _Inherited(cxx14::move(_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_M_head(__other.get())))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &__other)
        : _Inherited(static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > &>(__other)), _Base(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_head(__other))
    {
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    explicit CXX14_DETAIL_CONSTEXPR _Tuple_impl(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > > &__other)
        : _Inherited(cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > >  > >::_M_tail(__other.get()))), _Base(detail::tuple_move_marker<_T0>::make(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_head(__other.get())))
    {
    }

    _Tuple_impl &operator=(const _Tuple_impl &__other)
    {
        _M_head(*this) = _M_head(__other);
        _M_tail(*this) = _M_tail(__other);
        return *this;
    }

    _Tuple_impl &operator=(const tag<_Tuple_impl> &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_M_tail(__other.get()));
        return *this;
    }

    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    _Tuple_impl &operator=(const _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &__other)
    {
        _M_head(*this) = _Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_head(__other);
        _M_tail(*this) = static_cast<const _Tuple_impl<_Idx + 1, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > &>(__other);
        return *this;
    }

    /* GCC: _Tuple_impl& operator=(_Tuple_impl<_Idx, _UElements...>&&)
       （C++98 用 tag 载体表达；跨元素类型移动赋值）。 */
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    _Tuple_impl &operator=(const tag<_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > > &__other)
    {
        _M_head(*this) = cxx14::move_if_noexcept(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_head(__other.get()));
        _M_tail(*this) = cxx14::move(_Tuple_impl<_Idx, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > >::_M_tail(__other.get()));
        return *this;
    }

    void _M_swap(_Tuple_impl &__other)
    {
        detail::tuple_swap_one(_M_head(*this), _M_head(__other));
        _Inherited::_M_swap(_M_tail(__other));
    }
};
// GCC 6.4 <tuple> L1220-1245：tuple_element / tuple_size
// 变参递归在本库为“8 形参 -> 尾部 null_type 裁剪 -> typelist 递归”，语义一致。
template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
struct tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >
{
    /* 1.0.3 公开面收缩（extra-audit L11）：编译期诊断类域 typedef 是内部
     * 实现细节，放 private；标准公开成员 type 仍在 public。 */
private:
    CXX14_STATIC_ASSERT_DEPENDENT(
        (__i < detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value),
        _tuple_element_index_out_of_bounds);
public:
    typedef typename cxx14::tuple_element<
        __i, typename detail::tuple_types<
                 _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::type type;
};

template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
struct tuple_size<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> >
    : public integral_constant< ::std::size_t,
        detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value>
{
};

// GCC: template<std::size_t __i, typename... _Elements> get(tuple<_Elements...>&)
template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_ref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT;

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_cref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT;

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_ref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(const tag<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> > &__t) CXX14_DETAIL_NOEXCEPT;

// GCC: get<_Tp>(tuple<_Types...>&)（按类型取元素，C++14）
template <typename _Tp, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::__tuple_get_enable<
    typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                 _T7>::type,
    _Tp, typename detail::tuple_ref<_Tp>::type>::type
get(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT;

template <typename _Tp, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::__tuple_get_enable<
    typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                 _T7>::type,
    _Tp, typename detail::tuple_cref<_Tp>::type>::type
get(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT;

// GCC 6.4 <tuple> L552-860：tuple 主模板（逐段保留；C++11 变参 -> 8 形参）
// C++14 的 SFINAE 约束（_TC/_TC2/__and_/is_constructible）在 C++98 只能部分
// 表达：本类用“定长模板形参 + enable_if 元数约束”近似，行为边界见文档。
template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
class tuple
    : public _Tuple_impl<0, typename detail::tuple_types<
          _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>
{
    typedef _Tuple_impl<0, typename detail::tuple_types<
        _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type> _Inherited;

public:
#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR tuple(const tuple&) = default;
#endif
    // GCC: constexpr tuple() : _Inherited() { }
    // 1.1.10 P0（task-246）：C++14 档按 GCC 6.4 <tuple>:555-598 `_TC2` 约束
    // 默认构造——全部元素隐式默认可构造时隐式版本可用；全部可默认构造但至少
    // 一个仅显式时 explicit 版本可用（`tuple<NoDef>`/`tuple<int&>` 不再声称
    // 可默认构造，`tuple<ExplDef> t = {}` 被拒）。旧版 C++14 档无约束默认构造
    // （is_default_constructible<tuple<NoDef>> 假阳 1）即契约 K7-B；C++98 无
    // 函数模板默认模板实参，保留无约束单版本并继续登记 B 分档。
#if CXX14_TT_CXX11
    template <typename _Dummy = void,
              typename cxx14::enable_if<
                  detail::__tuple_default_ctor_implicit_ok<
                      _Dummy, _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value,
                  bool>::type = true>
    CXX14_DETAIL_CONSTEXPR tuple() : _Inherited() {}

    template <typename _Dummy = void,
              typename cxx14::enable_if<
                  detail::__tuple_default_ctor_explicit_ok<
                      _Dummy, _T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value,
                  bool>::type = false>
    explicit CXX14_DETAIL_CONSTEXPR tuple() : _Inherited() {}
#else
    CXX14_DETAIL_CONSTEXPR tuple() : _Inherited() {}
#endif

    // GCC: tuple(_UElements&&... __elements)（1 元转发构造；C++98 入口）
    // 1.1.4：hybrid 逐元素构造（左值首实参，保留引用元素绑定：tuple<int&> t = x）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0))
    {
    }

    // 1.1.4：hybrid 逐元素构造（const/右值首实参）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0))
    {
    }

    // 1.1.4：all-templated 转发构造（tag 载体/其余位置转换；hybrid 可覆盖时让位）。
    // 非 explicit（全部实参隐式可转换）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, null_type > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, null_type > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0))
    {
    }

    // 1.1.4：all-templated 转发构造：explicit（可构造但至少一个实参非隐式可转换）。
    template <typename _A0>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, null_type > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, null_type > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0))
    {
    }

    // GCC: tuple(_UElements&&... __elements)（2 元转发构造；C++98 入口）
    // 1.1.4：hybrid 逐元素构造（左值首实参，保留引用元素绑定：tuple<int&> t = x）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1)
    {
    }

    // 1.1.4：hybrid 逐元素构造（const/右值首实参）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1)
    {
    }

    // 1.1.4：all-templated 转发构造（tag 载体/其余位置转换；hybrid 可覆盖时让位）。
    // 非 explicit（全部实参隐式可转换）。
    template <typename _A0, typename _A1>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, null_type > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, null_type > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1))
    {
    }

    // 1.1.4：all-templated 转发构造：explicit（可构造但至少一个实参非隐式可转换）。
    template <typename _A0, typename _A1>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, null_type > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, null_type > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1))
    {
    }

    // GCC: tuple(_UElements&&... __elements)（3 元转发构造；C++98 入口）
    // 1.1.4：hybrid 逐元素构造（左值首实参，保留引用元素绑定：tuple<int&> t = x）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2)
    {
    }

    // 1.1.4：hybrid 逐元素构造（const/右值首实参）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2)
    {
    }

    // 1.1.4：all-templated 转发构造（tag 载体/其余位置转换；hybrid 可覆盖时让位）。
    // 非 explicit（全部实参隐式可转换）。
    template <typename _A0, typename _A1, typename _A2>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2))
    {
    }

    // 1.1.4：all-templated 转发构造：explicit（可构造但至少一个实参非隐式可转换）。
    template <typename _A0, typename _A1, typename _A2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, null_type > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2))
    {
    }

    // GCC: tuple(_UElements&&... __elements)（4 元转发构造；C++98 入口）
    // 1.1.4：hybrid 逐元素构造（左值首实参，保留引用元素绑定：tuple<int&> t = x）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3)
    {
    }

    // 1.1.4：hybrid 逐元素构造（const/右值首实参）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3)
    {
    }

    // 1.1.4：all-templated 转发构造（tag 载体/其余位置转换；hybrid 可覆盖时让位）。
    // 非 explicit（全部实参隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3))
    {
    }

    // 1.1.4：all-templated 转发构造：explicit（可构造但至少一个实参非隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, null_type > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3))
    {
    }

    // GCC: tuple(_UElements&&... __elements)（5 元转发构造；C++98 入口）
    // 1.1.4：hybrid 逐元素构造（左值首实参，保留引用元素绑定：tuple<int&> t = x）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4)
    {
    }

    // 1.1.4：hybrid 逐元素构造（const/右值首实参）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4)
    {
    }

    // 1.1.4：all-templated 转发构造（tag 载体/其余位置转换；hybrid 可覆盖时让位）。
    // 非 explicit（全部实参隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4))
    {
    }

    // 1.1.4：all-templated 转发构造：explicit（可构造但至少一个实参非隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, null_type > > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4))
    {
    }

    // GCC: tuple(_UElements&&... __elements)（6 元转发构造；C++98 入口）
    // 1.1.4：hybrid 逐元素构造（左值首实参，保留引用元素绑定：tuple<int&> t = x）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5)
    {
    }

    // 1.1.4：hybrid 逐元素构造（const/右值首实参）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5)
    {
    }

    // 1.1.4：all-templated 转发构造（tag 载体/其余位置转换；hybrid 可覆盖时让位）。
    // 非 explicit（全部实参隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5))
    {
    }

    // 1.1.4：all-templated 转发构造：explicit（可构造但至少一个实参非隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, null_type > > > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5))
    {
    }

    // GCC: tuple(_UElements&&... __elements)（7 元转发构造；C++98 入口）
    // 1.1.4：hybrid 逐元素构造（左值首实参，保留引用元素绑定：tuple<int&> t = x）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5, __a6)
    {
    }

    // 1.1.4：hybrid 逐元素构造（const/右值首实参）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5, __a6)
    {
    }

    // 1.1.4：all-templated 转发构造（tag 载体/其余位置转换；hybrid 可覆盖时让位）。
    // 非 explicit（全部实参隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5), detail::__tuple_forward_arg_get<_T6>::get(__a6))
    {
    }

    // 1.1.4：all-templated 转发构造：explicit（可构造但至少一个实参非隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, null_type > > > > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5), detail::__tuple_forward_arg_get<_T6>::get(__a6))
    {
    }

    // GCC: tuple(_UElements&&... __elements)（8 元转发构造；C++98 入口）
    // 1.1.4：hybrid 逐元素构造（左值首实参，保留引用元素绑定：tuple<int&> t = x）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(_A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6, typename detail::tuple_param<_T7>::type __a7,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5, __a6, __a7)
    {
    }

    // 1.1.4：hybrid 逐元素构造（const/右值首实参）。
    template <typename _A0>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, typename detail::tuple_param<_T1>::type __a1, typename detail::tuple_param<_T2>::type __a2, typename detail::tuple_param<_T3>::type __a3, typename detail::tuple_param<_T4>::type __a4, typename detail::tuple_param<_T5>::type __a5, typename detail::tuple_param<_T6>::type __a6, typename detail::tuple_param<_T7>::type __a7,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value &&
                  detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), __a1, __a2, __a3, __a4, __a5, __a6, __a7)
    {
    }

    // 1.1.4：all-templated 转发构造（tag 载体/其余位置转换；hybrid 可覆盖时让位）。
    // 非 explicit（全部实参隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
    CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::value &&
                  detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::value &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, true>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value) &&
                  !(detail::__tuple_hybrid_first_ok<_T0, _A0, false>::value && detail::__tuple_hybrid_rest_ok<typename detail::tuple_types<_T1, _T2, _T3, _T4, _T5, _T6, _T7>::type>::value),
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5), detail::__tuple_forward_arg_get<_T6>::get(__a6), detail::__tuple_forward_arg_get<_T7>::get(__a7))
    {
    }

    // 1.1.4：all-templated 转发构造：explicit（可构造但至少一个实参非隐式可转换）。
    template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const _A0 &__a0, const _A1 &__a1, const _A2 &__a2, const _A3 &__a3, const _A4 &__a4, const _A5 &__a5, const _A6 &__a6, const _A7 &__a7,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_forward_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::value &&
                  !detail::__tuple_forward_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typelist<_A0, typelist<_A1, typelist<_A2, typelist<_A3, typelist<_A4, typelist<_A5, typelist<_A6, typelist<_A7, null_type > > > > > > > > >::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::__tuple_forward_arg_get<_T0>::get(__a0), detail::__tuple_forward_arg_get<_T1>::get(__a1), detail::__tuple_forward_arg_get<_T2>::get(__a2), detail::__tuple_forward_arg_get<_T3>::get(__a3), detail::__tuple_forward_arg_get<_T4>::get(__a4), detail::__tuple_forward_arg_get<_T5>::get(__a5), detail::__tuple_forward_arg_get<_T6>::get(__a6), detail::__tuple_forward_arg_get<_T7>::get(__a7))
    {
    }

    // GCC: tuple(const tuple<_UElements...>& __other)（1 元转换构造）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<const Ui&, Ti>）。
    template <typename _U0>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, null_type > > &>(__other))
    {
    }

    // 1.1.4：1 元转换构造：explicit（可构造但至少一个元素非隐式可转换）。
    template <typename _U0>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, null_type > > &>(__other))
    {
    }

    // GCC: tuple(tuple<_UElements...>&& __other)（1 元转换移动；tag 载体）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<Ui&&, Ti>）。
    template <typename _U0>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, null_type > > &>(__other.get())))
    {
    }

    // 1.1.4：1 元转换移动：explicit（可构造但至少一个元素非隐式可移动转换）。
    template <typename _U0>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 1 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, null_type > > &>(__other.get())))
    {
    }

    // GCC: tuple(const tuple<_UElements...>& __other)（2 元转换构造）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<const Ui&, Ti>）。
    template <typename _U0, typename _U1>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other))
    {
    }

    // 1.1.4：2 元转换构造：explicit（可构造但至少一个元素非隐式可转换）。
    template <typename _U0, typename _U1>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other))
    {
    }

    // GCC: tuple(tuple<_UElements...>&& __other)（2 元转换移动；tag 载体）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<Ui&&, Ti>）。
    template <typename _U0, typename _U1>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other.get())))
    {
    }

    // 1.1.4：2 元转换移动：explicit（可构造但至少一个元素非隐式可移动转换）。
    template <typename _U0, typename _U1>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 2 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other.get())))
    {
    }

    // GCC: tuple(const tuple<_UElements...>& __other)（3 元转换构造）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<const Ui&, Ti>）。
    template <typename _U0, typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other))
    {
    }

    // 1.1.4：3 元转换构造：explicit（可构造但至少一个元素非隐式可转换）。
    template <typename _U0, typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other))
    {
    }

    // GCC: tuple(tuple<_UElements...>&& __other)（3 元转换移动；tag 载体）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<Ui&&, Ti>）。
    template <typename _U0, typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other.get())))
    {
    }

    // 1.1.4：3 元转换移动：explicit（可构造但至少一个元素非隐式可移动转换）。
    template <typename _U0, typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 3 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other.get())))
    {
    }

    // GCC: tuple(const tuple<_UElements...>& __other)（4 元转换构造）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<const Ui&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other))
    {
    }

    // 1.1.4：4 元转换构造：explicit（可构造但至少一个元素非隐式可转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other))
    {
    }

    // GCC: tuple(tuple<_UElements...>&& __other)（4 元转换移动；tag 载体）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<Ui&&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other.get())))
    {
    }

    // 1.1.4：4 元转换移动：explicit（可构造但至少一个元素非隐式可移动转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 4 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other.get())))
    {
    }

    // GCC: tuple(const tuple<_UElements...>& __other)（5 元转换构造）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<const Ui&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other))
    {
    }

    // 1.1.4：5 元转换构造：explicit（可构造但至少一个元素非隐式可转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other))
    {
    }

    // GCC: tuple(tuple<_UElements...>&& __other)（5 元转换移动；tag 载体）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<Ui&&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other.get())))
    {
    }

    // 1.1.4：5 元转换移动：explicit（可构造但至少一个元素非隐式可移动转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 5 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other.get())))
    {
    }

    // GCC: tuple(const tuple<_UElements...>& __other)（6 元转换构造）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<const Ui&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other))
    {
    }

    // 1.1.4：6 元转换构造：explicit（可构造但至少一个元素非隐式可转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other))
    {
    }

    // GCC: tuple(tuple<_UElements...>&& __other)（6 元转换移动；tag 载体）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<Ui&&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other.get())))
    {
    }

    // 1.1.4：6 元转换移动：explicit（可构造但至少一个元素非隐式可移动转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 6 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other.get())))
    {
    }

    // GCC: tuple(const tuple<_UElements...>& __other)（7 元转换构造）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<const Ui&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other))
    {
    }

    // 1.1.4：7 元转换构造：explicit（可构造但至少一个元素非隐式可转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other))
    {
    }

    // GCC: tuple(tuple<_UElements...>&& __other)（7 元转换移动；tag 载体）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<Ui&&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other.get())))
    {
    }

    // 1.1.4：7 元转换移动：explicit（可构造但至少一个元素非隐式可移动转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 7 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other.get())))
    {
    }

    // GCC: tuple(const tuple<_UElements...>& __other)（8 元转换构造）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<const Ui&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other))
    {
    }

    // 1.1.4：8 元转换构造：explicit（可构造但至少一个元素非隐式可转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other))
    {
    }

    // GCC: tuple(tuple<_UElements...>&& __other)（8 元转换移动；tag 载体）
    // 1.1.4：条件 explicit 隐式分支（全部元素 is_convertible<Ui&&, Ti>）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other.get())))
    {
    }

    // 1.1.4：8 元转换移动：explicit（可构造但至少一个元素非隐式可移动转换）。
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> > &__other,
          typename cxx14::enable_if<
              detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value &&
                  detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value == 8 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other.get())))
    {
    }

    // GCC tuple<_T1, _T2> 偏特化的 pair 接口并入主模板（用“元数==2”约束）：
    // pair 两元素构造 / pair 右值（tag 载体）构造；1.1.4 按条件 explicit 拆分
    // （全部元素隐式可转换 → 非 explicit；可构造但至少一个元素非隐式 → explicit）。
    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR tuple(const pair<_U1, _U2> &__pair_in,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1>::value == 2 &&
                  detail::tuple_arity<_U1, _U2>::value == 2 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value &&
                  detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(__pair_in.first, __pair_in.second)
    {
    }

    template <typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const pair<_U1, _U2> &__pair_in,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1>::value == 2 &&
                  detail::tuple_arity<_U1, _U2>::value == 2 &&
                  detail::__tuple_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value &&
                  !detail::__tuple_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(__pair_in.first, __pair_in.second)
    {
    }

    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR tuple(const tag<pair<_U1, _U2> > &__pair_in,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1>::value == 2 &&
                  detail::tuple_arity<_U1, _U2>::value == 2 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value &&
                  detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        /* HUNT-R2-E-01：不能直接 cxx14::move(__pair_in.get().first)——对非 const
           引用元素 cxx14::move 命中平凡入口①返回副本，_Head_base<T&> 无法由
           const int& 初始化（硬错误）。与同型/转换 tuple tag ctor 一致，改用
           detail::tuple_move_marker（引用元素转发 tag<E>、值元素 move_if_noexcept）：
           tuple<int&,int&> t(cxx14::move(make_pair(ref(x),ref(y)))) 绑定并写穿 referent。 */
        : _Inherited(detail::tuple_move_marker<_T0>::make(__pair_in.get().first),
                     detail::tuple_move_marker<_T1>::make(__pair_in.get().second))
    {
    }

    template <typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR tuple(const tag<pair<_U1, _U2> > &__pair_in,
          typename cxx14::enable_if<
              detail::tuple_arity<_T0, _T1>::value == 2 &&
                  detail::tuple_arity<_U1, _U2>::value == 2 &&
                  detail::__tuple_tag_constructible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value &&
                  !detail::__tuple_tag_implicitly_convertible_list<
                      typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type,
                      typename detail::tuple_types<_U1, _U2>::type>::value,
              detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
        : _Inherited(detail::tuple_move_marker<_T0>::make(__pair_in.get().first),
                     detail::tuple_move_marker<_T1>::make(__pair_in.get().second))
    {
    }

    // GCC: constexpr tuple(tuple&&) = default;（C++98 用 tag 载体表达移动）
    CXX14_DETAIL_CONSTEXPR tuple(const tag<tuple> &__other)
        : _Inherited(cxx14::move(static_cast<_Inherited &>(__other.get())))
    {
    }

    // GCC: tuple& operator=(const tuple& __other) / operator=(tuple&&)
    /* 拷贝赋值参与约束（1.1.3）：C++14 tuple 的拷贝赋值 = default，任一元素
       不可赋值时被删除（const 元素、const 引用元素、私有/删除赋值的类元素、
       不可赋值的引用目标等；GCC 6.4 由 defaulted operator= 隐式删除）。
       C++98 无 =delete：元素全部可赋值时形参为 const tuple&（正常拷贝赋值）；
       否则退化为 volatile tuple&——const/非 const 左值与右值均不能绑定
       volatile 左值引用，与 std 一样不可赋值（比 pair 的 pair& 回退更严格：
       非 const 左值源同样不可行）。逐元素判据复用 __tuple_assignable_list
       （与转换赋值、pair 赋值同源）；同时抑制隐式移动赋值，与 GCC 6.4 的
       显式 =default 拷贝赋值形态一致。 */
    tuple &operator=(typename cxx14::conditional<
        detail::__tuple_assignable_list<
            typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                         _T7>::type,
            typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                         _T7>::type>::value,
        const tuple &, volatile tuple &>::type __other)
    {
        static_cast<_Inherited &>(*this) = __other;
        return *this;
    }

    tuple &operator=(const tag<tuple> &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Inherited &>(__other.get()));
        return *this;
    }

    // GCC: template<typename... _UElements> tuple& operator=(const tuple<_UElements...>&)
    template <typename _U0>
    typename cxx14::enable_if<detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0>::type>::value, tuple &>::type
    operator=(const tuple<_U0> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, null_type > > &>(__other);
        return *this;
    }
    // GCC: template<typename... _UElements> tuple& operator=(tuple<_UElements...>&& __pair_in)
    template <typename _U0>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0>::value == detail::tuple_arity<_T0>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, null_type > > &>(__other.get()));
        return *this;
    }


    // GCC: template<typename... _UElements> tuple& operator=(const tuple<_UElements...>&)
    template <typename _U0, typename _U1>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other);
        return *this;
    }
    // GCC: template<typename... _UElements> tuple& operator=(tuple<_UElements...>&& __pair_in)
    template <typename _U0, typename _U1>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1>::value == detail::tuple_arity<_T0, _T1>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, null_type > > > &>(__other.get()));
        return *this;
    }


    // GCC: template<typename... _UElements> tuple& operator=(const tuple<_UElements...>&)
    template <typename _U0, typename _U1, typename _U2>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other);
        return *this;
    }
    // GCC: template<typename... _UElements> tuple& operator=(tuple<_UElements...>&& __pair_in)
    template <typename _U0, typename _U1, typename _U2>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2>::value == detail::tuple_arity<_T0, _T1, _T2>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, null_type > > > > &>(__other.get()));
        return *this;
    }


    // GCC: template<typename... _UElements> tuple& operator=(const tuple<_UElements...>&)
    template <typename _U0, typename _U1, typename _U2, typename _U3>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other);
        return *this;
    }
    // GCC: template<typename... _UElements> tuple& operator=(tuple<_UElements...>&& __pair_in)
    template <typename _U0, typename _U1, typename _U2, typename _U3>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3>::value == detail::tuple_arity<_T0, _T1, _T2, _T3>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, null_type > > > > > &>(__other.get()));
        return *this;
    }


    // GCC: template<typename... _UElements> tuple& operator=(const tuple<_UElements...>&)
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3, _U4> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other);
        return *this;
    }
    // GCC: template<typename... _UElements> tuple& operator=(tuple<_UElements...>&& __pair_in)
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3, _U4>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3, _U4> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, null_type > > > > > > &>(__other.get()));
        return *this;
    }


    // GCC: template<typename... _UElements> tuple& operator=(const tuple<_UElements...>&)
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3, _U4, _U5> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other);
        return *this;
    }
    // GCC: template<typename... _UElements> tuple& operator=(tuple<_UElements...>&& __pair_in)
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, null_type > > > > > > > &>(__other.get()));
        return *this;
    }


    // GCC: template<typename... _UElements> tuple& operator=(const tuple<_UElements...>&)
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other);
        return *this;
    }
    // GCC: template<typename... _UElements> tuple& operator=(tuple<_UElements...>&& __pair_in)
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, null_type > > > > > > > > &>(__other.get()));
        return *this;
    }


    // GCC: template<typename... _UElements> tuple& operator=(const tuple<_UElements...>&)
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    typename cxx14::enable_if<detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value, tuple &>::type
    operator=(const tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> &__other)
    {
        static_cast<_Inherited &>(*this) = static_cast<const _Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other);
        return *this;
    }
    // GCC: template<typename... _UElements> tuple& operator=(tuple<_UElements...>&& __pair_in)
    template <typename _U0, typename _U1, typename _U2, typename _U3, typename _U4, typename _U5, typename _U6, typename _U7>
    typename cxx14::enable_if<
        detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::value == detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::value && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7>::type>::value, tuple &>::type
    operator=(const tag<tuple<_U0, _U1, _U2, _U3, _U4, _U5, _U6, _U7> > &__other)
    {
        static_cast<_Inherited &>(*this) = cxx14::move(static_cast<_Tuple_impl<0, typelist<_U0, typelist<_U1, typelist<_U2, typelist<_U3, typelist<_U4, typelist<_U5, typelist<_U6, typelist<_U7, null_type > > > > > > > > > &>(__other.get()));
        return *this;
    }


    // GCC tuple<_T1, _T2> 偏特化：pair 两元素赋值 / pair 右值（tag 载体）赋值。
    template <typename _U1, typename _U2>
    typename cxx14::enable_if<
        detail::tuple_arity<_T0, _T1>::value == 2 &&
            detail::tuple_arity<_U1, _U2>::value == 2 && detail::__tuple_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U1, _U2>::type>::value, tuple &>::type
    operator=(const pair<_U1, _U2> &__pair_in)
    {
        this->_M_head(*this) = __pair_in.first;
        this->_M_tail(*this)._M_head(*this) = __pair_in.second;
        return *this;
    }

    template <typename _U1, typename _U2>
    typename cxx14::enable_if<
        detail::tuple_arity<_T0, _T1>::value == 2 &&
            detail::tuple_arity<_U1, _U2>::value == 2 && detail::__tuple_tag_assignable_list<typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7>::type, typename detail::tuple_types<_U1, _U2>::type>::value, tuple &>::type
    operator=(const tag<pair<_U1, _U2> > &__pair_in)
    {
        this->_M_head(*this) = cxx14::move_if_noexcept(__pair_in.get().first);
        this->_M_tail(*this)._M_head(*this) = cxx14::move_if_noexcept(__pair_in.get().second);
        return *this;
    }

    // GCC: void swap(tuple& __other)
    void swap(tuple &__other) { _Inherited::_M_swap(__other); }
};

// GCC: template<> class tuple<>（0 元显式特化）
template <>
class tuple<>
{
public:
#if CXX14_TT_CXX11
    CXX14_DETAIL_CONSTEXPR tuple() = default;
    CXX14_DETAIL_CONSTEXPR tuple(const tuple&) = default;
#endif
    void swap(tuple &) CXX14_DETAIL_NOEXCEPT {}
};

namespace detail
{

/* GCC6.4 的 `__is_empty_non_tuple` 排除特化是变参形式 `tuple<_El0, _El...>`，
   只命中“至少 1 个元素”的 tuple；空 tuple 仍是空类、照吃 EBO。C++98 的 8 形参
   表示会让 tuple<>（= tuple<null_type...>）也命中排除偏特化，这里补空 tuple
   的例外，使 `sizeof(tuple<tuple<>, int>)` 与 GCC6.4/std 一致。 */
template <>
struct __is_empty_non_tuple<tuple<> > : is_empty<tuple<> >
{
};

} // namespace detail

// GCC: template<typename _T1, typename _T2> class tuple<_T1, _T2>（pair 接口）
// 说明：GCC 的 2 元偏特化在 C++98 定长 tuple<T0=null,...,T7=null> 下会同时
// 匹配 arity 0/1（尾部 null_type 参与匹配），无法与主模板共存；因此本实现
// 把 pair 构造/赋值并入主模板，用“元数 == 2”的 enable_if 约束（结构等价）。
// GCC: template<typename _Tp, typename _Up, size_t __i, size_t __size>
//       struct __tuple_compare（逐元素 ==/<，递归到 __i == __size）
template <typename _Tp, typename _Up, ::std::size_t __i, ::std::size_t __size>
struct __tuple_compare
{
    static CXX14_DETAIL_CONSTEXPR bool __eq(const _Tp &__t, const _Up &__u)
    {
        return bool(cxx14::get<__i>(__t) == cxx14::get<__i>(__u)) &&
               __tuple_compare<_Tp, _Up, __i + 1, __size>::__eq(__t, __u);
    }

    static CXX14_DETAIL_CONSTEXPR bool __less(const _Tp &__t, const _Up &__u)
    {
        return bool(cxx14::get<__i>(__t) < cxx14::get<__i>(__u)) ||
               (!bool(cxx14::get<__i>(__u) < cxx14::get<__i>(__t)) &&
                __tuple_compare<_Tp, _Up, __i + 1, __size>::__less(__t, __u));
    }
};

template <typename _Tp, typename _Up, ::std::size_t __size>
struct __tuple_compare<_Tp, _Up, __size, __size>
{
    static CXX14_DETAIL_CONSTEXPR bool __eq(const _Tp &, const _Up &) { return true; }

    static CXX14_DETAIL_CONSTEXPR bool __less(const _Tp &, const _Up &) { return false; }
};

namespace detail
{

// GCC: __decay_and_strip（make_tuple 结果元素类型；tag<X> 载体剥成 X）
template <typename _Tp>
struct __decay_and_strip
{
    typedef typename decay<_Tp>::type __type;
};

template <typename _X>
struct __decay_and_strip<tag<_X> >
{
    typedef _X __type;
};

template <typename _Tp>
struct __decay_and_strip<const tag<_Tp> >
{
    typedef _Tp __type;
};

/* C++14 [tuple.creation]/1 规定 make_tuple 的结果元素类型为 __decay_and_strip<Ti>，
   其中 reference_wrapper<X> 解包为 X&（GCC 6.4 __strip_reference_wrapper 同款）；
   缺失该特化会让 make_tuple(ref(x)) 的结果类型是 tuple<reference_wrapper<X>> 而非
   tuple<X&>。 */
template <typename _Tp>
struct __decay_and_strip<reference_wrapper<_Tp> >
{
    typedef _Tp &__type;
};

// GCC: __get_helper(__Tuple_impl<__i, _Head, _Tail...>&)
template < ::std::size_t __i, typename _TL>
CXX14_DETAIL_CONSTEXPR inline typename tuple_ref<typename tuple_element<0, _TL>::type>::type
__get_helper(_Tuple_impl<__i, _TL> &__t) CXX14_DETAIL_NOEXCEPT
{
    return _Tuple_impl<__i, _TL>::_M_head(__t);
}

template < ::std::size_t __i, typename _TL>
CXX14_DETAIL_CONSTEXPR inline typename tuple_cref<typename tuple_element<0, _TL>::type>::type
__get_helper(const _Tuple_impl<__i, _TL> &__t) CXX14_DETAIL_NOEXCEPT
{
    return _Tuple_impl<__i, _TL>::_M_head(__t);
}

} // namespace detail

// GCC 6.4 <tuple> L1555-1565：_Swallow_assign / ignore
// constexpr（1.1.6）：LWG 2773（Making std::ignore constexpr，C++14 DR）要求
// ignore 及其赋值算子可用于常量表达式；GCC 6.4 尚未实现该 DR（无 constexpr），
// 宿主 libstdc++ 15 已标 constexpr。本库按 DR 补标；noexcept 维持既有契约不标。
struct _Swallow_assign
{
    template <typename _Tp>
    CXX14_DETAIL_CONSTEXPR const _Swallow_assign &operator=(const _Tp &) const
    {
        return *this;
    }
};

static CXX14_DETAIL_CONSTEXPR const _Swallow_assign ignore = _Swallow_assign();

namespace detail
{

/* make_tuple 实参转发（1.1.6）：C++14 标准 make_tuple 按值构造结果元素，
   对平凡可复制（trivially copyable）实参，拷贝与移动位等价，直接传 const&
   即可在常量表达式求值（标量与空类等平凡类实参均走此路）；非平凡类
   （如 tuple/pair）与 tag/rvalue 载体仍经 cxx14::move 保留移动入口。
   cxx14::move 的 tag/rvalue 载体在 C++98 载体模型下非字面类型（move 模块
   报告登记），故非平凡类实参的 make_tuple 调用不能常量求值（登记 B）。 */
template <typename _M,
          bool _Trivial = is_trivially_copyable<_M>::value &&
                          !move_detail::is_tag_impl<_M>::value>
struct __make_tuple_forward
{
    typedef tag<_M> type;
    static type get(_M &__a) { return cxx14::move(__a); }
};

template <typename _M>
struct __make_tuple_forward<_M, true>
{
    typedef const _M &type;
    static CXX14_DETAIL_CONSTEXPR type get(const _M &__a) CXX14_DETAIL_NOEXCEPT { return __a; }
};

template <typename _X>
struct __make_tuple_forward<tag<_X>, false>
{
    typedef tag<_X> type;
    static type get(tag<_X> &__a) { return cxx14::move(__a); }
};

template <typename _X>
struct __make_tuple_forward<rvalue<_X>, false>
{
    typedef tag<_X> type;
    static type get(rvalue<_X> &__a) { return cxx14::move(__a); }
};

} // namespace detail

// GCC: make_tuple(_Elements&&... __args) -> tuple<__decay_and_strip<_Elements>...>
// C++98：0~8 元定长重载；实参 const&，tag<X> 载体经 tuple_forward 保留移动入口。
CXX14_DETAIL_CONSTEXPR inline tuple<> make_tuple() { return tuple<>(); }

template <typename _M0>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type>
make_tuple(_M0 __a0)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0));
}

template <typename _M0, typename _M1>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type>
make_tuple(_M0 __a0, _M1 __a1)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1));
}

template <typename _M0, typename _M1, typename _M2>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2));
}

template <typename _M0, typename _M1, typename _M2, typename _M3>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3));
}

template <typename _M0, typename _M1, typename _M2, typename _M3, typename _M4>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3, _M4 __a4)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3), detail::__make_tuple_forward<_M4>::get(__a4));
}

template <typename _M0, typename _M1, typename _M2, typename _M3, typename _M4, typename _M5>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3, _M4 __a4, _M5 __a5)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3), detail::__make_tuple_forward<_M4>::get(__a4), detail::__make_tuple_forward<_M5>::get(__a5));
}

template <typename _M0, typename _M1, typename _M2, typename _M3, typename _M4, typename _M5, typename _M6>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3, _M4 __a4, _M5 __a5, _M6 __a6)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3), detail::__make_tuple_forward<_M4>::get(__a4), detail::__make_tuple_forward<_M5>::get(__a5), detail::__make_tuple_forward<_M6>::get(__a6));
}

template <typename _M0, typename _M1, typename _M2, typename _M3, typename _M4, typename _M5, typename _M6, typename _M7>
CXX14_DETAIL_CONSTEXPR inline tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type, typename detail::__decay_and_strip<_M7>::__type>
make_tuple(_M0 __a0, _M1 __a1, _M2 __a2, _M3 __a3, _M4 __a4, _M5 __a5, _M6 __a6, _M7 __a7)
{
    typedef tuple<typename detail::__decay_and_strip<_M0>::__type, typename detail::__decay_and_strip<_M1>::__type, typename detail::__decay_and_strip<_M2>::__type, typename detail::__decay_and_strip<_M3>::__type, typename detail::__decay_and_strip<_M4>::__type, typename detail::__decay_and_strip<_M5>::__type, typename detail::__decay_and_strip<_M6>::__type, typename detail::__decay_and_strip<_M7>::__type> __result_type;
    return __result_type(detail::__make_tuple_forward<_M0>::get(__a0), detail::__make_tuple_forward<_M1>::get(__a1), detail::__make_tuple_forward<_M2>::get(__a2), detail::__make_tuple_forward<_M3>::get(__a3), detail::__make_tuple_forward<_M4>::get(__a4), detail::__make_tuple_forward<_M5>::get(__a5), detail::__make_tuple_forward<_M6>::get(__a6), detail::__make_tuple_forward<_M7>::get(__a7));
}

// GCC: tie(_Elements&... __args) -> tuple<_Elements&...>
CXX14_DETAIL_CONSTEXPR inline tuple<> tie() CXX14_DETAIL_NOEXCEPT { return tuple<>(); }

template <typename _T0>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &>
tie(_T0 &__a0) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &>(__a0);
}

template <typename _T0, typename _T1>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &>
tie(_T0 &__a0, _T1 &__a1) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &>(__a0, __a1);
}

template <typename _T0, typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &>(__a0, __a1, __a2);
}

template <typename _T0, typename _T1, typename _T2, typename _T3>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &>(__a0, __a1, __a2, __a3);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &>(__a0, __a1, __a2, __a3, __a4);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &>(__a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>(__a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>
tie(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

// GCC: forward_as_tuple（C++14 返回右值引用；C++98 无右值引用，与 tie 同形，
// 需要移动时对元素再调用 cxx14::move；文档矩阵记录此差异。）
CXX14_DETAIL_CONSTEXPR inline tuple<> forward_as_tuple() CXX14_DETAIL_NOEXCEPT { return tuple<>(); }

template <typename _T0>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &>
forward_as_tuple(_T0 &__a0) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &>(__a0);
}

template <typename _T0, typename _T1>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &>(__a0, __a1);
}

template <typename _T0, typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &>(__a0, __a1, __a2);
}

template <typename _T0, typename _T1, typename _T2, typename _T3>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &>(__a0, __a1, __a2, __a3);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &>(__a0, __a1, __a2, __a3, __a4);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &>(__a0, __a1, __a2, __a3, __a4, __a5);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &>(__a0, __a1, __a2, __a3, __a4, __a5, __a6);
}

template <typename _T0, typename _T1, typename _T2, typename _T3, typename _T4, typename _T5, typename _T6, typename _T7>
CXX14_DETAIL_CONSTEXPR inline tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>
forward_as_tuple(_T0 &__a0, _T1 &__a1, _T2 &__a2, _T3 &__a3, _T4 &__a4, _T5 &__a5, _T6 &__a6, _T7 &__a7) CXX14_DETAIL_NOEXCEPT
{
    return tuple<_T0 &, _T1 &, _T2 &, _T3 &, _T4 &, _T5 &, _T6 &, _T7 &>(__a0, __a1, __a2, __a3, __a4, __a5, __a6, __a7);
}

// GCC: __get_helper / get（左值 + const 左值 + tag 载体形态）
template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_ref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT
{
    typedef typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5,
                                          _T6, _T7>::type _M_Types;
    typedef typename detail::tuple_impl_at<__i, _M_Types>::type _M_Impl;
    return detail::__get_helper<__i>(static_cast<_M_Impl &>(__t));
}

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_cref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT
{
    typedef typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5,
                                          _T6, _T7>::type _M_Types;
    typedef typename detail::tuple_impl_at<__i, _M_Types>::type _M_Impl;
    return detail::__get_helper<__i>(static_cast<const _M_Impl &>(__t));
}

template < ::std::size_t __i, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::tuple_ref<
    typename tuple_element<__i, tuple<_T0, _T1, _T2, _T3, _T4, _T5,
                                        _T6, _T7> >::type>::type
get(const tag<tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> > &__t) CXX14_DETAIL_NOEXCEPT
{
    // GCC: get(tuple<_Elements...>&&) 返回元素右值引用；C++98 以 tag 载体
    // 接受右值形态，返回元素左值，调用点再用 cxx14::move 消费（文档记录）。
    return cxx14::get<__i>(__t.get());
}

template <typename _Tp, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::__tuple_get_enable<
    typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                 _T7>::type,
    _Tp, typename detail::tuple_ref<_Tp>::type>::type
get(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT
{
    typedef typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5,
                                          _T6, _T7>::type _M_Types;
    return cxx14::get<cxx14::index_of<_M_Types, _Tp>::value>(__t);
}

template <typename _Tp, typename _T0, typename _T1, typename _T2,
          typename _T3, typename _T4, typename _T5, typename _T6,
          typename _T7>
CXX14_DETAIL_CONSTEXPR inline typename detail::__tuple_get_enable<
    typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                 _T7>::type,
    _Tp, typename detail::tuple_cref<_Tp>::type>::type
get(const tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__t) CXX14_DETAIL_NOEXCEPT
{
    typedef typename detail::tuple_types<_T0, _T1, _T2, _T3, _T4, _T5,
                                          _T6, _T7>::type _M_Types;
    return cxx14::get<cxx14::index_of<_M_Types, _Tp>::value>(__t);
}

// GCC: tuple swap（成员）+ 自由函数
template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7>
inline void swap(tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__x,
                 tuple<_T0, _T1, _T2, _T3, _T4, _T5, _T6, _T7> &__y)
{
    __x.swap(__y);
}

namespace detail
{

/* A-TUPLE-W2-001 / C++14 [tuple.rel]：两个 tuple 的元素个数必须相同。
   GCC libstdc++ 用 static_assert("tuple objects can only be compared if they
   have equal sizes") 拒绝；C++98 无 static_assert，这里用 SFINAE 落在比较算子
   的返回类型上：元数不等 -> 该算子从重载集移除，调用点报「no matching function」
   （与 get<T> 唯一性、构造等元数约束的干净拒绝口径一致，非函数体延迟硬错）。 */
template <typename _T0, typename _T1, typename _T2, typename _T3,
          typename _T4, typename _T5, typename _T6, typename _T7,
          typename _U0, typename _U1, typename _U2, typename _U3,
          typename _U4, typename _U5, typename _U6, typename _U7>
struct __tuple_compare_arity
    : ::cxx14::integral_constant<
          bool,
          ::cxx14::detail::tuple_arity<_T0, _T1, _T2, _T3, _T4, _T5, _T6,
                                       _T7>::value ==
              ::cxx14::detail::tuple_arity<_U0, _U1, _U2, _U3, _U4, _U5, _U6,
                                           _U7>::value>
{
};

} // namespace detail

// GCC L1310-1390：operator==/!=/</>/<=/>=（__tuple_compare 逐元素）
template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator==(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return __tuple_compare<_Tp, _Up, 0, detail::tuple_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7>::value>::__eq(__x, __y);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator!=(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return !__tuple_compare<_Tp, _Up, 0, detail::tuple_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7>::value>::__eq(__x, __y);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator<(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return __tuple_compare<_Tp, _Up, 0, detail::tuple_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7>::value>::__less(__x, __y);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator>(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return __tuple_compare<_Up, _Tp, 0, detail::tuple_arity<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value>::__less(__y, __x);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator<=(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return !__tuple_compare<_Up, _Tp, 0, detail::tuple_arity<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value>::__less(__y, __x);
}

template <typename _Tp0, typename _Tp1, typename _Tp2, typename _Tp3,
          typename _Tp4, typename _Tp5, typename _Tp6, typename _Tp7,
          typename _Up0, typename _Up1, typename _Up2, typename _Up3,
          typename _Up4, typename _Up5, typename _Up6, typename _Up7>
CXX14_DETAIL_CONSTEXPR inline typename cxx14::enable_if<
    detail::__tuple_compare_arity<
        _Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7,
        _Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7>::value,
    bool>::type
operator>=(const tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> &__x,
               const tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> &__y)
{
    typedef tuple<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7> _Tp;
    typedef tuple<_Up0, _Up1, _Up2, _Up3, _Up4, _Up5, _Up6, _Up7> _Up;
    return !__tuple_compare<_Tp, _Up, 0, detail::tuple_arity<_Tp0, _Tp1, _Tp2, _Tp3, _Tp4, _Tp5, _Tp6, _Tp7>::value>::__less(__x, __y);
}

// GCC 6.4 <tuple> L1410-1540：tuple_cat（变参 -> 0~8 元定长重载）
// GCC 用 __make_tuple_impl/__tuple_cat_result/__do_make_tuple 展开；C++98 无法
// 展开参数包，这里按“源元数 a + b <= 8”枚举重载；每个重载用元数 enable_if
// 约束（与 GCC __tuple_cat_result 的 sizeof... 检查等价），避免 8 形参下
// 尾部 null_type 造成的错误匹配。
CXX14_DETAIL_CONSTEXPR inline tuple<> tuple_cat() { return tuple<>(); }

template <typename _A0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0> tuple_cat(const tuple<_A0> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0>(cxx14::get<0>(__t0));
}

template <typename _A0, typename _A1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1> tuple_cat(const tuple<_A0, _A1> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0));
}

template <typename _A0, typename _A1, typename _A2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2> tuple_cat(const tuple<_A0, _A1, _A2> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5>::value == 6,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6>::value == 7,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7> &__t0,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value == 8,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0), cxx14::get<7>(__t0));
}

template <typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0> tuple_cat(const tuple<> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0>(cxx14::get<0>(__t1));
}

template <typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1>(cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3, _B4> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3, _B4>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3, _B4, _B5> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5>::value == 6,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3, _B4, _B5>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5, _B6>::value == 7,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1), cxx14::get<6>(__t1));
}

template <typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6, typename _B7>
CXX14_DETAIL_CONSTEXPR inline tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7> tuple_cat(const tuple<> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<null_type>::value == 0 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7>::value == 8,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t0;
    return tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6, _B7>(cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1), cxx14::get<6>(__t1), cxx14::get<7>(__t1));
}

template <typename _A0, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0>(cxx14::get<0>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2, _B3> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2, _B3>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2, _B3, _B4> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2, _B3, _B4>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2, _B3, _B4, _B5> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5>::value == 6,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2, _B3, _B4, _B5>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1));
}

template <typename _A0, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5, typename _B6>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _B0, _B1, _B2, _B3, _B4, _B5, _B6> tuple_cat(const tuple<_A0> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5, _B6> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0>::value == 1 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5, _B6>::value == 7,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _B0, _B1, _B2, _B3, _B4, _B5, _B6>(cxx14::get<0>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1), cxx14::get<6>(__t1));
}

template <typename _A0, typename _A1, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1, _B2> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1, _B2, _B3> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1, _B2, _B3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1, _B2, _B3, _B4> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1, _B2, _B3, _B4>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1));
}

template <typename _A0, typename _A1, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4, typename _B5>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _B0, _B1, _B2, _B3, _B4, _B5> tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4, _B5> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1>::value == 2 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4, _B5>::value == 6,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _B0, _B1, _B2, _B3, _B4, _B5>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1), cxx14::get<5>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0, _B1> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0, _B1, _B2> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0, _B1, _B2, _B3> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0, _B1, _B2, _B3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _B0, typename _B1, typename _B2, typename _B3, typename _B4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _B0, _B1, _B2, _B3, _B4> tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<_B0, _B1, _B2, _B3, _B4> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2>::value == 3 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3, _B4>::value == 5,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _B0, _B1, _B2, _B3, _B4>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1), cxx14::get<4>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _B0> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _B0, _B1> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _B0, _B1, _B2> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _B0, typename _B1, typename _B2, typename _B3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _B0, _B1, _B2, _B3> tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<_B0, _B1, _B2, _B3> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4 &&
                                    detail::tuple_arity<_B0, _B1, _B2, _B3>::value == 4,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _B0, _B1, _B2, _B3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1), cxx14::get<3>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _B0> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _B0, _B1> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _B0, typename _B1, typename _B2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _B0, _B1, _B2> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0, const tuple<_B0, _B1, _B2> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5 &&
                                    detail::tuple_arity<_B0, _B1, _B2>::value == 3,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _B0, _B1, _B2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1), cxx14::get<2>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _B0> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5>::value == 6 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<0>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _B0, typename _B1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _B0, _B1> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5> &__t0, const tuple<_B0, _B1> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5>::value == 6 &&
                                    detail::tuple_arity<_B0, _B1>::value == 2,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _B0, _B1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<0>(__t1), cxx14::get<1>(__t1));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _B0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _B0> tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6> &__t0, const tuple<_B0> &__t1,
                            typename cxx14::enable_if<
                                detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6>::value == 7 &&
                                    detail::tuple_arity<_B0>::value == 1,
                                detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _B0>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0), cxx14::get<0>(__t1));
}

// GCC 6.4 tuple_cat 的空 tuple 源
// 定长枚举必须覆盖“单源 0 元 / 两源中第二源为空”的 10 个组合（空 tuple 是合法
// 的 0 和，文档契约“1~2 个源、总和≤8”包含它们）。结果元素类型仍取源 tuple 的
// 元素类型（与 GCC __tuple_element_t 一致，不 decay）。
CXX14_DETAIL_CONSTEXPR inline tuple<> tuple_cat(const tuple<> &__t0)
{
    (void)__t0;
    return tuple<>();
}

CXX14_DETAIL_CONSTEXPR inline tuple<> tuple_cat(const tuple<> &__t0, const tuple<> &__t1)
{
    (void)__t0;
    (void)__t1;
    return tuple<>();
}

template <typename _A0>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0>
tuple_cat(const tuple<_A0> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0>::value == 1, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0>(cxx14::get<0>(__t0));
}

template <typename _A0, typename _A1>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1>
tuple_cat(const tuple<_A0, _A1> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1>::value == 2, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1>(cxx14::get<0>(__t0), cxx14::get<1>(__t0));
}

template <typename _A0, typename _A1, typename _A2>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2>
tuple_cat(const tuple<_A0, _A1, _A2> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2>::value == 3, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3>
tuple_cat(const tuple<_A0, _A1, _A2, _A3> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3>::value == 4, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4>
tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3, _A4>::value == 5, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3, _A4>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5>
tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5>::value == 6, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6>
tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6>::value == 7, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0));
}

template <typename _A0, typename _A1, typename _A2, typename _A3, typename _A4, typename _A5, typename _A6, typename _A7>
CXX14_DETAIL_CONSTEXPR inline tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>
tuple_cat(const tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7> &__t0, const tuple<> &__t1,
          typename cxx14::enable_if<detail::tuple_arity<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>::value == 8, detail::__tuple_ctor_pass>::type = detail::__tuple_ctor_pass())
{
    (void)__t1;
    return tuple<_A0, _A1, _A2, _A3, _A4, _A5, _A6, _A7>(cxx14::get<0>(__t0), cxx14::get<1>(__t0), cxx14::get<2>(__t0), cxx14::get<3>(__t0), cxx14::get<4>(__t0), cxx14::get<5>(__t0), cxx14::get<6>(__t0), cxx14::get<7>(__t0));
}

} // namespace cxx14

CXX14_DIAGNOSTIC_POP_MSVC()
#endif // CXX14_TUPLE_TUPLE_HPP
