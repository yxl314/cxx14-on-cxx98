#include <cxx14/cxx14.hpp>

static_assert(cxx14::is_same<cxx14::remove_reference<int&&>::type, int>::value,
              "cxx14::remove_reference<int&&> 应为 int");
static_assert(cxx14::is_reference<int&&>::value,
              "cxx14::is_reference<int&&> 应为 true");
static_assert(cxx14::is_rvalue_reference<int&&>::value,
              "cxx14::is_rvalue_reference<int&&> 应为 true");
static_assert(cxx14::is_same<cxx14::decay<int&&>::type, int>::value,
              "cxx14::decay<int&&> 应为 int");
static_assert(cxx14::is_same<cxx14::add_rvalue_reference<int>::type, int&&>::value,
              "cxx14::add_rvalue_reference<int> 应为 int&&");
int main() {}
