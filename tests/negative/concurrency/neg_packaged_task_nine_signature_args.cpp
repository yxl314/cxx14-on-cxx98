// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// B 类边界（docs/test-contract/concurrency.md #18）：packaged_task<R(Args...)> 只对
// 0~8 元签名提供特化（变参模板的 C++98 定长展开）；9 元签名的特化必须不存在
// （主模板只有前向声明 → 不完整类型），不得静默接受。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: incomplete type|invalid use of incomplete|aggregate|implicit instantiation of undefined template
int main()
{
  cxx14::packaged_task<int(int, int, int, int, int, int, int, int, int)> t; // NEG-LINE
  return t.valid() ? 1 : 0;
}
