// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 对齐边界负向（C++14）：aligned_storage 对齐桶上限 256（契约 B31）。
// alignas(512) 类型在 C++14 标准模式如实报告对齐 512（不封顶）；本库对齐存储
// 桶只到 256，超桶在实例化期由 aligned_storage 主模板（只声明未定义）拒绝
// （GCC 6.4 无桶上限，登记为 B31）。若未来静默截断对齐到 256 或支持 >256 桶，
// 本用例将不再失败、NEG-EXPECT 不命中。
#include <cxx14/type_traits/type_traits.hpp>

struct alignas(512) OverAligned512
{
  long long value;
};

// NEG-STD: c++14
// NEG-EXPECT: incomplete type|no type named .type.|implicit instantiation of undefined template|undefined template
typedef cxx14::aligned_storage<sizeof(OverAligned512), alignof(OverAligned512)>::type tt_neg_over_256; // NEG-LINE: 512 对齐超 256 桶必须拒绝
int main() { return 0; }
