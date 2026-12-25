#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace ttfix
{

const int* integral_constant_odr_address_tu1()
{
  return &cxx14::integral_constant<int, 7>::value;
}

}
