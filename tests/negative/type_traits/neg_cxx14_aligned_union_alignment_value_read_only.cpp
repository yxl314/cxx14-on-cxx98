#include <cxx14/type_traits/type_traits.hpp>

int main()
{
  cxx14::aligned_union<0, int>::alignment_value = 8;
  return 0;
}
