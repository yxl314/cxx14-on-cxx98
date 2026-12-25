#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  const cxx14::vector<int> &cv = v;
  cv[0] = 7;
  return 0;
}
