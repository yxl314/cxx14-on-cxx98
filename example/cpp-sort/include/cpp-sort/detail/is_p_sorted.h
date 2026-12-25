#ifndef CPPSORT_DETAIL_IS_P_SORTED_H_
#define CPPSORT_DETAIL_IS_P_SORTED_H_

#include <cpp-sort/utility/as_function.h>
#include "iterator_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename ForwardIterator, typename Compare, typename Projection>
    auto is_p_sorted(ForwardIterator first, ForwardIterator last, ForwardIterator pth,
                     Compare compare, Projection projection)
        -> bool
    {
        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        auto max_it = first;
        for (auto it1 = cxx14::next(pth); it1 != last; ++it1) {
            if (comp(proj(*max_it), proj(*first))) {
                max_it = first;
            }
            if (comp(proj(*it1), proj(*max_it))) {
                return false;
            }
            ++first;
        }
        return true;
    }
}}

#endif
