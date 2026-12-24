// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
//
// utility · 1.1.10 T0-属性（默认构造约束，C++14 标准模式负向用例）
//
// 契约点：utility:2 / BUG-UTILITY-009 修复回归。语义：元素默认构造为 `explicit`
// 时，C++14 档 `pair()` 默认构造按 GCC 6.4 `stl_pair.h:211-230` 为 explicit
// 模板，`pair<explicit_default_element,int> p = {};` 的 copy-list-initialization
// 必须被拒绝（`pair<...> p;` 直接默认初始化仍可用，见正向矩阵测试）。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: explicit constructor|explicit in copy-initialization|converting to
#include <cxx14/utility/utility.hpp>

struct explicit_default_element
{
  explicit explicit_default_element() : value(0) {}
  int value;
};

void neg_cxx14_pair_default_ctor_explicit_element_copy_list()
{
  cxx14::pair<explicit_default_element, int> value = {}; // NEG-LINE: 显式默认构造元素使 pair 默认构造为 explicit，copy-list-init 被拒
  (void)value;
}
