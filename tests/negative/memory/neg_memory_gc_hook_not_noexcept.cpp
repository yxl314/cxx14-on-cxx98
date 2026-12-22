// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// 1.1.8 标准属性/异常规范（[util.dynamic.safety] 20.6.4；GCC 6.4 <memory>:131-142）：
// 4 个 GC 钩子（declare_reachable / undeclare_reachable / declare_no_pointers /
// undeclare_no_pointers）在标准与 GCC 6.4 参考实现中均未标 noexcept；本库保持
// 同形、不额外收紧异常规范。反命题 static_assert（要求 declare_reachable 为
// noexcept）必须编译失败——防止未来误给钩子加 noexcept 改变异常规范（与
// get_pointer_safety 的 noexcept 区分，另见 neg_memory_get_pointer_safety_noexcept_revoked.cpp）。
// 不引用任何内部名（CXX14_DETAIL_* / cxx14::detail::）。
// NEG-STD: c++14
// NEG-EXPECT: static assertion failed|static_assert failed|static_assertion<false>
#include <cxx14/memory/memory.hpp>

static_assert(noexcept(cxx14::declare_reachable(static_cast<void*>(0))),
              "GC hook must not be noexcept (GCC 6.4 memory:131)"); // NEG-LINE: GC 钩子非 noexcept，反命题必失败

int main() { return 0; }
