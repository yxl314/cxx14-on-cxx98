#include <vector>

#include <range/v3/view/remove.hpp>
#include <range/v3/view/remove_if.hpp>

#include "../simple_test.hpp"
#include "../test_utils.hpp"

using namespace ranges;

void test_straight()
{
    std::vector<int> vec = {1,2,3,4,5};
    auto out = vec | views::remove(2);

    ::check_equal(out, {1,3,4,5});
}

struct Int
{
    int i;
};
bool operator==(Int left, Int right)
{
    return left.i == right.i;
}
void test_proj()
{
    const std::vector<Int> vec{ Int{1}, Int{2}, Int{3}, Int{4}, Int{5} };
    auto out = vec | views::remove(2, &Int::i);

    ::check_equal(out, {Int{1}, Int{3}, Int{4}, Int{5}});
}

int main()
{
    test_straight();
    test_proj();

    return test_result();
}
