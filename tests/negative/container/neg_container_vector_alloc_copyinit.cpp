#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v = cxx14::vector<int>::allocator_type();
  (void)v;
  return 0;
}
