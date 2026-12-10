/*
 * Copyright (c) 2020-2025 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <iterator>
#include <vector>
#include <catch2/catch_template_test_macros.hpp>
#include <cpp-sort/probes.h>
#include <testing-tools/distributions.h>
#include <testing-tools/functional_checks.h>
#include <cxx14/cxx14.hpp>

TEMPLATE_TEST_CASE( "every probe with comparison function altered by move", "[probe]",
                    decltype(cppsort::probe::block),
                    decltype(cppsort::probe::dis),
                    decltype(cppsort::probe::enc),
                    decltype(cppsort::probe::exc),
                    decltype(cppsort::probe::ham),
                    decltype(cppsort::probe::inv),
                    decltype(cppsort::probe::max),
                    decltype(cppsort::probe::mono),
                    decltype(cppsort::probe::osc),
                    decltype(cppsort::probe::rem),
                    decltype(cppsort::probe::runs),
                    decltype(cppsort::probe::spear),
                    decltype(cppsort::probe::sus) )
{
    cxx14::vector<int> collection; collection.reserve(491);
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 491, -125);

    using probe = TestType;
    auto mop = probe{}(collection, move_check_compare{});
    CHECK( mop >= 0 );
}

TEMPLATE_TEST_CASE( "every probe with projection function altered by move", "[probe]",
                    decltype(cppsort::probe::block),
                    decltype(cppsort::probe::dis),
                    decltype(cppsort::probe::enc),
                    decltype(cppsort::probe::exc),
                    decltype(cppsort::probe::ham),
                    decltype(cppsort::probe::inv),
                    decltype(cppsort::probe::max),
                    decltype(cppsort::probe::mono),
                    decltype(cppsort::probe::osc),
                    decltype(cppsort::probe::rem),
                    decltype(cppsort::probe::runs),
                    decltype(cppsort::probe::spear),
                    decltype(cppsort::probe::sus) )
{
    cxx14::vector<int> collection; collection.reserve(491);
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 491, -125);

    using probe = TestType;
    auto mop = probe{}(collection, move_check_projection{});
    CHECK( mop >= 0 );
}
