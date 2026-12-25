#include <cxx14/type_traits/type_traits.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int type_traits_probe()
{
  return cxx14::is_same<cxx14::remove_const<const int>::type, int>::value
             && !cxx14::is_same<int, long>::value ? 1 : 0;
}

}
