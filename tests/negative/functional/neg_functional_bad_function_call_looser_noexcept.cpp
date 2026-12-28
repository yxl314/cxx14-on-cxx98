// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: (looser exception specification|exception specification of overriding function is more lax)
#include <cxx14/functional/functional.hpp>

struct neg_functional_bad_call_looser_noexcept : cxx14::bad_function_call
{
  const char* what() const override { return "looser"; } // NEG-LINE: 覆盖 noexcept 虚函数不得声明更松的异常规范
};

int main() { return 0; }

