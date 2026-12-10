// ratio static 常量成员的跨 TU ODR-use 辅助 TU（链接进 ratio_test 目标，不单独注册）。
//
// 契约 #2 要求 ratio<N,D>::num/den 的类外定义在 -O0 多 TU 链接下成立：
// 本 TU 与主测试 TU 都对同一 static 成员取地址，链接后必须指向同一实体。

#include "unit/chrono/support_chrono_shared.hpp"

namespace cxx14_test_chrono
{

const cxx14::intmax_t *ratio_num_address()
{
  return &cxx14::ratio<1, 2>::num;
}

const cxx14::intmax_t *ratio_den_address()
{
  return &cxx14::nano::den;
}

cxx14::intmax_t ratio_num_value()
{
  return cxx14::ratio<1, 2>::num;
}

} // namespace cxx14_test_chrono
