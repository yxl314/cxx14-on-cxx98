// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向测试（1.1.10 smart_ptr T2 / 契约 NEG-37）：default_delete<T[]> 数组
// 转换构造约束。GCC 6.4 unique_ptr.h:110-114（数组特化）以
// is_convertible<_Up(*)[], _Tp(*)[]> 约束转换构造；数组元素只允许加 const
// 限定（T[] → const T[]），去 const（const T[] → T[]）必须被剔除。宿主 std
// 同样拒绝。若约束缺失，本用例会编译通过（COMPILED → FAIL）。只经公开 API。
// NEG-STD: c++14
#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
  cxx14::default_delete<const int[]> src;
  // NEG-EXPECT: (no matching function|no matching constructor|no viable|cannot convert|no match for|no type named)
  // NEG-LINE: `default_delete<int[]>` 不得接受 `const int[]` 删除器（数组去 const 反向）
  cxx14::default_delete<int[]> dst(src);
  (void)dst;
  return 0;
}
