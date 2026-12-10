// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/smart_ptr/smart_ptr.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int smart_ptr_probe()
{
  cxx14::unique_ptr<int> owner(new int(3));
  cxx14::shared_ptr<int> shared = cxx14::make_shared<int>(2);
  return *owner == 3 && *shared == 2 ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
