// Phase 2 集成测试骨架自检（task-64）：确认识别 GLOB/标签可用。
// 真实复合调用线用例由 task-64 交付后替换/并存。
#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

TEST(IntegrationSmoke, umbrella_usable)
{
  cxx14::tuple<int, cxx14::unique_ptr<int> > t;
  cxx14::get<0>(t) = 42;
  EXPECT_EQ(42, cxx14::get<0>(t));
}
