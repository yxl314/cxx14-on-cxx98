#include <cxx14/cxx14.hpp>
constexpr bool ok1 = cxx14::true_type::value;
static_assert(ok1, "");
int main() { return 0; }
