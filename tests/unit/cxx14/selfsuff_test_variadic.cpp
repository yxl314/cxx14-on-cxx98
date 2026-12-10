// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/variadic/variadic.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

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

} // namespace cxx14_test_selfsuff
