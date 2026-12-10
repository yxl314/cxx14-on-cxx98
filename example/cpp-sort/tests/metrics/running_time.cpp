/*
 * Copyright (c) 2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <chrono>
#include <iterator>
#include <list>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/metrics/running_time.h>
#include <cpp-sort/sorters/splay_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "basic metrics::running_time tests", "[metrics]" )
{
    using namespace std::chrono_literals;

    cxx14::list<int> collection;
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 102);

    SECTION( "with default duration type" )
    {
        cppsort::metrics::running_time<
            cppsort::splay_sorter
        > sorter;

        auto res = sorter(collection);
        CHECK( res > 0s );
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );
    }

    SECTION( "with explicit duration type" )
    {
        cppsort::metrics::running_time<
            cppsort::splay_sorter,
            std::chrono::microseconds
        > sorter;

        auto res = sorter(collection);
        CHECK( res > 0s );
        CHECK( res < 1s );
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );
    }

}
