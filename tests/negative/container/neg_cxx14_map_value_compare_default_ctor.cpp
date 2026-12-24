// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GNU Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.10 B 类边界负向用例（契约 container-associative.md #46 注记）：
// `map/multimap::value_compare` 按 GCC 6.4 `stl_map.h:114-127` 仅提供
// protected 构造 `value_compare(const _Compare&)`（由容器 `value_comp()`
// 返回），没有默认构造 —— 对应 `is_default_constructible == false`
// （1.1.10 探针：GCC 6.4 / 宿主 ::std 均为 0）。本用例锁定该类型不可默认
// 构造；1.1.10 P0-1 只补 first_argument_type/second_argument_type/
// result_type 三个别名，不改变构造访问控制。
// NEG-STD: c++14
// NEG-EXPECT: no matching function|no matching constructor
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int>::value_compare __vc; // NEG-LINE: value_compare 不可默认构造
  (void)__vc;
  return 0;
}
