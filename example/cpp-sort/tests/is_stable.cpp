/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <functional>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/fixed/low_comparisons_sorter.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/sorters/merge_sorter.h>
#include <cpp-sort/sorters/quick_sorter.h>
#include <cpp-sort/utility/functional.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "test is_stable with raw sorters",
           "[is_stable]" )
{
    // Exhaustive test for every scenario where is_sorter is
    // supposed to trivially fall back to is_always_stable

    using cppsort::is_stable;
    using cppsort::utility::identity;

    SECTION( "merge_sorter" )
    {
        using sorter = cppsort::merge_sorter;

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator)>::value );

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&, cxx14::less<>)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                       cxx14::less<>)>::value );

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&, cxx14::greater<>)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                       cxx14::greater<>)>::value );

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&, identity)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                       identity)>::value );

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&, std::negate<>)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                       std::negate<>)>::value );

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&, cxx14::less<>, identity)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                       cxx14::less<>, identity)>::value );

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&, cxx14::greater<>, identity)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                       cxx14::greater<>, identity)>::value );

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&, cxx14::less<>, std::negate<>)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                       cxx14::less<>, std::negate<>)>::value );

        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>&, cxx14::greater<>, std::negate<>)>::value );
        STATIC_CHECK( is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                       cxx14::greater<>, std::negate<>)>::value );
    }

    SECTION( "quick_sorter" )
    {
        using sorter = cppsort::quick_sorter;

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator)>::value );

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&, cxx14::less<>)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                           cxx14::less<>)>::value );

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&, cxx14::greater<>)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                           cxx14::greater<>)>::value );

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&, identity)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                           identity)>::value );

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&, std::negate<>)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                           std::negate<>)>::value );

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&, cxx14::less<>, identity)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                           cxx14::less<>, identity)>::value );

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&, cxx14::greater<>, identity)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                           cxx14::greater<>, identity)>::value );

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&, cxx14::less<>, std::negate<>)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                           cxx14::less<>, std::negate<>)>::value );

        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>&, cxx14::greater<>, std::negate<>)>::value );
        STATIC_CHECK( not is_stable<sorter(cxx14::vector<int>::iterator, cxx14::vector<int>::iterator,
                                           cxx14::greater<>, std::negate<>)>::value );
    }

    SECTION( "low_comparisons_sorter" )
    {
        // Many fixed-size sorters define is_always_stable through
        // sorter_traits, which makes this test interesting
        using sorter = cppsort::low_comparisons_sorter<8>;
        STATIC_CHECK( not is_stable<sorter(int(&)[8])>::value );
    }
}
