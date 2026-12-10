/*
 * Copyright (c) 2019-2022 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <testing-tools/cxx14_init.h>
#include <iterator>
#include <set>
#include <string>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/comparators/case_insensitive_less.h>
#include <cpp-sort/comparators/natural_less.h>
#include <cpp-sort/comparators/total_less.h>
#include <cxx14/cxx14.hpp>

namespace
{
    // Hacky struct to make sure that it is not directly constructible
    // from a string but is comparable with one
    struct string_wrapper
    {
        cxx14::vector<char> yay;

        string_wrapper(int value)
        {
            auto str = std::to_string(value);
            cxx14::copy(str.begin(), str.end(), cxx14::back_inserter(yay));
        }

        auto begin()
            -> decltype(yay.begin())
        {
            return yay.begin();
        }

        auto begin() const
            -> decltype(yay.begin())
        {
            return yay.begin();
        }

        auto end()
            -> decltype(yay.end())
        {
            return yay.end();
        }

        auto end() const
            -> decltype(yay.end())
        {
            return yay.end();
        }
    };

    auto total_less(const string_wrapper& lhs, const string_wrapper& rhs)
        -> bool
    {
        return lhs.yay < rhs.yay;
    }

    auto total_less(const string_wrapper& lhs, const std::string& rhs)
        -> bool
    {
        return cxx14::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    auto total_less(const std::string& lhs, const string_wrapper& rhs)
        -> bool
    {
        return cxx14::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    auto case_insensitive_less(const string_wrapper& lhs, const std::string& rhs)
        -> bool
    {
        // Doesn't make sense, but...
        return cxx14::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    auto case_insensitive_less(const std::string& lhs, const string_wrapper& rhs)
        -> bool
    {
        // Doesn't make sense, but...
        return cxx14::lexicographical_compare(lhs.begin(), lhs.end(), rhs.begin(), rhs.end());
    }

    auto natural_less(const string_wrapper& lhs, const std::string& rhs)
        -> bool
    {
        return cppsort::detail::natural_less(lhs, rhs);
    }

    auto natural_less(const std::string& lhs, const string_wrapper& rhs)
        -> bool
    {
        return cppsort::detail::natural_less(lhs, rhs);
    }
}

TEST_CASE( "Check that comparators work as transparent comparators",
           "[comparison][is_transparent]" )
{
    using namespace std::string_literals;

    SECTION( "total_less" )
    {
        auto strings = cppsort_test::make<cxx14::set<string_wrapper, cppsort::total_less_t>>({ 1, 2, 3, 4 });

        CHECK( strings.find("1"s) != strings.end() );
        CHECK( strings.find("8"s) == strings.end() );
    }

    SECTION( "case_insensitive_less" )
    {
        auto strings = cppsort_test::make<cxx14::set<string_wrapper, cppsort::case_insensitive_less_t>>({ 1, 2, 3, 4 });

        CHECK( strings.find("1"s) != strings.end() );
        CHECK( strings.find("8"s) == strings.end() );
    }

    SECTION( "natural_less" )
    {
        auto strings = cppsort_test::make<cxx14::set<string_wrapper, cppsort::natural_less_t>>({ 1, 2, 3, 4 });

        CHECK( strings.find("1"s) != strings.end() );
        CHECK( strings.find("8"s) == strings.end() );
    }
}
