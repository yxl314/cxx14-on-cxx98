#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m;
  m.insert_or_assign(1, 10);
  return 0;
}
