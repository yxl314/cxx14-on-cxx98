// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（F3：unique_ptr 接管构造的私有标签默认实参不可由调用方 `{}` 填充）。
// 旧 1.1.8、GCC 6.4 与宿主 std 均拒绝 `shared_ptr<Base> sp(cxx14::move(u), {})`：
// 第二形参只供默认标签实参使用（C++98 无默认模板实参的替代手法），不是公开的
// 可填参数。若 `__sp_unique_ptr_tag` 默认构造仍为 public（旧 1.1.9 缺陷），
// `{}` 会成功初始化第二实参而接受该调用；本用例将编译通过（COMPILED → FAIL）。
// 同时覆盖直接构造表达式与数组形态；只用公开 shared_ptr API，不引用内部名。
// NEG-STD: c++14
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct base { virtual ~base() { } };
struct derived : base { };

int main()
{
  cxx14::unique_ptr<derived> __u1(new derived());
  cxx14::unique_ptr<derived> __u2(new derived());
  cxx14::unique_ptr<int[]> __arr(new int[3]);
  // NEG-EXPECT: (private|no matching function|no matching constructor|no viable|cannot convert|no match for|not accessible|inaccessible)
  // NEG-LINE: `{}` 不得填充 unique_ptr 接管构造的默认标签实参（shared_ptr 的公开调用面）
  cxx14::shared_ptr<base> __sp1(cxx14::move(__u1), {});
  cxx14::shared_ptr<base> __sp2 = cxx14::shared_ptr<base>(cxx14::move(__u2), {});
  cxx14::shared_ptr<int[]> __sp3(cxx14::move(__arr), {});
  return __sp1.use_count() + __sp2.use_count() + __sp3.use_count();
}
