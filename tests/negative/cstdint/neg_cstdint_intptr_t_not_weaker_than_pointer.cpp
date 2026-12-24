// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// cstdint · 1.1.8 属性审查（对齐，C++14 标准模式负向用例）
//
// 契约点：docs/test-contract/cxx14.md #18（`intptr_t`/`uintptr_t` 为宿主指针
// 宽度整型 typedef 的 using 转发；1.1.8 登记见报告 B-10）。GCC 6.4 口径：
// x86_64 下 `intptr_t`/`void*` 对齐均为 8，i386 下均为 4。
// 语义：`intptr_t` 必须能往返承载任意 `void*` 值（[cstdint.syn]），其自然
// 对齐应与指针一致；若实现误把 `intptr_t` 退化为弱对齐载体（例如以 char
// 包装或窄整型替换），`alignof(cxx14::intptr_t) < alignof(void *)` 会变为真
// 并编译通过（COMPILED），从而暴露「指针宽度别名与指针同对齐」契约回归。
// 说明：本断言在正确实现下恒为假，故本 TU 必须编译失败。
// 只 include 公开聚合头；不引用 CXX14_DETAIL_* 或 cxx14::detail::。
// 1.1.11 N1 依据：C99 7.18.1.4 / C++14 [cstdint.syn]：intptr_t 可承载 void* 转换结果；
// GCC 6.4/宿主 ABI 下 intptr_t 与 void* 对齐一致（x86_64 均 8、i386 均 4），故不弱于
// void*。std:: 对拍：alignof(std::intptr_t) < alignof(void*) 同样 static_assert 失败
// （g++/clang++）。对齐属实现定义项，按项目基准锁 GCC 6.4（B-10/B-14）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/cstdint.hpp>

static_assert(alignof(cxx14::intptr_t) < alignof(void *), // NEG-LINE: intptr_t 对齐不得弱于 void*，本断言必失败
              "intptr_t must be at least as aligned as void*");
