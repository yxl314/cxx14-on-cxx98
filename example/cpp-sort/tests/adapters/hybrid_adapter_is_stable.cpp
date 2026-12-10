/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <array>
#include <forward_list>
#include <iterator>
#include <list>
#include <utility>
#include <vector>
#include <cpp-sort/adapters/hybrid_adapter.h>
#include <cpp-sort/adapters/small_array_adapter.h>
#include <cpp-sort/fixed/sorting_network_sorter.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/sorters/merge_sorter.h>
#include <cpp-sort/sorters/pdq_sorter.h>
#include <cpp-sort/sorters/selection_sorter.h>
#include <catch2/catch_test_macros.hpp>
#include <cxx14/cxx14.hpp>

TEST_CASE( "hybrid_adapter stability checks",
           "[hybrid_adapter][is_stable]" )
{
    SECTION( "simple sorters" )
    {
        using sorter = cppsort::hybrid_adapter<
            cppsort::selection_sorter,
            cppsort::rebind_iterator_category<
                cppsort::merge_sorter,
                cxx14::bidirectional_iterator_tag
            >,
            cppsort::pdq_sorter
        >;

        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::vector<int>&)>::value );
        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::vector<int>::iterator,
                                                    cxx14::vector<int>::iterator)>::value );

        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::list<int>&)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::list<int>::iterator,
                                                cxx14::list<int>::iterator)>::value );

        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::forward_list<int>&)>::value );
        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::forward_list<int>::iterator,
                                                    cxx14::forward_list<int>::iterator)>::value );
    }

    SECTION( "nested hybrid_adapter" )
    {
        using sorter = cppsort::hybrid_adapter<
            cppsort::selection_sorter,
            cppsort::hybrid_adapter<
                cppsort::rebind_iterator_category<
                    cppsort::merge_sorter,
                    cxx14::bidirectional_iterator_tag
                >
            >,
            cppsort::pdq_sorter
        >;

        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::vector<int>&)>::value );
        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::vector<int>::iterator,
                                                    cxx14::vector<int>::iterator)>::value );

        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::list<int>&)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::list<int>::iterator,
                                                cxx14::list<int>::iterator)>::value );

        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::forward_list<int>&)>::value );
        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::forward_list<int>::iterator,
                                                    cxx14::forward_list<int>::iterator)>::value );
    }

    SECTION( "with small_array_adapter" )
    {
        using sorter = cppsort::hybrid_adapter<
            cppsort::small_array_adapter<
                cppsort::sorting_network_sorter,
                std::make_index_sequence<14u>
            >,
            cppsort::merge_sorter
        >;

        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::vector<int>&)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::vector<int>::iterator,
                                                cxx14::vector<int>::iterator)>::value );

        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::list<int>&)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::list<int>::iterator,
                                                cxx14::list<int>::iterator)>::value );

        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::forward_list<int>&)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::forward_list<int>::iterator,
                                                cxx14::forward_list<int>::iterator)>::value );

        STATIC_CHECK( not cppsort::is_stable<sorter(cxx14::array<int, 5>&)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::array<int, 5>::iterator,
                                                cxx14::array<int, 5>::iterator)>::value );

        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::array<int, 16>&)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter(cxx14::array<int, 16>::iterator,
                                                cxx14::array<int, 16>::iterator)>::value );

        STATIC_CHECK( not cppsort::is_stable<sorter(int(&)[8])>::value );
        STATIC_CHECK( cppsort::is_stable<sorter(int(&)[20])>::value );
    }
}
