// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（P0-3：unique_ptr → shared_ptr 接管构造的指针可转换性约束，LWG 2399）。
// `unique_ptr<const int>::pointer = const int*` 不可转换为 `int*`，因此
// `shared_ptr<int>(tag<unique_ptr<const int>>)` 必须被约束拒绝（无匹配构造
// 函数）。该方向是 LWG 2399 的经典可观察面：约束缺失时构造函数体内才报
// `cannot convert 'const int*' to 'int*'`，IS_CONSTRUCTIBLE 恒真，且重载决议
// 会误选该构造函数。与正向 UniquePtrConversionConstraintsMatchLwg2399 成对。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
  cxx14::unique_ptr<const int> __u(new int(2));
  // NEG-EXPECT: (no matching function|no matching constructor|no viable|cannot convert|no match for|no type named)
  // NEG-LINE: const int* 不可转 int*，shared_ptr<int> 不得接受 tag<unique_ptr<const int>>
  cxx14::shared_ptr<int> __sp(cxx14::move(__u));
  return __sp.use_count();
}
