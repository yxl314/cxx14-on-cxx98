// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/bitset/bitset.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/bitset/bitset.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int bitset_probe()
{
  cxx14::bitset<8> bits(3);
  return bits.count() == 2 && bits.test(0) ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
