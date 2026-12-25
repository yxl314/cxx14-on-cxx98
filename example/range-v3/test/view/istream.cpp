#include <range/v3/view/istream.hpp>
#include <range/v3/view/subrange.hpp>
#include <sstream>
#include "../simple_test.hpp"
#include "../test_utils.hpp"

int main()
{
    static const char test[] = "abcd3210";
    std::istringstream ss{test};
    ::check_equal(ranges::istream<char>(ss),
                  ranges::make_subrange(test, test + sizeof(test) - 1));
    return ::test_result();
}
