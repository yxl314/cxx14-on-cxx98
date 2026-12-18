// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：容器本身没有布尔转换（C++14 容器公开面亦无 operator bool /
// safe-bool；`if (v)` 应改用 `!v.empty()`）。与 `vector<bool>::reference` 的
// 隐式 bool 转换（C++14 std 即隐式）区分。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v;
  if (v) { } // NEG-LINE: 容器无 bool 转换
  return 0;
}

// NEG-EXPECT: could not convert|not contextually convertible|no viable conversion|cannot convert|no match for|invalid conversion
