// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（D 类：C++14 不提供、C++17 才有的接口 —— 本移植不实现 not_fn）。
#include <cxx14/functional/functional.hpp>

struct NegLess
{
  bool operator()(int __a, int __b) const { return __a < __b; }
};

int main()
{
  NegLess __less;
  // NEG-EXPECT: not_fn.*(not a member|no member|not declared)
  // NEG-LINE: cxx14 不提供 not_fn（[func.not_fn] 是 C++17 设施）
  bool __r = cxx14::not_fn(__less)(1, 2);
  return __r ? 0 : 1;
}
