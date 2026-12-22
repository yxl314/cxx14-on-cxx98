// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（D 类：[func.search] 默认搜索器是 C++17 设施 —— 本移植不提供）。
#include <cxx14/functional/functional.hpp>

int main()
{
  // NEG-EXPECT: default_searcher.*(not a member|no member|not declared)|no member named
  // NEG-LINE: cxx14 不提供 default_searcher（C++17 [func.search]）
  cxx14::default_searcher<const char *> __s("ab");
  (void)__s;
  return 0;
}
