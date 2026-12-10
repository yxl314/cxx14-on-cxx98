// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/move/move.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/move/move.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int move_probe()
{
  int value = 5;
  const int copy = cxx14::move(value);
  return copy == 5 && value == 5 ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
