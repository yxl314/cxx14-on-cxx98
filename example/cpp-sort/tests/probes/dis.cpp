/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <forward_list>
#include <testing-tools/cxx14_init.h>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/probes/dis.h>
#include <cpp-sort/utility/size.h>
#include <testing-tools/internal_compare.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "presortedness measure: dis", "[probe][dis]" )
{
    using cppsort::probe::dis;

    SECTION( "simple tests" )
    {
        {
            auto li = cppsort_test::make<cxx14::forward_list<int>>({ 47, 53, 46, 41, 59, 81, 74, 97, 100, 45 });
            CHECK( dis(li) == 9 );
            CHECK( dis(li.begin(), li.end()) == 9 );

            cxx14::vector<internal_compare<int>> tricky(li.begin(), li.end());
            CHECK( dis(tricky, &internal_compare<int>::compare_to) == 9 );
        }
        {
            const auto li = cppsort_test::make<cxx14::forward_list<int>>({ 48, 43, 96, 44, 42, 34, 42, 57, 68, 69 });
            CHECK( dis(li) == 7 );
            CHECK( dis(li.begin(), li.end()) == 7 );

            cxx14::vector<internal_compare<int>> tricky(li.begin(), li.end());
            CHECK( dis(tricky, &internal_compare<int>::compare_to) == 7 );
        }
    }

    SECTION( "roughly sorting test" )
    {
        // Example from *Roughly Sorting: Sequential and Parallel Approach*
        // by T. Altman and Y. Igarashi

        const auto li = cppsort_test::make<cxx14::forward_list<int>>({
            2, 3, 5, 1, 4, 2, 6,
            8, 7, 9, 8, 11, 6, 13,
            12, 16, 15, 17, 18,
            20, 18, 19, 21, 19
        });
        CHECK( dis(li) == 5 );
    }

    SECTION( "upper bound" )
    {
        // The upper bound should correspond to the size of
        // the input sequence minus one

        auto li = cppsort_test::make<cxx14::forward_list<int>>({ 10, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0 });
        auto max_n = dis.max_for_size(cppsort::utility::size(li));
        CHECK( max_n == 10 );
        CHECK( dis(li) == max_n );
        CHECK( dis(li.begin(), li.end()) == max_n );
    }
}
