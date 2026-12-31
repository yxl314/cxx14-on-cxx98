// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>

struct base
{
  virtual ~base() { }
};

struct derived : base
{
};

int main()
{
  cxx14::unique_ptr<derived[]> src(new derived[1]);
// NEG-EXPECT: (no matching function|no matching constructor|no viable|cannot convert|no match for|no type named)
// NEG-LINE: derived[] 不得转换为 base[] 的 unique_ptr（数组不协变）
  cxx14::unique_ptr<base[]> dst(cxx14::move(src));
  (void)dst;
  return 0;
}

