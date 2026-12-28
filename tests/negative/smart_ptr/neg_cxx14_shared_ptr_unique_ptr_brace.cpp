// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>

struct base { virtual ~base() { } };
struct derived : base { };

int main()
{
  cxx14::unique_ptr<derived> __u1(new derived());
  cxx14::unique_ptr<derived> __u2(new derived());
  cxx14::unique_ptr<int[]> __arr(new int[3]);
// NEG-EXPECT: (private|no matching function|no matching constructor|no viable|cannot convert|no match for|not accessible|inaccessible)|expected expression
//   2.0.0 P5 老措辞矩阵：补 Apple clang/libc++（macarm 实测）诊断形态候选。
// NEG-LINE: `{}` 不得填充 unique_ptr 接管构造的默认标签实参（shared_ptr 的公开调用面）
  cxx14::shared_ptr<base> __sp1(cxx14::move(__u1), {});
  cxx14::shared_ptr<base> __sp2 = cxx14::shared_ptr<base>(cxx14::move(__u2), {});
  cxx14::shared_ptr<int[]> __sp3(cxx14::move(__arr), {});
  return __sp1.use_count() + __sp2.use_count() + __sp3.use_count();
}

