// ===========================================================================
// src/tests/unit/container/interop_host_std_container_test.cpp
//
// 正向互操作回归（BUG-CONTAINER-SEQ-001 修复面）：cxx14 容器区间构造/assign/
// insert 必须接受**宿主 std 迭代器**（含 std::istream_iterator 这类 input
// 迭代器；其 iterator_category 是 ::std::input_iterator_tag）。
// 覆盖：std::istream_iterator<int> → cxx14::vector/list/deque 区间构造、
//       assign、insert；std::vector/ std::list 迭代器 → cxx14 容器；
//       cxx14::copy 从宿主 input 迭代器拷入 cxx14 容器。
// 反向（宿主 std 容器构造拒绝 cxx14 迭代器）属 C++98 语言级 B 类边界，不修。
// ===========================================================================
#include <cxx14/container/container.hpp>
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <iterator>
#include <list>
#include <sstream>
#include <vector>

// ---------------------------------------------------------------------------
// std::istream_iterator（input）→ cxx14::vector
// ---------------------------------------------------------------------------
TEST(HostStdInteropContainer, VectorFromIstreamIterator)
{
  std::istringstream input("1 2 3 4 5");
  std::istream_iterator<int> __first(input), __last;
  cxx14::vector<int> __v(__first, __last);
  ASSERT_EQ(5u, __v.size());
  EXPECT_EQ(1, __v[0]);
  EXPECT_EQ(5, __v[4]);
}

// ---------------------------------------------------------------------------
// std::istream_iterator（input）→ cxx14::list
// ---------------------------------------------------------------------------
TEST(HostStdInteropContainer, ListFromIstreamIterator)
{
  std::istringstream input("7 8 9");
  std::istream_iterator<int> __first(input), __last;
  cxx14::list<int> __l(__first, __last);
  ASSERT_EQ(3u, __l.size());
  EXPECT_EQ(7, __l.front());
  EXPECT_EQ(9, __l.back());
}

// ---------------------------------------------------------------------------
// std::istream_iterator（input）→ cxx14::deque
// ---------------------------------------------------------------------------
TEST(HostStdInteropContainer, DequeFromIstreamIterator)
{
  std::istringstream input("10 20 30");
  std::istream_iterator<int> __first(input), __last;
  cxx14::deque<int> __d(__first, __last);
  ASSERT_EQ(3u, __d.size());
  EXPECT_EQ(10, __d[0]);
  EXPECT_EQ(30, __d[2]);
}

// ---------------------------------------------------------------------------
// 区间 assign（host input → cxx14 容器）
// ---------------------------------------------------------------------------
TEST(HostStdInteropContainer, AssignFromIstreamIterator)
{
  std::istringstream input("4 5 6 7");
  std::istream_iterator<int> __first(input), __last;
  cxx14::vector<int> __v;
  __v.assign(__first, __last);
  ASSERT_EQ(4u, __v.size());
  EXPECT_EQ(4, __v[0]);
  EXPECT_EQ(7, __v[3]);

  std::istringstream __in2("11 12");
  std::istream_iterator<int> __f2(__in2), __l2;
  cxx14::list<int> __l;
  __l.assign(__f2, __l2);
  EXPECT_EQ(2u, __l.size());
  EXPECT_EQ(11, __l.front());
}

// ---------------------------------------------------------------------------
// 区间 insert（host input → cxx14 容器）
// ---------------------------------------------------------------------------
TEST(HostStdInteropContainer, InsertFromIstreamIterator)
{
  std::istringstream input("2 3");
  std::istream_iterator<int> __first(input), __last;
  cxx14::vector<int> __v;
  __v.push_back(1);
  __v.insert(__v.end(), __first, __last);
  ASSERT_EQ(3u, __v.size());
  EXPECT_EQ(1, __v[0]);
  EXPECT_EQ(2, __v[1]);
  EXPECT_EQ(3, __v[2]);
}

// ---------------------------------------------------------------------------
// 宿主 std 随机访问/双向迭代器 → cxx14 容器（区间构造 / cxx14::copy）
// ---------------------------------------------------------------------------
TEST(HostStdInteropContainer, FromHostContainers)
{
  std::vector<int> __sv;
  __sv.push_back(1);
  __sv.push_back(2);
  __sv.push_back(3);

  cxx14::vector<int> __v(__sv.begin(), __sv.end());
  ASSERT_EQ(3u, __v.size());
  EXPECT_EQ(2, __v[1]);

  cxx14::list<int> __l(__sv.begin(), __sv.end());
  ASSERT_EQ(3u, __l.size());
  EXPECT_EQ(3, __l.back());

  cxx14::deque<int> __d(__sv.begin(), __sv.end());
  EXPECT_EQ(3u, __d.size());

  std::list<int> __sl;
  __sl.push_back(4);
  __sl.push_back(5);
  cxx14::vector<int> __v2(__sl.begin(), __sl.end());
  EXPECT_EQ(2u, __v2.size());
  EXPECT_EQ(4, __v2[0]);
}

// ---------------------------------------------------------------------------
// cxx14::copy：宿主 input 迭代器 → cxx14 容器迭代器
// ---------------------------------------------------------------------------
TEST(HostStdInteropContainer, CopyFromHostStreamIterator)
{
  std::istringstream input("9 8 7");
  std::istream_iterator<int> __first(input), __last;
  cxx14::vector<int> __v(3, 0);
  cxx14::copy(__first, __last, __v.begin());
  EXPECT_EQ(9, __v[0]);
  EXPECT_EQ(7, __v[2]);
}
