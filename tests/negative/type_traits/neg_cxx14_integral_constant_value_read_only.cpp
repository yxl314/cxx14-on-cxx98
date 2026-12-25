#include <cxx14/type_traits/type_traits.hpp>

int main()
{
  cxx14::integral_constant<int, 1>::value = 2;
  return 0;
}
