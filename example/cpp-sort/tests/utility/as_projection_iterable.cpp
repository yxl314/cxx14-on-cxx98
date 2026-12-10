/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <functional>
#include <iterator>
#include <type_traits>
#include <utility>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/sorters/selection_sorter.h>
#include <cpp-sort/utility/functional.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

namespace
{
    struct tricky_function
    {
        template<typename T, typename U>
        auto operator()(T&& lhs, U&& rhs)
            noexcept(noexcept(static_cast<T&&>(lhs) > static_cast<U&&>(rhs)))
            -> decltype(static_cast<T&&>(lhs) > static_cast<U&&>(rhs))
        {
            // Compare values in reverse order
            return static_cast<T&&>(lhs) > static_cast<U&&>(rhs);
        }

        template<typename T>
        auto operator()(T&& value) const noexcept
            -> decltype(static_cast<T&&>(value))
        {
            return static_cast<T&&>(value);
        }
    };

    enum struct call
    {
        iterator,
        iterable
    };

    struct comparison_sorter_impl
    {
        template<
            typename Iterator,
            typename Compare = cxx14::less<>,
            typename = typename cxx14::enable_if<cppsort::is_projection_iterator_v<
                cppsort::utility::identity, Iterator, Compare
            >>::type
        >
        auto operator()(Iterator first, Iterator last, Compare compare={}) const
            -> call
        {
            cppsort::selection_sort(first, last, compare);
            return call::iterator;
        }

        template<
            typename Iterable,
            typename Compare = cxx14::less<>,
            typename = typename cxx14::enable_if<cppsort::is_projection_v<
                cppsort::utility::identity, Iterable, Compare
            >>::type
        >
        auto operator()(Iterable& iterable, Compare compare={}) const
            -> call
        {
            cppsort::selection_sort(iterable, compare);
            return call::iterable;
        }
    };

    struct projection_sorter_impl
    {
        template<
            typename Iterator,
            typename Projection=cppsort::utility::identity,
            typename = typename cxx14::enable_if<cppsort::is_projection_iterator_v<
                Projection, Iterator
            >>::type
        >
        auto operator()(Iterator first, Iterator last, Projection projection={}) const
            -> call
        {
            // Use as_projection to make an actual projection-only sorter
            cppsort::selection_sort(first, last, cppsort::utility::as_projection(projection));
            return call::iterator;
        }

        template<
            typename Iterable,
            typename Projection=cppsort::utility::identity,
            typename = typename cxx14::enable_if<cppsort::is_projection_v<
                Projection, Iterable
            >>::type
        >
        auto operator()(Iterable& iterable, Projection projection={}) const
            -> call
        {
            // Use as_projection to make an actual projection-only sorter
            cppsort::selection_sort(iterable, cppsort::utility::as_projection(projection));
            return call::iterable;
        }
    };

    struct comparison_sorter:
        cppsort::sorter_facade<comparison_sorter_impl>
    {};

    struct projection_sorter:
        cppsort::sorter_facade<projection_sorter_impl>
    {};
}

TEST_CASE( "sorter_facade with sorters overloaded for iterables and mixed comparison/projection",
           "[sorter_facade][comparison][projection][as_projection]" )
{
    // Test the intersection between mixed comparison/projection functions,
    // as_projection, as_comparison and some additional sorter_facade
    // overloads

    cxx14::vector<int> collection;
    auto distribution = dist::shuffled{};
    distribution(cxx14::back_inserter(collection), 100);
    auto vec = collection;

    tricky_function func;
    comparison_sorter comp_sort;
    projection_sorter proj_sort;

    SECTION( "comparison_sorter" )
    {
        auto res1 = comp_sort(vec, func);
        CHECK( res1 == call::iterable );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );

        vec = collection;
        auto res2 = comp_sort(vec.begin(), vec.end(), func);
        CHECK( res2 == call::iterator );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );

        vec = collection;
        auto res3 = comp_sort(vec, cppsort::utility::as_comparison(func));
        CHECK( res3 == call::iterable );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );

        vec = collection;
        auto res4 = comp_sort(vec.begin(), vec.end(), cppsort::utility::as_comparison(func));
        CHECK( res4 == call::iterator );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );

        vec = collection;
        auto res5 = comp_sort(vec, cppsort::utility::as_projection(func));
        CHECK( res5 == call::iterable );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        vec = collection;
        auto res6 = comp_sort(vec.begin(), vec.end(), cppsort::utility::as_projection(func));
        CHECK( res6 == call::iterator );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        vec = collection;
        auto res7 = comp_sort(vec, func, cppsort::utility::as_projection(func));
        CHECK( res7 == call::iterable );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );

        vec = collection;
        auto res8 = comp_sort(vec.begin(), vec.end(), func,
                              cppsort::utility::as_projection(func));
        CHECK( res8 == call::iterator );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );

        vec = collection;
        auto res9 = comp_sort(vec, cppsort::utility::as_comparison(func),
                              cppsort::utility::as_projection(func));
        CHECK( res9 == call::iterable );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );

        vec = collection;
        auto res10 = comp_sort(vec.begin(), vec.end(),
                               cppsort::utility::as_comparison(func),
                               cppsort::utility::as_projection(func));
        CHECK( res10 == call::iterator );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "projection_sorter" )
    {
        auto res1 = proj_sort(vec, cppsort::utility::as_projection(func));
        CHECK( res1 == call::iterable );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        vec = collection;
        auto res2 = proj_sort(vec.begin(), vec.end(), cppsort::utility::as_projection(func));
        CHECK( res2 == call::iterator );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        vec = collection;
        auto res3 = proj_sort(vec, func);
        CHECK( res3 == call::iterable );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        vec = collection;
        auto res4 = proj_sort(vec.begin(), vec.end(), func);
        CHECK( res4 == call::iterator );
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }
}
