// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：1.1.9 声明/链接审查。
// algorithm 聚合头只把公开函数放在 `cxx14` 命名空间，绝不向全局命名空间注入
// `sort`/`min` 等名字，也不以 `using namespace std` 泄露。全局作用域写 `::sort`
// 必须无法解析（GCC 6.4 的 std::sort 只在 std 命名空间，本库同构）。
// NEG-STD: c++14
// NEG-EXPECT: not a member of '::'|no member named 'sort'|not declared in this scope|has not been declared|no matching function|no match for

#include <cxx14/algorithm/algorithm.hpp>

int main()
{
  int __values[3] = {3, 1, 2};
  ::sort(__values, __values + 3); // NEG-LINE: 全局命名空间不应有 sort
  return __values[0];
}
