#include <range/v3/utility/semiregular_box.hpp>
#include "../simple_test.hpp"

using namespace ranges;

void test_1499()
{
    ranges::semiregular_box_t<int> box1;
    ranges::semiregular_box_t<int &> box2;

    detail::ignore_unused(
        box1,
        box2);
}

int main()
{
    test_1499();

    return ::test_result();
}
