// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（C 类语言硬限制：C++98 没有 alias template，故不提供 C++14 的
// `result_of_t` 别名；等价写法是 `typename cxx14::result_of<...>::type`）。
// cxx14::result_of 本身是公开 API，本用例锁定 `_t` 别名不存在（C 类，见契约 functional.md #53）。
#include <cxx14/functional/functional.hpp>

struct NegResultFunctor
{
  typedef int result_type;
  int operator()() const { return 0; }
};

int main()
{
  // NEG-EXPECT: result_of_t.*(not a member|no member|not declared)|no template named
  // C++98 无 alias template：result_of_t 别名不存在（C 类边界）
  typedef cxx14::result_of_t<NegResultFunctor()> __res; // NEG-LINE
  __res::type *__p = 0;
  (void)__p;
  return 0;
}
