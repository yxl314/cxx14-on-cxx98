/*
 * Copyright (c) 2019-2024 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <forward_list>
#include <functional>
#include <iterator>
#include <list>
#include <type_traits>
#include <utility>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/adapters.h>
#include <cpp-sort/sorters/quick_merge_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

namespace
{
    template<typename IteratorCategory>
    struct stateful_sorter_impl
    {
        int dummy = 0;

        stateful_sorter_impl() = default;

        explicit constexpr stateful_sorter_impl(int a):
            dummy(a)
        {}

        template<
            typename Iterator,
            typename Compare = cxx14::less<>,
            typename = typename cxx14::enable_if<
                not cppsort::is_projection_iterator_v<Compare, Iterator>
            >::type
        >
        auto operator()(Iterator first, Iterator last, Compare compare={}) const
            -> int
        {
            cppsort::quick_merge_sort(static_cast<typename std::remove_reference<decltype((first))>::type&&>(first), static_cast<typename std::remove_reference<decltype((last))>::type&&>(last), static_cast<typename std::remove_reference<decltype((compare))>::type&&>(compare));
            if (std::is_same<IteratorCategory, cxx14::forward_iterator_tag>::value) {
                return 1;
            }
            if (std::is_same<IteratorCategory, cxx14::bidirectional_iterator_tag>::value) {
                return 2;
            }
            return 3;
        }

        using iterator_category = IteratorCategory;
        using is_always_stable = cxx14::false_type;
    };

    template<typename IteratorCategory=cxx14::forward_iterator_tag>
    struct stateful_sorter:
        cppsort::sorter_facade<stateful_sorter_impl<IteratorCategory>>
    {
        stateful_sorter() = default;
        stateful_sorter(int a):
            cppsort::sorter_facade<stateful_sorter_impl<IteratorCategory>>(a)
        {}
    };
}

TEST_CASE( "test stateful sorters with every adapter",
           "[adapters][adapter_storage]" )
{
    auto distribution = dist::shuffled{};

    // Collections to sort
    cxx14::vector<short int> collection; collection.reserve(15);
    distribution(cxx14::back_inserter(collection), 15, 0);
    cxx14::list<short int> li;
    distribution(cxx14::back_inserter(li), 15, 0);
    cxx14::forward_list<short int> fli;
    distribution(cxx14::front_inserter(fli), 15, 0);

    SECTION( "container_aware_adapter" )
    {
        stateful_sorter<> sorter(42);
        cppsort::container_aware_adapter<stateful_sorter<>> sort_it(sorter);

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        sort_it(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "counting_adapter" )
    {
        stateful_sorter<> sorter(42);
        cppsort::counting_adapter<stateful_sorter<>> sort_it(sorter);

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "hybrid_adapter" )
    {
        stateful_sorter<cxx14::forward_iterator_tag> sorter1(41);
        stateful_sorter<cxx14::bidirectional_iterator_tag> sorter2(42);
        stateful_sorter<cxx14::random_access_iterator_tag> sorter3(43);
        cppsort::hybrid_adapter<
            stateful_sorter<cxx14::forward_iterator_tag>,
            stateful_sorter<cxx14::bidirectional_iterator_tag>,
            stateful_sorter<cxx14::random_access_iterator_tag>
        > sort_it(sorter1, sorter2, sorter3);

        int res1 = sort_it(fli, cxx14::greater<>{});
        CHECK( res1 == 1 );
        CHECK( cxx14::is_sorted(fli.begin(), fli.end(), cxx14::greater<>{}) );

        int res2 = sort_it(li, cxx14::greater<>{});
        CHECK( res2 == 2 );
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );

        int res3 = sort_it(collection, cxx14::greater<>{});
        CHECK( res3 == 3 );
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "indirect_adapter" )
    {
        stateful_sorter<> sorter(42);
        cppsort::indirect_adapter<stateful_sorter<>> sort_it(sorter);

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "out_of_place_adapter" )
    {
        stateful_sorter<> sorter(42);
        cppsort::out_of_place_adapter<stateful_sorter<>> sort_it(sorter);

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        sort_it(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );

        sort_it(fli, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(fli.begin(), fli.end(), cxx14::greater<>{}) );
    }

    SECTION( "schwartz_adapter" )
    {
        stateful_sorter<> sorter(42);
        cppsort::schwartz_adapter<stateful_sorter<>> sort_it(sorter);

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "self_sort_adapter" )
    {
        stateful_sorter<> sorter(42);
        cppsort::self_sort_adapter<stateful_sorter<>> sort_it(sorter);

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        sort_it(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "stable_adapter<self_sort_adapter>" )
    {
        stateful_sorter<> sorter(42);
        auto sort_it = cppsort::stable_adapter<
            cppsort::self_sort_adapter<stateful_sorter<>>
        >(cppsort::self_sort_adapter<stateful_sorter<>>(sorter));

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );

        sort_it(li, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(li.begin(), li.end(), cxx14::greater<>{}) );
    }

    SECTION( "stable_adapter" )
    {
        stateful_sorter<> sorter(42);
        cppsort::stable_adapter<stateful_sorter<>> sort_it(sorter);

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }

    SECTION( "verge_adapter" )
    {
        stateful_sorter<> sorter(42);
        cppsort::verge_adapter<stateful_sorter<>> sort_it(sorter);

        sort_it(collection, cxx14::greater<>{});
        CHECK( cxx14::is_sorted(collection.begin(), collection.end(), cxx14::greater<>{}) );
    }
}
