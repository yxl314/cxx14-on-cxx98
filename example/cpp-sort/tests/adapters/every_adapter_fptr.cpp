/*
 * Copyright (c) 2018-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/adapters.h>
#include <cpp-sort/fixed_sorters.h>
#include <cpp-sort/sorters/merge_sorter.h>
#include <cpp-sort/sorters/poplar_sorter.h>
#include <cpp-sort/sorters/selection_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "function pointer test for every adapter",
           "[adapters][function_pointer]" )
{
    auto distribution = dist::shuffled{};

    // Collections to sort
    cxx14::vector<short int> collection; collection.reserve(65);
    distribution(cxx14::back_inserter(collection), 65, 0);
    cxx14::list<short int> li;
    distribution(cxx14::back_inserter(li), 65, 0);
    cxx14::forward_list<short int> fli;
    distribution(cxx14::front_inserter(fli), 65, 0);

    SECTION( "container_aware_adapter" )
    {
        using sorter = cppsort::container_aware_adapter<
            cppsort::selection_sorter
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};
        constexpr void(*sort_it2)(cxx14::list<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        sort_it2(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "counting_adapter" )
    {
        using sorter = cppsort::counting_adapter<
            cppsort::selection_sorter
        >;
        constexpr std::size_t(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};

        std::size_t res = sort_it(collection, cxx14::greater<>{});
        CHECK( res == 2080 );
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "hybrid_adapter" )
    {
        using sorter = cppsort::hybrid_adapter<
            cppsort::merge_sorter,
            cppsort::poplar_sorter
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "indirect_adapter" )
    {
        using sorter = cppsort::indirect_adapter<
            cppsort::poplar_sorter
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "out_of_place_adapter" )
    {
        using sorter = cppsort::out_of_place_adapter<
            cppsort::poplar_sorter
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};
        constexpr void(*sort_it2)(cxx14::list<short int>&, cxx14::greater<>) = sorter{};
        constexpr void(*sort_it3)(cxx14::forward_list<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        sort_it2(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );

        sort_it3(fli, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(fli.begin(), fli.end(), cxx14::greater<>{}) );
    }

    SECTION( "schwartz_adapter" )
    {
        using sorter = cppsort::schwartz_adapter<
            cppsort::poplar_sorter
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "schwartz_adapter<small_array_adapter>" )
    {
        using sorter = cppsort::schwartz_adapter<
            cppsort::small_array_adapter<cppsort::low_comparisons_sorter>
        >;
        constexpr void(*sort_it)(cxx14::array<short int, 6>&, cxx14::greater<>) = sorter{};

        cxx14::array<short int, 6> arr = {{ 4, 3, 2, 5, 6, 1 }};
        sort_it(arr, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(arr.begin(), arr.end(), cxx14::greater<>{}) );
    }

    SECTION( "self_sort_adapter" )
    {
        using sorter = cppsort::self_sort_adapter<
            cppsort::poplar_sorter
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};
        constexpr void(*sort_it2)(cxx14::list<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        sort_it2(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "stable_adapter<self_sort_adapter>" )
    {
        using sorter = cppsort::stable_adapter<
            cppsort::self_sort_adapter<cppsort::poplar_sorter>
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};
        constexpr void(*sort_it2)(cxx14::list<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        sort_it2(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "small_array_adapter" )
    {
        using namespace cppsort;

        using sorter2 = small_array_adapter<low_moves_sorter>;
        using sorter1 = small_array_adapter<low_comparisons_sorter>;
        using sorter3 = small_array_adapter<sorting_network_sorter>;
        constexpr void(*sort_it1)(cxx14::array<short int, 6>&, cxx14::greater<>) = sorter2{};
        constexpr void(*sort_it2)(cxx14::array<short int, 6>&, cxx14::greater<>) = sorter1{};
        constexpr void(*sort_it3)(cxx14::array<short int, 6>&, cxx14::greater<>) = sorter3{};

        cxx14::array<short int, 6> arr = {{ 4, 3, 2, 5, 6, 1 }};

        auto to_sort = arr;
        sort_it1(to_sort, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(to_sort.begin(), to_sort.end(), cxx14::greater<>{}) );

        to_sort = arr;
        sort_it2(to_sort, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(to_sort.begin(), to_sort.end(), cxx14::greater<>{}) );

        to_sort = arr;
        sort_it3(to_sort, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(to_sort.begin(), to_sort.end(), cxx14::greater<>{}) );
    }

    SECTION( "stable_adapter" )
    {
        using sorter = cppsort::stable_adapter<
            cppsort::poplar_sorter
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "verge_adapter" )
    {
        using sorter = cppsort::verge_adapter<
            cppsort::poplar_sorter
        >;
        constexpr void(*sort_it)(cxx14::vector<short int>&, cxx14::greater<>) = sorter{};

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }
}
