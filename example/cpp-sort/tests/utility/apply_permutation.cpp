/*
 * Copyright (c) 2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <testing-tools/cxx14_init.h>
#include <cstddef>
#include <iterator>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/poplar_sorter.h>
#include <cpp-sort/utility/apply_permutation.h>
#include <cpp-sort/utility/sorted_indices.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "apply_permutation test", "[utility][apply_permutation]" )
{
    SECTION( "simple case" )
    {
        auto vec = cppsort_test::make<cxx14::vector<int>>({ 6, 4, 2, 1, 8, 7, 0, 9, 5, 3 });
        auto indices = cppsort_test::make<cxx14::vector<std::ptrdiff_t>>({ 6, 3, 2, 9, 1, 8, 0, 5, 4, 7 });
        cppsort::utility::apply_permutation(vec, indices);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "empty collection" )
    {
        auto vec = cppsort_test::make<cxx14::vector<int>>({});
        auto indices = cppsort_test::make<cxx14::vector<std::ptrdiff_t>>({});
        cppsort::utility::apply_permutation(vec, indices);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "ascending" )
    {
        cxx14::vector<int> vec;
        auto distribution = dist::ascending{};
        distribution(cxx14::back_inserter(vec), 10);
        auto indices = cppsort_test::make<cxx14::vector<std::ptrdiff_t>>({ 0, 1, 2, 3, 4, 5, 6, 7, 8, 9 });
        cppsort::utility::apply_permutation(vec, indices);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "descending" )
    {
        cxx14::vector<int> vec;
        auto distribution = dist::descending{};
        distribution(cxx14::back_inserter(vec), 10);
        auto indices = cppsort_test::make<cxx14::vector<std::ptrdiff_t>>({ 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 });
        cppsort::utility::apply_permutation(vec, indices);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "big collection" )
    {
        cxx14::vector<int> vec;
        auto distribution = dist::shuffled{};
        distribution(cxx14::back_inserter(vec), 1'000);
        auto get_sorted_indices_for = cppsort::utility::sorted_indices<cppsort::poplar_sorter>{};
        cxx14::vector<std::ptrdiff_t> indices = get_sorted_indices_for(vec);
        cppsort::utility::apply_permutation(vec, indices);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }
}
