#include <cxx14/variadic/variadic.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int variadic_probe()
{
  typedef CXX14_TYPELIST_2(int, char) two_types;
  return cxx14::tuple_size<two_types>::value == 2
             && cxx14::contains<two_types, char>::value ? 1 : 0;
}

}
