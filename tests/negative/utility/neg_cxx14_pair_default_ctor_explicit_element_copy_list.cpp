// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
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

