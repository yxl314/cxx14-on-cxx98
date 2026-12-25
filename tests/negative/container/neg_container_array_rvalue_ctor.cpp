#include <cxx14/container/container.hpp>

int main()
{
  cxx14::array<int, 3> a = {{1, 2, 3}};
  cxx14::array<int, 3> b(cxx14::move(a));
  (void)b;
  return 0;
}
