// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 负向用例：container-emplace 是 B 类（emplace 族 0~8 元定长上限，1.0.5 B 边界）。
// deque::emplace(position, a1..a8) 是上限；从第 9 个元素构造实参起无匹配重载 ——
// 证明定长上限真实存在，而不是无限变参（容器 emplace 全族同一口径，本用例覆盖
// 序列容器带 position 的插入形态；vector 的 emplace_back 9 元另有
// neg_sequence_vector_emplace_back_9_args.cpp）。
#include <cxx14/container/container.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
  cxx14::deque<Nine> values;
  values.emplace(values.begin(), 1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 0~8 元定长上限
  return 0;
}

// NEG-EXPECT: no matching (function|member function)|no match for .call|no matching function for call|too many arguments
