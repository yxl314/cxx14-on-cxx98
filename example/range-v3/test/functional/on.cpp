#include <range/v3/functional/on.hpp>
#include <range/v3/functional/concepts.hpp>
#include "../simple_test.hpp"

using namespace ranges;

int square(int i) { return i * i; }

int main()
{
    auto fn = on(std::multiplies<>{}, square);
    CHECK(fn(2, 4) == 64);

    return ::test_result();
}
