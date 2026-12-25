#include <cxx14/container/container.hpp>

int main()
{
  cxx14::array<int, 3> a = {{1, 2, 3}};
  int value = cxx14::get<0>(cxx14::move(a));
  (void)value;
  return 0;
}
