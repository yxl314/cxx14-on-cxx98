#include <cxx14/cxx14.hpp>
#include <tuple>
#include <utility>
#include <type_traits>
#include <cstdio>
int main() {
  int h = std::is_base_of<std::integral_constant<std::size_t, 2>,
                          std::tuple_size<std::pair<int,int> > >::value;
  int c = std::is_base_of<cxx14::integral_constant<std::size_t, 2>,
                          std::tuple_size<std::pair<int,int> > >::value;
  std::printf("std-base=%d cxx14-base=%d %s\n", h, c, (h == 1 && c == 0) ? "REPRODUCED" : "NOT-REPRODUCED");
  return (h == 1 && c == 0) ? 0 : 1;
}
