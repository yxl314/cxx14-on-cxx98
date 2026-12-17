// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// A 类约束（[pointer.traits.types] rebind）：指针类既无嵌套 rebind 也不是
// 类模板实例化时，pointer_traits<P>::rebind<U> 必须无匹配（硬错），
// 不得静默给出错误类型。
// NEG-EXPECT: no class template named .rebind.|has no member named .rebind.|no member named .rebind.|rebind.*does not refer to a template
#include <cxx14/memory/memory.hpp>

struct NoRebindPtr
{
  typedef int element_type;
  int *raw;
};

typedef cxx14::pointer_traits<NoRebindPtr>::rebind<char>::other bad_ptr; // NEG-LINE
