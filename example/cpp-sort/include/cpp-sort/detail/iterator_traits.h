#ifndef CPPSORT_DETAIL_ITERATOR_TRAITS_H_
#define CPPSORT_DETAIL_ITERATOR_TRAITS_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/iter_move.h>
#include "type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    template<typename Iterator>
    using difference_type_t = typename cxx14::iterator_traits<Iterator>::difference_type;

    template<typename Iterator>
    using value_type_t = typename cxx14::iterator_traits<Iterator>::value_type;

    template<typename Iterator>
    using pointer_t = typename cxx14::iterator_traits<Iterator>::pointer;

    template<typename Iterator>
    using reference_t = typename cxx14::iterator_traits<Iterator>::reference;

    template<typename Iterator>
    using iterator_category_t = typename cxx14::iterator_category_t<Iterator>::type;

    template<typename Iterator>
    using rvalue_reference_t = utility::rvalue_reference_t<Iterator>;

    template<typename Iterator>
    using rvalue_type_t = remove_cvref_t<utility::rvalue_reference_t<Iterator>>;

    template<typename Iterator, typename Projection>
    using projected_t = remove_cvref_t<invoke_result_t<Projection, decltype(*cxx14::declval<Iterator&>())>>;
}}

#endif
