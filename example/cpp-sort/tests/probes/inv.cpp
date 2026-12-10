/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <forward_list>
#include <testing-tools/cxx14_init.h>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/probes/inv.h>
#include <cpp-sort/utility/size.h>
#include <testing-tools/internal_compare.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "presortedness measure: inv", "[probe][inv]" )
{
    using cppsort::probe::inv;

    SECTION( "simple test" )
    {
        const auto li = cppsort_test::make<cxx14::forward_list<int>>({ 48, 43, 96, 44, 42, 34, 42, 57, 68, 69 });
        CHECK( inv(li) == 19 );
        CHECK( inv(li.begin(), li.end()) == 19 );

        cxx14::vector<internal_compare<int>> tricky(li.begin(), li.end());
        CHECK( inv(tricky, &internal_compare<int>::compare_to) == 19 );
    }

    SECTION( "upper bound" )
    {
        // The upper bound should correspond to:
        // size * (size - 1) / 2

        const auto li = cppsort_test::make<cxx14::forward_list<int>>({ 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 });
        auto max_n = inv.max_for_size(cppsort::utility::size(li));
        CHECK( max_n == 55 );
        CHECK( inv(li) == max_n );
        CHECK( inv(li.begin(), li.end()) == max_n );
    }
}
