/*
 * Copyright (c) 2021-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <deque>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <vector>
#include <catch2/catch_template_test_macros.hpp>
#include <cpp-sort/sorters.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEMPLATE_TEST_CASE( "random-access sorters with a projection returning an rvalue", "[sorters][projection]",
                    cppsort::adaptive_shivers_sorter,
                    cppsort::cartesian_tree_sorter,
                    cppsort::d_ary_heap_sorter<8>,
                    cppsort::drop_merge_sorter,
                    cppsort::grail_sorter<>,
                    cppsort::heap_sorter,
                    cppsort::insertion_sorter,
                    cppsort::mel_sorter,
                    cppsort::merge_insertion_sorter,
                    cppsort::merge_sorter,
                    cppsort::pdq_sorter,
                    cppsort::poplar_sorter,
                    cppsort::quick_merge_sorter,
                    cppsort::quick_sorter,
                    cppsort::selection_sorter,
                    cppsort::slab_sorter,
                    cppsort::ska_sorter,
                    cppsort::smooth_sorter,
                    cppsort::spin_sorter,
                    cppsort::splay_sorter,
                    cppsort::split_sorter,
                    cppsort::std_sorter,
                    cppsort::tim_sorter,
                    cppsort::verge_sorter,
                    cppsort::wiki_sorter<> )
{
    // This test is meant to check that sorters can correctly handle
    // projections that return an rvalue, we use std::negate<int> as
    // the projection for simplicity

    auto distribution = dist::shuffled{};

    SECTION( "cxx14::vector" )
    {
        cxx14::vector<int> collection;
        distribution(cxx14::back_inserter(collection), 50);

        TestType sorter;
        sorter(collection, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "cxx14::deque" )
    {
        cxx14::deque<int> collection;
        distribution(cxx14::back_inserter(collection), 50);

        TestType sorter;
        sorter(collection, std::negate<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }
}

TEMPLATE_TEST_CASE( "bidirectional sorters with a projection returning an rvalue", "[sorters][projection]",
                    cppsort::cartesian_tree_sorter,
                    cppsort::drop_merge_sorter,
                    cppsort::insertion_sorter,
                    cppsort::mel_sorter,
                    cppsort::merge_sorter,
                    cppsort::quick_merge_sorter,
                    cppsort::quick_sorter,
                    cppsort::selection_sorter,
                    cppsort::slab_sorter,
                    cppsort::splay_sorter,
                    cppsort::verge_sorter )
{
    cxx14::list<int> collection;
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 50);

    TestType sorter;
    sorter(collection, std::negate<>{});
    CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
}

TEMPLATE_TEST_CASE( "forward sorters with a projection returning an rvalue", "[sorters][projection]",
                    cppsort::cartesian_tree_sorter,
                    cppsort::mel_sorter,
                    cppsort::merge_sorter,
                    cppsort::quick_merge_sorter,
                    cppsort::quick_sorter,
                    cppsort::selection_sorter,
                    cppsort::splay_sorter )
{
    cxx14::forward_list<int> collection;
    auto distribution = dist::shuffled{};
    distribution(cxx14::front_inserter(collection), 50);

    TestType sorter;
    sorter(collection, std::negate<>{});
    CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
}
