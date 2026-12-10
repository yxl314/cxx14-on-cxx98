// tuple 布局 / EBO（C++98 黑盒；[tuple] 20.4.2 的布局与空基类优化观察点）。
// 契约：空 tuple 元素必须参与 EBO（tuple<tuple<>,int> 尺寸 == sizeof(int)）；同类型
// 空元素地址必须不同（MSVC 传统布局合并为 1 字节）；引用元素按指针存储。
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
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<>));

  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<Empty>));

  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<Empty, int>));
  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<int, Empty>));
  EXPECT_EQ(sizeof(double), sizeof(cxx14::tuple<Empty, double>));
  EXPECT_EQ(sizeof(void *), sizeof(cxx14::tuple<Empty, void *>));

  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<cxx14::tuple<>, int>));
  EXPECT_EQ(static_cast<std::size_t>(1), sizeof(cxx14::tuple<cxx14::tuple<> >));

  EXPECT_EQ(static_cast<std::size_t>(1),
            sizeof(cxx14::tuple<Empty, Empty2>));

  int x = 1;
  cxx14::tuple<Empty, int &> tr(Empty(), x);
  EXPECT_EQ(sizeof(void *), sizeof(tr));
  cxx14::get<1>(tr) = 2;
  EXPECT_EQ(2, x);
}

TEST(TupleLayout, SameTypeEmptyElementsDistinct)
{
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

  EXPECT_EQ(sizeof(NonEmpty), sizeof(cxx14::tuple<NonEmpty>));
  EXPECT_EQ(static_cast<std::size_t>(2) * sizeof(NonEmpty),
            sizeof(cxx14::tuple<NonEmpty, NonEmpty>));

  EXPECT_EQ(sizeof(int), sizeof(cxx14::tuple<const int>));
  EXPECT_EQ(sizeof(double), sizeof(cxx14::tuple<const double>));

  EXPECT_EQ(sizeof(int *), sizeof(cxx14::tuple<int &>));

  EXPECT_EQ(static_cast<std::size_t>(2) * sizeof(int),
            sizeof(cxx14::tuple<cxx14::tuple<int>, int>));
}

TEST(TupleLayout, Alignment)
{
  cxx14::tuple<char, int> t('a', 7);
  const std::size_t addr =
      reinterpret_cast<std::size_t>(&cxx14::get<1>(t));
  EXPECT_EQ(static_cast<std::size_t>(0), addr % sizeof(int));
}
