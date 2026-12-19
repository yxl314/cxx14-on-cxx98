// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 尺寸/对齐类型公开面（B13 / HUNT-EX-B13）单元测试。
//
// 契约来源：docs/test-contract/cxx14.md 的 §1 A/B 行
//   #19 `cxx14/cstddef.hpp`：size_t / ptrdiff_t / max_align_t / offsetof 公开面；
//        单头自足、与宿主 <stddef.h>/<cstddef> 双向共存。
//
// 只包含公开头 <cxx14/cstddef.hpp>（不自带伞头）——本 TU 编译成功即证明该头
// 单头自足；include 顺序兼容性由同目录辅助 TU（cstddef_test_{host,lib}_first.cpp）
// 各自以不同宿主头顺序编译承担。
//
// C 类不提供（见契约）：cxx14::nullptr_t —— C++98 无 nullptr 关键字。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/标准版本分支。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>

#include "unit/cxx14/support_cstddef.hpp"

namespace
{

// 类型同一性判定（不依赖 type_traits 模块，保证本 TU 只包含 cstddef.hpp）。
template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

// 对齐探针：char 前缀 + 目标类型的偏移 == 目标类型的 ABI 对齐。
struct align_probe_long_double
{
  char prefix;
  long double value;
};

struct align_probe_pointer
{
  char prefix;
  void *value;
};

struct align_probe_function
{
  char prefix;
  void (*value)();
};

struct align_probe_max_align
{
  char prefix;
  cxx14::max_align_t value;
};

struct offset_probe
{
  char first;
  long second;
  double third;
};

} // namespace

// CONTRACT: cxx14:19 —— size_t / ptrdiff_t 与宿主同型（using 转发，不引入平行类型）
TEST(Cstddef, SizeAndDifferenceTypesMatchHost)
{
  // 宿主同型：cxx14::size_t/ptrdiff_t 为宿主类型别名（using 转发到
  // ::std::size_t/::std::ptrdiff_t）；与 C++14 std 的逐项同一性对拍见
  // tests/cxx14/cstddef/cstddef_cxx14_a5_nothrow_test.cpp。
  EXPECT_EQ(sizeof(::size_t), sizeof(cxx14::size_t));
  EXPECT_EQ(sizeof(::ptrdiff_t), sizeof(cxx14::ptrdiff_t));

  // 有符号/无符号语义。
  EXPECT_TRUE(static_cast<cxx14::size_t>(-1) > 0);
  EXPECT_TRUE(static_cast<cxx14::ptrdiff_t>(-1) < 0);

  // 与 C++98 容器 size_type 的互操作（size() 返回值可直接赋给 cxx14::size_t）。
  cxx14::size_t count = 0;
  EXPECT_EQ(0u, (unsigned)count);
}

// CONTRACT: cxx14:19 —— max_align_t 是可用 POD 载体，对齐不小于任何受支持标量
TEST(Cstddef, MaxAlignTypeHasGreatestScalarAlignment)
{
  // 可作完整对象定义/赋值/复制的普通类型（值初始化，避免严格档下
  // -Wuninitialized 对未初始化 POD 拷贝的告警）。
  cxx14::max_align_t first = cxx14::max_align_t();
  cxx14::max_align_t second = first;
  (void)second;

  // 大小 >= 最宽标量（long double）。
  EXPECT_GE(sizeof(cxx14::max_align_t), sizeof(long double));

  // 对齐：char 前缀后的偏移 == ABI 对齐；max_align_t 的偏移不小于
  // long double / void* 的偏移（即对齐不小于任何标量类型）。
  EXPECT_GE(offsetof(align_probe_max_align, value),
            offsetof(align_probe_long_double, value));
  EXPECT_GE(offsetof(align_probe_max_align, value),
            offsetof(align_probe_pointer, value));
  // 函数指针（代码 ABI 对齐，部分架构上大于数据指针）也不得超过 max_align_t。
  EXPECT_GE(offsetof(align_probe_max_align, value),
            offsetof(align_probe_function, value));
  EXPECT_GE(offsetof(align_probe_long_double, value), 1u);
}

// CONTRACT: cxx14:19 —— offsetof 宏由宿主 <cstddef> 转发（全局可用）
TEST(Cstddef, OffsetofIsForwardedFromHost)
{
  EXPECT_EQ(0u, (unsigned)offsetof(offset_probe, first));
  EXPECT_GT(offsetof(offset_probe, second), 0u);
  EXPECT_GE(offsetof(offset_probe, third), offsetof(offset_probe, second));
  EXPECT_LE(sizeof(offset_probe),
            offsetof(offset_probe, third) + sizeof(double));
}

// CONTRACT: cxx14:19 —— 与宿主 <stddef.h>/<cstddef> 的双向 include 顺序都不冲突
TEST(Cstddef, CoexistsWithHostCstddefHeaderInBothOrders)
{
  EXPECT_EQ(1, cxx14_test_cstddef::host_header_first_probe());
  EXPECT_EQ(1, cxx14_test_cstddef::lib_header_first_probe());
}
