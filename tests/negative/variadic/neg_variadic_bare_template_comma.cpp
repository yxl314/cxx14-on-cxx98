// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（预处理固有限制）：CXX14_TYPELIST 的实参含裸模板逗号时计数必然错
// （预处理器无法区分实参分隔逗号与模板逗号），必须先用 typedef 起别名。
// 1.1.11 分类：N2（预处理器逗号切分是语言/预处理固有限制：裸模板逗号被当作
//   宏实参分隔符，C++14 亦不可直接传；库以 typedef 中转替代）。
//   替代写法：`typedef cxx14::typelist<int, cxx14::null_type> alias;` 后传
//   `CXX14_TYPELIST(alias)`，或直接写 `cxx14::typelist<...>`。
#include <cxx14/variadic/variadic.hpp>

int main()
{
  // NEG-EXPECT: (CXX14_TYPELIST_ARITY|template argument|invalid|expected|not declared)
  // NEG-LINE: 裸模板逗号必须 typedef 中转，直接传必须编译失败
  typedef CXX14_TYPELIST(cxx14::typelist<int, cxx14::null_type>) via_bare;
  return static_cast<int>(cxx14::tuple_size<via_bare>::value);
}
