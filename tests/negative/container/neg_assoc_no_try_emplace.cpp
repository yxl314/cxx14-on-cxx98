#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m;
  m.try_emplace(1, 10);
  return 0;
}
