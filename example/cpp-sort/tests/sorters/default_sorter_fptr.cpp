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
#include <cpp-sort/sorters/default_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "default sorter function pointer tests",
           "[default_sorter][function_pointer]" )
{
    // Collection to sort
    cxx14::vector<int> vec; vec.reserve(80);
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(vec), 80, 0);

    // Projection to sort in descending order
    auto projection = [](int n) { return -n; };

    SECTION( "sort with random-access iterable" )
    {
        constexpr void(*sorter)(cxx14::vector<int>&) = cppsort::default_sorter();

        sorter(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with random-access iterable and compare" )
    {
        constexpr void(*sorter)(cxx14::vector<int>&, cxx14::greater<>) = cppsort::default_sorter();

        sorter(vec, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with random-access iterable and projection" )
    {
        constexpr void(*sorter)(cxx14::vector<int>&, decltype(projection)) = cppsort::default_sorter();

        sorter(vec, projection);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with random-access iterable, compare and projection" )
    {
        constexpr void(*sorter)(cxx14::vector<int>&,
                                cxx14::greater<>,
                                decltype(projection))
            = cppsort::default_sorter();

        sorter(vec, cxx14::greater<>{}, projection);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with random-access iterators" )
    {
        constexpr void(*sorter)(cxx14::vector<int>::iterator,
                                cxx14::vector<int>::iterator)
            = cppsort::default_sorter();

        sorter(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with random-access iterators and compare" )
    {
        constexpr void(*sorter)(cxx14::vector<int>::iterator,
                                cxx14::vector<int>::iterator,
                                cxx14::greater<>)
            = cppsort::default_sorter();

        sorter(vec.begin(), vec.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with random-access iterators and projection" )
    {
        constexpr void(*sorter)(cxx14::vector<int>::iterator,
                                cxx14::vector<int>::iterator,
                                decltype(projection))
            = cppsort::default_sorter();

        sorter(vec.begin(), vec.end(), projection);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with random-access iterators, compare and projection" )
    {
        constexpr void(*sorter)(cxx14::vector<int>::iterator,
                                cxx14::vector<int>::iterator,
                                cxx14::greater<>,
                                decltype(projection))
            = cppsort::default_sorter();

        sorter(vec.begin(), vec.end(), cxx14::greater<>{}, projection);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with bidirectional iterators" )
    {
        constexpr void(*sorter)(cxx14::list<int>::iterator,
                                cxx14::list<int>::iterator)
            = cppsort::default_sorter();

        cxx14::list<int> li(vec.begin(), vec.end());
        sorter(li.begin(), li.end());
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

    SECTION( "sort with bidirectional iterators and compare" )
    {
        constexpr void(*sorter)(cxx14::list<int>::iterator,
                                cxx14::list<int>::iterator,
                                cxx14::greater<>)
            = cppsort::default_sorter();

        cxx14::list<int> li(vec.begin(), vec.end());
        sorter(li.begin(), li.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with bidirectional iterators and projection" )
    {
        constexpr void(*sorter)(cxx14::list<int>::iterator,
                                cxx14::list<int>::iterator,
                                decltype(projection))
            = cppsort::default_sorter();

        cxx14::list<int> li(vec.begin(), vec.end());
        sorter(li.begin(), li.end(), projection);
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with bidirectional iterators, compare and projection" )
    {
        constexpr void(*sorter)(cxx14::list<int>::iterator,
                                cxx14::list<int>::iterator,
                                cxx14::greater<>,
                      decltype(projection))
            = cppsort::default_sorter();

        cxx14::list<int> li(vec.begin(), vec.end());
        sorter(li.begin(), li.end(), cxx14::greater<>{}, projection);
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

    SECTION( "sort with forward iterators" )
    {
        constexpr void(*sorter)(cxx14::forward_list<int>::iterator,
                                cxx14::forward_list<int>::iterator)
            = cppsort::default_sorter();

        cxx14::forward_list<int> li(vec.begin(), vec.end());
        sorter(li.begin(), li.end());
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

    SECTION( "sort with forward iterators and compare" )
    {
        constexpr void(*sorter)(cxx14::forward_list<int>::iterator,
                                cxx14::forward_list<int>::iterator,
                                cxx14::greater<>)
            = cppsort::default_sorter();

        cxx14::forward_list<int> li(vec.begin(), vec.end());
        sorter(li.begin(), li.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with forward iterators and projection" )
    {
        constexpr void(*sorter)(cxx14::forward_list<int>::iterator,
                                cxx14::forward_list<int>::iterator,
                                decltype(projection))
            = cppsort::default_sorter();

        cxx14::forward_list<int> li(vec.begin(), vec.end());
        sorter(li.begin(), li.end(), projection);
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "sort with forward iterators and projection" )
    {
        constexpr void(*sorter)(cxx14::forward_list<int>::iterator,
                                cxx14::forward_list<int>::iterator,
                                cxx14::greater<>,
                                decltype(projection))
            = cppsort::default_sorter();

        cxx14::forward_list<int> li(vec.begin(), vec.end());
        sorter(li.begin(), li.end(), cxx14::greater<>{}, projection);
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

    SECTION( "sort with self-sortable iterable" )
    {
        constexpr void(*sorter)(cxx14::list<int>&) = cppsort::default_sorter();

        cxx14::list<int> li(vec.begin(), vec.end());
        sorter(li);
        CHECK( cxx14::is_sorted(li.begin(), li.end()) );
    }

    SECTION( "sort with self-sortable iterable and compare" )
    {
        constexpr void(*sorter)(cxx14::forward_list<int>&, cxx14::greater<>) = cppsort::default_sorter();

        cxx14::forward_list<int> li(vec.begin(), vec.end());
        sorter(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }
}
