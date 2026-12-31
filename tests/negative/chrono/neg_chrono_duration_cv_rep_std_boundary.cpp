// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.11 N2 依据：B #61 边界：cv 限定 rep 的 `duration` 在本库兼容构造器下可用；C++14 宿主 std 收紧而本库不收紧，B 类登记。2.0.0 纯 C++98 收敛：static_assert 改负数组 tripwire（is_default_constructible 用本库 traits）。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

// NEG-REQ: ctor-probe-builtin
// NEG-REQ: cvrep-default-true
//   （B #61 断言依赖 is_default_constructible 精确探测；GCC<4.8 无
//   __is_constructible 内建且 sizeof-probe 在老 GCC 上因抽象/不完整类型
//   硬错误不可用，trait 走 POD 近似层——centos6 实测 duration<int> 亦
//   误报 false（运行时可构造性正常）。能力不足按 C 类客观未验证收口。）
//   （v27：第二条前提=trait 判真才谈得上「库保持可构造」契约——clang3.8
//   的 trait 实现判假=u16 一手 A→C 正名，非库语义漂移。）
// NEG-EXPECT: is negative|negative size|size of array

typedef char neg_tripwire[((!cxx14::is_default_constructible<cxx14::chrono::duration<const int> >::value) ? 1 : -1)]; // NEG-LINE: B #61：duration<const int> 在本库保持可默认构造，若按 std-strict 收紧则本 tripwire 反向触发

int main() { return 0; }
