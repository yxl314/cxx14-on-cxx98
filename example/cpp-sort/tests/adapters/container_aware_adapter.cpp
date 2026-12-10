/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <functional>
#include <list>
#include <type_traits>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/adapters/container_aware_adapter.h>
#include <cpp-sort/sorters/merge_sorter.h>
#include <testing-tools/algorithm.h>
#include <cxx14/cxx14.hpp>

namespace foobar
{
    template<typename T>
    struct cool_list:
        cxx14::list<T>
    {
        using cxx14::list<T>::list;
    };

    template<
        typename T,
        typename Compare,
        typename = typename cxx14::enable_if<
            not cppsort::is_projection<Compare, T>::value
        >::type
    >
    auto sort(cppsort::merge_sorter, cool_list<T>&, Compare)
        -> bool
    {
        return true;
    }
}

TEST_CASE( "basic tests with container_aware_adapter",
           "[container_aware_adapter]" )
{
    using sorter_t = cppsort::container_aware_adapter<
        cppsort::merge_sorter
    >;
    sorter_t sorter;

    // Cool list to "sort"
    foobar::cool_list<int> collection;

    SECTION( "with comparison" )
    {
        CHECK( sorter(collection, cxx14::greater<>{}) );
        STATIC_CHECK( not cppsort::is_stable<sorter_t(foobar::cool_list<int>&, cxx14::greater<>)>::value );
    }

    SECTION( "with projection" )
    {
        CHECK( sorter(collection, std::negate<>{}) );
        STATIC_CHECK( not cppsort::is_stable<sorter_t(foobar::cool_list<int>&, std::negate<>)>::value );
    }

    SECTION( "with automagic comparison-projection" )
    {
        CHECK( sorter(collection, cxx14::greater<>{}, std::negate<>{}) );
        STATIC_CHECK( not cppsort::is_stable<sorter_t(foobar::cool_list<int>&,
                                                      cxx14::greater<>, std::negate<>)>::value );
    }

    SECTION( "more about stability" )
    {
        STATIC_CHECK( cppsort::is_stable<sorter_t(cxx14::list<int>&)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter_t(cxx14::list<int>::iterator, cxx14::list<int>::iterator)>::value );
        STATIC_CHECK( cppsort::is_stable<sorter_t(foobar::cool_list<int>::iterator,
                                                  foobar::cool_list<int>::iterator)>::value );
    }
}
