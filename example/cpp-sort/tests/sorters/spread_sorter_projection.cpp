/*
 * Copyright (c) 2016-2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <functional>
#include <iterator>
#include <utility>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/spread_sorter.h>
#include <testing-tools/algorithm.h>
#include <testing-tools/random.h>
#include <testing-tools/wrapper.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "spread_sorter tests with projections",
           "[spread_sorter][projection]" )
{
    SECTION( "sort with int iterable" )
    {
        cxx14::vector<cxx14::pair<int, float>> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.emplace_back(i, float(i));
        }
        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, &cxx14::pair<int, float>::first);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(),
                                  cxx14::less<>{}, &cxx14::pair<int, float>::second) );
    }

    SECTION( "sort with unsigned int iterators" )
    {
        cxx14::vector<cxx14::pair<unsigned, float>> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.emplace_back(i, float(i));
        }
        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, &cxx14::pair<unsigned, float>::first);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(),
                                  cxx14::less<>{}, &cxx14::pair<unsigned, float>::second) );
    }

    SECTION( "sort with float iterable" )
    {
        cxx14::vector<cxx14::pair<int, float>> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.emplace_back(i, float(i));
        }
        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, &cxx14::pair<int, float>::second);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(),
                                  cxx14::less<>{}, &cxx14::pair<int, float>::first) );
    }

    SECTION( "sort with double iterators" )
    {
        cxx14::vector<cxx14::pair<int, double>> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.emplace_back(i, double(i));
        }
        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, &cxx14::pair<int, double>::second);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(),
                                  cxx14::less<>{}, &cxx14::pair<int, double>::first) );
    }

    SECTION( "sort with std::string iterators" )
    {
        using wrapper = generic_wrapper<std::string>;

        cxx14::vector<wrapper> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.emplace_back(std::to_string(i));
        }
        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(),
                                  cxx14::less<>{}, &wrapper::value) );
    }

    SECTION( "reverse sort with std::string iterators" )
    {
        using wrapper = generic_wrapper<std::string>;

        cxx14::vector<wrapper> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.emplace_back(std::to_string(i));
        }
        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, cxx14::greater<>{}, &wrapper::value);
        CHECK( helpers::is_sorted(vec.begin(), vec.end(),
                                  cxx14::greater<>{}, &wrapper::value) );
    }
}
