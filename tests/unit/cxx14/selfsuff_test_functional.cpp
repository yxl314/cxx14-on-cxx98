// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/functional/functional.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/functional/functional.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int functional_probe()
{
  return cxx14::plus<int>()(2, 3) == 5 && cxx14::less<int>()(1, 2) ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
