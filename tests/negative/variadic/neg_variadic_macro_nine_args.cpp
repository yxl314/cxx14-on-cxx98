#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST(int, int, int, int, int, int, int, int, int) nine;
  return static_cast<int>(cxx14::tuple_size<nine>::value);
}
