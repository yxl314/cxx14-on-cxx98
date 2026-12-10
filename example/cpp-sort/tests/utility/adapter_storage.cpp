/*
 * Copyright (c) 2018-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <testing-tools/cxx14_init.h>
#include <functional>
#include <type_traits>
#include <utility>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/sorters/selection_sorter.h>
#include <cpp-sort/utility/adapter_storage.h>
#include <cpp-sort/utility/functional.h>
#include <cxx14/cxx14.hpp>

namespace
{
    ////////////////////////////////////////////////////////////
    // Dummy adapter

    template<typename Sorter>
    struct dummy_adapter_impl:
        cppsort::utility::adapter_storage<Sorter>
    {
        dummy_adapter_impl() = default;

        explicit constexpr dummy_adapter_impl(Sorter&& sorter):
            cppsort::utility::adapter_storage<Sorter>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}

        template<
            typename ForwardIterator,
            typename Compare = cxx14::less<>,
            typename Projection = cppsort::utility::identity
        >
        auto operator()(ForwardIterator first, ForwardIterator last,
                        Compare compare={}, Projection projection={}) const
            -> typename cxx14::enable_if<cppsort::is_projection_iterator_v<
                Projection, ForwardIterator, Compare
            >>::type
        {
            this->get()(first, last, compare, projection);
        }
    };

    template<typename Sorter>
    struct dummy_adapter:
        cppsort::sorter_facade<dummy_adapter_impl<Sorter>>
    {
        dummy_adapter() = default;

        explicit constexpr dummy_adapter(Sorter sorter):
            cppsort::sorter_facade<dummy_adapter_impl<Sorter>>(static_cast<typename std::remove_reference<decltype((sorter))>::type&&>(sorter))
        {}
    };

    ////////////////////////////////////////////////////////////
    // Immutable & non-empty sorter

    struct non_empty_sorter_impl
    {
        int dummy1=0, dummy2=0;

        non_empty_sorter_impl() = default;
        constexpr non_empty_sorter_impl(int a, int b):
            dummy1(a), dummy2(b)
        {}

        template<
            typename Iterator,
            typename Compare = cxx14::less<>,
            typename = typename cxx14::enable_if<
                not cppsort::is_projection_iterator_v<Compare, Iterator>
            >::type
        >
        auto operator()(Iterator first, Iterator last, Compare compare={}) const
            -> void
        {
            cxx14::sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare));
        }

        using iterator_category = cxx14::random_access_iterator_tag;
        using is_always_stable = cxx14::false_type;
    };

    struct non_empty_sorter:
        cppsort::sorter_facade<non_empty_sorter_impl>
    {
        non_empty_sorter() = default;
        non_empty_sorter(int a, int b):
            cppsort::sorter_facade<non_empty_sorter_impl>(a, b)
        {}
    };
}

TEST_CASE( "test correct adapter_storage behavior", "[adapter_storage]" )
{
    auto arr = cppsort_test::make<cxx14::vector<int>>({ 2, 8, 7, 4, 3, 6, 0, 1, 2, 8, 6, 9 });

    SECTION( "with an immutable empty sorter" )
    {
        cppsort::selection_sorter original_sorter{};
        auto adapted_sorter = dummy_adapter<cppsort::selection_sorter>(original_sorter);

        adapted_sorter(arr);
        CHECK( cxx14::is_sorted(arr.begin(), arr.end()) );
    }

    SECTION( "with an immutable non-empty sorter" )
    {
        non_empty_sorter original_sorter(5, 8);
        auto adapted_sorter = dummy_adapter<non_empty_sorter>(original_sorter);

        adapted_sorter(arr);
        CHECK( cxx14::is_sorted(arr.begin(), arr.end()) );
    }
}
