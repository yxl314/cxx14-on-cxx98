/*
 * Copyright (c) 2015-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/default_sorter.h>
#include <cpp-sort/sort.h>
#include <testing-tools/algorithm.h>
#include <testing-tools/distributions.h>
#include <testing-tools/wrapper.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "default sorter tests with projections",
           "[default_sorter][projection]" )
{
    // Wrapper to hide the integer
    using wrapper = generic_wrapper<int>;

    // Collection to sort
    cxx14::vector<wrapper> vec;
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(vec), 80);

    SECTION( "sort with random-access iterable" )
    {
        cppsort::sort(vec, &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(), cxx14::less<>{}, &wrapper::value) );
    }

    SECTION( "sort with random-access iterable and compare" )
    {
        cppsort::sort(vec, cxx14::greater<>{}, &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}, &wrapper::value) );
    }

    SECTION( "sort with random-access iterators" )
    {
        cppsort::sort(vec.begin(), vec.end(), &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(), cxx14::less<>{}, &wrapper::value) );
    }

    SECTION( "sort with random-access iterators and compare" )
    {
        cppsort::sort(vec.begin(), vec.end(), cxx14::greater<>{}, &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}, &wrapper::value) );
    }

    SECTION( "sort with bidirectional iterators" )
    {
        cxx14::list<wrapper> li(vec.begin(), vec.end());
        cppsort::sort(li.begin(), li.end(), &wrapper::value);
        CHECK( helpers::is_sorted(li.begin(), li.end(), cxx14::less<>{}, &wrapper::value) );
    }

    SECTION( "sort with bidirectional iterators and compare" )
    {
        cxx14::list<wrapper> li(vec.begin(), vec.end());
        cppsort::sort(li.begin(), li.end(), cxx14::greater<>{}, &wrapper::value);
        CHECK( helpers::is_sorted(li.begin(), li.end(), cxx14::greater<>{}, &wrapper::value) );
    }

    SECTION( "sort with forward iterators" )
    {
        cxx14::forward_list<wrapper> li(vec.begin(), vec.end());
        cppsort::sort(li.begin(), li.end(), &wrapper::value);
        CHECK( helpers::is_sorted(li.begin(), li.end(), cxx14::less<>{}, &wrapper::value) );
    }

    SECTION( "sort with forward iterators and compare" )
    {
        cxx14::forward_list<wrapper> li(vec.begin(), vec.end());
        cppsort::sort(li.begin(), li.end(), cxx14::greater<>{}, &wrapper::value);
        CHECK( helpers::is_sorted(li.begin(), li.end(), cxx14::greater<>{}, &wrapper::value) );
    }
}
