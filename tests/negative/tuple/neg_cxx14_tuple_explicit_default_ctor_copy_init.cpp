// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.10 P0-2（契约 §1 T2 / §15）：仅元素显式默认可构造时，tuple 的零参构造
// 为 explicit（GCC 6.4 `tuple:582-598`）：直接初始化可用，复制列表初始化
// `tuple<ExplDef> t = {}` 必须以「使用显式构造」被拒。
// NEG-STD: c++14
// NEG-EXPECT: explicit constructor|explicit in copy-initialization|chosen constructor is explicit|converting to
#include <cxx14/tuple/tuple.hpp>

struct explicit_default
{
  explicit explicit_default() { }
};

int main()
{
  cxx14::tuple<explicit_default> t = {}; // NEG-LINE
  (void)t;
  return 0;
}
