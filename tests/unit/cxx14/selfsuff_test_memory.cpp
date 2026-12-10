// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/memory/memory.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/memory/memory.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int memory_probe()
{
  cxx14::allocator<int> allocator;
  int *value = allocator.allocate(1);
  if (value == 0)
    return 0;
  allocator.construct(value, 5);
  const bool correct = *value == 5;
  allocator.destroy(value);
  allocator.deallocate(value, 1);
  return correct ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
