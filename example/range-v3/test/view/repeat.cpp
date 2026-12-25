#include <vector>
#include <range/v3/core.hpp>
#include <range/v3/view/take.hpp>
#include <range/v3/view/repeat.hpp>
#include <range/v3/utility/copy.hpp>
#include "../simple_test.hpp"
#include "../test_utils.hpp"

int main()
{
    using namespace ranges;
    auto rng = views::repeat(9) | views::take(10);
    CPP_assert(view_<decltype(rng)>);
    CPP_assert(sized_range<decltype(rng)>);
    CPP_assert(random_access_iterator<decltype(rng.begin())>);
    ::check_equal(rng, {9, 9, 9, 9, 9, 9, 9, 9, 9, 9});

    return test_result();
}
