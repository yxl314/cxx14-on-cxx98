/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <testing-tools/cxx14_init.h>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/counting_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "counting_sorter tests", "[counting_sorter]" )
{
    // Distribution used to generate the data to sort
    auto distribution = dist::shuffled{};
    // Size of the collections to sort
    auto size = 100'000;

    SECTION( "sort with int iterable" )
    {
        cxx14::vector<int> vec; vec.reserve(size);
        distribution(cxx14::back_inserter(vec), size, -1568);
        cppsort::counting_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "reverse sort with int iterable" )
    {
        cxx14::vector<int> vec; vec.reserve(size);
        distribution(cxx14::back_inserter(vec), size, -1568);
        cppsort::counting_sort(vec, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with unsigned int iterators" )
    {
        cxx14::list<unsigned> li;
        distribution(cxx14::back_inserter(li), size, 0u);
        cppsort::counting_sort(li.begin(), li.end());
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

    SECTION( "reverse sort with long long iterable" )
    {
        cxx14::vector<long long> vec; vec.reserve(size);
        distribution(cxx14::back_inserter(vec), size, 1568);
        cppsort::counting_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "reverse sort with unsigned long long iterators" )
    {
        cxx14::forward_list<unsigned long long> li;
        distribution(cxx14::front_inserter(li), size, 0ULL);
        cppsort::counting_sort(li.begin(), li.end());
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

#ifdef __SIZEOF_INT128__
    SECTION( "sort with unsigned int128 iterators" )
    {
        cxx14::list<__uint128_t> li;;
        distribution(cxx14::back_inserter(li), size, __uint128_t(0));
        cppsort::counting_sort(li.begin(), li.end());
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }
#endif

    SECTION( "GitHub issue #103" )
    {
        // Specific bug in counting_sort due to another specific bug in
        // minmax_element_and_is_sorted due to another specific bug in
        // minmax_element... found while investigating GitHub issue #103;
        // better have a test

        auto vec = cppsort_test::make<cxx14::vector<int>>({ -47, -46, -45, -44, -43, -42, -41, -39, -40, -38 });
        cppsort::counting_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }
}
