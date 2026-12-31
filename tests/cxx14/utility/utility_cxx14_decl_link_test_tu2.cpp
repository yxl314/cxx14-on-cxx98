// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <typeinfo>

namespace utility_cxx14_decl_link_test
{

typedef cxx14::make_index_sequence<4>::type index_enc;
typedef cxx14::index_sequence<index_enc> index_seq;
typedef cxx14::make_integer_sequence<int, 3>::type int_enc;

struct tag_move_only
{
  tag_move_only() : value(0) {}
  explicit tag_move_only(int v) : value(v) {}
  explicit tag_move_only(const cxx14::tag<tag_move_only> &marker)
    : value(marker.get().value)
  {
    marker.get().value = -1;
  }
  tag_move_only &operator=(const cxx14::tag<tag_move_only> &marker)
  {
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }
  tag_move_only(const tag_move_only &) = delete;
  tag_move_only &operator=(const tag_move_only &) = delete;

  int value;
};

const void *tu2_piecewise_construct_address()
{
  return static_cast<const void *>(&cxx14::piecewise_construct);
}

const std::type_info *tu2_piecewise_construct_typeinfo()
{
  return &typeid(cxx14::piecewise_construct_t);
}

const std::type_info *tu2_pair_int_typeinfo()
{
  return &typeid(cxx14::pair<int, int>);
}

const std::type_info *tu2_index_seq_typeinfo()
{
  return &typeid(index_seq);
}

const void *tu2_index_seq_size_address()
{
  return static_cast<const void *>(&index_seq::size);
}

const void *tu2_seq_at_value_address()
{
  return static_cast<const void *>(&cxx14::seq_at<index_enc, 2>::value);
}

std::size_t tu2_index_seq_size_value()
{
  return index_seq::size;
}

std::size_t tu2_seq_at_value()
{
  return cxx14::seq_at<index_enc, 2>::value;
}

int tu2_int_seq_at1_value()
{
  return cxx14::seq_at<int_enc, 1>::value;
}

int &(*tu2_get0_function())(cxx14::pair<int, int> &)
{
  return &cxx14::get<0, int, int>;
}

int tu2_get0_read(cxx14::pair<int, int> &p)
{
  return cxx14::get<0>(p);
}

int tu2_get_by_type_read(cxx14::pair<long, int> &p)
{
  return cxx14::get<int>(p);
}

cxx14::pair<int, int> tu2_make_pair_value(int a, int b)
{
  return cxx14::make_pair(a, b);
}

int tu2_tag_move_value(int seed)
{
  tag_move_only src(seed);
  cxx14::tag<tag_move_only> marker(src);
  cxx14::pair<tag_move_only, int> p(marker, 3);
  return p.first.value * 100 + p.second + (src.value == -1 ? 1 : 0);
}

}
