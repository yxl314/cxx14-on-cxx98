#include <cxx14/cxx14.hpp>
#include <type_traits>
#include <cstdio>
struct S { ~S() {} };
int main() {
  int s = std::is_nothrow_destructible<S>::value ? 1 : 0;
  int c = cxx14::is_nothrow_destructible<S>::value ? 1 : 0;
  std::printf("std=%d cxx14=%d %s\n", s, c, (s == 1 && c == 0) ? "REPRODUCED" : "NOT-REPRODUCED");
  return (s == 1 && c == 0) ? 0 : 1;
}
