/*
 * Copyright (c) 2021-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <functional>
#include <type_traits>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include <cxx14/cxx14.hpp>

namespace
{
    struct dummy_t {};

    struct sorter_impl
    {
        template<
            typename Iterator,
            typename Compare = cxx14::less<>,
            typename Projection = cppsort::utility::identity,
            typename = typename cxx14::enable_if<cppsort::is_projection_iterator_v<
                Projection, Iterator, Compare
            >>::type
        >
        auto operator()(Iterator, Iterator, Compare={}, Projection={}) const
            -> dummy_t
        {
            return {};
        }
    };

    struct sorter:
        cppsort::sorter_facade<sorter_impl>
    {};
}

TEST_CASE( "check conversions from sorter_facade to fptr",
           "[sorter_facade][function_pointer]" )
{
    // Collection to "sort"
    cxx14::vector<int> vec;
    sorter sort_it;

    // The tests in this section are just compilation tests

    SECTION( "conversion to function pointer" )
    {
        constexpr dummy_t(*sort1)(cxx14::vector<int>&) = sort_it;
        constexpr dummy_t(*sort2)(cxx14::vector<int>&, cxx14::greater<>) = sort_it;
        constexpr dummy_t(*sort3)(cxx14::vector<int>&, std::negate<>) = sort_it;
        constexpr dummy_t(*sort4)(cxx14::vector<int>&, cxx14::greater<>, std::negate<>) = sort_it;
        constexpr dummy_t(*sort5)(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator) = sort_it;
        constexpr dummy_t(*sort6)(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                  cxx14::greater<>) = sort_it;
        constexpr dummy_t(*sort7)(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                  std::negate<>) = sort_it;
        constexpr dummy_t(*sort8)(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                  cxx14::greater<>, std::negate<>) = sort_it;

        (void)sort1;
        (void)sort2;
        (void)sort3;
        (void)sort4;
        (void)sort5;
        (void)sort6;
        (void)sort7;
        (void)sort8;

        CHECK( true );
    }

    SECTION( "conversion to function pointer with void return type" )
    {
        constexpr void(*sort1)(cxx14::vector<int>&) = sort_it;
        constexpr void(*sort2)(cxx14::vector<int>&, cxx14::greater<>) = sort_it;
        constexpr void(*sort3)(cxx14::vector<int>&, std::negate<>) = sort_it;
        constexpr void(*sort4)(cxx14::vector<int>&, cxx14::greater<>, std::negate<>) = sort_it;
        constexpr void(*sort5)(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator) = sort_it;
        constexpr void(*sort6)(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                               cxx14::greater<>) = sort_it;
        constexpr void(*sort7)(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                               std::negate<>) = sort_it;
        constexpr void(*sort8)(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                               cxx14::greater<>, std::negate<>) = sort_it;

        (void)sort1;
        (void)sort2;
        (void)sort3;
        (void)sort4;
        (void)sort5;
        (void)sort6;
        (void)sort7;
        (void)sort8;

        CHECK( true );
    }
}
