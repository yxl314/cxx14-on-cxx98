// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：emplace 族是 B 类（最多 8 个实参，见兼容说明 §3/§4）。
// 第 9 个实参应无匹配重载 —— 证明上限真实存在而不是无限变参。
#include <cxx14/container/container.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
  cxx14::vector<Nine> v;
  v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 0~8 元定长上限
  return 0;
}

// NEG-EXPECT: no matching (function|member function)|no match for .call|no matching function for call
