#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST(int, char) tl;
  cxx14::tuple_size<tl>::value = 1;
  return 0;
}
