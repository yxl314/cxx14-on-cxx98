/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <functional>
#include <iterator>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/adapters/indirect_adapter.h>
#include <cpp-sort/sorters/quick_sorter.h>
#include <cpp-sort/sorters/spread_sorter.h>
#include <testing-tools/algorithm.h>
#include <testing-tools/distributions.h>
#include <testing-tools/span.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "basic tests with indirect_adapter",
           "[indirect_adapter]" )
{
    cxx14::vector<int> vec; vec.reserve(221);
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(vec), 221, -32);

    // Working shuffled copy
    auto collection = vec;

    cppsort::indirect_adapter<
        cppsort::quick_sorter
    > sorter;

    SECTION( "with comparison" )
    {
        sorter(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = vec;
        sorter(collection.begin(), collection.end(), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "with projection" )
    {
        sorter(collection, std::negate<>{});
        CHECK( helpers::is_sorted(collection.begin(), collection.end(),
                                  cxx14::less<>{}, std::negate<>{}) );

        collection = vec;
        sorter(collection.begin(), collection.end(), std::negate<>{});
        CHECK( helpers::is_sorted(collection.begin(), collection.end(),
                                  cxx14::less<>{}, std::negate<>{}) );
    }

    SECTION( "with comparison and projection" )
    {
        sorter(collection, cxx14::greater<>{}, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );

        collection = vec;
        sorter(collection.begin(), collection.end(), cxx14::greater<>{}, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );
    }
}

TEST_CASE( "indirect_adapter with temporary span",
           "[indirect_adapter][span]" )
{
    cxx14::vector<int> collection; collection.reserve(221);
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 221, -32);

    cppsort::indirect_adapter<
        cppsort::quick_sorter
    > sorter;

    SECTION( "with comparison" )
    {
        sorter(make_span(collection), cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "with projection" )
    {
        sorter(make_span(collection), std::negate<>{});
        CHECK( helpers::is_sorted(collection.begin(), collection.end(),
                                  cxx14::less<>{}, std::negate<>{}) );
    }

    SECTION( "with comparison and projection" )
    {
        sorter(make_span(collection), cxx14::greater<>{}, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );
    }
}


TEST_CASE( "indirect_adapter over non-comparison sorter",
           "[indirect_adapter][spread_sorter]" )
{
    cxx14::vector<int> collection; collection.reserve(221);
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 221, -32);

    cppsort::indirect_adapter<cppsort::spread_sorter> sorter;
    sorter(collection, std::negate<>{});
    CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
}
