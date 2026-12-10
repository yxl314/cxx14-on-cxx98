/*
 * Copyright (c) 2015-2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <iterator>
#include <string>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/spread_sorter.h>
#include <testing-tools/distributions.h>
#include <testing-tools/random.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "spread_sorter tests", "[spread_sorter]" )
{
    auto distribution = dist::shuffled{};

    SECTION( "sort with int iterable" )
    {
        cxx14::vector<int> vec;
        vec.reserve(100'000);
        distribution(cxx14::back_inserter(vec), 100'000);
        cppsort::spread_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with unsigned int iterators" )
    {
        cxx14::vector<unsigned> vec;
        vec.reserve(100'000);
        distribution(cxx14::back_inserter(vec), 100'000);
        cppsort::spread_sort(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with float iterable" )
    {
        cxx14::vector<float> vec;
        vec.reserve(100'000);
        distribution.call<float>(cxx14::back_inserter(vec), 100'000);
        cppsort::spread_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with double iterators" )
    {
        cxx14::vector<double> vec;
        vec.reserve(100'000);
        distribution.call<double>(cxx14::back_inserter(vec), 100'000);
        cppsort::spread_sort(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with std::string" )
    {
        cxx14::vector<std::string> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.push_back(std::to_string(i));
        }

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "reverse sort with std::string" )
    {
        cxx14::vector<std::string> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.push_back(std::to_string(i));
        }

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::spread_sort(vec.begin(), vec.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }
}
