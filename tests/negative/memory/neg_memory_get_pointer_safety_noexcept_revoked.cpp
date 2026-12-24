// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 标准属性/异常规范（[util.dynamic.safety] 20.6.4；GCC 6.4 <memory>:146-147）：
// get_pointer_safety() 在标准与 GCC 6.4 参考实现中均标 noexcept；本库保持同形。
// 反命题 static_assert（声称其非 noexcept）必须编译失败——与
// neg_memory_gc_hook_not_noexcept.cpp 成对锁定「get_pointer_safety noexcept、
// 4 个 GC 钩子非 noexcept」的 GCC 6.4 异常规范口径。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// 1.1.11 N1 依据：C++14 [util.dynamic.safety] 的 get_pointer_safety() 声明为 noexcept；std C++14 对拍 p18 rc=1（其 noexcept 为真）；GCC 6.4 <memory>:147 同形。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/memory/memory.hpp>

static_assert(!noexcept(cxx14::get_pointer_safety()),
              "get_pointer_safety must be noexcept (GCC 6.4 memory:147)"); // NEG-LINE: 反命题必失败

int main() { return 0; }
