/*
 * Copyright (c) 2015-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <functional>
#include <iterator>
#include <numeric>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/spread_sorter.h>
#include <cpp-sort/utility/functional.h>
#include <testing-tools/random.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "spread_sorter generate overloads",
           "[spread_sorter][sorter_facade]" )
{
    // These tests use spread_sorter as a real-world Guinea pig
    // to make sure that sorter_facade generates the expected
    // operator() overloads for non-comparison sorters

    SECTION( "default operator() with cxx14::less<>" )
    {
        cxx14::vector<int> vec(100'000);
        cxx14::iota(vec.begin(), vec.end(), 0);

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, cxx14::less<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::less<>{}) );

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec.begin(), vec.end(), cxx14::less<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::less<>{}) );
    }

    SECTION( "default operator() with utility::identity" )
    {
        cxx14::vector<int> vec(100'000);
        cxx14::iota(vec.begin(), vec.end(), 0);

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, cppsort::utility::identity{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec.begin(), vec.end(), cppsort::utility::identity{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "default operator() with both" )
    {
        cxx14::vector<int> vec(100'000);
        cxx14::iota(vec.begin(), vec.end(), 0);

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, cxx14::less<>{}, cppsort::utility::identity{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec.begin(), vec.end(), cxx14::less<>{}, cppsort::utility::identity{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }
}
