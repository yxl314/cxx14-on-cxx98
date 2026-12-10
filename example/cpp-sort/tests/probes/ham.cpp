/*
 * Copyright (c) 2016-2025 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <forward_list>
#include <testing-tools/cxx14_init.h>
#include <iterator>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <rapidcheck.h>
#include <rapidcheck/catch.h>
#include <cpp-sort/probes/ham.h>
#include <cpp-sort/utility/size.h>
#include <testing-tools/distributions.h>
#include <testing-tools/internal_compare.h>
#include <cxx14/cxx14.hpp>
#include <testing-tools/rapidcheck_cxx14.h>

TEST_CASE( "presortedness measure: ham", "[probe][ham]" )
{
    using cppsort::probe::ham;

    SECTION( "simple test" )
    {
        auto li = cppsort_test::make<cxx14::forward_list<int>>({ 34, 43, 96, 42, 44, 48, 57, 42, 68, 69 });
        CHECK( ham(li) == 6 );
        CHECK( ham(li.begin(), li.end()) == 6 );

        cxx14::vector<internal_compare<int>> tricky(li.begin(), li.end());
        CHECK( ham(tricky, &internal_compare<int>::compare_to) == 6 );
    }

    SECTION( "upper bound" )
    {
        // The upper bound should correspond to the size of
        // the input sequence

        auto li = cppsort_test::make<cxx14::forward_list<int>>({ 10, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 });
        auto max_n = ham.max_for_size(cppsort::utility::size(li));
        CHECK( max_n == 11 );
        CHECK( ham(li) == max_n );
        CHECK( ham(li.begin(), li.end()) == max_n );
    }

    SECTION( "regressions" )
    {
        cxx14::vector<int> collection;
        collection.reserve(100);
        auto distribution = dist::ascending_duplicates{};
        distribution(cxx14::back_inserter(collection), 100);

        CHECK( ham(collection) == 0 );
    }

    rc::prop("Ham(X) ≠ 1", [](const cxx14::vector<int>& sequence) {
        return cppsort::probe::ham(sequence) != 1;
    });
}
