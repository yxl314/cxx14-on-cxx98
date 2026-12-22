// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// variadic · 1.1.8 属性审查（对齐，C++14 标准模式负向用例）
//
// 契约点：B2（元载体为空类型，自然对齐 1，无 alignas/over-aligned 包装）。
// 语义：null_type / typelist / tuple_size / tuple_element / contains / index_of /
// push_front / push_back / concat / construct 均只含 typedef/enum/静态函数，是
// 自然对齐 1 的空类型；若未来为对齐或存储给这些元载体加 alignas(>1) 包装或
// 数据成员（例如 aligned_storage 承载），alignof(typelist<int>) 会升到 32，
// 下面的 static_assert 成立并编译通过（COMPILED），从而暴露契约/ABI 回归。
// 参照类型用仓库内 alignas(32) 探针（不引 std oracle，测试纯度 R10）；只 include
// 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/variadic/variadic.hpp>

struct over_aligned_probe {
  int value;
};
struct alignas(32) aligned_probe_32 {
  int value;
};

static_assert(alignof(cxx14::typelist<int>) > alignof(aligned_probe_32), // NEG-LINE: 空载体自然对齐 1，本断言必失败
              "typelist must not be over-aligned: empty meta carrier natural alignment only");
