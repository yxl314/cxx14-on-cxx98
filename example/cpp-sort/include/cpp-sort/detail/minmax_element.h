#ifndef CPPSORT_DETAIL_MINMAX_ELEMENT_H_
#define CPPSORT_DETAIL_MINMAX_ELEMENT_H_

#include <iterator>
#include <utility>
#include <cpp-sort/utility/as_function.h>
#include "config.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
    template<typename ForwardIterator, typename Compare, typename Projection>
    auto unchecked_minmax_element(ForwardIterator begin, ForwardIterator end,
                                  Compare compare, Projection projection)
        -> cxx14::pair<ForwardIterator, ForwardIterator>
    {
        CPPSORT_ASSUME(begin != end);
        CPPSORT_ASSUME(cxx14::next(begin) != end);

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);
        cxx14::pair<ForwardIterator, ForwardIterator> result{begin, begin};

        while (++begin != end) {
            ForwardIterator tmp = begin;
            if (++begin == end) {
                if (comp(proj(*tmp), proj(*result.first))) {
                    result.first = tmp;
                } else if(not comp(proj(*tmp), proj(*result.second))) {
                    result.second = tmp;
                }
                break;
            } else {
                if (comp(proj(*begin), proj(*tmp))) {
                    if (comp(proj(*begin), proj(*result.first))) {
                        result.first = begin;
                    } if (not comp(proj(*tmp), proj(*result.second))) {
                        result.second = tmp;
                    }
                } else {
                    if (comp(proj(*tmp), proj(*result.first))) {
                        result.first = tmp;
                    } if(not comp(proj(*begin), proj(*result.second))) {
                        result.second = begin;
                    }
                }
            }
        }
        return result;
    }

    template<typename ForwardIterator, typename Compare, typename Projection>
    auto minmax_element(ForwardIterator begin, ForwardIterator end,
                        Compare compare, Projection projection)
        -> cxx14::pair<ForwardIterator, ForwardIterator>
    {
        cxx14::pair<ForwardIterator, ForwardIterator> result{begin, begin};
        if (begin == end || cxx14::next(begin) == end) {
            return result;
        }
        return unchecked_minmax_element(static_cast<typename std::remove_reference<decltype((begin))>::type&&>(begin), static_cast<typename std::remove_reference<decltype((end))>::type&&>(end),
                                        static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
    }
}}

#endif
