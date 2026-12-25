#include <cxx14/container/container.hpp>

int main()
{
  cxx14::less<int> __cmp;
  cxx14::map<int, int>::value_compare __vc(__cmp);
  (void)__vc;
  return 0;
}
