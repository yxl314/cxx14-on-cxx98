#ifndef CXX14_UTILITY_INDEX_SEQUENCE_HPP
#define CXX14_UTILITY_INDEX_SEQUENCE_HPP 1

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>

namespace cxx14
{

namespace detail
{

template <typename _Tp, ::std::size_t _Offset, ::std::size_t _Num>
struct _Index_range
{
};

template <typename _Tp, ::std::size_t _Offset, ::std::size_t _Num,
          ::std::size_t _I, bool = (_I < _Num)>
struct _Index_range_at;

template <typename _Tp, ::std::size_t _Offset, ::std::size_t _Num,
          ::std::size_t _I>
struct _Index_range_at<_Tp, _Offset, _Num, _I, true>
{
    typedef integral_constant<_Tp, static_cast<_Tp>(_Offset + _I)> type;
};

template <typename _Tp, _Tp _Num, bool _IsUnsigned = is_unsigned<_Tp>::value>
struct _Seq_negative : integral_constant<bool, (_Num < static_cast<_Tp>(0))>
{
};

template <typename _Tp, _Tp _Num>
struct _Seq_negative<_Tp, _Num, true> : false_type
{
};

template <bool _Negative, typename _Tp, ::std::size_t _Num>
struct _Seq_check;

template <typename _Tp, ::std::size_t _Num>
struct _Seq_check<false, _Tp, _Num>
{
    typedef _Index_range<_Tp, 0, _Num> __type;
};

template <typename _Tp, _Tp _Num>
struct _Make_integer_sequence
{
    typedef typename _Seq_check<_Seq_negative<_Tp, _Num>::value, _Tp,
                                static_cast< ::std::size_t>(_Num)>::__type
        __type;
};

}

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

template <typename _Tp, typename _TL>
struct integer_sequence
{
    typedef _Tp value_type;
    typedef _TL __type;
    static const ::std::size_t size = tuple_size<_TL>::value;
};

template <typename _Tp, typename _TL>
const ::std::size_t integer_sequence<_Tp, _TL>::size;

template <typename _Tp, _Tp _Num>
struct make_integer_sequence
{
    typedef typename detail::_Make_integer_sequence<_Tp, _Num>::__type __type;
    typedef typename detail::_Make_integer_sequence<_Tp, _Num>::__type type;
};

template <typename _TL>
struct index_sequence : integer_sequence< ::std::size_t, _TL>
{
};

template < ::std::size_t _Num>
struct make_index_sequence
{
    typedef typename make_integer_sequence< ::std::size_t, _Num>::__type __type;
    typedef typename make_integer_sequence< ::std::size_t, _Num>::__type type;
};

template <typename _TL>
struct index_sequence_for
{
    typedef typename make_index_sequence<tuple_size<_TL>::value>::__type __type;
    typedef typename make_index_sequence<tuple_size<_TL>::value>::__type type;
};

template <typename _TL, ::std::size_t _I>
struct seq_at
{
    typedef typename tuple_element<_I, _TL>::type integral_constant_type;
    typedef typename integral_constant_type::value_type value_type;
    static const value_type value = integral_constant_type::value;
};

template <typename _TL, ::std::size_t _I>
const typename seq_at<_TL, _I>::value_type seq_at<_TL, _I>::value;

}

#endif
