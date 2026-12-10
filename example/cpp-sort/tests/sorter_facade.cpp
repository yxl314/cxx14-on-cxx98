/*
 * Copyright (c) 2015-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <functional>
#include <type_traits>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorter_facade.h>
#include <cpp-sort/sorter_traits.h>
#include <cpp-sort/utility/functional.h>
#include <testing-tools/wrapper.h>
#include <cxx14/cxx14.hpp>

namespace
{
    struct comparison_sorter_impl
    {
        template<typename Iterator, typename Compare=cxx14::less<>>
        auto operator()(Iterator, Iterator, Compare={}) const
            -> bool
        {
            return true;
        }
    };

    struct projection_sorter_impl
    {
        template<typename Iterator, typename Projection=cppsort::utility::identity>
        auto operator()(Iterator, Iterator, Projection={}) const
            -> bool
        {
            return true;
        }
    };

    struct comparison_projection_sorter_impl
    {
        template<
            typename Iterator,
            typename Compare = cxx14::less<>,
            typename Projection = cppsort::utility::identity,
            typename = typename cxx14::enable_if<cppsort::is_projection_iterator_v<
                Projection, Iterator, Compare
            >>::type
        >
        auto operator()(Iterator, Iterator, Compare={}, Projection={}) const
            -> bool
        {
            return true;
        }
    };

    struct comparison_sorter:
        cppsort::sorter_facade<comparison_sorter_impl>
    {};

    struct projection_sorter:
        cppsort::sorter_facade<projection_sorter_impl>
    {};

    struct comparison_projection_sorter:
        cppsort::sorter_facade<comparison_projection_sorter_impl>
    {};
}

TEST_CASE( "sorter_facade miscellaneous checks",
           "[sorter_facade][comparison][projection]" )
{
    // Some checks to make sure that sorter_facade always
    // forwards the value correctly in the most common cases

    using wrapper = generic_wrapper<int>;

    // Collection to "sort"
    cxx14::vector<int> vec;
    cxx14::vector<wrapper> vec_wrap;

    SECTION( "with comparison only" )
    {
        CHECK( comparison_sorter{}(vec, cxx14::less<>{}) );
        CHECK( comparison_sorter{}(vec.begin(), vec.end(), cxx14::less<>{}) );

        CHECK( comparison_sorter{}(vec, cxx14::greater<>{}) );
        CHECK( comparison_sorter{}(vec.begin(), vec.end(), cxx14::greater<>{}) );
    }

    SECTION( "with projection only" )
    {
        CHECK( projection_sorter{}(vec, cppsort::utility::identity{}) );
        CHECK( projection_sorter{}(vec.begin(), vec.end(), cppsort::utility::identity{}) );

        CHECK( projection_sorter{}(vec_wrap, &wrapper::value) );
        CHECK( projection_sorter{}(vec_wrap.begin(), vec_wrap.end(), &wrapper::value) );
    }

    SECTION( "with both comparison and projection" )
    {
        CHECK( comparison_projection_sorter{}(vec, cxx14::less<>{}) );
        CHECK( comparison_projection_sorter{}(vec.begin(), vec.end(), cxx14::less<>{}) );

        CHECK( comparison_projection_sorter{}(vec, cxx14::greater<>{}) );
        CHECK( comparison_projection_sorter{}(vec.begin(), vec.end(), cxx14::greater<>{}) );

        CHECK( comparison_projection_sorter{}(vec, cppsort::utility::identity{}) );
        CHECK( comparison_projection_sorter{}(vec.begin(), vec.end(), cppsort::utility::identity{}) );

        CHECK( comparison_projection_sorter{}(vec_wrap, &wrapper::value) );
        CHECK( comparison_projection_sorter{}(vec_wrap.begin(), vec_wrap.end(), &wrapper::value) );

        CHECK( comparison_projection_sorter{}(vec, cxx14::greater<>{}, cppsort::utility::identity{}) );
        CHECK( comparison_projection_sorter{}(vec.begin(), vec.end(),
                                              cxx14::greater<>{}, cppsort::utility::identity{}) );

        CHECK( comparison_projection_sorter{}(vec_wrap, cxx14::greater<>{}, &wrapper::value) );
        CHECK( comparison_projection_sorter{}(vec_wrap.begin(), vec_wrap.end(),
                                              cxx14::greater<>{}, &wrapper::value) );
    }
}
