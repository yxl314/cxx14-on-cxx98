// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/type_traits/type_traits.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int type_traits_probe()
{
  return cxx14::is_same<cxx14::remove_const<const int>::type, int>::value
             && !cxx14::is_same<int, long>::value ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
