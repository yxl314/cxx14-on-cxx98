// tests/regression/cxx14/regression_infra_smoke_test.cpp
//
// 回归测试目录的基础设施 smoke（非业务回归）：证明 tests/regression/ 的
// GLOB 注册、CTest 标签（cxx14_regression）、公开头包含链路真实可用。
// 缺陷修复后的业务回归用例见同目录/各模块目录的 hunt_r*_<bugid>_test.cpp。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

// REGRESSION: INFRA-SMOKE
TEST(RegressionInfraSmoke, UmbrellaHeaderIsUsableFromRegressionDir)
{
  // 只用公开可观察行为：伞头可用 → 容器聚合面构造/查询可运行。
  int values[] = { 1, 2, 3 };
  cxx14::vector<int> sequence(values, values + 3);

  EXPECT_EQ(3, static_cast<int>(sequence.size()));
  EXPECT_EQ(1, sequence.front());
  EXPECT_EQ(3, sequence.back());
}
