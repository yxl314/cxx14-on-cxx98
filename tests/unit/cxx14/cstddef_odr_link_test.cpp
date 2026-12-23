// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 尺寸/对齐类型（cstddef）单元测试 · 1.1.9 声明与链接 ODR 回归
// （纯 C++98 主交付档）。
//
// 契约行：`docs/test-contract/cxx14.md` §1 #19（`<cxx14/cstddef.hpp>` 公开面：
// `cxx14::size_t`/`cxx14::ptrdiff_t` 与宿主 `::std::size_t`/`::std::ptrdiff_t`
// 同一类型（using 转发）、`cxx14::max_align_t` 独立 POD 对齐载体、`offsetof`
// 转发宿主宏）。
//
// 1.1.9 声明与链接口径（本 TU 锁定）：
//   * 公开面只有 `using` 转发与唯一类型定义（`max_align_t` 定义在 compiler 轴），
//     没有函数/变量/模板/静态数据成员/占位符/默认实参/`extern template`/
//     `inline` 变量 —— 因此**没有类外定义 / 显式实例化 / 占位符链接缺口**，
//     2-TU 链接成功与实体身份一致即证明 ODR 满足；
//   * `cxx14::size_t`/`ptrdiff_t` 与宿主类型同型（指针双向传参编译期即同型证明）；
//   * `cxx14::max_align_t` 在 C++98 档是 `cxx14::` 下唯一实体：跨 TU 传指针、
//     `sizeof`、对齐探针与 `offsetof` 一致；
//   * `offsetof` 为宿主宏：跨 TU 对同一布局计算一致；
//   * 主 TU 先 `<cxx14/cstddef.hpp>` 后 `<cstddef>`；辅助 TU 先 `<cstddef>` 后
//     `<cxx14/cstddef.hpp>`，两种 include 顺序跨 TU 混链无冲突。
//
// 2-TU 约定：本文件（主 TU）+ `cstddef_odr_link_test_tu2.cpp`（辅助 TU，由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。只使用公开
// 聚合头，不引用实现细节名（铁面测试规范 R14），不做条件编译分支。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>

#include <cstddef>

namespace
{

// 对齐探针：char 前缀 + cxx14::max_align_t 的偏移即其 ABI 对齐（C++98 无
// alignof，沿用 cstddef 既有测试的对齐探针口径）。
struct align_probe
{
  char prefix;
  cxx14::max_align_t value;
};

struct align_probe_pointer
{
  char prefix;
  void *value;
};

// offsetof 探针：多种标量成员，验证宿主宏转发与布局跨 TU 一致。
struct offset_probe
{
  char first;
  int second;
  long third;
  double fourth;
};

} // namespace

namespace cstddef_odr98
{

// 辅助 TU `cstddef_odr_link_test_tu2.cpp` 提供的身份 / 布局读取函数。
cxx14::max_align_t *max_align_identity_tu2(cxx14::max_align_t *p);
cxx14::size_t *size_identity_tu2(cxx14::size_t *p);
cxx14::ptrdiff_t *diff_identity_tu2(cxx14::ptrdiff_t *p);
::size_t *host_size_identity_tu2(::size_t *p);
::ptrdiff_t *host_diff_identity_tu2(::ptrdiff_t *p);
::size_t max_align_sizeof_tu2();
::size_t max_align_member_offset_tu2();
::size_t offsetof_second_tu2();
::size_t offsetof_third_tu2();
::size_t offsetof_fourth_tu2();

} // namespace cstddef_odr98

// 契约 #19：size_t/ptrdiff_t 为 using 转发 —— 与宿主 ::size_t/::ptrdiff_t 同型；
// 指针双向传参在编译期即要求同一类型，链接后地址往返一致。
// CONTRACT: cxx14:19
TEST(CstddefOdrLink, SizeAndDifferenceAliasesMatchHostAcrossTUs)
{
  cxx14::size_t lib_from_host = 0;
  ::size_t *host_view = cstddef_odr98::host_size_identity_tu2(&lib_from_host);
  EXPECT_EQ(&lib_from_host, host_view);

  ::size_t host_size = 0;
  cxx14::size_t *lib_view = cstddef_odr98::size_identity_tu2(&host_size);
  EXPECT_EQ(&host_size, lib_view);

  cxx14::ptrdiff_t lib_diff = 0;
  ::ptrdiff_t *host_diff_view =
      cstddef_odr98::host_diff_identity_tu2(&lib_diff);
  EXPECT_EQ(&lib_diff, host_diff_view);

  ::ptrdiff_t host_diff = 0;
  cxx14::ptrdiff_t *lib_diff_view =
      cstddef_odr98::diff_identity_tu2(&host_diff);
  EXPECT_EQ(&host_diff, lib_diff_view);

  EXPECT_EQ(sizeof(::size_t), sizeof(cxx14::size_t));
  EXPECT_EQ(sizeof(::ptrdiff_t), sizeof(cxx14::ptrdiff_t));
  EXPECT_TRUE(static_cast<cxx14::size_t>(-1) > 0);
  EXPECT_TRUE(static_cast<cxx14::ptrdiff_t>(-1) < 0);
}

// 契约 #19：max_align_t 是 cxx14:: 下唯一对齐载体类型 —— 跨 TU 同一类型实体
// （指针往返）、sizeof 一致、对齐探针偏移一致且覆盖普通对象指针对齐。
// CONTRACT: cxx14:19
TEST(CstddefOdrLink, MaxAlignEntityAndLayoutAgreeAcrossTUs)
{
  cxx14::max_align_t object = cxx14::max_align_t();
  cxx14::max_align_t *same =
      cstddef_odr98::max_align_identity_tu2(&object);
  EXPECT_EQ(&object, same);

  EXPECT_EQ(sizeof(cxx14::max_align_t),
            cstddef_odr98::max_align_sizeof_tu2());

  const ::size_t alignment = offsetof(align_probe, value);
  EXPECT_GT(alignment, 0u);
  EXPECT_EQ(alignment, cstddef_odr98::max_align_member_offset_tu2());
  EXPECT_GE(alignment, offsetof(align_probe_pointer, value));
  EXPECT_EQ(0u, sizeof(cxx14::max_align_t) % alignment);
}

// 契约 #19：offsetof 转发宿主 C 标准宏 —— 跨 TU 对同一标准布局类型计算一致，
// 且成员偏移单调、落在对象尺寸内。
// CONTRACT: cxx14:19
TEST(CstddefOdrLink, OffsetofMacroAgreesAcrossTUs)
{
  const ::size_t second = offsetof(offset_probe, second);
  const ::size_t third = offsetof(offset_probe, third);
  const ::size_t fourth = offsetof(offset_probe, fourth);

  EXPECT_EQ(second, cstddef_odr98::offsetof_second_tu2());
  EXPECT_EQ(third, cstddef_odr98::offsetof_third_tu2());
  EXPECT_EQ(fourth, cstddef_odr98::offsetof_fourth_tu2());
  EXPECT_LT(second, third);
  EXPECT_LT(third, fourth);
  EXPECT_LT(fourth, sizeof(offset_probe));
}

// 契约 #19：主 TU（库头在前）与辅助 TU（宿主 <cstddef> 在前）两种 include
// 顺序跨 TU 混链 —— 类型身份、尺寸、对齐探针、offsetof 全部一致（无重复定义 /
// 无 ODR 冲突）。
// CONTRACT: cxx14:19
TEST(CstddefOdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)
{
  EXPECT_EQ(sizeof(cxx14::max_align_t),
            cstddef_odr98::max_align_sizeof_tu2());
  EXPECT_EQ(offsetof(align_probe, value),
            cstddef_odr98::max_align_member_offset_tu2());
  EXPECT_EQ(offsetof(offset_probe, fourth),
            cstddef_odr98::offsetof_fourth_tu2());

  cxx14::size_t value = 7;
  ::size_t *roundtrip = cstddef_odr98::host_size_identity_tu2(&value);
  EXPECT_EQ(&value, roundtrip);
  EXPECT_EQ(static_cast< ::size_t>(7), *roundtrip);
}
