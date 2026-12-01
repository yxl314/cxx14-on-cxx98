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
// 取 C++14 分支）：保留 GCC 的
//   _Index_tuple / _Itup_cat / _Build_index_tuple（折半递归）/
//   integer_sequence / _Make_integer_sequence / make_integer_sequence /
//   index_sequence / make_index_sequence / index_sequence_for
// 实现结构与命名。
//
// C++98 词汇替换：
//   - GCC `_Index_tuple<size_t... _Idx>` -> `_Index_tuple<typelist<...>>`
//     （序列元素用 integral_constant<size_t, _Idx> 编码）；
//   - `integer_sequence<_Tp, _Tp... _Idx>` -> `integer_sequence<_Tp, 类型表>`
//     （变参非类型模板实参在 C++98 不可表达，用类型表等价编码）；
//   - GCC 的 alias template `make_integer_sequence/_Tp,_Num>` /
//     `make_index_sequence<_Num>` / `index_sequence_for<_Types...>` ->
//     C++98 的 struct + `__type`（alias 不存在），语义与 GCC 相同；
//   - `static constexpr size_t size()` -> `static const std::size_t size`；
//   - index_sequence_for 的变参类型包 -> 单类型表形参（C++98 无变参模板）。
// 边界见 docs/cxx14差分-02-STL.md。
// ===========================================================================

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{

namespace detail
{

/* GCC: template<std::size_t...> struct _Index_tuple;
   C++98：元素序列用 integral_constant<size_t, i> 的类型表编码。 */
template <typename _TL>
struct _Index_tuple
{
    typedef _TL __type;
};

/* GCC: struct _Itup_cat<_Index_tuple<_I1...>, _Index_tuple<_I2...>>
   （拼接两个 index tuple）；这里用 typelist::concat 等价实现。 */
/* 把 integral_constant<size_t, v> 序列整体加上 _Offset（对应 GCC
   `_Ind2 + sizeof...(_Ind1)`）。 */
template < ::std::size_t _Offset, typename _TL>
struct _Seq_add;

template < ::std::size_t _Offset>
struct _Seq_add<_Offset, null_type>
{
    typedef null_type type;
};

template < ::std::size_t _Offset, ::std::size_t _V, typename _T>
struct _Seq_add<_Offset, typelist<integral_constant< ::std::size_t, _V>, _T> >
{
    typedef typelist<integral_constant< ::std::size_t, _V + _Offset>,
                     typename _Seq_add<_Offset, _T>::type> type;
};

/* GCC: _Itup_cat<_Index_tuple<_Ind1...>, _Index_tuple<_Ind2...>>
   { using __type = _Index_tuple<_Ind1..., (_Ind2 + sizeof...(_Ind1))...>; } */
template <typename _Itup1, typename _Itup2>
struct _Itup_cat
{
    typedef _Index_tuple<
        typename concat<typename _Itup1::__type,
                        typename _Seq_add<tuple_size<typename _Itup1::__type>::value,
                                          typename _Itup2::__type>::type>::type>
        __type;
};

/* GCC: _Build_index_tuple<_Num> 折半递归，构造 _Index_tuple<0,1,...,_Num-1> */
template < ::std::size_t _Num>
struct _Build_index_tuple
    : _Itup_cat<typename _Build_index_tuple<_Num / 2>::__type,
                typename _Build_index_tuple<_Num - _Num / 2>::__type>
{
};

template <>
struct _Build_index_tuple<1>
{
    typedef _Index_tuple<typelist<integral_constant< ::std::size_t, 0>,
                                  null_type> > __type;
};

template <>
struct _Build_index_tuple<0>
{
    typedef _Index_tuple<null_type> __type;
};

/* 把 integral_constant<size_t, v> 序列转换成 integral_constant<_Tp, v>
   （对应 GCC `_Make_integer_sequence` 里的 static_cast<_Tp>(_Idx)...）。 */
template <typename _Tp, typename _TL>
struct _Seq_cast;

template <typename _Tp>
struct _Seq_cast<_Tp, null_type>
{
    typedef null_type type;
};

template <typename _Tp, ::std::size_t _V, typename _T>
struct _Seq_cast<_Tp, typelist<integral_constant< ::std::size_t, _V>, _T> >
{
    typedef typelist<integral_constant<_Tp, static_cast<_Tp>(_V)>,
                     typename _Seq_cast<_Tp, _T>::type> type;
};

/* GCC: template<typename _Tp, _Tp _Num, typename _ISeq> struct
   _Make_integer_sequence;（_ISeq 默认 _Build_index_tuple<_Num>::__type） */
template <typename _Tp, ::std::size_t _Num,
          typename _ISeq = typename _Build_index_tuple<_Num>::__type>
struct _Make_integer_sequence;

template <typename _Tp, ::std::size_t _Num, typename _TL>
struct _Make_integer_sequence<_Tp, _Num, _Index_tuple<_TL> >
{
    typedef typename _Seq_cast<_Tp, _TL>::type __type;
};

} // namespace detail

/* GCC: template<typename _Tp, _Tp... _Idx> struct integer_sequence
   { typedef _Tp value_type; static constexpr size_t size(); }; */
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
   C++98 以 struct + __type 等价。 */
template <typename _Tp, ::std::size_t _Num>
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

/* 序列第 _I 个元素（GCC 的序列是值包，这里从类型表取 integral_constant）。 */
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
