/*
 * Copyright (c) 2015-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/merge_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "merge_sorter tests", "[merge_sorter]" )
{
    // Collection to sort
    cxx14::vector<int> vec; vec.reserve(80);
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(vec), 80, 0);

    SECTION( "sort with random-access iterable" )
    {
        cppsort::merge_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with random-access iterable and compare" )
    {
        cppsort::merge_sort(vec, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with random-access iterators" )
    {
        cppsort::merge_sort(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with random-access iterators and compare" )
    {
        cppsort::merge_sort(vec.begin(), vec.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with bidirectional iterators" )
    {
        cxx14::list<int> li(vec.begin(), vec.end());
        cppsort::merge_sort(li.begin(), li.end());
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

    SECTION( "sort with bidirectional iterators and compare" )
    {
        cxx14::list<int> li(vec.begin(), vec.end());
        cppsort::merge_sort(li.begin(), li.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with forward iterators" )
    {
        cxx14::forward_list<int> li(vec.begin(), vec.end());
        cppsort::merge_sort(li.begin(), li.end());
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

    SECTION( "sort with forward iterators and compare" )
    {
        cxx14::forward_list<int> li(vec.begin(), vec.end());
        cppsort::merge_sort(li.begin(), li.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }
}
