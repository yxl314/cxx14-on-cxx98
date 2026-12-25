#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  cxx14::vector<int>::iterator it = v.cbegin();
  (void)it;
  return 0;
}
