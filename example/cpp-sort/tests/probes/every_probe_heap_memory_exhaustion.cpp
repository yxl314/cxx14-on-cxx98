/*
 * Copyright (c) 2020-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <forward_list>
#include <iterator>
#include <list>
#include <vector>
#include <catch2/catch_template_test_macros.hpp>
#include <cpp-sort/probes.h>
#include <testing-tools/distributions.h>
#include <testing-tools/memory_exhaustion.h>
#include <cxx14/cxx14.hpp>

//
// Specific tests to check that a selection of probes still run fine
// even when there isn't any extra heap memory available
//
// These tests shouldn't be part of the main test suite executable
//

TEMPLATE_TEST_CASE( "heap exhaustion for random-access probes", "[probe][heap_exhaustion]",
                    decltype(cppsort::probe::dis),
                    decltype(cppsort::probe::mono),
                    decltype(cppsort::probe::osc),
                    decltype(cppsort::probe::runs) )
{
    cxx14::vector<int> collection; collection.reserve(491);
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 491, -125);

    cxx14::vector<int>::difference_type mop;
    using probe = TestType;
    {
        scoped_memory_exhaustion _;
        mop = probe{}(collection);
    }
    CHECK( mop >= 0 );
}

TEMPLATE_TEST_CASE( "heap exhaustion for bidirectional probes", "[probe][heap_exhaustion]",
                    decltype(cppsort::probe::dis),
                    decltype(cppsort::probe::mono),
                    decltype(cppsort::probe::osc),
                    decltype(cppsort::probe::runs) )
{
    cxx14::list<int> collection;
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 491, -125);

    cxx14::list<int>::difference_type mop;
    using probe = TestType;
    {
        scoped_memory_exhaustion _;
        mop = probe{}(collection);
    }
    CHECK( mop >= 0 );
}

TEMPLATE_TEST_CASE( "heap exhaustion for forward probes", "[probe][heap_exhaustion]",
                    decltype(cppsort::probe::dis),
                    decltype(cppsort::probe::mono),
                    decltype(cppsort::probe::osc),
                    decltype(cppsort::probe::runs) )
{
    cxx14::forward_list<int> collection;
    auto distribution = dist::shuffled{};
    distribution(cxx14::front_inserter(collection), 491, -125);

    cxx14::forward_list<int>::difference_type mop;
    using probe = TestType;
    {
        scoped_memory_exhaustion _;
        mop = probe{}(collection);
    }
    CHECK( mop >= 0 );
}
