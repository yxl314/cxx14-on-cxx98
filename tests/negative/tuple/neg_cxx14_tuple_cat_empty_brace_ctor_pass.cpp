// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.10 P0-1（契约 §1 T3 / §15）：`tuple_cat(t1, t2, {})` 的尾部 `{}` 不能填入
// 单/双源重载尾部的 `__tuple_ctor_pass` 默认实参形态（GCC 6.4 / std 无三参
// 形态；修复前空类默认构造公开时 `{}` 被吸收而静默编译）；本用例锁定拒绝。
// NEG-STD: c++14
// NEG-EXPECT: explicit constructor|initializer list|no matching function|no matching constructor|converting to
#include <cxx14/tuple/tuple.hpp>

int main()
{
  const cxx14::tuple<int> t1(1);
  const cxx14::tuple<long> t2(2L);
  const cxx14::tuple<int, long> r = cxx14::tuple_cat(t1, t2, {}); // NEG-LINE
  (void)r;
  return 0;
}
