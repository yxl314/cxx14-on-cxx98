// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.9 声明与链接审查（tuple:K15）：`piecewise_construct` 是命名空间作用域的
// `const` 常量对象（内部链接，每 TU 一份），不可赋值；本负向用例在 C++14 档对
// 其赋值，锁定"常量对象只读"边界（与 GCC 6.4 / 宿主 std 同形）。
// NEG-STD: c++14
// NEG-EXPECT: discards qualifiers|no viable overloaded|assignment of read-only
#include <cxx14/tuple/tuple.hpp>

int main()
{
  cxx14::piecewise_construct = cxx14::piecewise_construct_t(); // NEG-LINE
  return 0;
}
