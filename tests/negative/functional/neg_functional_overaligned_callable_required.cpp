// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: no matching function.*function<|no type named .type.|no matching constructor for initialization
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/functional/functional.hpp>

namespace
{

struct noncallable_probe
{
  int value;

  explicit noncallable_probe(int __v = 0) : value(__v) {}
};

}

int main()
{
  noncallable_probe __n(1);
  cxx14::function<int()> __fn(__n); // NEG-LINE: 普通数据体不可调用，不得被 function<int()> 接受（2.0.0：去 alignas 探针，非可调用判定不变）
  return __fn ? 1 : 0;
}
