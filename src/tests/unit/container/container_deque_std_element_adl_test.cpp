// ===========================================================================
// src/tests/unit/container/container_deque_std_element_adl_test.cpp
//
// 【缺陷回归】R2-CONTAINER-SEQ-001：`deque` 的元素类型关联 `namespace std`
// 时（如 std::string / std::pair / std::vector），填充/赋值/插入路径编译失败。
//
// 根因：deque.hpp 的 __deque_detail 辅助函数内部对 `_Destroy(...)` 与
// `__uninitialized_*(...)` 的调用是**非限定**的；实参为 std 类型时 ADL 会
// 把 `std::_Destroy` / `std::__uninitialized_*`（libstdc++ 内部设施）加入
// 候选集 → 重载歧义（GCC 15 / clang 22 报 ambiguous；老编译器部分隐藏）。
// 修复：这些内部调用全部限定为 `__deque_detail::`，关闭 ADL。
//
// 本用例锁定 8 个曾失败的常用操作（编译通过 + 运行结果正确）：
//   deque(n,v) / 拷贝构造 / 拷贝赋值 / resize / assign(n,v) / assign(range)
//   / insert(pos,n,v) / insert(pos,range)
// 元素类型覆盖 std::string、std::pair<int,int>、std::vector<int>。
//
// 编译：g++ -std=c++98 -Wall -Wextra -pedantic -Werror
//           -I src/include src/tests/unit/container/container_deque_std_element_adl_test.cpp -o /tmp/t
// ===========================================================================

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include <cxx14/container/container.hpp>

TEST(ContainerDequeStdElementAdl, StdStringFillConstruct)
{
  cxx14::deque<std::string> d(3, std::string("x"));
  ASSERT_EQ(3u, d.size());
  EXPECT_EQ(std::string("x"), d[0]);
  EXPECT_EQ(std::string("x"), d[2]);
}

TEST(ContainerDequeStdElementAdl, StdStringCopyCtorAndAssign)
{
  cxx14::deque<std::string> d;
  d.push_back(std::string("a"));
  d.push_back(std::string("b"));

  cxx14::deque<std::string> copy(d);
  ASSERT_EQ(2u, copy.size());
  EXPECT_EQ(std::string("b"), copy[1]);

  cxx14::deque<std::string> assigned;
  assigned = d;
  ASSERT_EQ(2u, assigned.size());
  EXPECT_EQ(std::string("a"), assigned[0]);
}

TEST(ContainerDequeStdElementAdl, StdStringResizeAssignInsert)
{
  cxx14::deque<std::string> d;
  d.resize(2);
  ASSERT_EQ(2u, d.size());
  EXPECT_TRUE(d[0].empty());

  d.resize(4, std::string("r"));
  ASSERT_EQ(4u, d.size());
  EXPECT_EQ(std::string("r"), d[3]);

  d.assign(2, std::string("y"));
  ASSERT_EQ(2u, d.size());
  EXPECT_EQ(std::string("y"), d[1]);

  std::vector<std::string> src;
  src.push_back(std::string("p"));
  src.push_back(std::string("q"));
  d.assign(src.begin(), src.end());
  ASSERT_EQ(2u, d.size());
  EXPECT_EQ(std::string("q"), d[1]);

  d.insert(d.begin(), 2, std::string("z"));
  ASSERT_EQ(4u, d.size());
  EXPECT_EQ(std::string("z"), d[0]);

  d.insert(d.begin() + 1, src.begin(), src.end());
  ASSERT_EQ(6u, d.size());
  EXPECT_EQ(std::string("p"), d[1]);
}

TEST(ContainerDequeStdElementAdl, StdPairAndVectorElements)
{
  cxx14::deque<std::pair<int, int> > pd(2, std::make_pair(1, 2));
  ASSERT_EQ(2u, pd.size());
  EXPECT_EQ(2, pd[1].second);

  cxx14::deque<std::vector<int> > vd(2, std::vector<int>(3, 7));
  ASSERT_EQ(2u, vd.size());
  EXPECT_EQ(3u, vd[0].size());
  EXPECT_EQ(7, vd[1][2]);

  cxx14::deque<std::vector<int> > vd2(vd);
  EXPECT_EQ(2u, vd2.size());
}
