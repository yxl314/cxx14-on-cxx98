/*
 * Copyright (c) 2015-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <array>
#include <cstddef>
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/adapters/hybrid_adapter.h>
#include <cpp-sort/adapters/small_array_adapter.h>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include <testing-tools/wrapper.h>
#include <cxx14/cxx14.hpp>

namespace
{
    enum struct sorter_type
    {
        regular,
        fixed_with_domain,
        fixed_without_domain
    };

    template<std::size_t N>
    struct fixed_sorter_impl
    {
        template<
            typename RandomAccessIterator,
            typename Compare = cxx14::less<>
        >
        auto operator()(RandomAccessIterator, RandomAccessIterator, Compare={}) const
            -> sorter_type
        {
            return sorter_type::fixed_without_domain;
        }
    };

    template<std::size_t N>
    struct fixed_sorter_with_domain_impl
    {
        template<
            typename RandomAccessIterator,
            typename Compare = cxx14::less<>,
            typename Projection = cppsort::utility::identity,
            typename = typename cxx14::enable_if<cppsort::is_projection_iterator_v<
                Projection, RandomAccessIterator, Compare
            >>::type
        >
        auto operator()(RandomAccessIterator, RandomAccessIterator,
                        Compare={}, Projection={}) const
            -> sorter_type
        {
            return sorter_type::fixed_with_domain;
        }
    };

    struct regular_sorter_impl
    {
        template<
            typename RandomAccessIterator,
            typename Compare = cxx14::less<>,
            typename Projection = cppsort::utility::identity,
            typename = typename cxx14::enable_if<cppsort::is_projection_iterator_v<
                Projection, RandomAccessIterator, Compare
            >>::type
        >
        auto operator()(RandomAccessIterator, RandomAccessIterator,
                        Compare={}, Projection={}) const
            -> sorter_type
        {
            return sorter_type::regular;
        }

        using iterator_category = cxx14::random_access_iterator_tag;
    };

    template<std::size_t N>
    struct fixed_sorter:
        cppsort::sorter_facade<fixed_sorter_impl<N>>
    {};

    template<std::size_t N>
    struct fixed_sorter_with_domain:
        cppsort::sorter_facade<fixed_sorter_with_domain_impl<N>>
    {};

    struct regular_sorter:
        cppsort::sorter_facade<regular_sorter_impl>
    {};
}

namespace cppsort
{
    template<>
    struct fixed_sorter_traits<fixed_sorter>
    {
        using iterator_category = cxx14::random_access_iterator_tag;
    };

    template<>
    struct fixed_sorter_traits<fixed_sorter_with_domain>
    {
        using domain = std::make_index_sequence<9>;
        using iterator_category = cxx14::random_access_iterator_tag;
    };
}

TEST_CASE( "small array adapter",
           "[small_array_adapter][hybrid_adapter]" )
{
    cxx14::array<int, 6u> array;
    cxx14::array<int, 25u> big_array;

    SECTION( "without explicit indices not domain" )
    {
        cppsort::small_array_adapter<fixed_sorter> sorter;

        auto res1 = sorter(array);
        CHECK( res1 == sorter_type::fixed_without_domain );
        auto res2 = sorter(big_array);
        CHECK( res2 == sorter_type::fixed_without_domain );
    }

    SECTION( "with domain without explicit indices" )
    {
        cppsort::small_array_adapter<fixed_sorter_with_domain> sorter;

        auto res = sorter(array);
        CHECK( res == sorter_type::fixed_with_domain );
    }

    SECTION( "with explicit indices" )
    {
        cppsort::small_array_adapter<
            fixed_sorter,
            std::make_index_sequence<14u>
        > sorter;

        auto res = sorter(array);
        CHECK( res == sorter_type::fixed_without_domain );
    }

    SECTION( "with indices in hybrid_adapter" )
    {
        cppsort::hybrid_adapter<
            cppsort::small_array_adapter<
                fixed_sorter,
                std::make_index_sequence<14u>
            >,
            regular_sorter
        > sorter;

        auto res1 = sorter(array);
        CHECK( res1 == sorter_type::fixed_without_domain );
        auto res2 = sorter(big_array);
        CHECK( res2 == sorter_type::regular );
    }

    SECTION( "with domain in hybrid_adapter" )
    {
        cppsort::hybrid_adapter<
            cppsort::small_array_adapter<fixed_sorter_with_domain>,
            regular_sorter
        > sorter;

        auto res1 = sorter(array);
        CHECK( res1 == sorter_type::fixed_with_domain );
        auto res2 = sorter(big_array);
        CHECK( res2 == sorter_type::regular );
    }

    SECTION( "with domain and projections" )
    {
        using wrapper = generic_wrapper<int>;
        cxx14::array<wrapper, 7> collection;

        cppsort::small_array_adapter<
            fixed_sorter_with_domain
        > sorter;

        auto res1 = sorter(collection, cxx14::greater<>{}, &wrapper::value);
        CHECK( res1 == sorter_type::fixed_with_domain );
        auto res2 = sorter(collection, &wrapper::value);
        CHECK( res2 == sorter_type::fixed_with_domain );
    }
}
