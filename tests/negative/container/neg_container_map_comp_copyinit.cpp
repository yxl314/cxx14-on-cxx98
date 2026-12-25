#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m = cxx14::map<int, int>::key_compare();
  (void)m;
  return 0;
}
