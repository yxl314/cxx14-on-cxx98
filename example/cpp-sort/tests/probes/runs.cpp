#include <forward_list>
#include <testing-tools/cxx14_init.h>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <cpp-sort/probes/runs.h>
#include <cpp-sort/utility/size.h>
#include <testing-tools/internal_compare.h>
#include <cxx14/cxx14.hpp>

TEST_CASE( "presortedness measure: runs", "[probe][runs]" )
{
    using cppsort::probe::runs;

    SECTION( "simple tests" )
    {
        auto li = cppsort_test::make<cxx14::forward_list<int>>({ 40, 49, 58, 99, 60, 70, 12, 87, 9, 8, 82, 91, 99, 67, 82, 92 });
        CHECK( runs(li) == 5 );
        CHECK( runs(li.begin(), li.end()) == 5 );

        auto li2 = cppsort_test::make<cxx14::forward_list<int>>({ 4, 2, 6, 5, 3, 1, 9, 7, 10, 8 });
        CHECK( runs(li2) == 6 );
        CHECK( runs(li2.begin(), li2.end()) == 6 );

        cxx14::vector<internal_compare<int>> tricky(li.begin(), li.end());
        CHECK( runs(tricky, &internal_compare<int>::compare_to) == 5 );
    }

    SECTION( "upper bound" )
    {

        auto li = cppsort_test::make<cxx14::forward_list<int>>({ 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0 });
        auto max_n = runs.max_for_size(cppsort::utility::size(li));
        CHECK( max_n == 10 );
        CHECK( runs(li) == max_n );
        CHECK( runs(li.begin(), li.end()) == max_n );
    }
}
