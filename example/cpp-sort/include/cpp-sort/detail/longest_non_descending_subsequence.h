#ifndef CPPSORT_DETAIL_LONGEST_NON_DESCENDING_SUBSEQUENCE_H_
#define CPPSORT_DETAIL_LONGEST_NON_DESCENDING_SUBSEQUENCE_H_

#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>
#include <cpp-sort/utility/as_function.h>
#include <cpp-sort/utility/functional.h>
#include "iterator_traits.h"
#include "upper_bound.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{

    template<
        bool RecomputeSize,
        typename ForwardIterator,
        typename Compare,
        typename Projection
    >
    auto longest_non_descending_subsequence(ForwardIterator first, ForwardIterator last,
                                            difference_type_t<ForwardIterator> size,
                                            Compare compare, Projection projection)
        -> cxx14::pair<difference_type_t<ForwardIterator>, difference_type_t<ForwardIterator>>
    {
        constexpr bool is_random_access = std::is_base_of<
            cxx14::random_access_iterator_tag,
            iterator_category_t<ForwardIterator>
        >::value;

        if (first == last) {
            return { 0, 0 };
        }
        if (cxx14::next(first) == last) {
            return { 1, 1 };
        }

        if (RecomputeSize && is_random_access) {
            size = cxx14::distance(first, last);
        }

        auto&& proj = utility::as_function(projection);

        cxx14::vector<ForwardIterator> stack_tops;

        while (first != last) {
            auto it = detail::upper_bound(
                stack_tops.begin(), stack_tops.end(),
                proj(*first), compare, utility::indirect{} | projection);

            if (it == stack_tops.end()) {
                stack_tops.emplace_back(first);
            } else {
                *it = first;
            }
            ++first;

            if (RecomputeSize && not is_random_access) {
                ++size;
            }
        }

        return { static_cast<difference_type_t<ForwardIterator>>(stack_tops.size()), size };
    }
}}

#endif
