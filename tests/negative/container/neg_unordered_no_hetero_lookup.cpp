// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 无序容器异构查找是 C++20，不提供（B 类边界：仅有序容器支持 is_transparent）。
// NEG-EXPECT: no matching function|no viable conversion|no matching member function
#include <cxx14/container/container.hpp>

struct strict_key
{
};

int main()
{
  cxx14::unordered_map<strict_key, int, cxx14::hash<strict_key> > m;
  const char *probe = "x";
  return m.find(probe) == m.end() ? 0 : 1; // NEG-LINE
}
