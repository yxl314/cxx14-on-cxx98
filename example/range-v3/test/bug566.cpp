#include <vector>
#include <memory>
#include <range/v3/view/for_each.hpp>
#include <range/v3/view/move.hpp>
#include "./simple_test.hpp"
#include "./test_utils.hpp"

using namespace ranges;

int main()
{
    std::vector<std::unique_ptr<int>> d;
    d.emplace_back(std::unique_ptr<int>(new int(1)));
    d.emplace_back(std::unique_ptr<int>(new int(5)));
    d.emplace_back(std::unique_ptr<int>(new int(4)));

    auto rng = d | views::move | views::for_each([](std::unique_ptr<int> ptr)
    {
        return yield(*ptr);
    });

    check_equal(rng, {1, 5, 4});

    return ::test_result();
}
