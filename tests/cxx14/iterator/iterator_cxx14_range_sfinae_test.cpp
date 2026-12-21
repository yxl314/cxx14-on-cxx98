// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator · C++14 标准模式 · B9 非 range 的 begin/end 保持 SFINAE 失败
// （铁面测试整改迁移：原位于 tests/regression/iterator/hunt_ex_b9_b6_test.cpp
// 的条件编译探针，现改为无条件 C++14 精确断言）。
//
// 契约：`docs/test-contract/iterator.md`；证据见
// `docs/验证/1.1.5/iterator.md`（铁面测试整改节）。只经公开聚合头。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include <gtest/gtest.h>

namespace
{

struct member_only_range
{
  int data[3];
  member_only_range()
  {
    data[0] = 1;
    data[1] = 2;
    data[2] = 3;
  }
  int* begin() { return data; }
  int* end() { return data + 3; }
};

struct not_a_range
{
  int x;
};

// SFINAE 探针：可调用时 sizeof(表达式) 为指针大小（>1），不可调用时因重载
// 替换失败落入选定返回类型 char（1）。
struct probe_yes
{
  char pad[2];
};
struct probe_no
{
  char pad;
};

template <typename T>
probe_yes has_cxx14_begin(char (*)[sizeof(decltype(cxx14::begin(*(T*)0)))]);
template <typename T>
probe_no has_cxx14_begin(...);

template <typename T>
probe_yes has_cxx14_end(char (*)[sizeof(decltype(cxx14::end(*(T*)0)))]);
template <typename T>
probe_no has_cxx14_end(...);

static_assert(sizeof(has_cxx14_begin<member_only_range>(0)) == 2,
              "B9: 成员-only range 必须命中 cxx14::begin");
static_assert(sizeof(has_cxx14_end<member_only_range>(0)) == 2,
              "B9: 成员-only range 必须命中 cxx14::end");
static_assert(sizeof(has_cxx14_begin<not_a_range>(0)) == 1,
              "B9: 非 range 的 cxx14::begin 必须保持 SFINAE 失败（非硬错误）");
static_assert(sizeof(has_cxx14_end<not_a_range>(0)) == 1,
              "B9: 非 range 的 cxx14::end 必须保持 SFINAE 失败（非硬错误）");
static_assert(sizeof(has_cxx14_begin<int[3]>(0)) == 2,
              "B9: 数组必须命中 cxx14::begin 数组重载");

} // namespace

TEST(IteratorCxx14RangeSfinae, NonRangeBeginEndStaysSfinaeFriendly)
{
  member_only_range values;
  EXPECT_EQ(values.data, cxx14::begin(values));
  EXPECT_EQ(values.data + 3, cxx14::end(values));
  EXPECT_EQ(2, (int)sizeof(has_cxx14_begin<member_only_range>(0)));
  EXPECT_EQ(2, (int)sizeof(has_cxx14_end<member_only_range>(0)));
  EXPECT_EQ(1, (int)sizeof(has_cxx14_begin<not_a_range>(0)));
  EXPECT_EQ(1, (int)sizeof(has_cxx14_end<not_a_range>(0)));
  EXPECT_EQ(2, (int)sizeof(has_cxx14_begin<int[3]>(0)));
}
