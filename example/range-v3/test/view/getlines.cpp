#include <sstream>
#include <range/v3/core.hpp>
#include <range/v3/range/traits.hpp>
#include "../simple_test.hpp"
#include "../test_utils.hpp"

using namespace ranges;

int main()
{
    const char* text =
R"(Now is
the time
for all
good men
)";

    std::stringstream sin{text};
    auto rng = getlines(sin);
    ::check_equal(rng, {"Now is", "the time", "for all", "good men"});

    using Rng = decltype(rng);
    CPP_assert(input_range<Rng> && view_<Rng>);
    CPP_assert(!(forward_range<Rng> && view_<Rng>));
    CPP_assert(same_as<range_rvalue_reference_t<Rng>, std::string &&>);

    return ::test_result();
}
