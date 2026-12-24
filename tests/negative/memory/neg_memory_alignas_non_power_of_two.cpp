// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 对齐（[basic.align] / [dcl.align]；GCC 6.4 与宿主 std 同）：
// 标准拼写 alignas(N) 要求 N 为 2 的幂；非 2 的幂对齐必须在编译期被拒绝（不得
// 静默接受后产生错位存储）。以 memory 公开类型 pointer_safety 作成员，锁定
// 对齐约束：本库实现层 align() 对非 2 的幂是文档化运行时边界（返回空且不改
// 参数），而标准属性 alignas 的非法对齐仍由编译器在编译期硬错。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 1.1.11 N1 依据：C++14 [dcl.align]/2：alignas 的对齐值必须是 2 的幂（0 或合法对齐值除外）；非 2 的幂 alignas(3) ill-formed；std C++14 对拍 p19 rc=1。
// NEG-STD: c++14
// NEG-EXPECT: not a positive power of 2|not a power of 2|requested alignment.*power of 2
#include <cxx14/memory/memory.hpp>

struct alignas(3) BadAlignedType { cxx14::pointer_safety value; }; // NEG-LINE: alignas(3) 非 2 的幂，编译期拒绝

int main() { return 0; }
