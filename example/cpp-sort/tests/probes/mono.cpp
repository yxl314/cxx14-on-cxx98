/*
 * Copyright (c) 2018-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <forward_list>
#include <testing-tools/cxx14_init.h>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/probes/mono.h>
#include <cpp-sort/utility/size.h>
#include <testing-tools/internal_compare.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "presortedness measure: mono", "[probe][mono]" )
{
    using cppsort::probe::mono;

    SECTION( "simple test" )
    {
        const auto li = cppsort_test::make<cxx14::forward_list<int>>({ 48, 43, 96, 44, 42, 34, 42, 57, 68, 69 });
        CHECK( mono(li) == 2 );
        CHECK( mono(li.begin(), li.end()) == 2 );

        cxx14::vector<internal_compare<int>> tricky(li.begin(), li.end());
        CHECK( mono(tricky, &internal_compare<int>::compare_to) == 2 );
    }

    SECTION( "lower bound" )
    {
        const auto li1 = cppsort_test::make<cxx14::forward_list<int>>({ 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 });
        CHECK( mono(li1) == 0 );
    }

    SECTION( "upper bound" )
    {
        // The upper bound should correspond to:
        // size / 2

        const auto li = cppsort_test::make<cxx14::forward_list<int>>({ 0, 1, 0, 1, 0, 1, 0, 1, 0, 1, 0 });
        auto max_n = mono.max_for_size(cppsort::utility::size(li));
        CHECK( max_n == 5 );
        CHECK( mono(li) == max_n );
        CHECK( mono(li.begin(), li.end()) == max_n );
    }

    SECTION( "equal neighbours in the sequence" )
    {
        const auto li = cppsort_test::make<cxx14::forward_list<int>>({ 0, 0, 0, 1, 2, 3, 4, 6, 5, 3 });
        CHECK( mono(li) == 1 );

        const auto li1 = cppsort_test::make<cxx14::forward_list<int>>({ 6, 5, 4, 3, 2, 2, 2, 2 });
        CHECK( mono(li1) == 0 );

        const auto li2 = cppsort_test::make<cxx14::forward_list<int>>({ 1, 1, 2, 8, 3, 3, 2, 1, 1, 5, 6 });
        CHECK( mono(li2) == 2 );
    }
}
