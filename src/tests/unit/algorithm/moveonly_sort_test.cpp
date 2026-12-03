// sort 族对 move-only 元素的支持（C++14 [alg.sorting] 只要求 MoveConstructible +
// MoveAssignable；C++98 移植经 tag 移动载体表达）。F1（task-115）回归面。
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/utility/utility.hpp>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::unique_ptr<int> IP;

struct Inc
{
  bool operator()(const IP &a, const IP &b) const { return *a < *b; }
};

void fill(cxx14::vector<IP> &v, const int *vals, int n)
{
  for (int i = 0; i < n; ++i)
  {
    IP p(new int(vals[i]));
    v.push_back(cxx14::move(p)); // move-only 元素必须经 tag 载体入容器
  }
}

int deref_n(const cxx14::vector<IP> &v, int i) { return *v[i]; }

} // namespace

TEST(AlgorithmMoveOnly, sort)
{
  int vals[6] = {5, 2, 9, 1, 7, 3};
  cxx14::vector<IP> v; fill(v, vals, 6);
  cxx14::sort(v.begin(), v.end(), Inc());
  EXPECT_EQ(1, deref_n(v, 0)); EXPECT_EQ(9, deref_n(v, 5));
}

TEST(AlgorithmMoveOnly, stable_sort)
{
  int vals[5] = {3, 1, 2, 1, 3};
  cxx14::vector<IP> v; fill(v, vals, 5);
  cxx14::stable_sort(v.begin(), v.end(), Inc());
  for (int i = 0; i + 1 < 5; ++i) EXPECT_LE(deref_n(v, i), deref_n(v, i + 1));
}

TEST(AlgorithmMoveOnly, partial_sort)
{
  int vals[6] = {5, 2, 9, 1, 7, 3};
  cxx14::vector<IP> v; fill(v, vals, 6);
  cxx14::partial_sort(v.begin(), v.begin() + 3, v.end(), Inc());
  EXPECT_EQ(1, deref_n(v, 0)); EXPECT_EQ(2, deref_n(v, 1)); EXPECT_EQ(3, deref_n(v, 2));
}

TEST(AlgorithmMoveOnly, nth_element)
{
  int vals[6] = {5, 2, 9, 1, 7, 3};
  cxx14::vector<IP> v; fill(v, vals, 6);
  cxx14::nth_element(v.begin(), v.begin() + 2, v.end(), Inc());
  EXPECT_EQ(3, deref_n(v, 2)); // 第 3 小
}

TEST(AlgorithmMoveOnly, reverse_rotate)
{
  int vals[4] = {1, 2, 3, 4};
  cxx14::vector<IP> v; fill(v, vals, 4);
  cxx14::reverse(v.begin(), v.end());
  EXPECT_EQ(4, deref_n(v, 0)); EXPECT_EQ(1, deref_n(v, 3));
  // [4,3,2,1] 左旋 1 位 → [3,2,1,4]
  cxx14::rotate(v.begin(), v.begin() + 1, v.end());
  EXPECT_EQ(3, deref_n(v, 0)); EXPECT_EQ(4, deref_n(v, 3));
}

TEST(AlgorithmMoveOnly, heap_algorithms)
{
  int vals[5] = {4, 1, 5, 2, 3};
  cxx14::vector<IP> v; fill(v, vals, 5);
  cxx14::make_heap(v.begin(), v.end(), Inc());
  EXPECT_EQ(5, deref_n(v, 0));
  cxx14::sort_heap(v.begin(), v.end(), Inc());
  for (int i = 0; i + 1 < 5; ++i) EXPECT_LE(deref_n(v, i), deref_n(v, i + 1));
}
