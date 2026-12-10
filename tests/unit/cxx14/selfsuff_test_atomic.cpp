// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/atomic/atomic.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/atomic/atomic.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int atomic_probe()
{
  cxx14::atomic<int> value(1);
  value.fetch_add(2);
  return value.load() == 3 ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
