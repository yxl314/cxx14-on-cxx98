#ifndef CPPSORT_PROBES_REM_H_
#define CPPSORT_PROBES_REM_H_

#include <functional>
#include <iterator>
#include <utility>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/size.h>
#include <cpp-sort/utility/static_const.h>
#include "../detail/longest_non_descending_subsequence.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace probe
{
    namespace detail
    {
        struct rem_impl
        {
            template<
                typename ForwardIterable,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = cppsort::detail::enable_if_t<
                    is_projection_v<Projection, ForwardIterable, Compare> && (
                        cppsort::detail::is_detected_v<
                            cppsort::utility::detail::has_size_method_t,
                            ForwardIterable
                        > ||
                        cppsort::detail::is_bounded_array_v<
                            cppsort::detail::remove_cvref_t<ForwardIterable>
                        >
                    )
                >
            >
            auto operator()(ForwardIterable&& iterable,
                            Compare compare={}, Projection projection={}) const
                -> decltype(auto)
            {
                auto res = cppsort::detail::longest_non_descending_subsequence<false>(
                    std::begin(iterable), std::end(iterable),
                    utility::size(iterable),
                    static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
                );
                auto lnds_size = res.second - res.first;
                return lnds_size >= 0 ? lnds_size : 0;
            }

            template<
                typename ForwardIterator,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = cppsort::detail::enable_if_t<
                    is_projection_iterator_v<Projection, ForwardIterator, Compare>
                >
            >
            auto operator()(ForwardIterator first, ForwardIterator last,
                            Compare compare={}, Projection projection={}) const
                -> decltype(auto)
            {
                auto res = cppsort::detail::longest_non_descending_subsequence<true>(
                    first, last, 0, static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
                );
                auto lnds_size = res.second - res.first;
                return lnds_size >= 0 ? lnds_size : 0;
            }

            template<typename Integer>
            static constexpr auto max_for_size(Integer n)
                -> Integer
            {
                return n == 0 ? 0 : n - 1;
            }
        };
    }

    namespace
    {
        constexpr auto&& rem = utility::static_const<
            sorter_facade<detail::rem_impl>
        >::value;
    }
}}

#endif
