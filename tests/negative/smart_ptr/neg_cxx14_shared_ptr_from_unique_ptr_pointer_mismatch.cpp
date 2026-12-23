// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（P0-3：unique_ptr → shared_ptr 接管构造的指针可转换性约束，LWG 2399）。
// GCC 6.4 shared_ptr.h:261-264 与 shared_ptr_base.h:957-966 要求
// `unique_ptr<Y,D>::pointer` 可转换为 `Y*`（我方数组扩展为 element_type*）；
// `unique_ptr<double>` 的 `double*` 不可转换为 `int*`，因此
// `shared_ptr<int>(tag<unique_ptr<double>>)` 必须不可构造（无匹配构造函数，
// 而非在构造函数体内硬报错）。若约束被放宽/移除，本用例会编译通过（COMPILED
// → FAIL）。与正向 tests/cxx14/smart_ptr/smart_ptr_cxx14_linkage_test.cpp 的
// `UniquePtrConversionConstraintsMatchLwg2399` 成对。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
  cxx14::unique_ptr<double> __u(new double(1.5));
  // NEG-EXPECT: (no matching function|no matching constructor|no viable|cannot convert|no match for|no type named)
  // NEG-LINE: double* 不可转 int*，shared_ptr<int> 不得接受 tag<unique_ptr<double>>
  cxx14::shared_ptr<int> __sp(cxx14::move(__u));
  return __sp.use_count();
}
