#include <cxx14/cxx14.hpp>
static_assert(cxx14::is_rvalue_reference<int&&>::value, "EXPECTED true for int&&, cxx14 says false");
int main() {}
