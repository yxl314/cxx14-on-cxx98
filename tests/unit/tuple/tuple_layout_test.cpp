// tuple 单元测试：布局 / EBO（空 tuple 尺寸、空元素 EBO、同类型空元素地址互异、
// 嵌套 tuple）。
// 从 docs/test-contract/tuple.md 的 A/B 契约行出发（#22）。
//
// 只使用公开聚合头：<cxx14/tuple/tuple.hpp>。纯 C++98；无平台/编译器分支。
// 布局断言只断契约明确承诺的可观察量（不硬编码编译器 sizeof 巧合）：
//   * 空 tuple 尺寸 1；
//   * tuple<Empty, int> 与 sizeof(int) 相同（空元素吃 EBO）；
//   * 同类型空元素的地址必须互异（子对象身份）。

#include <gtest/gtest.h>

#include <cxx14/tuple/tuple.hpp>

#include "unit/tuple/support_tuple_types.hpp"

// CONTRACT: tuple:22 —— 空 tuple 尺寸 1
TEST(TupleLayout, EmptyTupleSize)
{
  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
  EXPECT_EQ(1u, sizeof(cxx14::tuple<tuple_test_support::empty1>));
  EXPECT_EQ(1u, sizeof(cxx14::tuple<tuple_test_support::empty1,
                                     tuple_test_support::empty2>));
}

// CONTRACT: tuple:22 —— 空元素 EBO（与 sizeof(int) 相同，不额外占字节）
TEST(TupleLayout, EmptyElementEbo)
{
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<tuple_test_support::empty1, int>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int, tuple_test_support::empty1>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<tuple_test_support::empty1,
                                             int,
                                             tuple_test_support::empty2>));
}

// CONTRACT: tuple:22 —— 嵌套空 tuple（0 元 tuple<>）元素同样吃 EBO
// （BUG-TUPLE-009 回归；契约只承诺 tuple<> 这一空 tuple 形态）
TEST(TupleLayout, NestedEmptyTupleEbo)
{
  EXPECT_EQ(1u, sizeof(cxx14::tuple<>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<cxx14::tuple<>, int>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int, cxx14::tuple<> >));
}

// CONTRACT: tuple:22 —— 同类型空元素的地址互异（契约明确承诺的子对象身份；
// 不写平台/编译器分支。已知平台差异 K4：传统 MSVC 布局会把同类型空基址合并
// 成 1 字节，属契约文档登记的 MSVC 平台差异，非实现缺陷。）
TEST(TupleLayout, SameTypeEmptyElementAddressesDistinct)
{
  cxx14::tuple<tuple_test_support::empty1, tuple_test_support::empty1> value;
  const void *first = &cxx14::get<0>(value);
  const void *second = &cxx14::get<1>(value);
  EXPECT_NE(first, second);

  // 嵌套 tuple 的空元素地址同样互异
  typedef cxx14::tuple<tuple_test_support::empty1,
                       tuple_test_support::empty1> empty_pair;
  cxx14::tuple<empty_pair, empty_pair> nested;
  EXPECT_NE(&cxx14::get<0>(nested), &cxx14::get<1>(nested));
}

// CONTRACT: tuple:22 —— 嵌套 tuple：逐层 get 与比较
TEST(TupleLayout, NestedTupleComposition)
{
  cxx14::tuple<cxx14::tuple<int, int>, int> value(
    cxx14::make_tuple(1, 2), 3);

  EXPECT_EQ(1, cxx14::get<0>(cxx14::get<0>(value)));
  EXPECT_EQ(2, cxx14::get<1>(cxx14::get<0>(value)));
  EXPECT_EQ(3, cxx14::get<1>(value));

  cxx14::get<0>(cxx14::get<0>(value)) = 10;
  EXPECT_EQ(10, cxx14::get<0>(cxx14::get<0>(value)));

  cxx14::tuple<cxx14::tuple<int, int>, int> other(
    cxx14::make_tuple(1, 2), 4);
  EXPECT_TRUE(other < value);         // 第 0 位 (1,2) < (10,2) 决定
  EXPECT_TRUE(value != other);
}
