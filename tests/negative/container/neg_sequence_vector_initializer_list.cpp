#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(cxx14::initializer_list<int>());
  (void)v;
  return 0;
}
