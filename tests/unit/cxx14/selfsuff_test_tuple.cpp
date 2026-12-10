// cxx14 伞头单头自足辅助 TU：只包含 <cxx14/tuple/tuple.hpp>（不含伞头、不含其它
// 模块聚合头）。链接进 selfsuff_test 目标，不单独注册 CTest。

#include <cxx14/tuple/tuple.hpp>

#include "unit/cxx14/support_selfsuff.hpp"

namespace cxx14_test_selfsuff
{

int tuple_probe()
{
  cxx14::tuple<int, char> values(1, 'a');
  return cxx14::get<0>(values) == 1 && cxx14::get<1>(values) == 'a'
             && cxx14::tuple_size<cxx14::tuple<int, char> >::value == 2
             ? 1 : 0;
}

} // namespace cxx14_test_selfsuff
