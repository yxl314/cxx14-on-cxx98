/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#ifndef CPPSORT_PROBES_INV_H_
#define CPPSORT_PROBES_INV_H_

////////////////////////////////////////////////////////////
// Headers
////////////////////////////////////////////////////////////
#include <functional>
#include <iterator>
#include <memory>
#include <utility>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include <cpp-sort/utility/size.h>
#include <cpp-sort/utility/static_const.h>
#include "../detail/count_inversions.h"
#include "../detail/iterator_traits.h"
#include "../detail/type_traits.h"
#include <cxx14/cxx14.hpp>

namespace cppsort
{
namespace probe
{
    namespace detail
    {
        template<typename ForwardIterator, typename Compare, typename Projection>
        auto inv_probe_algo(ForwardIterator first, ForwardIterator last,
                            cppsort::detail::difference_type_t<ForwardIterator> size,
                            Compare compare, Projection projection)
            -> ::cppsort::detail::difference_type_t<ForwardIterator>
        {
            using difference_type = ::cppsort::detail::difference_type_t<ForwardIterator>;

            if (size < 2) {
                return 0;
            }

            cxx14::unique_ptr<ForwardIterator[]> iterators(cxx14::make_unique<ForwardIterator[]>(size));
            cxx14::unique_ptr<ForwardIterator[]> buffer(cxx14::make_unique<ForwardIterator[]>(size));

            auto store = iterators.get();
            for (auto it = first; it != last; ++it) {
                *store++ = it;
            }

            return cppsort::detail::count_inversions<difference_type>(
                iterators.get(), iterators.get() + size, buffer.get(),
                static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare),
                utility::indirect{} | static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection)
            );
        }

        struct inv_impl
        {
            template<
                typename ForwardIterable,
                typename Compare = cxx14::less<>,
                typename Projection = utility::identity,
                typename = cppsort::detail::enable_if_t<
                    is_projection_v<Projection, ForwardIterable, Compare>
                >
            >
            auto operator()(ForwardIterable&& iterable,
                            Compare compare={}, Projection projection={}) const
                -> decltype(auto)
            {
                return inv_probe_algo(std::begin(iterable), std::end(iterable),
                                      utility::size(iterable),
                                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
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
                return inv_probe_algo(first, last, cxx14::distance(first, last),
                                      static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare), static_cast<typename std::remove_reference<decltype((projection))>::type&&>(projection));
            }

            template<typename Integer>
            static constexpr auto max_for_size(Integer n)
                -> Integer
            {
                return n == 0 ? 0 : n * (n - 1) / 2;
            }
        };
    }

    namespace
    {
        constexpr auto&& inv = utility::static_const<
            sorter_facade<detail::inv_impl>
        >::value;
    }
}}

#endif // CPPSORT_PROBES_INV_H_
