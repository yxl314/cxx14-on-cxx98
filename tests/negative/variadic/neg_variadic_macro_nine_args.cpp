// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（B 类边界：公开变参入口 CXX14_TYPELIST(...) 只支持 1~8 元；
// 9 元命中显式错误宏，诊断固定含 CXX14_TYPELIST_ARITY，不静默接受）。
// 1.1.11 分类：N2（C++98 预处理/无变长模板下的宏元数上限 8；B 类边界）。
//   替代写法：`CXX14_TYPELIST_8(前 8 元)` 后接 `cxx14::typelist<尾元>` / 直接手写
//   `cxx14::typelist<...>`（类型表无元数上限）；构造侧拆 ≤8 元。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  // NEG-EXPECT: CXX14_TYPELIST_ARITY
  // NEG-LINE: CXX14_TYPELIST 超过 8 元必须报显式元数错误
  typedef CXX14_TYPELIST(int, int, int, int, int, int, int, int, int) nine;
  return static_cast<int>(cxx14::tuple_size<nine>::value);
}
