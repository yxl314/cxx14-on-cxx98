// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstdint · 1.1.8 属性审查（对齐，C++14 标准模式负向用例）
//
// 契约点：docs/test-contract/cxx14.md #18（`intmax_t` 为宿主最大宽度整型
// typedef 的 using 转发、不另加人为过对齐；1.1.8 登记见报告 B-10）。GCC 6.4
// 口径：x86_64 下 `intmax_t` 对齐 8、`max_align_t` 对齐 16；i386 下分别为
// 4 与 16，`intmax_t` 对齐始终不超过 `max_align_t`（[cstddef.syn] 规定
// `max_align_t` 对齐至少覆盖每个标量类型）。
// 语义：定宽/最大宽度整型别名必须保持宿主整型的自然对齐，不得被库或平台层
// 人为过对齐（否则会破坏 `sizeof`/布局/`operator new` 基础对齐假设）；若实现
// 给 `intmax_t` 施加超出 `max_align_t` 的对齐（或 `max_align_t` 退化为弱
// 对齐），`alignof(cxx14::intmax_t) > alignof(cxx14::max_align_t)` 会变为真
// 并编译通过（COMPILED），从而暴露「整数别名过对齐 / max_align_t 上界失效」
// 契约回归。
// 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// 1.1.11 N1 依据：C++14 [support.types]/8：max_align_t 的对齐要求 >= 每个标量类型
// （intmax_t 为标量整型），故 alignof(intmax_t) > alignof(max_align_t) 必假。GCC 6.4/
// 宿主 x86_64：intmax_t=long 对齐 8、max_align_t 对齐 16（i386 4/16）；std:: 对拍：
// alignof(std::intmax_t) > alignof(std::max_align_t) 同样失败（g++/clang++）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstddef.hpp>
#include <cxx14/cstdint.hpp>

static_assert(alignof(cxx14::intmax_t) > alignof(cxx14::max_align_t), // NEG-LINE: intmax_t 不得过对齐超出 max_align_t，本断言必失败
              "intmax_t must not be over-aligned beyond max_align_t");
