#include <algorithm>
#include <iterator>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/sorters/poplar_sorter.h>
#include <testing-tools/distributions.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "poplar_sorter tests", "[poplar_sorter]" )
{
    auto distribution = dist::shuffled{};

    SECTION( "tricky test case 131073" )
    {

        auto size = 131073;
        cxx14::vector<int> vec; vec.reserve(size);
        distribution(cxx14::back_inserter(vec), size, -1568);
        cppsort::poplar_sort(vec);
        CHECK( cxx14::is_sorted(vec.begin(), vec.end()) );
    }
}
