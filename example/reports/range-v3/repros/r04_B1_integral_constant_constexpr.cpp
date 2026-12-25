#include <cxx14/cxx14.hpp>
constexpr bool ok1 = cxx14::true_type::value;
constexpr bool bad = cxx14::true_type{};
int main() { return bad ? 0 : 1; }
