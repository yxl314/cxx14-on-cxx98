// ===========================================================================
// src/tests/unit/algorithm/interop_host_std_algorithm_test.cpp
//
// 正向互操作回归（BUG-ALGORITHM-001 修复面）：cxx14 算法必须接受**宿主
// std 容器迭代器**（其 iterator_category 是 ::std::*_iterator_tag）。
// 覆盖：std::vector / std::list / std::deque 迭代器 → cxx14::find_end /
//       reverse / rotate / copy / distance / advance；
// 反向（宿主 std 算法拒绝 cxx14 迭代器）是 C++98 语言级 B 类边界，不在此测、
// 也不修（见 reports/fix-host-std-iterator-interop.md）。
// ===========================================================================
#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <deque>
#include <iterator>
#include <list>
#include <sstream>
#include <vector>

namespace
{

bool is_even(int __x) { return __x % 2 == 0; }

// find_end 的谓词是二元比较
bool both_even(int __a, int __b) { return is_even(__a) && is_even(__b); }

} // namespace

// ---------------------------------------------------------------------------
// std::vector（宿主随机访问迭代器）→ 算法
// ---------------------------------------------------------------------------
TEST(HostStdInteropAlgorithm, VectorIterators)
{
  std::vector<int> __v;
  __v.push_back(1);
  __v.push_back(2);
  __v.push_back(3);
  __v.push_back(2);
  __v.push_back(3);

  std::vector<int> __pat;
  __pat.push_back(2);
  __pat.push_back(3);

  // find_end：宿主随机访问 + 宿主随机访问
  std::vector<int>::iterator __fe =
      cxx14::find_end(__v.begin(), __v.end(), __pat.begin(), __pat.end());
  ASSERT_TRUE(__fe != __v.end());
  EXPECT_EQ(2, *__fe);
  EXPECT_EQ(3, __fe - __v.begin()); // 最后一次出现（下标 3）

  // find_end 谓词版
  std::vector<int> __pat_even;
  __pat_even.push_back(2);
  __pat_even.push_back(2);
  (void)cxx14::find_end(__v.begin(), __v.end(), __pat_even.begin(),
                        __pat_even.end(), both_even);

  // reverse / rotate（宿主随机访问迭代器）
  cxx14::reverse(__v.begin(), __v.end());
  EXPECT_EQ(3, __v[0]);
  EXPECT_EQ(1, __v[4]);
  cxx14::rotate(__v.begin(), __v.begin() + 2, __v.end());
  EXPECT_EQ(3, __v[0]); // {3,2,3,2,1} 左旋 2 → {3,2,1,3,2}
  EXPECT_EQ(1, __v[2]);

  // copy：宿主 → 宿主
  std::vector<int> __dst(5, 0);
  cxx14::copy(__v.begin(), __v.end(), __dst.begin());
  EXPECT_EQ(__v[0], __dst[0]);
  EXPECT_EQ(__v[4], __dst[4]);

  // distance / advance：宿主随机访问迭代器
  EXPECT_EQ(5, static_cast<int>(cxx14::distance(__v.begin(), __v.end())));
  std::vector<int>::iterator __it = __v.begin();
  cxx14::advance(__it, 3);
  EXPECT_EQ(__v[3], *__it);
  cxx14::advance(__it, -3);
  EXPECT_EQ(__v[0], *__it);
}

// ---------------------------------------------------------------------------
// std::list（宿主双向迭代器）→ 算法
// ---------------------------------------------------------------------------
TEST(HostStdInteropAlgorithm, ListIterators)
{
  std::list<int> __l;
  __l.push_back(4);
  __l.push_back(5);
  __l.push_back(6);
  __l.push_back(5);
  __l.push_back(6);

  std::list<int> __pat;
  __pat.push_back(5);
  __pat.push_back(6);

  std::list<int>::iterator __fe =
      cxx14::find_end(__l.begin(), __l.end(), __pat.begin(), __pat.end());
  ASSERT_TRUE(__fe != __l.end());
  EXPECT_EQ(5, *__fe);

  cxx14::reverse(__l.begin(), __l.end());
  EXPECT_EQ(6, __l.front());
  EXPECT_EQ(4, __l.back());
  cxx14::rotate(__l.begin(), __l.begin(), __l.end()); // nop（middle==first）
  EXPECT_EQ(6, __l.front());

  EXPECT_EQ(5, static_cast<int>(cxx14::distance(__l.begin(), __l.end())));
  std::list<int>::iterator __it = __l.begin();
  cxx14::advance(__it, 2);
  EXPECT_EQ(6, *__it); // 反转后前三个：6,5,6
  cxx14::advance(__it, -1);
  EXPECT_EQ(5, *__it);
}

// ---------------------------------------------------------------------------
// std::deque（宿主随机访问迭代器）→ 算法
// ---------------------------------------------------------------------------
TEST(HostStdInteropAlgorithm, DequeIterators)
{
  std::deque<int> __d;
  __d.push_back(1);
  __d.push_back(2);
  __d.push_back(3);

  cxx14::reverse(__d.begin(), __d.end());
  EXPECT_EQ(3, __d[0]);
  EXPECT_EQ(1, __d[2]);
  cxx14::rotate(__d.begin(), __d.begin() + 1, __d.end());
  EXPECT_EQ(2, __d[0]);

  std::deque<int>::iterator __it = __d.begin();
  cxx14::advance(__it, 2);
  EXPECT_EQ(3, *__it); // {3,2,1} 左旋 1 → {2,1,3}；advance 2 指向 3
  EXPECT_EQ(3, static_cast<int>(cxx14::distance(__d.begin(), __d.end())));
}

// ---------------------------------------------------------------------------
// std::istream_iterator（宿主输入迭代器）→ cxx14::copy / distance / advance
// ---------------------------------------------------------------------------
TEST(HostStdInteropAlgorithm, StreamIteratorInput)
{
  // copy：宿主输入迭代器 → 宿主输出
  {
    std::istringstream input("1 2 3");
    std::istream_iterator<int> __first(input), __last;
    std::vector<int> output(3, 0);
    cxx14::copy(__first, __last, output.begin());
    EXPECT_EQ(1, output[0]);
    EXPECT_EQ(3, output[2]);
  }
  // advance / next：宿主输入迭代器
  {
    std::istringstream input("10 20 30 40");
    std::istream_iterator<int> __it(input);
    cxx14::advance(__it, 2);
    EXPECT_EQ(30, *__it);
    std::istream_iterator<int> __n = cxx14::next(__it);
    EXPECT_EQ(40, *__n);
  }
  // distance：宿主输入迭代器（单遍计数）
  {
    std::istringstream input("5 6 7 8");
    std::istream_iterator<int> __first(input), __last;
    EXPECT_EQ(4, static_cast<int>(cxx14::distance(__first, __last)));
  }
}

// ---------------------------------------------------------------------------
// 混合：宿主 std 迭代器 + cxx14 算法受谓词/返回值契约
// ---------------------------------------------------------------------------
TEST(HostStdInteropAlgorithm, MixedPredicates)
{
  std::vector<int> __v;
  __v.push_back(2);
  __v.push_back(4);
  __v.push_back(5);
  EXPECT_TRUE(cxx14::all_of(__v.begin(), __v.end(), is_even) == false);
  EXPECT_TRUE(cxx14::any_of(__v.begin(), __v.end(), is_even));
  std::vector<int> __even(2, 0);
  (void)cxx14::copy_if(__v.begin(), __v.end(), __even.begin(), is_even);
  (void)__even;
}
