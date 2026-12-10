/*
 * Copyright (c) 2016-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <utility>
#include <testing-tools/cxx14_init.h>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/utility/iter_move.h>
#include <cxx14/cxx14.hpp>

namespace
{
    namespace adl_swap
    {
        struct foo
        {
            bool swap_flag = false;
            bool iter_swap_flag = false;
            bool iter_move_flag = false;
        };

        auto swap(foo& lhs, foo&)
            -> void
        {
            lhs.swap_flag = true;
        }
    }

    namespace adl_iter_move
    {
        template<typename Iterator>
        struct iterator
        {
            Iterator base;

            // Port adaptation: cxx14::iterator_traits requires nested typedefs.
            using iterator_category = cxx14::input_iterator_tag;
            using value_type = typename cxx14::remove_reference<decltype(*base)>::type;
            using difference_type = std::ptrdiff_t;
            using pointer = value_type*;
            using reference = decltype(*base);

            auto operator*()
                -> decltype(*base)
            {
                return *base;
            }
        };

        template<typename Iterator>
        auto iter_move(iterator<Iterator> it)
            -> decltype(static_cast<typename std::remove_reference<decltype((*it.base))>::type&&>(*it.base))
        {
            it.base->iter_move_flag = true;
            return static_cast<typename std::remove_reference<decltype((*it.base))>::type&&>(*it.base);
        }
    }

    namespace adl_iter_swap
    {
        template<typename Iterator>
        struct iterator
        {
            Iterator base;

            // Port adaptation: cxx14::iterator_traits requires nested typedefs.
            using iterator_category = cxx14::input_iterator_tag;
            using value_type = typename cxx14::remove_reference<decltype(*base)>::type;
            using difference_type = std::ptrdiff_t;
            using pointer = value_type*;
            using reference = decltype(*base);

            auto operator*()
                -> decltype(*base)
            {
                return *base;
            }
        };

        template<typename Iterator>
        auto iter_swap(iterator<Iterator> it, iterator<Iterator>)
            -> void
        {
            it.base->iter_swap_flag = true;
        }
    }

    namespace adl_iter_swap_and_move
    {
        template<typename Iterator>
        struct iterator
        {
            Iterator base;

            // Port adaptation: cxx14::iterator_traits requires nested typedefs.
            using iterator_category = cxx14::input_iterator_tag;
            using value_type = typename cxx14::remove_reference<decltype(*base)>::type;
            using difference_type = std::ptrdiff_t;
            using pointer = value_type*;
            using reference = decltype(*base);

            auto operator*()
                -> decltype(*base)
            {
                return *base;
            }
        };

        template<typename Iterator>
        auto iter_move(iterator<Iterator> it)
            -> decltype(static_cast<typename std::remove_reference<decltype((*it.base))>::type&&>(*it.base))
        {
            it.base->iter_move_flag = true;
            return static_cast<typename std::remove_reference<decltype((*it.base))>::type&&>(*it.base);
        }

        template<typename Iterator>
        auto iter_swap(iterator<Iterator> it, iterator<Iterator>)
            -> void
        {
            it.base->iter_swap_flag = true;
        }
    }
}

TEST_CASE( "ADL tests for swap and iter_swap",
           "[utility][iter_move][iter_swap]" )
{
    SECTION( "custom swap is found" )
    {
        auto vec = cppsort_test::make<cxx14::vector<adl_swap::foo>>({ {}, {} });

        using cppsort::utility::iter_swap;
        iter_swap(vec.data(), vec.data() + 1);
        CHECK( vec.front().swap_flag );
        CHECK( not vec.front().iter_swap_flag );
        CHECK( not vec.front().iter_move_flag );
    }

    SECTION( "custom iter_swap is found" )
    {
        auto vec = cppsort_test::make<cxx14::vector<adl_swap::foo>>({ {}, {} });

        using cppsort::utility::iter_swap;
        iter_swap(
            adl_iter_swap::iterator<adl_swap::foo*>{vec.data()},
            adl_iter_swap::iterator<adl_swap::foo*>{vec.data() + 1}
        );
        CHECK( not vec.front().swap_flag );
        CHECK( vec.front().iter_swap_flag );
        CHECK( not vec.front().iter_move_flag );
    }

    SECTION( "custom iter_move is found" )
    {
        auto vec = cppsort_test::make<cxx14::vector<adl_swap::foo>>({ {}, {} });

        using cppsort::utility::iter_swap;
        iter_swap(
            adl_iter_move::iterator<adl_swap::foo*>{vec.data()},
            adl_iter_move::iterator<adl_swap::foo*>{vec.data() + 1}
        );
        CHECK( not vec.front().swap_flag );
        CHECK( not vec.front().iter_swap_flag );
        CHECK( vec.front().iter_move_flag );
    }

    SECTION( "custom iter_swap is found even when iter_move is there" )
    {
        auto vec = cppsort_test::make<cxx14::vector<adl_swap::foo>>({ {}, {} });

        using cppsort::utility::iter_swap;
        iter_swap(
            adl_iter_swap_and_move::iterator<adl_swap::foo*>{vec.data()},
            adl_iter_swap_and_move::iterator<adl_swap::foo*>{vec.data() + 1}
        );
        CHECK( not vec.front().swap_flag );
        CHECK( vec.front().iter_swap_flag );
        CHECK( not vec.front().iter_move_flag );
    }
}
