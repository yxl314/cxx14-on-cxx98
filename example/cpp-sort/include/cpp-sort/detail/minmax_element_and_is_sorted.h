#ifndef CPPSORT_DETAIL_MINMAX_ELEMENT_AND_IS_SORTED_H_
#define CPPSORT_DETAIL_MINMAX_ELEMENT_AND_IS_SORTED_H_

#include <functional>
#include <iterator>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/functional.h>
#include "minmax_element.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<
        typename ForwardIterator,
        typename Compare = cxx14::less<>,
        typename Projection = utility::identity
    >
    auto minmax_element_and_is_sorted(ForwardIterator first, ForwardIterator last,
                                      Compare compare={}, Projection projection={})
        -> decltype(auto)
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        struct result_type
        {
            ForwardIterator min;
            ForwardIterator max;
            bool is_sorted;
        } result = { first, first, true };

        if (first == last) return result;
        auto next = cxx14::next(first);
        if (next == last) return result;

        auto current = first;
        while (not comp(proj(*next), proj(*current)))
        {
            ++current;
            ++next;

            if (next == last)
            {
                result.max = current;
                return result;
            }
        }

        result.is_sorted = false;
        result.min = first;
        result.max = current;

        auto tmp = minmax_element(next, last, compare, projection);
        if (comp(proj(*tmp.first), proj(*result.min)))
        {
            result.min = tmp.first;
        }
        if (not comp(proj(*tmp.second), proj(*result.max)))
        {
            result.max = tmp.second;
        }
        return result;
    }
}}

#endif
