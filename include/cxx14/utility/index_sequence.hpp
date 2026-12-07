#ifndef _CXX14_UTILITY_INDEX_SEQUENCE_HPP
#define _CXX14_UTILITY_INDEX_SEQUENCE_HPP 1

//
// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <utility> 的 C++14 分支
// （integer_sequence / make_integer_sequence / index_sequence 族），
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
// cxx14/utility/index_sequence.hpp —— integer_sequence / index_sequence
//
// 来源（third_party/gcc-6.4/include/c++/6/utility，按 __cplusplus == 201402L
// 取 C++14 分支）：保留 GCC 的公开面
//   integer_sequence / _Make_integer_sequence / make_integer_sequence /
//   index_sequence / make_index_sequence / index_sequence_for
// 的结构与命名。
//
// 与 GCC 原实现的差异（C++98 语言限制 ⇒ 编码替换，语义等价）：
//   - GCC `_Index_tuple<size_t... _Idx>` 用参数包，`_Itup_cat` 用包展开
//     `_Index_tuple<_Ind1..., (_Ind2 + sizeof...(_Ind1))...>` 拼接，实例化
//     深度 O(log N)。C++98 没有参数包/包展开；**任何“物化”的 typelist 编码**
//     （cons 表）其 tuple_size/tuple_element/concat 的递归深度都是 O(N)，
//     逐元素递归的 _Seq_add/_Seq_cast 同样无济于事 —— 旧实现即因此在大 N
//     撞默认模板深度（GCC N≥897、Clang N≥1022 硬错，clang-18 N=1024 ICE）。
//   - 因此 make_integer_sequence / make_index_sequence 改产**惰性区间编码**
//     `detail::_Index_range<_Tp, _Offset, _Num>`：只记（起值, 长度），第 I 个
//     元素由 tuple_element<_I, ...> 用算术 O(1) 得到，实例化深度 O(1)。
//     make_index_sequence<16384> 在默认 -ftemplate-depth（GCC 900 /
//     Clang 1024）下即可编译，与 std C++14 同规模可用。
//   - 序列的读取接口不变：tuple_size / tuple_element / seq_at / cv 转发对
//     惰性区间与显式 typelist 编码（旧调用点仍可写
//     `integer_sequence<int, typelist<integral_constant<int,0>, ...> >`）都可用。
//     `integer_sequence<_Tp, _TL>` 的第二形参因此由“类型表”放宽为“序列编码”。
//   - 非类型形参类型保留 GCC 的 `_Tp _Num`（旧实现误改成 size_t，会接受 std
//     拒绝的越界 N，如 make_integer_sequence<char, 200> 生成截断值）；负长度用
//     _Seq_check 的未定义特化等价于 GCC 的 static_assert(_Num >= 0)。
//   - `static constexpr size_t size()` -> `static const std::size_t size`；
//   - index_sequence_for 的变参类型包 -> 单类型表形参（C++98 无变参模板）。
// 修复（reports/utility.md）：
//   - BUG-UTILITY-005：make_integer_sequence/make_index_sequence 大 N 模板深度
//     硬错（clang-18 N=1024 ICE）—— 改惰性区间编码，N=16384 默认深度可用。
//   - BUG-UTILITY-008：_Num 形参类型从 size_t 恢复为 _Tp，拒绝 std 拒绝的
//     越界 N（如 make_integer_sequence<char, 200>），并保留负长度拒绝语义。
// 边界见 docs/cxx14差分-02-STL.md。
// ===========================================================================

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{

namespace detail
{

/* 惰性区间编码：表示连续整数序列 [_Offset, _Offset + _Num)，第 I 个元素的
   类型为 integral_constant<_Tp, static_cast<_Tp>(_Offset + I)>。
   对应 GCC 的 `_Index_tuple<_Idx...>`（C++98 无法用参数包物化；见文件头）。 */
template <typename _Tp, ::std::size_t _Offset, ::std::size_t _Num>
struct _Index_range
{
};

/* 区间第 _I 个元素。越界（_I >= _Num）时无匹配定义 —— 等价于 GCC 侧
   “序列没有第 _I 个元素”的硬错，不静默产出假值。 */
template <typename _Tp, ::std::size_t _Offset, ::std::size_t _Num,
          ::std::size_t _I, bool = (_I < _Num)>
struct _Index_range_at;

template <typename _Tp, ::std::size_t _Offset, ::std::size_t _Num,
          ::std::size_t _I>
struct _Index_range_at<_Tp, _Offset, _Num, _I, true>
{
    typedef integral_constant<_Tp, static_cast<_Tp>(_Offset + _I)> type;
};

/* 负长度判定（对应 GCC: static_assert(_Num >= 0,
   "Cannot make integer sequence of negative length")）。无符号 _Tp 恒非负，
   走特化以避免 signed/unsigned 比较告警。 */
template <typename _Tp, _Tp _Num, bool _IsUnsigned = is_unsigned<_Tp>::value>
struct _Seq_negative : integral_constant<bool, (_Num < static_cast<_Tp>(0))>
{
};

template <typename _Tp, _Tp _Num>
struct _Seq_negative<_Tp, _Num, true> : false_type
{
};

/* 长度检查 + 序列构造：_Negative == true 时无定义（使用即硬错）。 */
template <bool _Negative, typename _Tp, ::std::size_t _Num>
struct _Seq_check;

template <typename _Tp, ::std::size_t _Num>
struct _Seq_check<false, _Tp, _Num>
{
    typedef _Index_range<_Tp, 0, _Num> __type;
};

/* GCC: template<typename _Tp, _Tp _Num,
                 typename _ISeq = typename _Build_index_tuple<_Num>::__type>
           struct _Make_integer_sequence;
   C++98：直接产出惰性区间，不再经过 _Build_index_tuple（保持 GCC 的
   “入口做长度检查、序列编码 O(1) 深度”语义）。 */
template <typename _Tp, _Tp _Num>
struct _Make_integer_sequence
{
    typedef typename _Seq_check<_Seq_negative<_Tp, _Num>::value, _Tp,
                                static_cast< ::std::size_t>(_Num)>::__type
        __type;
};

} // namespace detail

/* 惰性区间编码的 tuple 接口（与 typelist 编码并存；cv 转发由 typelist.hpp
   的通用偏特化提供）。 */
template <typename _Tp, ::std::size_t _Offset, ::std::size_t _Num>
struct tuple_size<detail::_Index_range<_Tp, _Offset, _Num> >
    : integral_constant< ::std::size_t, _Num>
{
};

template < ::std::size_t _I, typename _Tp, ::std::size_t _Offset,
           ::std::size_t _Num>
struct tuple_element<_I, detail::_Index_range<_Tp, _Offset, _Num> >
{
    typedef typename detail::_Index_range_at<_Tp, _Offset, _Num, _I>::type type;
};

/* GCC: template<typename _Tp, _Tp... _Idx> struct integer_sequence
   { typedef _Tp value_type; static constexpr size_t size(); };
   C++98：第二形参是“序列编码”（detail::_Index_range 或显式 typelist）。 */
template <typename _Tp, typename _TL>
struct integer_sequence
{
    typedef _Tp value_type;
    typedef _TL __type;
    static const ::std::size_t size = tuple_size<_TL>::value;
};

template <typename _Tp, typename _TL>
const ::std::size_t integer_sequence<_Tp, _TL>::size;

/* GCC: template<typename _Tp, _Tp _Num>
   using make_integer_sequence = typename _Make_integer_sequence<_Tp,_Num>::__type;
   C++98 以 struct + `__type`/`type` 等价（语义与 GCC 相同）。 */
template <typename _Tp, _Tp _Num>
struct make_integer_sequence
{
    typedef typename detail::_Make_integer_sequence<_Tp, _Num>::__type __type;
    typedef typename detail::_Make_integer_sequence<_Tp, _Num>::__type type;
};

/* GCC: template<size_t... _Idx>
   using index_sequence = integer_sequence<size_t, _Idx...>; */
template <typename _TL>
struct index_sequence : integer_sequence< ::std::size_t, _TL>
{
};

/* GCC: template<size_t _Num>
   using make_index_sequence = make_integer_sequence<size_t, _Num>; */
template < ::std::size_t _Num>
struct make_index_sequence
{
    typedef typename make_integer_sequence< ::std::size_t, _Num>::__type __type;
    typedef typename make_integer_sequence< ::std::size_t, _Num>::__type type;
};

/* GCC: template<typename... _Types>
   using index_sequence_for = make_index_sequence<sizeof...(_Types)>;
   C++98：以“类型表”形参代替变参类型包。 */
template <typename _TL>
struct index_sequence_for
{
    typedef typename make_index_sequence<tuple_size<_TL>::value>::__type __type;
    typedef typename make_index_sequence<tuple_size<_TL>::value>::__type type;
};

/* 序列第 _I 个元素（GCC 的序列是值包，这里从序列编码取 integral_constant）。 */
template <typename _TL, ::std::size_t _I>
struct seq_at
{
    typedef typename tuple_element<_I, _TL>::type integral_constant_type;
    typedef typename integral_constant_type::value_type value_type;
    static const value_type value = integral_constant_type::value;
};

template <typename _TL, ::std::size_t _I>
const typename seq_at<_TL, _I>::value_type seq_at<_TL, _I>::value;

} // namespace cxx14

#endif // _CXX14_UTILITY_INDEX_SEQUENCE_HPP
