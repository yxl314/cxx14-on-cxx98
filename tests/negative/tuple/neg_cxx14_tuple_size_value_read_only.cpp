#include <cxx14/tuple/tuple.hpp>

int main()
{
  cxx14::tuple_size<cxx14::tuple<int, char> >::value = 5;
  return 0;
}
