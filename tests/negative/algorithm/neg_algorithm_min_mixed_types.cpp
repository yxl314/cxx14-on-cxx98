// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：1.1.9 声明/链接审查（两值极值函数模板的单一类型约束）。
// 与 GCC 6.4 `std::min(const _Tp&, const _Tp&)`、本库实现一致：两个实参必须
// 推导出同一个 `_Tp`，不能像 `std::min<int>`（初始值列表形态）那样隐式转换。
// 混合类型 `cxx14::min(int, long)` 必须编译失败（不是"提供隐式转换"）。
// N1 依据（1.1.11）：C++14 [alg.min.max] 两值 min/max 要求同一 _Tp（GCC 6.4 bits/stl_algo.h 两值模板）；宿主 std::min(int,long) 对拍同样失败。
// NEG-STD: c++14
// NEG-EXPECT: no matching function|deduced conflicting types|no match for

#include <cxx14/algorithm/algorithm.hpp>

int main()
{
  int __a = 1;
  long __b = 2;
  int __r = cxx14::min(__a, __b); // NEG-LINE: int 与 long 推导冲突
  return __r + static_cast<int>(cxx14::max(__a, __b));
}
