#include <algorithm>
#include <iterator>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/spin_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "spin_sorter tests", "[spin_sorter]" )
{

    cxx14::vector<int> collection;
    auto distribution = dist::shuffled{};

    SECTION( "even number of levels" )
    {
        const int size = 2800;
        collection.reserve(size);
        distribution(cxx14::back_inserter(collection), size, 0);
        cppsort::spin_sort(collection);
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );
    }

    SECTION( "odd number of levels" )
    {
        const int size = 2300;
        collection.reserve(size);
        distribution(cxx14::back_inserter(collection), size, 0);
        cppsort::spin_sort(collection);
        CHECK( cxx14::is_sorted(collection.begin(), collection.end()) );
    }
}
