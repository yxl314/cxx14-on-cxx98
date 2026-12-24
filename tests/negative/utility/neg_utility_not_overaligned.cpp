// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N2 依据：B2 边界：`pair<T1,T2>` 自然对齐 == max(元素对齐)，1..256 over-aligned 存储边界；C++14 合法但本库不支持的 B 类边界，保留并写替代。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。
//
// utility · 1.1.8 属性审查（对齐，C++14 标准模式负向用例）
//
// 契约点：B2（pair<T1,T2> 自然对齐 == max(元素对齐)，非 over-aligned）。
// 语义：pair 仅两个数据成员 first/second，无基类/vptr/对齐指示符；若未来给
// pair 或其元素存储加 alignas(> 自然对齐) 的过对齐包装，下面的 static_assert
// 会成立并编译通过（COMPILED），从而暴露布局/ABI 回归（pair 与宿主
// std::pair 布局对拍、over-aligned 元素对齐保证都会被破坏）。
// 参照类型用仓库内 alignas(32) 探针（不引 std oracle，测试纯度 R10）；只 include
// 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/utility/utility.hpp>

struct over_aligned_probe {
  int value;
};
struct alignas(32) aligned_probe_32 {
  int value;
};

static_assert(alignof(cxx14::pair<int, int>) > alignof(aligned_probe_32), // NEG-LINE: 自然对齐远小于 32，本断言必失败
              "pair<int,int> must not be over-aligned: natural element alignment only");
