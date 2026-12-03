// ===========================================================================
// utility_test.cpp —— utility 模块公开 API 的最小 CTest 覆盖（task-27）
//
// 18 公开模块口径中 utility 之前只被 tuple_utility 目标间接覆盖；本文件按
// “每模块至少一个公开测试目标”补齐独立入口（只 include 模块聚合头）。
// 覆盖：pair / make_pair / pair 的 tuple 接口（tuple_size/tuple_element/
// get<0>/get<1>）、piecewise_construct、index_sequence 族。
// ===========================================================================

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>

#include <cstddef>

TEST(Utility, pair_and_make_pair)
{
  cxx14::pair<int, int> __p(1, 2);
  EXPECT_EQ(__p.first, 1);
  EXPECT_EQ(__p.second, 2);

  cxx14::pair<int, int> __q = cxx14::make_pair(5, 6);
  EXPECT_EQ(__q.first, 5);
  EXPECT_EQ(__q.second, 6);

  __p = __q;
  EXPECT_EQ(__p.first, 5);
}

TEST(Utility, pair_tuple_interface)
{
  cxx14::pair<int, long> __p(7, 8L);
  const std::size_t __pair_size
      = cxx14::tuple_size<cxx14::pair<int, long> >::value;
  EXPECT_EQ(__pair_size, static_cast<std::size_t>(2));
  EXPECT_EQ(cxx14::get<0>(__p), 7);
  EXPECT_EQ(cxx14::get<1>(__p), 8L);

  const cxx14::pair<int, long> __cp(9, 10L);
  EXPECT_EQ(cxx14::get<0>(__cp), 9);
  EXPECT_EQ(cxx14::get<1>(__cp), 10L);

  typedef cxx14::tuple_element<0, cxx14::pair<int, long> >::type first_type;
  EXPECT_EQ(sizeof(first_type), sizeof(int));
}

TEST(Utility, piecewise_construct_available)
{
  // GCC <utility> 的 piecewise_construct_t：本库 pair 的 piecewise 构造暂缺
  // （见头注释 B 边界），但类型/对象本身是公开面，必须可见、可拷贝。
  cxx14::piecewise_construct_t __pc = cxx14::piecewise_construct;
  cxx14::piecewise_construct_t __copy(__pc);
  (void)__copy;
  EXPECT_GE(sizeof(cxx14::piecewise_construct_t), static_cast<std::size_t>(1));
}

TEST(Utility, index_sequence_family)
{
  typedef cxx14::make_index_sequence<3>::type __seq3;
  const std::size_t __seq3_size = cxx14::tuple_size<__seq3>::value;
  const std::size_t __seq3_at1 = cxx14::seq_at<__seq3, 1>::value;
  EXPECT_EQ(__seq3_size, static_cast<std::size_t>(3));
  EXPECT_EQ(__seq3_at1, static_cast<std::size_t>(1));

  typedef cxx14::make_integer_sequence<int, 4>::type __iseq4;
  const std::size_t __iseq4_size = cxx14::tuple_size<__iseq4>::value;
  const int __iseq4_at3 = cxx14::seq_at<__iseq4, 3>::value;
  EXPECT_EQ(__iseq4_size, static_cast<std::size_t>(4));
  EXPECT_EQ(__iseq4_at3, 3);
}
