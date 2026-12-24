#ifndef CXX14_CONTAINER_PAIR_HPP
#define CXX14_CONTAINER_PAIR_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_pair.h>（third_party 只读参考），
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
//

// cxx14/detail/container/pair.hpp —— 容器支撑层：pair
//
// 来源：third_party/gcc-6.4/include/c++/6/bits/stl_pair.h（C++14 语义，C++98
// 词汇表达）；pair 放 cxx14 顶层。
// 与 GCC 6.4 C++98 分支的差异（均为修复 C++14 语义偏离）：
//   - 二参构造参数对“引用元素”折叠为 A&（C++98 无引用折叠，否则 pair<T&,U&>
//     形成“引用的引用”硬错）；C++98 等价见 detail::__pair_param。
//   - 显式声明拷贝赋值（C++11 起非静态引用成员使隐式拷贝赋值被删除），按 std
//     语义逐个赋值；拷贝/转换赋值、转换/二参构造按 _PCC* 约束做 SFINAE。
//   - 默认构造：C++11+ 档对齐 GCC 6.4 `stl_pair.h:211-230` 的隐式/显式两条
//     约束构造模板（元素既须可默认构造，隐式默认构造的才走非 explicit 重载）；
//     元素不可默认构造时 pair 不可默认构造（SFINAE，`is_default_constructible`
//     与 std 一致，GCC 15 上不再实例化元素默认构造硬错误）；C++98 档保留无
//     约束值初始化（C++98 语言边界 K1）。
//   - make_pair 按 C++14 __decay_and_strip 对 reference_wrapper<T> 解包为 T&。
//   - tag 转发构造/赋值：C++14 pair(U1&&,U2&&) 与 pair& operator=(pair&&)
//     的 C++98 载体（容器节点就地构造 pair<const K,V>、move-only 键/元素）；
//     另加 pair(const std::pair<U1,U2>&) 互操作构造。
//   - 1.1.4：构造 SFINAE 形参由 `enable_if<..., int>::type* = 0` 改为类类型
//     默认实参 `detail::__pair_ctor_pass = detail::__pair_ctor_pass()`，消除
//     C++14 禁止的多参调用越权（pair(tag,tag,0)/pair(pair,0) 等，见
//     docs/验证/1.1.4/utility.md）。
//   - 1.1.6：C++14 常量表达式属性。C++14 [pairs.pair] 规定 pair 的默认/二参/
//     拷贝/转换构造与 `make_pair` 为 constexpr，[pairs.spec] 规定 pair 的六个
//     关系运算符为 constexpr；C++98 语法无 constexpr，统一用平台宏
//     `CXX14_DETAIL_CONSTEXPR`（C++14+ 落成 constexpr，C++98/11 展开为空，登记
//     B 类）。`pair::swap` / `operator=` 在 C++14 标准中不是 constexpr，保持不标。
//   - 1.1.9：声明面与 GCC 6.4 / C++14 [pairs.pair] 对齐。C++11+ 拷贝构造恢复
//     `constexpr pair(const pair&) = default;`（GCC 6.4 `stl_pair.h:288`），
//     平凡/不抛拷贝可观察、不可拷贝元素隐式删除；C++98 无 `= default`，条件
//     形参回退到 `const __pair_unusable&`（任意 pair 源均不可绑定）。拷贝赋值
//     不可赋值回退形参同样改为 `const __pair_unusable&`（对应 GCC 6.4
//     `stl_pair.h:362-378` 的 deleted `__wrap_nonesuch` 分支），使
//     is_constructible / is_assignable 的 trait 值与 std / GCC 6.4 一致。
// std::get<pair>（C++14 新增）在 <cxx14/utility/utility.hpp> 实现；本文件不引入
// utility 依赖（避免容器 ↔ utility 循环包含），容器只用 first/second。
// 比较运算保留 stl_pair.h 的 ==/!=/</>/<=/>= 六件套。

#include <utility>   // std::pair（C++98 标准设施）：pair 的 std::pair 互操作构造

#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/move/move.hpp>   // cxx14::tag（tag 转发构造的载体类型）
#include <cxx14/detail/container/memory.hpp>
// 共享引用折叠 traits（__pair_param / __pair_lref）：container 支撑层与
// utility 的公开 get() 共用，收口在 platform/support/pair_traits.hpp。
#include <cxx14/detail/platform/support/pair_traits.hpp>

/* pair 元素交换的 ADL 兜底（HUNT-R1-C8-01）：C++14 [pairs] 规定 pair::swap 的
   效果是无限定 `swap(first, p.first)` / `swap(second, p.second)`（两阶段查找，
   元素命名空间的定制 swap 经 ADL 参与重载决议），而不是限定调用 std::swap。
   该 helper 必须放在 cxx14 命名空间之外——否则 unqualified swap 的普通查找会先
   找到本库泛型 cxx14::swap，遮蔽元素命名空间内的定制 swap。与 tuple 模块
   （cxx14_tuple_swap_detail）同因同治。 */
namespace cxx14_pair_swap_detail
{
using ::std::swap;

template <typename _Tp>
inline void
adl_swap(_Tp &__a, _Tp &__b)
{
    swap(__a, __b);
}
} // namespace cxx14_pair_swap_detail

namespace cxx14
{

/* 前置声明（定义见 cxx14/functional/reference_wrapper.hpp）。make_pair 的
   __pair_decay_and_strip 需要识别 reference_wrapper<T> 才能像 std C++14 一样
   解包成 T&；这里只前置声明，不引入 functional 模块依赖。 */
template <typename _Tp>
class reference_wrapper;

namespace detail
{

/* pair 二参构造的形参类型 / 元素可写引用类型（__pair_param / __pair_lref）实体在
   平台共享 support 层 <cxx14/detail/platform/support/pair_traits.hpp>；本头顶部
   include 该头，实体在 cxx14::detail 根命名空间。 */

/* 占位形参类型：元素不可构造时二参构造退化为该类型，重载不可行（SFINAE）。 */
class __pair_unusable
{
  private:
    __pair_unusable();
};

/* 1.1.4：C++98 模板构造 SFINAE 的默认实参防护（与 tuple 1.1.3 的
   __tuple_ctor_pass 同因同治）。
   C++14 的参与约束写在模板默认实参上（C++11 特性，C++98 不可写），本库改用
   「enable_if 形参」。若该形参为 `enable_if<..., int>::type* = 0`，默认值 0
   是空指针常量，会让 C++14 明确禁止的多参调用（pair(tag,tag,0)、
   pair(pair<short,short>,0)、pair(std::pair<...>,int*) 等）静默可编译。
   改为类类型默认实参后：合法调用由默认实参 __pair_ctor_pass() 填充；越权调用
   里的 0/指针/整数不能转换为空类 -> 重载不可行（与 std 同样拒绝）；约束不满足
   时 enable_if<false, ...>::type 仍缺失，在模板实参替换阶段 SFINAE 掉
   （GCC 4.4/4.8/15、Clang 的 C++98 档实测，见 docs/验证/1.1.4/utility.md）。 */
struct __pair_ctor_pass
{
};

/* 可由“二参构造的形参类型”构造（对应 GCC _PCC 的 _ConstructiblePair）。 */
template <typename _Tp>
struct __pair_constructible
    : is_constructible<_Tp, typename __pair_param<_Tp>::type>
{
};

/* 二参构造形参：可构造时用真类型，否则退化为 __pair_unusable。 */
template <typename _Tp, bool _Ok = __pair_constructible<_Tp>::value>
struct __pair_param_if
{
    typedef __pair_unusable type;
};

template <typename _Tp>
struct __pair_param_if<_Tp, true>
{
    typedef typename __pair_param<_Tp>::type type;
};

/* 直接初始化可用性探针：`_To` 能否由实参类型 `_Arg` 直接初始化
   （[dcl.init] 直接初始化语义：explicit 构造函数可用、访问检查按直接初始化）。
   动机：无 __is_constructible 内建的老编译器（GCC 4.4–5.4 / 老 Clang）上，
   is_constructible 的跨类型源近似走“隐式转换到 const To&”，会把 explicit
   构造判假 —— pair 的 tag 转发构造（元素 tag 构造为 explicit）与跨类型转换
   构造（如 Expl 的 explicit Expl(int)）因此被 SFINAE 整体禁掉，g++5.4/4.4.7
   下 pair_tag_test/pair_test 编译失败。
   能力分档（见 detail/platform/compiler/type_traits_probe.hpp 的
   CXX14_TT_DIRECT_INIT_EXPR_SFINAE）：有表达式 SFINAE 的编译器用
   `__typeof__(T(declval<A>()))` 精确判定（不触碰目标拷贝构造，故无 GCC
   4.4.7 私有拷贝构造硬错误）；其它无内建编译器退回 is_constructible
   （B 类近似）。
   注意：**不在 type_traits.hpp 全局改 is_constructible** —— 全局直接初始化
   探针会实例化 functional/function.hpp 的 ctor SFINAE 近似，在 GCC 4.4.7
   上是硬错误（功能性 TU 会硬错），故更精确的语义只限制在 pair 的元素
   构造判定内。 */
template <typename _Tp>
struct __pair_expr_id
{
    typedef _Tp type;
};

/* 直接初始化表达式的实参形态：`_Arg` 是形参类型（`const T&` / 引用折叠后的
   `T&`），先剥引用再取对象左值（`*(_Arg*)0`），不能直接 `*(_Arg*)0`
   （指向引用的指针非法；GCC 4.4.7/5.4 会把所有类目标误判为假）。 */
template <typename _Arg>
struct __pair_probe_source
{
    typedef typename remove_reference<_Arg>::type type;
};

/* 直接初始化表达式探针的适用范围（旧编译器兼容）：
   * 仅对**类/联合**目标启用：标量/指针/函数指针/引用目标不会从跨类型构造
     获益，反而在旧 Clang 上把整型常量/函数指针转换编成扩展告警或硬错误
     （pair.hpp 旧版在 tuple_make_tie/ref 测试的 int→指针路径）；
   * 同型源（含 `const T&` → T）不走表达式：那是拷贝构造路径，旧编译器上
     私有 copy 构造是硬错误（GCC 4.4.7：tuple/conversions_test.cpp:87、
     tuple_construct_test.cpp:250、tuple_layout_test.cpp:73）。同型判真由
     is_constructible 近似给出（旧编译器保守为真；可拷贝类型真、私有拷贝在
     运行期/其它探针处拒——与 C++14 真实约束的差异按 B 类登记）；
   * 跨类型类构造仍用表达式：GCC 4.4.7 可识别公有 explicit 标签/转换构造，
     私有**转换**构造的访问错误在 GCC 上按替换失败处理（B 类近似）。 */
template <typename _To, typename _Arg>
struct __pair_direct_init_ok
{
    typedef typename remove_cv<_To>::type _To0;
    typedef typename remove_cv<
        typename __pair_probe_source<_Arg>::type>::type _Arg0;
    static const bool value =
        (is_class<_To0>::value || is_union<_To0>::value) &&
        !is_same<_To0, _Arg0>::value;
};

template <typename _To, typename _Arg,
          bool = __pair_direct_init_ok<_To, _Arg>::value>
struct __pair_direct_init
    : is_constructible<_To, _Arg>
{
};

#if defined(CXX14_TT_DIRECT_INIT_EXPR_SFINAE)
template <typename _To, typename _Arg>
struct __pair_direct_init<_To, _Arg, true>
{
    template <typename _T2, typename _A2>
    static char test(typename __pair_expr_id<
                         __typeof__(_T2(*(
                             typename __pair_probe_source<_A2>::type *)0))>::type *);

    template <typename _T2, typename _A2>
    static char (&test(...))[2];

    static const bool value = sizeof(test<_To, _Arg>(0)) == 1;
};
#endif

/* 可赋值（对应 GCC 的 is_copy_assignable<_T1>；引用元素按“引用可赋值”）。
   旧编译器（GCC 4.4–4.9 / Clang 3.x 无 __is_assignable 内建）的 is_assignable
   对同型类采用乐观近似：私有/删除的拷贝赋值仍判真。**不能**用赋值表达式探针
   替代——GCC 4.4 / Clang 3.4 在 `sizeof` 形参替换中遇到私有 operator= 会硬错
   而非 SFINAE。这里保留 is_assignable 近似；是否真正调用 pair 赋值由实际
   实例化决定（不可赋值类型一旦调用仍按语言规则编译失败）。 */
template <typename _Tp>
struct __pair_assignable : is_assignable<_Tp &, const _Tp &>
{
};

template <typename _Tp>
struct __pair_assignable<_Tp &> : is_assignable<_Tp &, _Tp &>
{
};

/* _T1 可由 _U1 构造（对应 GCC _PCC 的 _ConstructiblePair；
   `const _U1&` 的 C++98 折叠走 __pair_param）。 */
template <typename _To, typename _From>
struct __pair_constructible_from
    : __pair_direct_init<_To, typename __pair_param<_From>::type>
{
};

/* _To 可由 _From 隐式转换（对应 GCC _PCC 的 _ImplicitlyConvertiblePair）。
   注意：is_convertible 对“目标不可拷贝”的类型会因按值探针访问私有拷贝构造
   而硬错（如 NonCopy），故仅在 __pair_constructible_from 为真时才实例化
   is_convertible（惰性二段分派）；不可构造时直接假。 */
template <typename _To, typename _From,
          bool _Constructible = __pair_constructible_from<_To, _From>::value>
struct __pair_implicitly_convertible_from : false_type
{
};

/* tag 载体探测：识别 cxx14::tag<_U>（C++14 右值 T&& 的 C++98 载体）。 */
template <typename _From>
struct __pair_is_tag : false_type
{
};

template <typename _U>
struct __pair_is_tag<cxx14::tag<_U> > : true_type
{
};

/* 隐式可转换探测：普通类型仍用 is_convertible；**tag 载体不得实例化
   is_convertible** —— 其 C++98 按值探针 `test(_To)` 要求目标类型可拷贝，
   move-only 目标会因访问私有拷贝构造而硬错（是编译错误而非 SFINAE）。
   语义：tag<T> 对应 C++14 的 T&&，而 T 的 tag 构造入口非 explicit，故
   tag<T> → T 属隐式可转换；能走到本分支时 __pair_constructible_from 已为
   真，直接 true_type。 */
template <typename _To, typename _From,
          bool _IsTag = __pair_is_tag<_From>::value>
struct __pair_conv_probe
    : is_convertible<typename __pair_param<_From>::type, _To>
{
};

template <typename _To, typename _U>
struct __pair_conv_probe<_To, cxx14::tag<_U>, true> : true_type
{
};

template <typename _To, typename _From>
struct __pair_implicitly_convertible_from<_To, _From, true>
    : __pair_conv_probe<_To, _From>
{
};

/* pair 元素的可写引用类型 __pair_lref（对应 C++11 的 `_Tp1&`，引用元素折叠
   为自身）已迁到平台共享 support 层 pair_traits.hpp（同 __pair_param）。 */

/* _To 可由 tag<_From> 载体就地移动构造（C++14 pair 转发构造的 C++98 约束）。
   map 的 value_type 是 pair<const K, V>：_To = const K 时同样成立
   （const 成员是“初始化”而不是“赋值”，K(const tag<K>&) 可直接构造它）。 */
template <typename _To, typename _From>
struct __pair_tag_constructible : __pair_direct_init<_To, const tag<_From> &>
{
};

/* 目标元素可由源元素赋值（转换赋值约束）。 */
template <typename _To, typename _From>
struct __pair_assignable_from
    : is_assignable<_To &, typename __pair_param<_From>::type>
{
};

template <typename _To, typename _From>
struct __pair_assignable_from<_To &, _From>
    : is_assignable<_To &, typename __pair_param<_From>::type>
{
};

/* make_pair 的 __decay_and_strip（GCC 6.4 type_traits 的 __decay_and_strip /
   __strip_reference_wrapper）：decay 之后再把 reference_wrapper<T> 解包成 T&。
   名字带 __pair_ 前缀是为了与 tuple 模块（make_tuple 用）的同名 helper 区分，
   二者语义不同且 pair 层不能反向依赖 tuple.hpp。 */
template <typename _Tp>
struct __pair_strip_reference_wrapper
{
    typedef _Tp __type;
};

template <typename _Tp>
struct __pair_strip_reference_wrapper<reference_wrapper<_Tp> >
{
    typedef _Tp &__type;
};

template <typename _Tp>
struct __pair_decay_and_strip
{
    typedef typename __pair_strip_reference_wrapper<
        typename decay<_Tp>::type>::__type __type;
};

/* 把 make_pair 的按值形参转成元素构造实参：reference_wrapper 解包为 T&，
   其余按原左值转发。 */
template <typename _Tp>
CXX14_DETAIL_CONSTEXPR inline _Tp &
__pair_unwrap_ref(_Tp &__v)
{
    return __v;
}

template <typename _Tp>
CXX14_DETAIL_CONSTEXPR inline _Tp &
__pair_unwrap_ref(reference_wrapper<_Tp> &__v)
{
    return __v.get();
}

/* ---------------------------------------------------------------------------
 * pair 元素交换分派：逐元素可感知 swap（嵌套含引用成员 pair 的静默丢值修复）。
 * 旧实现用“去引用类型的三拷贝”，对元素内部含引用的 pair 会把临时量绑定到同一
 * 组引用、第二次赋值覆盖另一侧 referent 而静默丢值。分派顺序（见 move.hpp
 * move_detail::element_swap_dispatch，唯一实现）：
 *   1) 元素有 ADL 定制 swap -> 无限定 `using std::swap; swap(a,b)`（C8-01/02/03）；
 *   2) 元素有成员 swap -> a.swap(b)（嵌套 pair 递归到标量）；
 *   3) 元素有 tag 移动构造且无成员 swap -> move_detail::swap_one（tag 三交换）；
 *   4) 其余 -> ADL swap 兜底（C++98 拷贝三交换 / 元素定制 swap）。
 * 本处只提供 pair 专属兜底策略：两阶段 ADL swap，语义与 std::pair 一致。
 * --------------------------------------------------------------------------- */
struct __pair_swap_fallback
{
    template <typename _Tp>
    static void apply(_Tp &__a, _Tp &__b)
    {
        ::cxx14_pair_swap_detail::adl_swap(__a, __b);
    }
};

template <typename _Tp>
inline void
__pair_swap_one(_Tp &__a, _Tp &__b)
{
    cxx14::move_detail::element_swap_dispatch<
        _Tp, __pair_swap_fallback>::apply(__a, __b);
}

/* ---------------------------------------------------------------------------
 * tag 转发赋值（C++14 `pair& operator=(pair&&)` 的 C++98 载体）
 *
 * exchange(T&, const tag<T>&) 的赋值步要求 `T` 有 operator=(const tag<T>&)；
 * pair 原先只有拷贝/转换赋值。逐元素 tag 赋值入口（C++14 移动赋值等价）：
 *   * 元素有 tag 移动赋值（has_tag_assign）→ 真移动（move-only 元素可用）；
 *   * 否则退回拷贝赋值（C++14 中按右值绑定 const E& 走拷贝赋值，语义等价）；
 *   * 两者都不可赋值 → 与 C++14 一样编译失败。
 * 引用元素（_T1 = T&）经函数形参推导为 T&，赋值写穿 referent，与 std 一致。
 * 探测沿用 move.hpp has_tag_ctor 的两档策略：有 CXX14_TT_ASSIGNABLE 用内建
 * is_assignable，否则用赋值表达式 SFINAE 探针（C++98 老编译器的 is_assignable
 * 近似对“不同型源”保守判假，会把实现了 tag 赋值的元素误判进拷贝分支）。
 * --------------------------------------------------------------------------- */
template <typename _Tp>
struct __pair_has_tag_assign
#if defined(CXX14_TT_ASSIGNABLE)
    : is_assignable<_Tp &, const tag<_Tp> &>
{
};
#else
{
    template <typename _U>
    static move_detail::yes_type test(char (*)[sizeof(static_cast<_U &>(*(_U *)0)
                                                  = *(const tag<_U> *)0)]);

    template <typename _U>
    static move_detail::no_type test(...);

    enum
    {
        value = sizeof(test<_Tp>(0)) == sizeof(move_detail::yes_type)
    };
    typedef integral_constant<bool, value> type;
};
#endif

/* 元素走 tag 赋值（适用于实现了 tag 移动赋值的元素）。 */
template <typename _Tp>
inline void
__pair_tag_assign_tag(_Tp &__a, const tag<_Tp> &__b, true_type)
{
    __a = __b;
}

/* 元素退回拷贝赋值（对应 C++14 右值绑定 const E& 的拷贝赋值）。 */
template <typename _Tp>
inline void
__pair_tag_assign_tag(_Tp &__a, const tag<_Tp> &__b, false_type)
{
    __a = __b.get();
}

/* 元素分派：只有实现了 tag 移动构造的元素，`cxx14::move(element)` 才返回
 * tag<E>；否则（标量/无 tag 构造的类）直接拷贝赋值。 */
template <typename _Tp,
          bool _HasTagCtor = move_detail::has_tag_ctor<_Tp>::value>
struct __pair_tag_assign_dispatch;

template <typename _Tp>
struct __pair_tag_assign_dispatch<_Tp, true>
{
    static void apply(_Tp &__a, _Tp &__b)
    {
        __pair_tag_assign_tag(__a, cxx14::move(__b),
                              typename __pair_has_tag_assign<_Tp>::type());
    }
};

template <typename _Tp>
struct __pair_tag_assign_dispatch<_Tp, false>
{
    static void apply(_Tp &__a, _Tp &__b) { __a = __b; }
};

/* 元素级 tag 赋值（形参推导，避免 _T1 = T& 时的“引用的引用”硬错）。 */
template <typename _Tp>
inline void
__pair_tag_assign_element(_Tp &__a, _Tp &__b)
{
    __pair_tag_assign_dispatch<_Tp>::apply(__a, __b);
}

/* pair 的 tag 赋值可行性（元素 tag 赋值或拷贝赋值任一可用即可）。
   惰性分派：拷贝赋值可行时不再实例化 __pair_has_tag_assign 的表达式探针——
   旧编译器对“私有拷贝赋值、无 tag 赋值”的元素（如 explicit_moveonly 的
   MoveOnly）会在探针里硬错，而这类元素只需在真正调用 tag 赋值时才报错；
   pair 类型声明/构造/emplace 不应因此被误杀。 */
template <typename _Tp, bool _Copy = __pair_assignable<_Tp>::value>
struct __pair_tag_assign_ok : true_type
{
};

template <typename _Tp>
struct __pair_tag_assign_ok<_Tp, false>
    : __pair_has_tag_assign<typename remove_reference<_Tp>::type>
{
};

/* ---------------------------------------------------------------------------
 * tag 移动构造（C++14 `pair(pair&&)` 的 C++98 载体）
 *
 * exchange(T&, const tag<T>&) 的旧值交付走 rvalue<T> 载体，需要 T 有 tag 移动
 * 构造（move_traits 判据）；本处补逐元素 tag 构造：
 *   * 元素有 tag 移动构造 → 真移动；否则退回拷贝构造；
 *   * 引用元素（_T1 = E&）按 C++14 语义绑定同一 referent（不移动 referent）；
 *   * 元素既无 tag 构造也不可拷贝构造时本构造经 enable_if 退出（pair 不可
 *     移动/拷贝构造，与 std 一致）。
 * 形参推导用辅助 arg 包装，返回 tag<E> 或 const E&/E&，避免按值中转造成
 * move-only 元素被拷贝。
 * --------------------------------------------------------------------------- */
template <typename _Tp, bool _Move>
struct __pair_tag_ctor_arg;

template <typename _Tp>
struct __pair_tag_ctor_arg<_Tp, true>
{
    static tag<_Tp> apply(_Tp &__e) { return cxx14::move(__e); }
};

template <typename _Tp>
struct __pair_tag_ctor_arg<_Tp, false>
{
    static const _Tp &apply(_Tp &__e) { return __e; }
};

/* 引用元素：绑定同一 referent（C++14 pair<E&,F&> 移动构造 = 默认构造，复制引用）。 */
template <typename _Tp>
struct __pair_tag_ctor_arg<_Tp &, true>
{
    static _Tp &apply(_Tp &__e) { return __e; }
};

template <typename _Tp>
struct __pair_tag_ctor_arg<_Tp &, false>
{
    static _Tp &apply(_Tp &__e) { return __e; }
};

/* 元素可由 tag 移动构造：引用元素恒可（绑定），否则 has_tag_ctor<elem>。
   const 元素显式走拷贝回退：不实例化 has_tag_ctor<const T>（GCC 4.4-9 的
   表达式探针在 T 带 const 时会因“const 对象无法由 tag 构造”而硬错误，
   且 const 元素本就不能移动）。 */
template <typename _Tp, bool _IsRef = is_reference<_Tp>::value>
struct __pair_tag_ctor_elem
    : move_detail::has_tag_ctor<typename remove_reference<_Tp>::type>
{
};

template <typename _Tp>
struct __pair_tag_ctor_elem<_Tp, true> : true_type
{
};

template <typename _Tp>
struct __pair_tag_ctor_elem<const _Tp, false> : false_type
{
};

/* pair tag 构造整体可行性：元素各自可 tag 构造或可拷贝构造。 */
template <typename _Tp, bool _IsRef = is_reference<_Tp>::value>
struct __pair_tag_ctor_ok
    : integral_constant<
          bool,
          __pair_tag_ctor_elem<_Tp>::value || __pair_constructible<_Tp>::value>
{
};

template <typename _Tp>
struct __pair_tag_ctor_ok<_Tp, true> : true_type
{
};

/* const 元素：拷贝构造路径（不实例化 __pair_constructible<const T>，避免
   老编译器对 const 目标的 constructible 探针硬错误）。 */
template <typename _Tp>
struct __pair_tag_ctor_ok<const _Tp, false> : true_type
{
};

#if CXX14_TT_CXX11
/* 1.1.10：默认构造的隐式/显式双约束（GCC 6.4 `type_traits:1372-1399` 的
   __is_implicitly_default_constructible + `stl_pair.h:211-230`）。
   `{}` 初始化只对隐式默认构造可行；`const _Tp&` 绑定失败时 SFINAE 回退到
   `__test(...)`。C++11+ 才可用（C++98 无变参/默认模板实参，见 K1）。 */
template <typename _Tp>
struct __pair_implicit_default_probe
{
  private:
    template <typename _U1>
    static void __helper(const _U1 &);

    template <typename _U1>
    static true_type __test(const _U1 &,
                            decltype(__helper<const _U1 &>({})) * = 0);

    static false_type __test(...);

  public:
    typedef decltype(__test(declval<_Tp>())) type;
    static const bool value = type::value;
};

template <typename _Tp>
struct __pair_implicitly_default_constructible
    : integral_constant<bool,
                        is_default_constructible<_Tp>::value
                            && __pair_implicit_default_probe<_Tp>::value>
{
};
#endif

} // namespace detail

template <typename _T1, typename _T2>
struct pair
{
    typedef _T1 first_type;
    typedef _T2 second_type;

    _T1 first;
    _T2 second;

    /* 默认构造。
       C++11+ 档按 GCC 6.4 `stl_pair.h:211-230` 的两条约束模板：
         * 非 explicit：两元素均隐式默认构造可行（`{}` 可行）；
         * explicit：两元素均可默认构造（`is_default_constructible`），但至少
           一个不是隐式默认构造（典型：`explicit` 默认构造的元素）。
       两者均不满足时本 pair 不可默认构造（SFINAE；元素不可默认构造时
       `is_default_constructible<pair<...>>` = false 且不实例化元素默认构造）。
       C++98 档无函数模板默认实参/`{}` 隐式判定，保留无约束值初始化
       （C++98 语言边界 K1，见文件头与 docs/test-contract/utility.md §7.1）。 */
#if CXX14_TT_CXX11
    template <typename _U1 = _T1, typename _U2 = _T2,
              typename enable_if<
                  detail::__pair_implicitly_default_constructible<_U1>::value
                      && detail::__pair_implicitly_default_constructible<_U2>::value,
                  bool>::type = true>
    CXX14_DETAIL_CONSTEXPR pair() : first(), second() {}

    template <typename _U1 = _T1, typename _U2 = _T2,
              typename enable_if<
                  is_default_constructible<_U1>::value
                      && is_default_constructible<_U2>::value
                      && !(detail::__pair_implicitly_default_constructible<_U1>::value
                           && detail::__pair_implicitly_default_constructible<_U2>::value),
                  bool>::type = false>
    explicit CXX14_DETAIL_CONSTEXPR pair() : first(), second() {}
#else
    CXX14_DETAIL_CONSTEXPR pair() : first(), second() {}
#endif

    /* 二参构造（GCC C++14: pair(const _T1&, const _T2&) + _ConstructiblePair
       约束；引用元素参数类型折叠为 A&，避免“引用的引用”硬错）。 */
    CXX14_DETAIL_CONSTEXPR pair(typename detail::__pair_param_if<_T1>::type __a,
                                typename detail::__pair_param_if<_T2>::type __b)
        : first(__a), second(__b)
    {
    }

    /* tag 转发构造：C++14 `pair(U1&&, U2&&)` 的 C++98 载体形态。
       容器 emplace 在节点内就地构造 pair<const K,V> 时传入 tag<K>/tag<V>，
       这里把 first/second 就地移动构造（move-only 元素可用）。
       三段形态覆盖 emplace(move(k), move(v)) / emplace(move(k), v) /
       emplace(k, move(v))；_T1 = const K 时 tag<K> 仍可直接初始化 const 成员。 */
    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR pair(const tag<_U1> &__a, const tag<_U2> &__b,
                                typename enable_if<
                                    detail::__pair_tag_constructible<_T1, _U1>::value
                                        && detail::__pair_tag_constructible<_T2, _U2>::value,
                                    detail::__pair_ctor_pass>::type
                                    = detail::__pair_ctor_pass())
        : first(__a), second(__b)
    {
    }

    template <typename _U1>
    CXX14_DETAIL_CONSTEXPR pair(const tag<_U1> &__a,
                                typename detail::__pair_param<_T2>::type __b,
                                typename enable_if<
                                    detail::__pair_tag_constructible<_T1, _U1>::value
                                        && detail::__pair_constructible<_T2>::value,
                                    detail::__pair_ctor_pass>::type
                                    = detail::__pair_ctor_pass())
        : first(__a), second(__b)
    {
    }

    template <typename _U2>
    CXX14_DETAIL_CONSTEXPR pair(typename detail::__pair_param<_T1>::type __a,
                                const tag<_U2> &__b,
                                typename enable_if<
                                    detail::__pair_constructible<_T1>::value
                                        && detail::__pair_tag_constructible<_T2, _U2>::value,
                                    detail::__pair_ctor_pass>::type
                                    = detail::__pair_ctor_pass())
        : first(__a), second(__b)
    {
    }

    /* 拷贝构造（C++14 `pair(const pair&) = default`）。
       C++11+ 直接 `= default`（GCC 6.4 `stl_pair.h:288` / [pairs.pair]）：平凡
       拷贝构造与不抛属性可观察，元素不可拷贝时隐式删除（与 std 同）。
       C++98 无 `= default`，以条件形参近似：元素不可拷贝时形参退化为
       `const __pair_unusable&`（任意 pair 实参均不可绑定）使重载不可行，
       is_copy_constructible / is_constructible<pair<NonCopy>, pair&> 为 false。 */
#if CXX14_TT_CXX11
    constexpr pair(const pair &) = default;
#else
    CXX14_DETAIL_CONSTEXPR pair(typename conditional<
                                detail::__pair_constructible<_T1>::value
                                    && detail::__pair_constructible<_T2>::value,
                                const pair &,
                                const detail::__pair_unusable &>::type __p)
        : first(__p.first), second(__p.second)
    {
    }
#endif

    /* tag 移动构造（C++14 `pair(pair&&)` 的 C++98 载体）：
       逐元素 tag 移动/拷贝回退；引用元素绑定同一 referent。
       move-only 元素 pair 的 exchange/rvalue 载体依赖本构造。 */
    /* 显式：C++14 `pair(pair&&)` 语义上是“显式移动”，本库 tag 载体也遵循
       “移动必须显式”（move.hpp 约定 1）；且隐式转换会让容器 `insert(pos,
       tag<value_type>)` 与 `insert(pos, const value_type&)` 争抢同一实参
       （map/vector 的 tag 重载是显式入口，隐式转换会造成重载二义）。 */
    explicit CXX14_DETAIL_CONSTEXPR pair(
        typename conditional<detail::__pair_tag_ctor_ok<_T1>::value
                                 && detail::__pair_tag_ctor_ok<_T2>::value,
                             const tag< pair<_T1, _T2> > &,
                             detail::__pair_unusable &>::type __p)
        : first(detail::__pair_tag_ctor_arg<
                    _T1, detail::__pair_tag_ctor_elem<_T1>::value>::apply(
                    __p.get().first)),
          second(detail::__pair_tag_ctor_arg<
                     _T2, detail::__pair_tag_ctor_elem<_T2>::value>::apply(
                     __p.get().second))
    {
    }

    /* 转换构造（隐式）：GCC _PCCFP + _ConstructiblePair + _ImplicitlyConvertiblePair。 */
    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR pair(
        const pair<_U1, _U2> &__p,
        typename enable_if<
            detail::__pair_constructible_from<_T1, _U1>::value
            && detail::__pair_constructible_from<_T2, _U2>::value
            && detail::__pair_implicitly_convertible_from<_T1, _U1>::value
            && detail::__pair_implicitly_convertible_from<_T2, _U2>::value
            && (!is_same<_U1, _T1>::value || !is_same<_U2, _T2>::value),
            detail::__pair_ctor_pass>::type = detail::__pair_ctor_pass())
        : first(__p.first), second(__p.second)
    {
    }

    /* 转换构造（显式）：可构造但不可隐式转换（GCC 的 explicit 分支）。 */
    template <typename _U1, typename _U2>
    explicit CXX14_DETAIL_CONSTEXPR pair(
        const pair<_U1, _U2> &__p,
        typename enable_if<
            detail::__pair_constructible_from<_T1, _U1>::value
            && detail::__pair_constructible_from<_T2, _U2>::value
            && !(detail::__pair_implicitly_convertible_from<_T1, _U1>::value
                 && detail::__pair_implicitly_convertible_from<_T2, _U2>::value)
            && (!is_same<_U1, _T1>::value || !is_same<_U2, _T2>::value),
            detail::__pair_ctor_pass>::type = detail::__pair_ctor_pass())
        : first(__p.first), second(__p.second)
    {
    }

    /* 拷贝赋值（C++14 显式声明 `pair& operator=(const pair&)`）。
       C++11 起引用成员使隐式拷贝赋值被删除，故必须显式声明；元素不可赋值时
       形参退化为 `const __pair_unusable&`（任意 pair 源均不可绑定）使重载不可行，
       traits 得 std 语义的 false（对应 GCC 6.4 `stl_pair.h:362-378` 的
       deleted `__wrap_nonesuch` 分支：is_assignable<pair&, const pair&> 与
       is_assignable<pair&, pair&> 同为 false）。 */
    pair &operator=(typename conditional<
                   detail::__pair_assignable<_T1>::value
                           && detail::__pair_assignable<_T2>::value,
                   const pair &,
                   const detail::__pair_unusable &>::type __p)
    {
        first = __p.first;
        second = __p.second;
        return *this;
    }

    /* 转换赋值（GCC: enable_if<is_assignable<_T1&, const _U1&> &&
       is_assignable<_T2&, const _U2&>> 的 template operator=）。 */
    template <typename _U1, typename _U2>
    typename enable_if<detail::__pair_assignable_from<_T1, _U1>::value
                           && detail::__pair_assignable_from<_T2, _U2>::value,
                       pair &>::type
    operator=(const pair<_U1, _U2> &__p)
    {
        first = __p.first;
        second = __p.second;
        return *this;
    }

    /* tag 转发赋值（C++14 `pair& operator=(pair&&)` 的 C++98 载体）：
       逐元素 tag 赋值/拷贝回退；供 exchange(pair&, const tag<pair>&) 使用，
       move-only 元素要求元素实现 tag 移动赋值。
       元素均不可赋值时本重载经 enable_if 退出（pair 本就不移动赋值）。 */
    pair &operator=(typename conditional<detail::__pair_tag_assign_ok<_T1>::value
                                                && detail::__pair_tag_assign_ok<
                                                       _T2>::value,
                                            const tag< pair<_T1, _T2> > &,
                                            detail::__pair_unusable &>::type __p)
    {
        detail::__pair_tag_assign_element(this->first, __p.get().first);
        detail::__pair_tag_assign_element(this->second, __p.get().second);
        return *this;
    }

    /* std::pair 互操作构造：C++98 的 std::make_pair 返回 std::pair（与
       cxx14::pair 不是同一类型），`m.insert(std::make_pair(...))` 是 C++14 惯用法
       （std C++14 里两者同型）。条件与转换构造保持一致（元素可由源元素构造）；
       对 tag 载体（std::pair<tag<K>, V>）同样成立，因此 move-only 键的
       `insert(std::make_pair(move(k), v))` 可经此构造就地转移。
       注：C++14 std::pair 跨类型构造的 implicit/explicit 细分无法在 C++98 忠实
       表达（对本库 is_convertible 探针会因按值形参而硬错），此处统一隐式。 */
    template <typename _U1, typename _U2>
    CXX14_DETAIL_CONSTEXPR pair(
        const ::std::pair<_U1, _U2> &__p,
        typename enable_if<
            detail::__pair_constructible_from<_T1, _U1>::value
                && detail::__pair_constructible_from<_T2, _U2>::value,
            detail::__pair_ctor_pass>::type = detail::__pair_ctor_pass())
        : first(__p.first), second(__p.second)
    {
    }

    void
    swap(pair &__p)
    {
        /* 逐元素可感知 swap 分派（修复嵌套含引用成员 pair 的静默丢值，并让 tag
           可移动/move-only 元素可 swap）；引用元素经 _Tp& 形参推导交换 referent
           值，与 std::pair::swap 一致。 */
        detail::__pair_swap_one(this->first, __p.first);
        detail::__pair_swap_one(this->second, __p.second);
    }
};

/* make_pair：按 __decay_and_strip 推导元素类型，对 reference_wrapper<T> 解包
   成 T&（C++98 按值形参已天然完成数组/函数/顶层 cv 的 decay）。 */
template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline pair<
    typename detail::__pair_decay_and_strip<_T1>::__type,
    typename detail::__pair_decay_and_strip<_T2>::__type>
make_pair(_T1 __x, _T2 __y)
{
    typedef typename detail::__pair_decay_and_strip<_T1>::__type __ds_type1;
    typedef typename detail::__pair_decay_and_strip<_T2>::__type __ds_type2;
    typedef pair<__ds_type1, __ds_type2> __pair_type;
    return __pair_type(detail::__pair_unwrap_ref(__x), detail::__pair_unwrap_ref(__y));
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator==(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __x.first == __y.first && __x.second == __y.second;
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator!=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__x == __y);
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator<(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __x.first < __y.first ||
           (!(__y.first < __x.first) && __x.second < __y.second);
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator>(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __y < __x;
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator<=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__y < __x);
}

template <typename _T1, typename _T2>
CXX14_DETAIL_CONSTEXPR inline bool
operator>=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__x < __y);
}

} // namespace cxx14

#endif // CXX14_CONTAINER_PAIR_HPP
