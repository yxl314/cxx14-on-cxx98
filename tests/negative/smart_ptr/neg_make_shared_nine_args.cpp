// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 工厂 B 类边界（docs/test-contract/smart_ptr.md S14）；1.1.11 负向修订：N2（保留）
// C++14 [util.smartptr.shared.create] 的 make_shared/allocate_shared 为变参模板
// （实参个数无上限）；本库 C++98 单一口径无变参模板，工厂展开为 0~8 元定长重载
// （B 类边界），9 个实参必须被拒绝。
// 替代写法：需要 9 元及以上时拆分构造（≤8 元）或直接显式构造后交给
// `shared_ptr<Nine>(new Nine(...))`。
// NEG-STD: c++14
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

// NEG-EXPECT: no matching function|no viable|candidate
int main()
{
  cxx14::shared_ptr<Nine> p = cxx14::make_shared<Nine>(0, 1, 2, 3, 4, 5, 6, 7, 8); // NEG-LINE
  return p ? 0 : 1;
}
