// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.10 smart_ptr T3 / 契约 NEG-38）：unique_ptr<T[]> 数组转换约束。
// [unique.ptr.runtime.ctor] 要求转换移动仅在 U(*)[] 可转换为 T(*)[] 时参与
// 重载决议；数组类型不协变（derived(*)[] 不能转 base(*)[]），GCC 6.4
// unique_ptr.h:752-764 以 is_convertible<_Up_element_type(*)[], element_type(*)[]>
// 约束，宿主 std 同样拒绝。若约束缺失，`unique_ptr<derived[]>` 会被
// `unique_ptr<base[]>` 接管，并在 delete[] 时经基类指针释放派生数组（UB）。
// 本用例必须编译失败；能编译通过即 COMPILED → FAIL。只经公开 API。
// NEG-STD: c++14
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct base
{
  virtual ~base() { }
};

struct derived : base
{
};

int main()
{
  cxx14::unique_ptr<derived[]> src(new derived[1]);
  // NEG-EXPECT: (no matching function|no matching constructor|no viable|cannot convert|no match for|no type named)
  // NEG-LINE: derived[] 不得转换为 base[] 的 unique_ptr（数组不协变）
  cxx14::unique_ptr<base[]> dst(cxx14::move(src));
  (void)dst;
  return 0;
}
