#include <cxx14/cxx14.hpp>
#include <type_traits>
#include <cstdio>
int main() {
  int a = std::is_same<cxx14::remove_reference<int&&>::type, int&&>::value;
  int b = !cxx14::is_reference<int&&>::value;
  int c = std::is_same<cxx14::decay<int&&>::type, int&&>::value;
  int d = std::is_same<cxx14::add_rvalue_reference<int>::type, int&>::value;
  std::printf("remove_reference<int&&>!=int:%d is_reference<int&&>==false:%d decay<int&&>!=int:%d add_rvalue_ref<int>==int&:%d %s\n",
              a, b, c, d, (a && b && c && d) ? "REPRODUCED" : "NOT-REPRODUCED");
  return (a && b && c && d) ? 0 : 1;
}
