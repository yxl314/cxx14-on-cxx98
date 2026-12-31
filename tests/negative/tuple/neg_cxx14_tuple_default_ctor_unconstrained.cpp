// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std 同拒，保留并补依据。2.0.0 纯 C++98 收敛：=delete 非 C++98，元素改私有默认构造函数表达「默认构造受元素约束」。

// NEG-EXPECT: is private|private within this context|no matching|cannot access|has private default constructor|within this context
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
#include <cxx14/tuple/tuple.hpp>

struct no_default
{
 private:
  no_default();

 public:
  explicit no_default(int __v) : v(__v) {}
  int v;
};

int main()
{
  cxx14::tuple<no_default> t; // NEG-LINE: 元素默认构造私有，tuple 默认构造不得无约束放行
  (void)t;
  return 0;
}
