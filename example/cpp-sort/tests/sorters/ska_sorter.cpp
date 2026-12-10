/*
 * Copyright (c) 2017-2023 Morwenn
 * SPDX-License-Identifier: MIT
 */
#include <algorithm>
#include <cstdint>
#include <deque>
#include <iterator>
#include <limits>
#include <string>
#include <tuple>
#include <utility>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/ska_sorter.h>
#include <testing-tools/distributions.h>
#include <testing-tools/random.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "ska_sorter tests", "[ska_sorter]" )
{
    auto distribution = dist::shuffled{};

    SECTION( "sort with int iterable" )
    {
        cxx14::vector<int> vec;
        vec.reserve(100'000);
        distribution(cxx14::back_inserter(vec), 100'000);
        cppsort::ska_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with unsigned int iterators" )
    {
        cxx14::vector<unsigned> vec;
        vec.reserve(100'000);
        distribution(cxx14::back_inserter(vec), 100'000);
        cppsort::ska_sort(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

#ifdef __SIZEOF_INT128__
    SECTION( "sort with int128 iterable" )
    {
        cxx14::vector<__int128_t> vec;
        vec.reserve(100'000);
        distribution(cxx14::back_inserter(vec), 100'000, -10'000);
        cppsort::ska_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with unsigned int128 iterable" )
    {
        cxx14::vector<__uint128_t> vec;
        vec.reserve(100'000);
        distribution(cxx14::back_inserter(vec), 100'000);
        cppsort::ska_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }
#endif

    SECTION( "sort with float iterable" )
    {
        cxx14::vector<float> vec;
        vec.reserve(100'000);
        distribution.call<float>(cxx14::back_inserter(vec), 100'000);
        cppsort::ska_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with double iterators" )
    {
        cxx14::vector<double> vec;
        vec.reserve(100'000);
        distribution.call<double>(cxx14::back_inserter(vec), 100'000);
        cppsort::ska_sort(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }

    SECTION( "sort with std::string" )
    {
        cxx14::vector<std::string> vec;
        vec.reserve(100'000);
        for (int i = 0 ; i < 100'000 ; ++i) {
            vec.push_back(std::to_string(i));
        }

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::ska_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );

        std::shuffle(vec.begin(), vec.end(), hasard::engine());
        cppsort::ska_sort(vec.begin(), vec.end());
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }
}

namespace
{
    template<typename T>
    constexpr bool is_ska_sortable = cppsort::detail::is_ska_sortable_v<T>;
}

TEST_CASE( "is_ska_sortable", "[ska_sorter]" )
{
    // This isn't really common, but we will be testing
    // a function that isn't exposed in the interface for
    // the sake of it

    SECTION( "built-in integral types" )
    {
        STATIC_CHECK( is_ska_sortable<bool> );
        STATIC_CHECK( is_ska_sortable<char> );
        STATIC_CHECK( is_ska_sortable<unsigned char> );
        STATIC_CHECK( is_ska_sortable<signed char> );
        STATIC_CHECK( is_ska_sortable<wchar_t> );
        STATIC_CHECK( is_ska_sortable<char16_t> );
        STATIC_CHECK( is_ska_sortable<char32_t> );
        STATIC_CHECK( is_ska_sortable<unsigned short> );
        STATIC_CHECK( is_ska_sortable<signed short> );
        STATIC_CHECK( is_ska_sortable<unsigned int> );
        STATIC_CHECK( is_ska_sortable<signed int> );
        STATIC_CHECK( is_ska_sortable<unsigned long> );
        STATIC_CHECK( is_ska_sortable<signed long> );
        STATIC_CHECK( is_ska_sortable<unsigned long long> );
        STATIC_CHECK( is_ska_sortable<signed long long> );
    }

    SECTION( "built-in floating point types" )
    {
        STATIC_CHECK(( is_ska_sortable<float> ||
                       sizeof(float) != sizeof(std::uint32_t) ||
                       not std::numeric_limits<float>::is_iec559 ));

        STATIC_CHECK(( is_ska_sortable<double> ||
                       sizeof(double) != sizeof(std::uint64_t) ||
                       not std::numeric_limits<double>::is_iec559 ));

        STATIC_CHECK_FALSE( is_ska_sortable<long double> );
    }

    SECTION( "standard collections" )
    {
        // Srings
        STATIC_CHECK( is_ska_sortable<std::string> );
        STATIC_CHECK( is_ska_sortable<std::wstring> );
        STATIC_CHECK( is_ska_sortable<std::basic_string<char16_t>> );

        // Other collections
        STATIC_CHECK( is_ska_sortable<cxx14::vector<int>> );
        STATIC_CHECK( is_ska_sortable<cxx14::vector<std::string>> );
        STATIC_CHECK( is_ska_sortable<cxx14::vector<cxx14::vector<std::string>>> );
        STATIC_CHECK( is_ska_sortable<cxx14::deque<cxx14::vector<long long>>> );
        STATIC_CHECK_FALSE( is_ska_sortable<cxx14::deque<long double>> );
    }

    SECTION( "pairs and tuples" )
    {
        // cxx14::pair
        STATIC_CHECK( is_ska_sortable<cxx14::pair<int, int>> );
        STATIC_CHECK( is_ska_sortable<cxx14::pair<int, cxx14::deque<bool>>> );
        STATIC_CHECK( is_ska_sortable<cxx14::pair<cxx14::vector<cxx14::pair<int, long>>, cxx14::deque<bool>>> );
        STATIC_CHECK_FALSE( is_ska_sortable<cxx14::pair<cxx14::vector<cxx14::pair<int, long double>>, cxx14::deque<bool>>> );

        // cxx14::tuple
        STATIC_CHECK( is_ska_sortable<cxx14::tuple<int>> );
        STATIC_CHECK( is_ska_sortable<cxx14::tuple<long int, int, std::string, cxx14::vector<unsigned long long>>> );
        STATIC_CHECK_FALSE( is_ska_sortable<cxx14::tuple<std::string, cxx14::vector<unsigned long long>, cxx14::deque<long double>>> );
    }
}
