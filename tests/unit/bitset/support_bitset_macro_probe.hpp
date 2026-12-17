// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 契约 #55（头内宏卫生）的编译期探针——不使用条件编译。
//
// `cxx14/bitset/bitset.hpp` 末尾必须 #undef 三个内部宏
// CXX14_BITSET_WORDS / CXX14_BITSET_BITS_PER_WORD / CXX14_BITSET_BITS_PER_ULL，
// 不得把它们泄漏到用户 TU 的预处理命名空间（BUG-BITSET-003）。
//
// 探测方式：把三个宏名当作普通 C++ 标识符来声明。宏已清理时这几行是合法的
// 常量/函数声明；任一宏泄漏时，宏会在这里被展开成非法声明，包含本头的测试 TU
// 直接编译失败（即契约被破坏时测试不可能 PASS）。
//
// 本头必须在 <cxx14/bitset/bitset.hpp> 之后展开；为自足，自身先包含该聚合头。
#ifndef CXX14_TESTS_BITSET_SUPPORT_MACRO_PROBE_HPP
#define CXX14_TESTS_BITSET_SUPPORT_MACRO_PROBE_HPP 1

#include <cxx14/bitset/bitset.hpp>

namespace bitset_macro_probe
{

// 对象式宏若泄漏：本行被展开为 `const int (CHAR_BIT * sizeof(unsigned long)) = 1;`
// → 非法声明 → 编译失败。
const int CXX14_BITSET_BITS_PER_WORD = 1;
const int CXX14_BITSET_BITS_PER_ULL = 2;

// 函数式宏若泄漏：本原型被展开为 `int ((int) / ... + ...);` → 非法声明 → 编译失败。
// 未泄漏时是一个普通函数声明（不定义、不调用，仅用于编译期探测）。
int CXX14_BITSET_WORDS(int);

} // namespace bitset_macro_probe

#endif // CXX14_TESTS_BITSET_SUPPORT_MACRO_PROBE_HPP
