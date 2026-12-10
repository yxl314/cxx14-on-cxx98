/*
 * Copyright (c) 2016-2018 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_DETAIL_ITERATOR_TRAITS_H_
#define CPPSORT_DETAIL_ITERATOR_TRAITS_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <iterator>
#include <utility>
#include <cpp-sort/utility/iter_move.h>
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    //
    // A few type aliases to make it easier to write
    // code that uses cxx14::iterator_traits; there are
    // equivalent aliases in the Ranges TS
    //

    template<typename Iterator>
    using difference_type_t = typename cxx14::iterator_traits<Iterator>::difference_type;

    template<typename Iterator>
    using value_type_t = typename cxx14::iterator_traits<Iterator>::value_type;

    template<typename Iterator>
    using pointer_t = typename cxx14::iterator_traits<Iterator>::pointer;

    template<typename Iterator>
    using reference_t = typename cxx14::iterator_traits<Iterator>::reference;

    // Adapt: host std::string is kept (cxx14 has no string). Its iterators carry
    // host std tags which cxx14 tag dispatch does not recognise, so normalise
    // std tag -> cxx14 tag one-way. cxx14 container iterators already carry
    // cxx14 tags and pass through unchanged.
    template<typename Tag> struct normalize_iterator_tag { using type = Tag; };
    template<> struct normalize_iterator_tag<std::random_access_iterator_tag>
    { using type = cxx14::random_access_iterator_tag; };
    template<> struct normalize_iterator_tag<std::bidirectional_iterator_tag>
    { using type = cxx14::bidirectional_iterator_tag; };
    template<> struct normalize_iterator_tag<std::forward_iterator_tag>
    { using type = cxx14::forward_iterator_tag; };
    template<> struct normalize_iterator_tag<std::input_iterator_tag>
    { using type = cxx14::input_iterator_tag; };
    template<> struct normalize_iterator_tag<std::output_iterator_tag>
    { using type = cxx14::output_iterator_tag; };

    template<typename Iterator>
    using iterator_category_t = typename normalize_iterator_tag<
        typename cxx14::iterator_traits<Iterator>::iterator_category>::type;

    // Addition used by proxy iterators from P0022
    template<typename Iterator>
    using rvalue_reference_t = utility::rvalue_reference_t<Iterator>;

    // Additional common type to use instead of value_t
    template<typename Iterator>
    using rvalue_type_t = remove_cvref_t<utility::rvalue_reference_t<Iterator>>;

    // Handy addition from time to time
    template<typename Iterator, typename Projection>
    using projected_t = remove_cvref_t<invoke_result_t<Projection, decltype(*cxx14::declval<Iterator&>())>>;
}}

#endif // CPPSORT_DETAIL_ITERATOR_TRAITS_H_
