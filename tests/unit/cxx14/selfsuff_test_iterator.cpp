// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/iterator/iterator.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/iterator/iterator.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int iterator_probe()
{
  int values[3] = { 1, 2, 3 };
  return cxx14::distance(values, values + 3) == 3
             && *cxx14::next(values, 1) == 2 ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
