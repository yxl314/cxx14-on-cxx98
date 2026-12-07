// ===========================================================================
// sequence_vector_insert_return_test.cpp —— F-01 回归：C++14
// `vector::insert(const_iterator, size_type, const value_type&)` 与
// `vector::insert(const_iterator, first, last)` 必须返回 iterator（指向首个
// 插入元素；区间为空/n==0 时返回原 position）。
//
// 缺陷（task-24 狩猎发现，P2）：两重载返回 void，合法 C++14 代码
//   `it = v.insert(pos, n, x);` 编译失败（cxx14 与 std::vector 的源码兼容缺口）；
//   c++98 形参的 iterator 重载同样返回 void。修复见 include/cxx14/container/vector.hpp。
//
// 覆盖：填充插入（首/中/尾、n==0、扩容路径）、区间插入（指针/双向迭代器/
// 空区间）、const_iterator 实参、返回值后续元素完整性；并顺带检查 vector<bool>
// 的同名重载（原本已正确，防回归）。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/container/container.hpp>

#include <cstddef>
#include <list>

namespace
{

typedef cxx14::vector<int> VI;

static void expect_seq(const VI &__v, const int *__expected, std::size_t __n)
{
  ASSERT_EQ(__v.size(), __n);
  for (std::size_t __i = 0; __i < __n; ++__i)
    EXPECT_EQ(__v[__i], __expected[__i]) << "index " << __i;
}

TEST(VectorInsertReturn, FillMiddle)
{
  VI __v;
  for (int __i = 0; __i < 5; ++__i) __v.push_back(__i * 10);
  const int __expected[] = {0, 10, 7, 7, 7, 20, 30, 40};
  VI::iterator __it = __v.insert(__v.begin() + 2, (std::size_t)3, 7);
  ASSERT_EQ(__it - __v.begin(), 2);
  EXPECT_EQ(*__it, 7);
  expect_seq(__v, __expected, sizeof(__expected) / sizeof(__expected[0]));
  // 返回的迭代器必须可继续遍历（指向的是真实元素，不是悬空副本）
  EXPECT_EQ(*(__it + 1), 7);
  EXPECT_EQ(*(__it + 2), 7);
  EXPECT_EQ(*(__it + 3), 20);
}

TEST(VectorInsertReturn, FillBeginEnd)
{
  VI __v;
  for (int __i = 0; __i < 3; ++__i) __v.push_back(__i);
  VI::iterator __it = __v.insert(__v.begin(), (std::size_t)2, 9);
  EXPECT_EQ(__it, __v.begin());
  EXPECT_EQ(*__it, 9);

  VI::iterator __it2 = __v.insert(__v.end(), (std::size_t)2, 8);
  EXPECT_EQ(__it2, __v.end() - 2);
  EXPECT_EQ(*__it2, 8);
  EXPECT_EQ(*(__it2 + 1), 8);
  const int __expected[] = {9, 9, 0, 1, 2, 8, 8};
  expect_seq(__v, __expected, sizeof(__expected) / sizeof(__expected[0]));
}

TEST(VectorInsertReturn, FillZeroReturnsPosition)
{
  VI __v;
  for (int __i = 0; __i < 4; ++__i) __v.push_back(__i);
  VI::const_iterator __pos = __v.begin() + 2;
  VI::iterator __it = __v.insert(__pos, (std::size_t)0, 42);
  EXPECT_EQ(__it, __pos);
  EXPECT_EQ(__it - __v.begin(), 2);
  EXPECT_EQ(__v.size(), (std::size_t)4);
}

TEST(VectorInsertReturn, FillReallocationPath)
{
  VI __v;  // capacity 恰好等于 size：插入必然扩容
  __v.push_back(1);
  __v.push_back(2);
  VI::iterator __it = __v.insert(__v.begin(), (std::size_t)2, 0);
  ASSERT_EQ(__it - __v.begin(), 0);
  EXPECT_EQ(*__it, 0);
  const int __expected[] = {0, 0, 1, 2};
  expect_seq(__v, __expected, sizeof(__expected) / sizeof(__expected[0]));
}

TEST(VectorInsertReturn, RangeWithPointers)
{
  VI __v;
  for (int __i = 0; __i < 4; ++__i) __v.push_back(__i);
  int __arr[3] = {7, 8, 9};
  VI::iterator __it = __v.insert(__v.begin() + 1, __arr, __arr + 3);
  ASSERT_EQ(__it - __v.begin(), 1);
  EXPECT_EQ(*__it, 7);
  const int __expected[] = {0, 7, 8, 9, 1, 2, 3};
  expect_seq(__v, __expected, sizeof(__expected) / sizeof(__expected[0]));
}

TEST(VectorInsertReturn, RangeWithBidirectionalIterator)
{
  VI __v;
  for (int __i = 0; __i < 3; ++__i) __v.push_back(__i);
  std::list<int> __l;
  __l.push_back(5);
  __l.push_back(6);
  VI::iterator __it = __v.insert(__v.end() - 1, __l.begin(), __l.end());
  ASSERT_EQ(__it - __v.begin(), 2);
  EXPECT_EQ(*__it, 5);
  const int __expected[] = {0, 1, 5, 6, 2};
  expect_seq(__v, __expected, sizeof(__expected) / sizeof(__expected[0]));
}

TEST(VectorInsertReturn, RangeEmptyReturnsPosition)
{
  VI __v;
  for (int __i = 0; __i < 3; ++__i) __v.push_back(__i);
  int *__p = 0;
  VI::const_iterator __pos = __v.begin() + 1;
  VI::iterator __it = __v.insert(__pos, __p, __p);
  EXPECT_EQ(__it, __pos);
  EXPECT_EQ(__v.size(), (std::size_t)3);
}

TEST(VectorInsertReturn, ConstIteratorArgument)
{
  VI __v;
  for (int __i = 0; __i < 4; ++__i) __v.push_back(__i);
  const VI &__cv = __v;
  VI::iterator __it = __v.insert(__cv.begin() + 2, (std::size_t)2, 6);
  EXPECT_EQ(__it - __v.begin(), 2);
  EXPECT_EQ(*__it, 6);
  int __arr[1] = {7};
  VI::iterator __it2 = __v.insert(__cv.begin(), __arr, __arr + 1);
  EXPECT_EQ(__it2, __v.begin());
  EXPECT_EQ(*__it2, 7);
}

// vector<bool> 的同名重载原本即返回 iterator：防止修复误伤。
TEST(VectorInsertReturn, VectorBoolStillReturnsIterator)
{
  cxx14::vector<bool> __v(3, true);
  cxx14::vector<bool>::iterator __it =
      __v.insert(__v.begin() + 1, (std::size_t)2, false);
  EXPECT_EQ(__it - __v.begin(), 1);
  EXPECT_FALSE(*__it);
  EXPECT_EQ(__v.size(), (std::size_t)5);
  bool __arr[1] = {true};
  cxx14::vector<bool>::iterator __it2 = __v.insert(__v.end(), __arr, __arr + 1);
  EXPECT_EQ(__it2, __v.end() - 1);
  EXPECT_TRUE(*__it2);
}

}  // namespace
