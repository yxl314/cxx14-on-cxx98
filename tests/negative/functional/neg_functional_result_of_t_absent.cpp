// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/functional/functional.hpp>

struct NegResultFunctor
{
  typedef int result_type;
  int operator()() const { return 0; }
};

int main()
{
// NEG-EXPECT: result_of_t.*(not a member|no member|not declared)|no template named
  typedef cxx14::result_of_t<NegResultFunctor()> __res; // NEG-LINE
  __res::type *__p = 0;
  (void)__p;
  return 0;
}

