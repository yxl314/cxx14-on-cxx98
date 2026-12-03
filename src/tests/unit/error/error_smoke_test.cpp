/* error 模块冒烟：GLOB 自动注册 + 公开聚合头自足性。 */
#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

namespace
{
bool smoke_ok()
{
  cxx14::error_code ec(5, cxx14::generic_category());
  return ec.value() == 5;
}
} // namespace

TEST(ErrorSmoke, AggregationHeaderWorks)
{
  EXPECT_TRUE(smoke_ok());
  EXPECT_STREQ(cxx14::generic_category().name(), "generic");
  EXPECT_STREQ(cxx14::system_category().name(), "system");
}
