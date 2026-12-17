// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 尺寸/对齐类型公开面：本库头在前（<cxx14/cstddef.hpp> → <stddef.h>）。
//
// 只 include 本库公开头与宿主 C89 尺寸头；定义 support_cstddef.hpp 的 probe。
// 本 TU 的编译成功即证明反向包含顺序不冲突（两者都只 include 宿主 <cstddef> 并
// 做 using 转发，可重复包含/任意顺序）。

#include <cxx14/cstddef.hpp>

#include <stddef.h>

#include "unit/cxx14/support_cstddef.hpp"

namespace cxx14_test_cstddef
{

int lib_header_first_probe()
{
  // 类型同一（反方向赋值同样要求同一类型）。
  cxx14::size_t lib_size = 0;
  size_t host_size = lib_size;
  lib_size = host_size;

  cxx14::ptrdiff_t lib_diff = 0;
  ptrdiff_t host_diff = lib_diff;
  lib_diff = host_diff;

  // offsetof 由宿主 <cstddef>/<stddef.h> 转发（宏无法命名空间化）。
  struct pod_type
  {
    char first;
    long second;
  };
  if (offsetof(pod_type, first) != 0)
    return 0;
  if (offsetof(pod_type, second) == 0)
    return 0;
  return 1;
}

} // namespace cxx14_test_cstddef
