#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m;
  const cxx14::map<int, int> &cm = m;
  cm[0] = 1;
  return 0;
}
