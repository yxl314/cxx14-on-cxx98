#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m(cxx14::initializer_list<cxx14::map<int, int>::value_type>());
  return 0;
}
