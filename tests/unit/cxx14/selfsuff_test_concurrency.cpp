// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/concurrency/concurrency.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/concurrency/concurrency.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int concurrency_probe()
{
  cxx14::mutex mutual_exclusion;
  {
    cxx14::lock_guard<cxx14::mutex> guard(mutual_exclusion);
  }
  return cxx14::this_thread::get_id() != cxx14::thread::id() ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
