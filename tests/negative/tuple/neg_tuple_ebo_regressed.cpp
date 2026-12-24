// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
// 1.1.11 N1 依据：C++14 明确禁止/标准行为；GCC 6.4 与宿主 std（`-std=c++14`）同拒，保留并补依据。保留；不改变 NEG-STD/NEG-EXPECT/NEG-LINE。

// 1.1.8 对齐审查（tuple:K11）：非 final 空元素 EBO 为本库契约（1.1.7 回退守卫）；
// 若 tuple<Empty,int> 尺寸大于 int（EBO 退化），本负向用例以 static_assert 硬错拒绝，
// 防止 1.1.8 对齐审查改动导致 1.1.7 EBO 修复回退。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|EBO
#include <cxx14/tuple/tuple.hpp>

struct Empty
{
};

static_assert(!(sizeof(cxx14::tuple<Empty, int>) <= sizeof(int)),
              "非 final 空元素 EBO 不得回退"); // NEG-LINE
