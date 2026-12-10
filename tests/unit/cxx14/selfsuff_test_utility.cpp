// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/utility/utility.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/utility/utility.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int utility_probe()
{
  cxx14::pair<int, long> pair_value = cxx14::make_pair(3, 4L);
  int other = 9;
  const int previous = cxx14::exchange(other, 7);
  return pair_value.first == 3 && pair_value.second == 4L
             && previous == 9 && other == 7 ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
