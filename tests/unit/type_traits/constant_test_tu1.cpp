// A31（integral_constant::value ODR）跨 TU 辅助 TU：链接进 constant_test.cpp
// 目标，不单独注册 CTest。只经公开聚合头取同一实例的地址。

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace ttfix
{

const int* integral_constant_odr_address_tu1()
{
  return &cxx14::integral_constant<int, 7>::value;
}

} // namespace ttfix
