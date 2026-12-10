/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <forward_list>
#include <functional>
#include <list>
#include <string>
#include <vector>
#include <catch2/catch_template_test_macros.hpp>
#include <cpp-sort/adapters/schwartz_adapter.h>
#include <cpp-sort/sorters.h>
#include <cpp-sort/utility/buffer.h>
#include <testing-tools/algorithm.h>
#include <testing-tools/distributions.h>
#include <testing-tools/random.h>
#include <testing-tools/wrapper.h>
#include <cxx14/cxx14.hpp>

// NOTE: this test used to use wrapper<double>, but it was later
//       switched to wrapper<float> because the former segfaults
//       with MinGW-w64 64 bits in Release mode
template<typename T=float>
using wrapper = generic_wrapper<T>;

TEMPLATE_TEST_CASE( "every random-access sorter with Schwartzian transform adapter", "[schwartz_adapter]",
                    cppsort::adaptive_shivers_sorter,
                    cppsort::cartesian_tree_sorter,
                    cppsort::d_ary_heap_sorter<9>,
                    cppsort::default_sorter,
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
                    cppsort::smooth_sorter,
                    cppsort::spin_sorter,
                    cppsort::splay_sorter,
                    cppsort::split_sorter,
                    cppsort::tim_sorter,
                    cppsort::verge_sorter,
                    cppsort::wiki_sorter<cppsort::utility::fixed_buffer<0>> )
{
    cxx14::vector<wrapper<>> collection;
    auto distribution = dist::shuffled{};
    distribution.call<float>(cxx14::back_inserter(collection), 412, -125);

    cppsort::schwartz_adapter<TestType> sorter;
    sorter(collection, &wrapper<>::value);
    CHECK( helpers::is_sorted(collection.begin(), collection.end(),
                              cxx14::less<>{}, &wrapper<>::value) );
}

TEMPLATE_TEST_CASE( "every bidirectional sorter with Schwartzian transform adapter", "[schwartz_adapter]",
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
    cxx14::list<wrapper<>> collection;
    auto distribution = dist::shuffled{};
    distribution.call<float>(cxx14::back_inserter(collection), 412, -125);

    cppsort::schwartz_adapter<TestType> sorter;
    sorter(collection, &wrapper<>::value);
    CHECK( helpers::is_sorted(collection.begin(), collection.end(),
                              cxx14::less<>{}, &wrapper<>::value) );
}

TEMPLATE_TEST_CASE( "every forward sorter with Schwartzian transform adapter", "[schwartz_adapter]",
                    cppsort::cartesian_tree_sorter,
                    cppsort::mel_sorter,
                    cppsort::merge_sorter,
                    cppsort::quick_merge_sorter,
                    cppsort::quick_sorter,
                    cppsort::selection_sorter,
                    cppsort::splay_sorter )
{
    cxx14::forward_list<wrapper<>> collection;
    auto distribution = dist::shuffled{};
    distribution.call<float>(cxx14::front_inserter(collection), 412, -125);

    cppsort::schwartz_adapter<TestType> sorter;
    sorter(collection, &wrapper<>::value);
    CHECK( helpers::is_sorted(collection.begin(), collection.end(),
                              cxx14::less<>{}, &wrapper<>::value) );
}

TEST_CASE( "type-specific sorters with Schwartzian transform adapter", "[schwartz_adapter]" )
{
    auto distribution = dist::shuffled{};

    cxx14::vector<wrapper<>> collection(412);
    distribution.call<float>(cxx14::back_inserter(collection), 412, -125);

    cxx14::vector<wrapper<int>> collection2(412);
    distribution(cxx14::back_inserter(collection2), 412, -125);

    cxx14::vector<wrapper<std::string>> collection3;
    for (int i = -125 ; i < 287 ; ++i) {
        collection3.emplace_back(std::to_string(i));
    }
    std::shuffle(collection3.begin(), collection3.end(), hasard::engine());

    SECTION( "ska_sorter" )
    {
        cppsort::schwartz_adapter<cppsort::ska_sorter> sorter;

        sorter(collection, &wrapper<>::value);
        CHECK( helpers::is_sorted(collection.begin(), collection.end(),
                                  cxx14::less<>{}, &wrapper<>::value) );

        sorter(collection2, &wrapper<int>::value);
        CHECK( helpers::is_sorted(collection2.begin(), collection2.end(),
                                  cxx14::less<>{}, &wrapper<int>::value) );

        sorter(collection3, &wrapper<std::string>::value);
        CHECK( helpers::is_sorted(collection3.begin(), collection3.end(),
                                  cxx14::less<>{}, &wrapper<std::string>::value) );
    }

    SECTION( "spread_sorter" )
    {
        cppsort::schwartz_adapter<cppsort::spread_sorter> sorter;

        sorter(collection, &wrapper<>::value);
        CHECK( helpers::is_sorted(collection.begin(), collection.end(),
                                  cxx14::less<>{}, &wrapper<>::value) );

        sorter(collection2, &wrapper<int>::value);
        CHECK( helpers::is_sorted(collection2.begin(), collection2.end(),
                                  cxx14::less<>{}, &wrapper<int>::value) );

        sorter(collection3, &wrapper<std::string>::value);
        CHECK( helpers::is_sorted(collection3.begin(), collection3.end(),
                                  cxx14::less<>{}, &wrapper<std::string>::value) );

        std::shuffle(collection3.begin(), collection3.end(), hasard::engine());
        sorter(collection3, cxx14::greater<>{}, &wrapper<std::string>::value);
        CHECK( helpers::is_sorted(collection3.begin(), collection3.end(),
                                  cxx14::greater<>{}, &wrapper<std::string>::value) );
    }
}
