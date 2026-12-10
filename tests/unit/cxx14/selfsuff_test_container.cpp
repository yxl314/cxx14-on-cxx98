// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/container/container.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/container/container.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int container_probe()
{
  cxx14::vector<int> values;
  values.push_back(1);
  values.push_back(2);
  return values.size() == 2 && values[1] == 2 ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
