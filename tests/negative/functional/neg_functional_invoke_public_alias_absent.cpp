// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（C 类：C++14 参考实现 的 __invoke 是内部名；公开面只提供 cxx14::invoke，
// 不暴露 cxx14::__invoke 别名）。
#include <cxx14/functional/functional.hpp>

struct NegInvokeFunctor
{
  int operator()(int __x) const { return __x; }
};

int main()
{
  NegInvokeFunctor __f;
  int __a = 1;
  // NEG-EXPECT: __invoke.*(not a member|no member|not declared)|no member named
  // NEG-LINE: cxx14::__invoke 公开别名不存在（内部实现在 detail::functional）
  int __r = cxx14::__invoke(__f, __a);
  return __r;
}
