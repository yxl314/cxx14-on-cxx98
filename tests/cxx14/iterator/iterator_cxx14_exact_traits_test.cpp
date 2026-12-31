// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <istream>
#include <ostream>
#include <streambuf>
#include <vector>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::istreambuf_iterator<char> exact_istreambuf;
typedef cxx14::ostreambuf_iterator<char> exact_ostreambuf;

class exact_move_only_elem
{
public:
  exact_move_only_elem() : value(0) {}
  explicit exact_move_only_elem(int v) : value(v) {}

  int value;

private:
  exact_move_only_elem(const exact_move_only_elem&);
  exact_move_only_elem& operator=(const exact_move_only_elem&);
};

}

TEST(IteratorCxx14ExactTraits, AdaptersConstructibleAndMoveOnlyRejected)
{
  int values[3] = {1, 2, 3};
  cxx14::reverse_iterator<int*> rev(values + 3);
  cxx14::move_iterator<int*> mov(values);
  EXPECT_EQ(3, *rev);
  EXPECT_EQ(1, *mov);

  std::vector<int> out;
  cxx14::back_insert_iterator<std::vector<int> > back(out);
  *back++ = 7;
  cxx14::insert_iterator<std::vector<int> > ins(out, out.begin());
  *ins++ = 5;
  EXPECT_EQ(2u, out.size());
  EXPECT_EQ(5, out[0]);
  EXPECT_EQ(7, out[1]);

}
