#include <cxx14/variadic/variadic.hpp>

int main()
{
  typedef CXX14_TYPELIST(int, char) tl;
  typedef cxx14::tuple_element<2, tl>::type oob;
  return sizeof(oob) != 0 ? 0 : 1;
}
