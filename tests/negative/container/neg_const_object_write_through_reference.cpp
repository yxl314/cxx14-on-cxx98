// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：const 容器的 operator[] 返回 const_reference，经其写元素必须
// 编译失败（C++14 [sequence.reqmts]：const 对象只读；const 重载不得返回
// 可写引用）。const 传播错位会让 const 对象被静默改写。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  const cxx14::vector<int> &cv = v;
  cv[0] = 7; // NEG-LINE: const 重载必须返回 const_reference，不得写穿
  return 0;
}

// NEG-EXPECT: read-only|cannot assign|discards qualifiers|assignment of read-only
