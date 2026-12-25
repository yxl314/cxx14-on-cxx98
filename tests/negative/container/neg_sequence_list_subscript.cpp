#include <cxx14/container/container.hpp>

int main()
{
  cxx14::list<int> l;
  l.push_back(1);
  (void)l[0];
  return 0;
}
