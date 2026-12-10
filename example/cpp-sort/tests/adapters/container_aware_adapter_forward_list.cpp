/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <forward_list>
#include <functional>
#include <iterator>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/adapters/container_aware_adapter.h>
#include <cpp-sort/sorters/insertion_sorter.h>
#include <cpp-sort/sorters/mel_sorter.h>
#include <cpp-sort/sorters/merge_sorter.h>
#include <cpp-sort/sorters/selection_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "container_aware_adapter and cxx14::forward_list",
           "[container_aware_adapter]" )
{
    // Tests for the sorters that have container-aware
    // overloads for cxx14::forward_list

    cxx14::vector<double> vec; vec.reserve(187);
    auto distribution = dist::shuffled{};
    distribution.call<double>(cxx14::back_inserter(vec), 187, -24);

    SECTION( "insertion_sorter" )
    {
        cppsort::container_aware_adapter<
            cppsort::insertion_sorter
        > sorter;
        cxx14::forward_list<double> collection(vec.begin(), vec.end());

        collection = { vec.begin(), vec.end() };
        sorter(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = { vec.begin(), vec.end() };
        sorter(collection, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = { vec.begin(), vec.end() };
        sorter(collection, cxx14::greater<>{}, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );

        // Make sure that the generic overload is also called when needed

        auto vec_copy = vec;
        sorter(vec_copy);
        CHECK( cxx14::is_sorted(vec_copy.begin(), vec_copy.end()) );
    }

    SECTION( "merge_sorter" )
    {
        cppsort::container_aware_adapter<
            cppsort::merge_sorter
        > sorter;
        cxx14::forward_list<double> collection(vec.begin(), vec.end());

        collection = { vec.begin(), vec.end() };
        sorter(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = { vec.begin(), vec.end() };
        sorter(collection, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = { vec.begin(), vec.end() };
        sorter(collection, cxx14::greater<>{}, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );

        // Make sure that the generic overload is also called when needed

        auto vec_copy = vec;
        sorter(vec_copy);
        CHECK( cxx14::is_sorted(vec_copy.begin(), vec_copy.end()) );
    }

    SECTION( "mel_sorter" )
    {
        cppsort::container_aware_adapter<
            cppsort::mel_sorter
        > sorter;
        cxx14::forward_list<double> collection(vec.begin(), vec.end());

        collection = cxx14::forward_list<double>(vec.begin(), vec.end());
        sorter(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = cxx14::forward_list<double>(vec.begin(), vec.end());
        sorter(collection, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = cxx14::forward_list<double>(vec.begin(), vec.end());
        sorter(collection, cxx14::greater<>{}, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );

        // Make sure that the generic overload is also called when needed

        auto vec_copy = vec;
        sorter(vec_copy);
        CHECK( cxx14::is_sorted(vec_copy.begin(), vec_copy.end()) );
    }

    SECTION( "selection_sorter" )
    {
        cppsort::container_aware_adapter<
            cppsort::selection_sorter
        > sorter;
        cxx14::forward_list<double> collection(vec.begin(), vec.end());

        collection = { vec.begin(), vec.end() };
        sorter(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = { vec.begin(), vec.end() };
        sorter(collection, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        collection = { vec.begin(), vec.end() };
        sorter(collection, cxx14::greater<>{}, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );

        // Make sure that the generic overload is also called when needed

        auto vec_copy = vec;
        sorter(vec_copy);
        CHECK( cxx14::is_sorted(vec_copy.begin(), vec_copy.end()) );
    }
}
