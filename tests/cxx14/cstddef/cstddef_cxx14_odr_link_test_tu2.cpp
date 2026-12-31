// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cstddef>

#include <cxx14/cstddef.hpp>

#include <type_traits>

namespace cstddef_odr14
{

namespace
{

struct align_probe
{
  char prefix;
  cxx14::max_align_t value;
};

struct offset_probe
{
  char first;
  int second;
  long third;
  double fourth;
};

}

cxx14::max_align_t *max_align_identity_tu2(cxx14::max_align_t *p)
{
  return p;
}

cxx14::size_t *size_identity_tu2(cxx14::size_t *p)
{
  return p;
}

cxx14::ptrdiff_t *diff_identity_tu2(cxx14::ptrdiff_t *p)
{
  return p;
}

std::size_t *host_size_identity_tu2(std::size_t *p)
{
  return p;
}

std::ptrdiff_t *host_diff_identity_tu2(std::ptrdiff_t *p)
{
  return p;
}

bool size_alias_is_std_tu2()
{
  return std::is_same<cxx14::size_t, std::size_t>::value;
}

bool diff_alias_is_std_tu2()
{
  return std::is_same<cxx14::ptrdiff_t, std::ptrdiff_t>::value;
}

bool max_align_is_pod_tu2()
{
  return std::is_pod<cxx14::max_align_t>::value;
}

std::size_t max_align_sizeof_tu2()
{
  return sizeof(cxx14::max_align_t);
}

std::size_t max_align_alignof_tu2()
{
  return alignof(cxx14::max_align_t);
}

std::size_t max_align_member_offset_tu2()
{
  return offsetof(align_probe, value);
}

std::size_t offsetof_second_tu2()
{
  return offsetof(offset_probe, second);
}

std::size_t offsetof_third_tu2()
{
  return offsetof(offset_probe, third);
}

std::size_t offsetof_fourth_tu2()
{
  return offsetof(offset_probe, fourth);
}

}
