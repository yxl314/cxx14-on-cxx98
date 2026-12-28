// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// NEG-EXPECT: incomplete type|implicit instantiation of undefined template|undefined template
#include <cxx14/memory/memory.hpp>

struct alignas(512) OverAligned512 { char c; };

int main()
{
  cxx14::shared_ptr<OverAligned512> sp =
      cxx14::allocate_shared<OverAligned512>(cxx14::allocator<OverAligned512>()); // NEG-LINE: 256 桶外对齐在实例化期拒绝
  (void)sp;
  return 0;
}

