// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/error/error.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/error/error.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int error_probe()
{
  cxx14::error_code code;
  return !code ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
