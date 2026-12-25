#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  (void)cxx14::size(v);
  return 0;
}
