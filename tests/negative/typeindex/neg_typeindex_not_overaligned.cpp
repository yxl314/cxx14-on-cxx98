// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex · 1.1.8 属性审查（对齐，C++14 标准模式负向用例）
//
// 契约点：B6（type_index 为单指针薄封装，自然对齐 == 指针/宿主对齐，非
// over-aligned）。语义：type_index 不得被 alignas/过度对齐包装成 over-aligned
// 类型，否则 sizeof/对齐/ABI 与宿主 std::type_index 分叉；若未来给 type_index
// 或 _M_target 加 alignas(> 自然对齐)，下面的 static_assert 会成立并编译通过
// （COMPILED），从而暴露布局/ABI 回归。
// 参照类型用仓库内 alignas(32) 探针（不引 std oracle，测试纯度 R10）；只 include
// 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/typeindex/typeindex.hpp>

struct over_aligned_probe {
  int value;
};
struct alignas(32) aligned_probe_32 {
  int value;
};

static_assert(alignof(cxx14::type_index) > alignof(aligned_probe_32), // NEG-LINE: 自然对齐远小于 32，本断言必失败
              "type_index must not be over-aligned: natural pointer alignment only");
