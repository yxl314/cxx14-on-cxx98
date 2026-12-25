#ifndef CPPSORT_DETAIL_BOOST_COMMON_UTIL_MERGE_H_
#define CPPSORT_DETAIL_BOOST_COMMON_UTIL_MERGE_H_

#include <algorithm>
#include <functional>
#include <iterator>
#include <memory>
#include <type_traits>
#include <cpp-sort/utility/as_function.h>
#include "../../buffered_inplace_merge.h"
#include "../../config.h"
#include "../../iterator_traits.h"
#include "../../merge_move.h"
#include "../../move.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace detail
{
namespace boost_common
{
namespace util
{
    template<typename RandomAccessIterator1, typename RandomAccessIterator2, typename RandomAccessIterator3,
             typename Compare, typename Projection>
    auto merge(RandomAccessIterator1 buf1, RandomAccessIterator1 end_buf1,
               RandomAccessIterator2 buf2, RandomAccessIterator2 end_buf2,
               RandomAccessIterator3 buf_out,
               Compare compare, Projection projection)
        -> RandomAccessIterator3
    {
        constexpr std::size_t min_size = 1024;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (std::size_t((end_buf1 - buf1) + (end_buf2 - buf2)) >= min_size) {
            if (buf1 == end_buf1) return cppsort::detail::move(buf2, end_buf2, buf_out);
            if (buf2 == end_buf2) return cppsort::detail::move(buf1, end_buf1, buf_out);

            if (not comp(proj(*buf2), proj(*cxx14::prev(end_buf1)))) {
                auto mid = cppsort::detail::move(buf1, end_buf1, buf_out);
                return cppsort::detail::move(buf2, end_buf2, mid);
            }

            if (comp(proj(*cxx14::prev(end_buf2)), proj(*buf1))) {
                auto mid = cppsort::detail::move(buf2, end_buf2, buf_out);
                return cppsort::detail::move(buf1, end_buf1, mid);
            }
        }

        return cppsort::detail::merge_move(buf1, end_buf1, buf2, end_buf2, buf_out,
                                           compare, projection, projection);
    }

    template<typename RandomAccessIterator1, typename RandomAccessIterator2,
             typename Compare, typename Projection>
    auto merge_half(RandomAccessIterator1 buf1, RandomAccessIterator1 end_buf1,
                    RandomAccessIterator2 buf2, RandomAccessIterator2 end_buf2,
                    RandomAccessIterator2 buf_out,
                    Compare compare, Projection projection)
        -> RandomAccessIterator2
    {
        CPPSORT_ASSERT(buf2 - buf_out == end_buf1 - buf1);

        constexpr std::size_t min_size = 1024;

        auto&& comp = utility::as_function(compare);
        auto&& proj = utility::as_function(projection);

        if (std::size_t((end_buf1 - buf1) + (end_buf2 - buf2)) >= min_size) {
            if (buf1 == end_buf1) return end_buf2;
            if (buf2 == end_buf2) return cppsort::detail::move(buf1, end_buf1, buf_out);

            if (not comp(proj(*buf2), proj(*cxx14::prev(end_buf1)))) {
                cppsort::detail::move(buf1, end_buf1, buf_out);
                return end_buf2;
            }

            if (comp(proj(*cxx14::prev(end_buf2)), proj(*buf1))) {
                auto mid = cppsort::detail::move(buf2, end_buf2, buf_out);
                return cppsort::detail::move(buf1, end_buf1, mid);
            }
        }

        cppsort::detail::half_inplace_merge(buf1, end_buf1, buf2, end_buf2, buf_out,
                                            end_buf1 - buf1, compare, projection);
        return end_buf2;
    }
}}}}

#endif
