// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstddef 模块 · 1.1.9 声明与链接 ODR 回归（C++14 标准模式正向 2-TU 测试）。
//
// 契约行：`docs/test-contract/cxx14.md` §1 #19（`<cxx14/cstddef.hpp>` 公开面：
// `cxx14::size_t`/`cxx14::ptrdiff_t` 与 `::std::size_t`/`::std::ptrdiff_t` 同一
// 类型（using 转发）、`cxx14::max_align_t` 独立 POD 对齐载体、`offsetof` 转发
// 宿主宏）。
//
// 1.1.9 声明与链接口径（本 TU 锁定）：
//   * 公开面只有 `using` 转发与唯一类型定义（`max_align_t` 定义在 compiler 轴），
//     没有函数/变量/模板/静态数据成员/占位符/默认实参/`extern template`/
//     `inline` 变量 —— 没有类外定义 / 显式实例化 / 占位符链接缺口；2-TU 链接
//     成功 + 实体身份/布局一致即证明 ODR 满足；
//   * C++14 标准模式可用标准 oracle（`std::is_same`/`std::is_pod`/`alignof`）
//     验证别名同型、POD 与对齐不弱于宿主 `std::max_align_t`；
//   * 主 TU 先 `<cxx14/cstddef.hpp>` 后 `<cstddef>`；辅助 TU 先 `<cstddef>` 后
//     `<cxx14/cstddef.hpp>`，两种 include 顺序跨 TU 混链无冲突。
//
// 2-TU 约定：本文件（主 TU）+ `cstddef_cxx14_odr_link_test_tu2.cpp`（辅助 TU，由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。只使用公开
// 聚合头与标准头，不引用实现细节名（铁面测试规范 R14），不做条件编译分支。

#include <gtest/gtest.h>

#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <type_traits>

namespace
{

struct align_probe
{
  char prefix;
  cxx14::max_align_t value;
};

struct offset_probe
{
  char first;
  int second;
  long third;
  double fourth;
};

} // namespace

namespace cstddef_odr14
{

// 辅助 TU `cstddef_cxx14_odr_link_test_tu2.cpp` 提供的身份 / 布局读取函数。
cxx14::max_align_t *max_align_identity_tu2(cxx14::max_align_t *p);
cxx14::size_t *size_identity_tu2(cxx14::size_t *p);
cxx14::ptrdiff_t *diff_identity_tu2(cxx14::ptrdiff_t *p);
std::size_t *host_size_identity_tu2(std::size_t *p);
std::ptrdiff_t *host_diff_identity_tu2(std::ptrdiff_t *p);
bool size_alias_is_std_tu2();
bool diff_alias_is_std_tu2();
bool max_align_is_pod_tu2();
std::size_t max_align_sizeof_tu2();
std::size_t max_align_alignof_tu2();
std::size_t max_align_member_offset_tu2();
std::size_t offsetof_second_tu2();
std::size_t offsetof_third_tu2();
std::size_t offsetof_fourth_tu2();

} // namespace cstddef_odr14

// 契约 #19 / 1.1.9：size_t/ptrdiff_t 为 using 转发 —— C++14 档与 std 类型同一
// （主 TU 与辅助 TU 两侧 `std::is_same` 均成立），指针双向传参编译期同型、链接
// 后地址往返一致。
// CONTRACT: cxx14:19
TEST(CstddefCxx14OdrLink, SizeAndDifferenceAliasesMatchStdAcrossTUs)
{
  EXPECT_TRUE((std::is_same<cxx14::size_t, std::size_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value));
  EXPECT_TRUE(cstddef_odr14::size_alias_is_std_tu2());
  EXPECT_TRUE(cstddef_odr14::diff_alias_is_std_tu2());

  cxx14::size_t lib_from_host = 0;
  std::size_t *host_view =
      cstddef_odr14::host_size_identity_tu2(&lib_from_host);
  EXPECT_EQ(&lib_from_host, host_view);

  std::size_t host_size = 0;
  cxx14::size_t *lib_view = cstddef_odr14::size_identity_tu2(&host_size);
  EXPECT_EQ(&host_size, lib_view);

  cxx14::ptrdiff_t lib_diff = 0;
  std::ptrdiff_t *host_diff_view =
      cstddef_odr14::host_diff_identity_tu2(&lib_diff);
  EXPECT_EQ(&lib_diff, host_diff_view);

  std::ptrdiff_t host_diff = 0;
  cxx14::ptrdiff_t *lib_diff_view =
      cstddef_odr14::diff_identity_tu2(&host_diff);
  EXPECT_EQ(&host_diff, lib_diff_view);

  EXPECT_EQ(sizeof(std::size_t), sizeof(cxx14::size_t));
  EXPECT_EQ(sizeof(std::ptrdiff_t), sizeof(cxx14::ptrdiff_t));
  EXPECT_TRUE(static_cast<cxx14::size_t>(-1) > 0);
  EXPECT_TRUE(static_cast<cxx14::ptrdiff_t>(-1) < 0);
}

// 契约 #19 / 1.1.9：max_align_t 跨 TU 同一类型实体（指针往返）、尺寸/对齐一致、
// 为 POD 且对齐不弱于宿主 std::max_align_t（B-11 口径）；对齐探针偏移与辅助
// TU 一致。
// CONTRACT: cxx14:19
TEST(CstddefCxx14OdrLink, MaxAlignEntityAndLayoutAgreeAcrossTUs)
{
  cxx14::max_align_t object;
  cxx14::max_align_t *same =
      cstddef_odr14::max_align_identity_tu2(&object);
  EXPECT_EQ(&object, same);

  EXPECT_EQ(sizeof(cxx14::max_align_t),
            cstddef_odr14::max_align_sizeof_tu2());
  EXPECT_EQ(alignof(cxx14::max_align_t),
            cstddef_odr14::max_align_alignof_tu2());
  EXPECT_TRUE((std::is_pod<cxx14::max_align_t>::value));
  EXPECT_TRUE(cstddef_odr14::max_align_is_pod_tu2());
  EXPECT_GE(alignof(cxx14::max_align_t), alignof(std::max_align_t));

  const std::size_t alignment = offsetof(align_probe, value);
  EXPECT_EQ(alignment, cstddef_odr14::max_align_member_offset_tu2());
  EXPECT_EQ(0u, alignment % alignof(cxx14::max_align_t));
}

// 契约 #19：offsetof 转发宿主 C 标准宏 —— 跨 TU 对同一标准布局类型计算一致，
// 且成员偏移单调、落在对象尺寸内。
// CONTRACT: cxx14:19
TEST(CstddefCxx14OdrLink, OffsetofMacroAgreesAcrossTUs)
{
  const std::size_t second = offsetof(offset_probe, second);
  const std::size_t third = offsetof(offset_probe, third);
  const std::size_t fourth = offsetof(offset_probe, fourth);

  EXPECT_EQ(second, cstddef_odr14::offsetof_second_tu2());
  EXPECT_EQ(third, cstddef_odr14::offsetof_third_tu2());
  EXPECT_EQ(fourth, cstddef_odr14::offsetof_fourth_tu2());
  EXPECT_LT(second, third);
  EXPECT_LT(third, fourth);
  EXPECT_LT(fourth, sizeof(offset_probe));
}

// 契约 #19：主 TU（库头在前）与辅助 TU（宿主 <cstddef> 在前）两种 include
// 顺序跨 TU 混链 —— 别名同型、实体身份、尺寸、对齐探针、offsetof 全部一致
// （无重复定义 / 无 ODR 冲突）。
// CONTRACT: cxx14:19
TEST(CstddefCxx14OdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)
{
  EXPECT_TRUE((std::is_same<cxx14::size_t, std::size_t>::value));
  EXPECT_TRUE((std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value));
  EXPECT_EQ(sizeof(cxx14::max_align_t),
            cstddef_odr14::max_align_sizeof_tu2());
  EXPECT_EQ(alignof(cxx14::max_align_t),
            cstddef_odr14::max_align_alignof_tu2());
  EXPECT_EQ(offsetof(align_probe, value),
            cstddef_odr14::max_align_member_offset_tu2());
  EXPECT_EQ(offsetof(offset_probe, fourth),
            cstddef_odr14::offsetof_fourth_tu2());

  cxx14::size_t value = 7;
  std::size_t *roundtrip = cstddef_odr14::host_size_identity_tu2(&value);
  EXPECT_EQ(&value, roundtrip);
  EXPECT_EQ(static_cast<std::size_t>(7), *roundtrip);
}
