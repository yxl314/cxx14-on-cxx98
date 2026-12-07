// tuple 布局 / EBO（C++98 黑盒；[tuple] 20.4.2 的布局与空基类优化观察点）。
//
// 覆盖契约：
//   * 空 tuple 尺寸 1、空元素 EBO（BUG-TUPLE-009 回归：空 tuple 元素必须参与
//     EBO，tuple<tuple<>,int> 尺寸 == sizeof(int)）；
//   * 同类型空元素必须具有不同地址（标准要求；MSVC 已知扩展合并为 1 字节）；
//   * 非空元素元数/对齐下的尺寸公式；
//   * 嵌套 tuple 元素布局、引用/const 元素尺寸。
#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

struct Empty
{
};

struct Empty2
{
};

struct NonEmpty
{
  int v;
};

} // namespace

TEST(TupleLayout, EmptyTupleAndEbo)
{
  // 空 tuple 尺寸 1
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<>));

  // 单个空元素 EBO
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<Empty>));

  // 空元素 + 非空元素：只占非空元素大小
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<Empty, int>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int, Empty>));
  EXPECT_EQ(sizeof(double), sizeof(cxx14::tuple<Empty, double>));
  EXPECT_EQ(sizeof(void *), sizeof(cxx14::tuple<Empty, void *>));

  // BUG-TUPLE-009：空 tuple 元素参与 EBO（修复前为 2*sizeof(int)）
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<cxx14::tuple<>, int>));
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<cxx14::tuple<> >));

  // 多个不同空类型 EBO
  EXPECT_EQ(static_cast<std::size_t>(1),
            sizeof(cxx14::tuple<Empty, Empty2>));

  // 空 + 引用元素
  int x = 1;
  cxx14::tuple<Empty, int &> tr(Empty(), x);
  EXPECT_EQ(sizeof(void *), sizeof(tr));
  cxx14::get<1>(tr) = 2;
  EXPECT_EQ(2, x);
}

TEST(TupleLayout, SameTypeEmptyElementsDistinct)
{
  // 标准要求：同一 tuple 中同类型空元素具有不同地址（MSVC 传统布局合并为 1）
  cxx14::tuple<Empty, Empty> t;
  const void *p0 = &cxx14::get<0>(t);
  const void *p1 = &cxx14::get<1>(t);
  EXPECT_TRUE(p0 != p1);
#if defined(_MSC_VER)
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<Empty, Empty>));
#else
  EXPECT_EQ(static_cast<std::size_t>(2), sizeof(cxx14::tuple<Empty, Empty>));
  EXPECT_EQ(static_cast<std::size_t>(3),
            sizeof(cxx14::tuple<Empty, Empty, Empty>));
#endif
  (void)p0;
  (void)p1;
}

TEST(TupleLayout, NonEmptySizes)
{
  // 基本尺寸公式（与对齐无关的安全断言）
  EXPECT_EQ(sizeof(char), sizeof(cxx14::tuple<char>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int>));
  EXPECT_EQ(sizeof(double), sizeof(cxx14::tuple<double>));
  EXPECT_EQ(static_cast<std::size_t>(2), sizeof(cxx14::tuple<char, char>));
  EXPECT_EQ(static_cast<std::size_t>(2) * sizeof(double),
            sizeof(cxx14::tuple<double, double>));
  EXPECT_EQ(static_cast<std::size_t>(2) * sizeof(int),
            sizeof(cxx14::tuple<int, int>));
  EXPECT_EQ(static_cast<std::size_t>(4) * sizeof(int),
            sizeof(cxx14::tuple<int, int, int, int>));
  EXPECT_EQ(static_cast<std::size_t>(8) * sizeof(int),
            sizeof(cxx14::tuple<int, int, int, int, int, int, int, int>));

  // 非空元素类型（含成员）
  EXPECT_EQ(sizeof(NonEmpty), sizeof(cxx14::tuple<NonEmpty>));
  EXPECT_EQ(static_cast<std::size_t>(2) * sizeof(NonEmpty),
            sizeof(cxx14::tuple<NonEmpty, NonEmpty>));

  // const 元素：尺寸同底层类型
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<const int>));
  EXPECT_EQ(sizeof(double), sizeof(cxx14::tuple<const double>));

  // 引用元素：实现为指针存储（与 std 一致的可观察尺寸）
  EXPECT_EQ(sizeof(int *), sizeof(cxx14::tuple<int &>));

  // 嵌套非空
  EXPECT_EQ(static_cast<std::size_t>(2) * sizeof(int),
            sizeof(cxx14::tuple<cxx14::tuple<int>, int>));
}

TEST(TupleLayout, Alignment)
{
  // tuple 自身满足元素的自然对齐（取地址是 int 对齐）
  cxx14::tuple<char, int> t('a', 7);
  const std::size_t addr =
      reinterpret_cast<std::size_t>(&cxx14::get<1>(t));
  EXPECT_EQ(static_cast<std::size_t>(0), addr % sizeof(int));
}
