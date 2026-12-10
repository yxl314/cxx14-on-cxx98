// clock is_steady 静态成员的跨 TU ODR-use 辅助 TU（链接进 clock_test 目标，不单独注册）。
//
// 契约 #38 要求 clock 的 is_steady 是多 TU 可 ODR 使用的静态成员（不能用普通
// static 定义，历史 BUG-CHRONO-002）。本 TU 与主测试 TU 都对同一成员取地址。
// steady_clock 只在有单调时钟源的平台存在，因此其 ODR 用法按公开能力宏分档。

#include "unit/chrono/support_chrono_shared.hpp"

namespace cxx14_test_chrono
{

const bool *system_clock_steady_address()
{
  return &cxx14::chrono::system_clock::is_steady;
}

bool system_clock_steady_value()
{
  return cxx14::chrono::system_clock::is_steady;
}

#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK

const bool *steady_clock_steady_address()
{
  return &cxx14::chrono::steady_clock::is_steady;
}

bool steady_clock_steady_value()
{
  return cxx14::chrono::steady_clock::is_steady;
}

#endif

} // namespace cxx14_test_chrono
