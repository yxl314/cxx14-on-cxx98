#ifndef CPPSORT_DETAIL_IS_SORTED_UNTIL_H_
#define CPPSORT_DETAIL_IS_SORTED_UNTIL_H_

#include <cpp-sort/utility/as_function.h>
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename ForwardIterator, typename Compare, typename Projection>
    constexpr auto is_sorted_until(ForwardIterator first, ForwardIterator last,
                                   Compare compare, Projection projection)
        -> ForwardIterator
    {
        if (first != last) {
            auto&& comp = utility::as_function(compare);
            auto&& proj = utility::as_function(projection);

            ForwardIterator next = first;
            while (++next != last) {
                if (comp(proj(*next), proj(*first))) {
                    return next;
                }
                first = next;
            }
        }
        return last;
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    constexpr auto is_sorted(ForwardIterator first, ForwardIterator last,
                             Compare compare, Projection projection)
        -> bool
    {
        return detail::is_sorted_until(
            first, last,
            static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
        ) == last;
    }
}}

#endif
