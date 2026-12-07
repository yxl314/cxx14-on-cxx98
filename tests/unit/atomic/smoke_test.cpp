// ===========================================================================
// smoke_test.cpp —— atomic 模块黑盒测试骨架（GLOB 自动注册、oracle 链接自检）
// ===========================================================================
#include <gtest/gtest.h>

#include <cxx14/atomic/atomic.hpp>

TEST(AtomicSmoke, ScaffoldingWorks)
{
  cxx14::atomic<int> a(7);
  EXPECT_EQ(7, a.load());
  EXPECT_EQ(0, static_cast<int>(sizeof(cxx14::atomic_flag) < 1));
}
