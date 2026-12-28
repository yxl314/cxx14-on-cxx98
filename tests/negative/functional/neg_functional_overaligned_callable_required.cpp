// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: (no match|no matching function|no matching constructor|invalid|no viable|too many arguments|no type named|candidate template ignored|enable_if)
#include <cxx14/functional/functional.hpp>

namespace
{

struct alignas(64) over_aligned_noncallable
{
  int value;

  explicit over_aligned_noncallable(int __v = 0) : value(__v) {}
};

}

int main()
{
  over_aligned_noncallable __n(1);
// NEG-LINE: alignas(64) 普通数据体不可调用，不得被 function<int()> 接受
  cxx14::function<int()> __fn(__n);
  return __fn ? 1 : 0;
}

