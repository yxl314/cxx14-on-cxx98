/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <functional>
#include <iterator>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/std_sorter.h>
#include <testing-tools/algorithm.h>
#include <testing-tools/distributions.h>
#include <testing-tools/wrapper.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "std_sorter tests", "[std_sorter]" )
{
    cxx14::vector<int> vec;
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(vec), 80);

    SECTION( "sort with iterable" )
    {
        cppsort::std_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with iterable and compare" )
    {
        cppsort::std_sort(vec, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with iterators" )
    {
        cppsort::std_sort(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with iterators and compare" )
    {
        cppsort::std_sort(vec.begin(), vec.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }
}

TEST_CASE( "std_sorter tests with projections",
           "[std_sorter][projection]" )
{
    // Wrapper to hide the integer
    using wrapper = generic_wrapper<int>;

    cxx14::vector<wrapper> vec;
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(vec), 80);

    SECTION( "sort with iterable" )
    {
        cppsort::std_sort(vec, &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(), cxx14::less<>{}, &wrapper::value) );
    }

    SECTION( "sort with iterable and compare" )
    {
        cppsort::std_sort(vec, cxx14::greater<>{}, &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}, &wrapper::value) );
    }

    SECTION( "sort with iterators" )
    {
        cppsort::std_sort(vec.begin(), vec.end(), &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(), cxx14::less<>{}, &wrapper::value) );
    }

    SECTION( "sort with iterators and compare" )
    {
        cppsort::std_sort(vec.begin(), vec.end(), cxx14::greater<>{}, &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}, &wrapper::value) );
    }
}

TEST_CASE( "stable_adapter<std_sorter> tests",
           "[std_sorter][stable_adapter]" )
{
    cxx14::vector<int> vec;
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(vec), 80);

    auto sort = cppsort::stable_adapter<cppsort::std_sorter>(cppsort::std_sort);
    sort(vec);
    CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
}
