// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.10 P0-2（契约 §1 T1 / §15）：`tuple<NoDef>` 的默认构造须按元素
// `is_default_constructible` 约束参与（GCC 6.4 `tuple:555-598` `_TC2`）：
// 元素不可默认构造时零参构造不可行（std 同为拒绝）；本用例锁定修复前
// 「无约束默认构造」形态不得回归。
// NEG-STD: c++14
// NEG-EXPECT: no matching constructor|no matching function|use of deleted function|deleted|no default constructor|not viable
#include <cxx14/tuple/tuple.hpp>

struct no_default
{
  no_default() = delete;
};

int main()
{
  cxx14::tuple<no_default> t; // NEG-LINE
  (void)t;
  return 0;
}
