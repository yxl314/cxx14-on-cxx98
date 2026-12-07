#ifndef _CXX14_CONTAINER_PAIR_HPP
#define _CXX14_CONTAINER_PAIR_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <bits/stl_pair.h>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// // Copyright (C) 2001-2016 Free Software Foundation, Inc.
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
// cxx14/detail/container/pair.hpp —— 容器支撑层：pair
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：bits/stl_pair.h（取
// __cplusplus == 201402L 的 C++14 分支语义，用 C++98 词汇表达）。
//
// C++98 改造约定：
//   - namespace std → cxx14；pair 放顶层（与 smart_ptr/其它模块无重名）。
//   - C++11 的移动构造/移动赋值/完美转发 → 跳过（本库移动走 tag/rvalue，
//     容器任务在需要时用 tag 版本；pair 保持 C++98 值语义）。
//   - std::get<pair>（C++14 新增）在 <cxx14/utility/utility.hpp> 实现；本文件
//     不引入 utility 依赖，避免容器 ↔ utility 循环包含；容器只用 first/second。
//   - 比较运算保留 stl_pair.h 的 ==/!=/</>/<=/>= 六件套。
//
// 与 GCC 6.4 C++98 分支的差异（均为修复 C++14 语义偏离，逐项对照 stl_pair.h）：
//   - 二参构造参数类型对“引用元素”折叠为 A&（C++98 不能写 const _T1& 再指望
//     C++11 的引用折叠；否则 pair<T&,U&> 形成“引用的引用”硬错）。
//     GCC C++14 用 `const _T1&` + 引用折叠；C++98 等价见 detail::__pair_param。
//   - 显式声明拷贝赋值（GCC 6.4 C++14: `pair& operator=(const pair&)`）。C++11
//     起“非静态引用成员使隐式拷贝赋值被删除”，引用成员 pair 因此不可赋值；
//     显式声明后按 std 语义逐个赋值（引用元素即改所指对象）。
//   - 拷贝赋值/转换赋值/转换构造/二参构造按 GCC 6.4 的 _PCC* 约束做 SFINAE：
//     C++98 无默认模板实参（函数模板）也不能写 = delete，故：
//       * 转换构造/转换赋值（函数模板）用 deduced 参数 + enable_if（参数或缺省
//         形参位置）实现；
//       * 拷贝赋值/二参构造（非模板）用“条件形参类型”实现：条件不满足时形参
//         退化为不可由 pair 转换的类型/不可绑定的引用，重载不可行（不触发
//         函数体实例化，traits 得 std 语义的 false）。
//   - 默认构造保持 C++98 的“值初始化”语义（first(), second()）。C++11 的
//     “仅当元素默认可构造才参与重载”约束在 C++98 **无法表达**（函数模板默认
//     模板实参是 C++11 特性；用条件默认实参则在 Clang 的 __is_constructible
//     下是硬错误）——记为 C++98 语言边界，is_default_constructible<pair<NoDef,int>>
//     仍报 true（与 GCC 6.4 的 C++98 分支一致）。
//   - make_pair：按 C++14 std::make_pair 的 __decay_and_strip 语义，对
//     reference_wrapper<T> 解包为 T&（GCC 6.4 的 C++98 分支不剥，属 C++14 语义
//     补正；见 std::make_pair 的 C++14 分支）。
//   - tag 转发构造（BUG-COMPOSITE-003 收尾）：C++14 `pair(U1&&, U2&&)` /
//     piecewise 的 C++98 载体形态。容器节点内就地构造 pair<const K,V> 时，
//     emplace(move(k), v) 传入的是 tag<K>（move() 的载体），pair 必须有入口
//     把它就地移动进 first（map/unordered 的 move-only 键因此可用）。
//     形参按“tag 载体元素类型”推导（template<typename _U1> pair(const tag<_U1>&, ...)），
//     因此 _T1 = const K（map 的 value_type）时 tag<K> 可直接构造 const K。
//     另加 `pair(const std::pair<U1,U2>&)` 互操作构造：C++98 的 std::make_pair
//     返回 std::pair（与 cxx14::pair 是不同类型），`m.insert(std::make_pair(...))`
//     这一 C++14 惯用法需要跨类型转换入口（std C++14 中二者是同一类型）。
// ===========================================================================

#include <utility>   // std::pair（C++98 标准设施）：pair 的 std::pair 互操作构造

#include <cxx14/move/move.hpp>   // cxx14::tag（tag 转发构造的载体类型）
#include <cxx14/detail/container/memory.hpp>

namespace cxx14
{

/* 前置声明（定义见 cxx14/functional/reference_wrapper.hpp）。make_pair 的
   __pair_decay_and_strip 需要识别 reference_wrapper<T> 才能像 std C++14 一样
   解包成 T&；这里只前置声明，不引入 functional 模块依赖。 */
template <typename _Tp>
class reference_wrapper;

namespace detail
{

/* pair 二参构造的形参类型（GCC `const _T1&` 的 C++98 等价）：
   普通元素 -> const A&；引用元素 -> A&（C++98 对 _T1 = A& 写 const _T1& 会
   形成“引用的引用”硬错，必须折叠掉）。 */
template <typename _Tp>
struct __pair_param
{
    typedef const _Tp &type;
};

template <typename _Tp>
struct __pair_param<_Tp &>
{
    typedef _Tp &type;
};

/* 占位形参类型：元素不可构造时二参构造退化为该类型，重载不可行（SFINAE）。 */
class __pair_unusable
{
  private:
    __pair_unusable();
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

/* 直接初始化可用性探针（task-124）：`_To` 能否由实参类型 `_Arg` 直接初始化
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
   上是硬错误（实测功能性 TU 构建红），故更精确的语义只限制在 pair 的元素
   构造判定内。 */
template <typename _Tp>
struct __pair_expr_id
{
    typedef _Tp type;
};

/* 直接初始化表达式的实参形态：`_Arg` 是形参类型（`const T&` / 引用折叠后的
   `T&`），先剥引用再取对象左值（`*(_Arg*)0`），不能直接 `*(_Arg*)0`
   （指向引用的指针非法——GCC 4.4.7/5.4 实测会把所有类目标误判为假）。 */
template <typename _Arg>
struct __pair_probe_source
{
    typedef typename remove_reference<_Arg>::type type;
};

template <typename _To, typename _Arg>
struct __pair_direct_init
#if defined(CXX14_TT_DIRECT_INIT_EXPR_SFINAE)
{
    template <typename _T2, typename _A2>
    static char test(typename __pair_expr_id<
                         __typeof__(_T2(*(
                             typename __pair_probe_source<_A2>::type *)0))>::type *);

    template <typename _T2, typename _A2>
    static char (&test(...))[2];

    static const bool value = sizeof(test<_To, _Arg>(0)) == 1;
};
#else
    : is_constructible<_To, _Arg>
{
};
#endif

/* 可赋值（对应 GCC 的 is_copy_assignable<_T1>；引用元素按“引用可赋值”）。 */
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
   真，直接 true_type。
   代改说明：本节由 container 任务（task-100 R3）代打，utility owner 已知会
   （lead 裁决），详见 reports/fix-composite-residual-container.md。 */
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

/* pair 元素的可写引用类型：对应 C++11 的 `_Tp1&`（引用元素折叠为自身）。 */
template <typename _Tp>
struct __pair_lref
{
    typedef _Tp &type;
};

template <typename _Tp>
struct __pair_lref<_Tp &>
{
    typedef _Tp &type;
};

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
inline _Tp &
__pair_unwrap_ref(_Tp &__v)
{
    return __v;
}

template <typename _Tp>
inline _Tp &
__pair_unwrap_ref(reference_wrapper<_Tp> &__v)
{
    return __v.get();
}

/* ---------------------------------------------------------------------------
 * pair 元素交换分派（R2-UTILITY-001，P1）
 *
 * GCC/std::pair::swap 是 `swap(first, other.first); swap(second, other.second)`。
 * 旧实现用"去引用类型的三拷贝"：对 `_T1 = pair<int&,int&>`（元素本身不是引用，
 * 但内部含引用）时，`_V1 __tmp1 = first` 拷贝构造出的临时量**绑定同一组引用**
 * 而不是独立值 —— 第二次赋值会把另一侧的 referent 写成已改写的值，静默丢值
 * （`pair<pair<int&,int&>,int>::swap` 实测 cxx14 得 c=3 d=4，std 得 c=1 d=2）。
 *
 * 分派顺序（与 tuple 模块 R2-TUPLE-001 修复同口径）：
 *   1) 元素有成员 swap（本库 pair 自身、unique_ptr 等）-> a.swap(b)，
 *      嵌套 pair 由此递归到最终标量，语义与 std 逐元素 swap 一致；
 *   2) 元素有 tag 移动构造且无成员 swap -> move_detail::swap_one（tag 三交换）；
 *   3) 其余 -> ::std::swap（C++98 拷贝三交换，平凡/内建/仅拷贝类型）。
 * 步骤 1/2 同时修复"pair::swap 不感知 tag 移动"（move-only / 拷贝抛异常元素）。
 * --------------------------------------------------------------------------- */
template <typename _Tp>
struct __pair_has_member_swap
{
    template <typename _U>
    static char _S_test(char (*)[sizeof(((_U *)0)->swap(*(_U *)0), 0)]);
    template <typename _U>
    static char (&_S_test(...))[2];
    enum { value = sizeof(_S_test<_Tp>(0)) == 1 };
};

template <typename _Tp,
          bool _Move = cxx14::move_detail::has_tag_ctor<_Tp>::value,
          bool _MemberSwap = __pair_has_member_swap<_Tp>::value>
struct __pair_swap_impl
{
    static void apply(_Tp &__a, _Tp &__b) { ::std::swap(__a, __b); }
};

template <typename _Tp, bool _MemberSwap>
struct __pair_swap_impl<_Tp, true, _MemberSwap>
{
    static void apply(_Tp &__a, _Tp &__b) { cxx14::move_detail::swap_one(__a, __b); }
};

template <typename _Tp>
struct __pair_swap_impl<_Tp, true, true>
{
    static void apply(_Tp &__a, _Tp &__b) { __a.swap(__b); }
};

template <typename _Tp>
struct __pair_swap_impl<_Tp, false, true>
{
    static void apply(_Tp &__a, _Tp &__b) { __a.swap(__b); }
};

template <typename _Tp>
inline void
__pair_swap_one(_Tp &__a, _Tp &__b)
{
    __pair_swap_impl<_Tp>::apply(__a, __b);
}

} // namespace detail

template <typename _T1, typename _T2>
struct pair
{
    typedef _T1 first_type;
    typedef _T2 second_type;

    _T1 first;
    _T2 second;

    /* 默认构造：保持 C++98 的“值初始化”语义。
       C++11 的 SFINAE 约束（仅当元素默认可构造才参与重载）在 C++98 无法
       表达——函数模板默认模板实参是 C++11 特性；条件默认实参则在 Clang
       的 __is_constructible 下是硬错误。见文件头 “C++98 语言边界”。 */
    pair() : first(), second() {}

    /* 二参构造（GCC C++14: pair(const _T1&, const _T2&) + _ConstructiblePair
       约束；引用元素参数类型折叠为 A&）。修复 BUG-UTILITY-001（引用的引用硬错）。 */
    pair(typename detail::__pair_param_if<_T1>::type __a,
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
    pair(const tag<_U1> &__a, const tag<_U2> &__b,
         typename enable_if<detail::__pair_tag_constructible<_T1, _U1>::value
                                && detail::__pair_tag_constructible<_T2, _U2>::value,
                            int>::type * = 0)
        : first(__a), second(__b)
    {
    }

    template <typename _U1>
    pair(const tag<_U1> &__a, typename detail::__pair_param<_T2>::type __b,
         typename enable_if<detail::__pair_tag_constructible<_T1, _U1>::value
                                && detail::__pair_constructible<_T2>::value,
                            int>::type * = 0)
        : first(__a), second(__b)
    {
    }

    template <typename _U2>
    pair(typename detail::__pair_param<_T1>::type __a, const tag<_U2> &__b,
         typename enable_if<detail::__pair_constructible<_T1>::value
                                && detail::__pair_tag_constructible<_T2, _U2>::value,
                            int>::type * = 0)
        : first(__a), second(__b)
    {
    }

    /* 拷贝构造（GCC 6.4 C++14: `pair(const pair&) = default;` 的 C++98 等价；
       修复 BUG-UTILITY-007 的 copy 构造面）。元素不可拷贝时形参退化为 pair&，
       const pair& 源不可绑定 -> 重载不可行，使
       is_copy_constructible<pair<NonCopy,int>> 与 std 一致为 false。 */
    pair(typename conditional<
         detail::__pair_constructible<_T1>::value
             && detail::__pair_constructible<_T2>::value,
         const pair &, pair &>::type __p)
        : first(__p.first), second(__p.second)
    {
    }

    /* 转换构造（隐式）：GCC _PCCFP + _ConstructiblePair + _ImplicitlyConvertiblePair。 */
    template <typename _U1, typename _U2>
    pair(const pair<_U1, _U2> &__p,
         typename enable_if<
             detail::__pair_constructible_from<_T1, _U1>::value
             && detail::__pair_constructible_from<_T2, _U2>::value
             && detail::__pair_implicitly_convertible_from<_T1, _U1>::value
             && detail::__pair_implicitly_convertible_from<_T2, _U2>::value
             && (!is_same<_U1, _T1>::value || !is_same<_U2, _T2>::value),
             int>::type * = 0)
        : first(__p.first), second(__p.second)
    {
    }

    /* 转换构造（显式）：可构造但不可隐式转换（GCC 的 explicit 分支）。 */
    template <typename _U1, typename _U2>
    explicit pair(const pair<_U1, _U2> &__p,
                  typename enable_if<
                      detail::__pair_constructible_from<_T1, _U1>::value
                      && detail::__pair_constructible_from<_T2, _U2>::value
                      && !(detail::__pair_implicitly_convertible_from<_T1, _U1>::value
                           && detail::__pair_implicitly_convertible_from<_T2, _U2>::value)
                      && (!is_same<_U1, _T1>::value || !is_same<_U2, _T2>::value),
                      int>::type * = 0)
        : first(__p.first), second(__p.second)
    {
    }

    /* 拷贝赋值（GCC 6.4 C++14 显式声明 `pair& operator=(const pair&)`；
       修复 BUG-UTILITY-002/003/007 的赋值面）。
       C++11 起引用成员使隐式拷贝赋值被删除，故必须显式声明；元素不可赋值时
       形参退化为 pair&（const pair& 源不可绑定）使重载不可行，traits 得
       std 语义的 false（对应 GCC 的 __wrap_nonesuch 分支）。 */
    pair &operator=(typename conditional<
                   detail::__pair_assignable<_T1>::value
                           && detail::__pair_assignable<_T2>::value,
                   const pair &, pair &>::type __p)
    {
        first = __p.first;
        second = __p.second;
        return *this;
    }

    /* 转换赋值（GCC: enable_if<is_assignable<_T1&, const _U1&>
       && is_assignable<_T2&, const _U2&>> 的 template operator=）。 */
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

    /* std::pair 互操作构造：C++98 的 std::make_pair 返回 std::pair（与
       cxx14::pair 不是同一类型），`m.insert(std::make_pair(...))` 是 C++14 惯用法
       （std C++14 里两者同型）。条件与转换构造保持一致（元素可由源元素构造）；
       对 tag 载体（std::pair<tag<K>, V>）同样成立，因此 move-only 键的
       `insert(std::make_pair(move(k), v))` 可经此构造就地转移。
       注：C++14 std::pair 跨类型构造的 implicit/explicit 细分无法在 C++98 忠实
       表达（对本库 is_convertible 探针会因按值形参而硬错），此处统一隐式。 */
    template <typename _U1, typename _U2>
    pair(const ::std::pair<_U1, _U2> &__p,
         typename enable_if<
             detail::__pair_constructible_from<_T1, _U1>::value
                 && detail::__pair_constructible_from<_T2, _U2>::value,
             int>::type * = 0)
        : first(__p.first), second(__p.second)
    {
    }

    void
    swap(pair &__p)
    {
        /* R2-UTILITY-001（P1）：改为逐元素可感知 swap 分派，修复嵌套含引用
           成员 pair 的静默丢值；同时让 tag 可移动/move-only 元素可 swap
           （细节见 detail::__pair_swap_impl 注释）。
           引用元素（_T1 = T&）经 __pair_swap_one 的 `_Tp&` 形参推导为 T&，
           交换 referent 值，与 std::pair::swap 一致。 */
        detail::__pair_swap_one(this->first, __p.first);
        detail::__pair_swap_one(this->second, __p.second);
    }
};

/* GCC 6.4 C++14 make_pair：按 __decay_and_strip 推导元素类型，对
   reference_wrapper<T> 解包成 T&（C++98 按值形参已天然完成数组/函数/顶层 cv
   的 decay，故 __decay_and_strip 实际只剩 reference_wrapper 展开）。
   修复 BUG-UTILITY-006（make_pair(ref(x),1) 类型应为 pair<int&,int>）。 */
template <typename _T1, typename _T2>
inline pair<typename detail::__pair_decay_and_strip<_T1>::__type,
            typename detail::__pair_decay_and_strip<_T2>::__type>
make_pair(_T1 __x, _T2 __y)
{
    typedef typename detail::__pair_decay_and_strip<_T1>::__type __ds_type1;
    typedef typename detail::__pair_decay_and_strip<_T2>::__type __ds_type2;
    typedef pair<__ds_type1, __ds_type2> __pair_type;
    return __pair_type(detail::__pair_unwrap_ref(__x), detail::__pair_unwrap_ref(__y));
}

template <typename _T1, typename _T2>
inline bool
operator==(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __x.first == __y.first && __x.second == __y.second;
}

template <typename _T1, typename _T2>
inline bool
operator!=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__x == __y);
}

template <typename _T1, typename _T2>
inline bool
operator<(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __x.first < __y.first ||
           (!(__y.first < __x.first) && __x.second < __y.second);
}

template <typename _T1, typename _T2>
inline bool
operator>(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return __y < __x;
}

template <typename _T1, typename _T2>
inline bool
operator<=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__y < __x);
}

template <typename _T1, typename _T2>
inline bool
operator>=(const pair<_T1, _T2> &__x, const pair<_T1, _T2> &__y)
{
    return !(__x < __y);
}

} // namespace cxx14

#endif // _CXX14_CONTAINER_PAIR_HPP
