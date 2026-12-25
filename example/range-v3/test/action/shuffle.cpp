#include <vector>
#include <random>
#include <range/v3/core.hpp>
#include <range/v3/view/iota.hpp>
#include <range/v3/view/stride.hpp>
#include <range/v3/algorithm/copy.hpp>
#include <range/v3/algorithm/move.hpp>
#include <range/v3/algorithm/is_sorted.hpp>
#include <range/v3/algorithm/equal.hpp>
#include <range/v3/algorithm/sort.hpp>
#include <range/v3/action/shuffle.hpp>
#include "../simple_test.hpp"
#include "../test_utils.hpp"

int main()
{
    using namespace ranges;
    std::mt19937 gen;

    auto v = views::ints(0,100) | to<std::vector>();
    auto v2 = v | copy | actions::shuffle(gen);
    CHECK(is_sorted(v));
    CHECK(!is_sorted(v2));
    CHECK(size(v2) == size(v));
    CPP_assert(same_as<decltype(v), decltype(v2)>);
    CHECK(!equal(v, v2));

    sort(v2);
    CHECK(is_sorted(v2));
    CHECK(equal(v, v2));

    v |= actions::shuffle(gen);
    v2 = v2 | move | actions::shuffle(gen);
    CHECK(!is_sorted(v));
    CHECK(!is_sorted(v2));
    CHECK(size(v2) == size(v));
    CHECK(!equal(v, v2));

    v = views::ints(0,100) | to<std::vector>();
    auto & v3 = actions::shuffle(v, gen);
    CHECK(!is_sorted(v));
    CHECK(&v3 == &v);

    v = views::ints(0,100) | to<std::vector>();
    auto r = views::ref(v);
    r |= actions::shuffle(gen);
    CHECK(!is_sorted(v));

    v = views::ints(0,100) | to<std::vector>();
    v | views::stride(2) | actions::shuffle(gen);
    CHECK(!is_sorted(v));

    return ::test_result();
}
