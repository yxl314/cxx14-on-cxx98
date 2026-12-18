// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：array 保持聚合语义（C++98 聚合初始化 `array<int,3> a = {{...}}`
// 依赖“无用户构造函数”），因此 **不提供** C++14 隐式逐元素移动构造的 tag 载体。
// C++14 `array<int,3> b(std::move(a));` 在 cxx14 无对应形态，右值场景退化为
// 拷贝（可拷贝元素）或不可用（move-only 元素）——登记为 B 边界（1.1.2 ref 轮次）。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::array<int, 3> a = {{1, 2, 3}};
  cxx14::array<int, 3> b(cxx14::move(a)); // NEG-LINE: 不提供 array 的 tag 移动构造（保聚合性）
  (void)b;
  return 0;
}

// NEG-EXPECT: no matching (function|constructor)|no match for|cannot convert|no viable
