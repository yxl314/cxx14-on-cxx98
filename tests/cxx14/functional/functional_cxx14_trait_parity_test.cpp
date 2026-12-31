// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/functional/functional.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <functional>
#include <string>
#include <type_traits>

namespace
{

struct Nullary
{
  int operator()() const { return 7; }
};

struct Unary
{
  int operator()(int v) const { return v + 1; }
};

struct Widget
{
  Widget() : value(0) {}
  explicit Widget(int v) : value(v) {}

  int read() { return value; }
  int read_const() const { return value; }

  int value;
};

typedef decltype(cxx14::bind(Nullary())) nullary_bind_type;
typedef decltype(cxx14::bind(Unary(), 4)) unary_bind_type;
typedef decltype(cxx14::mem_fn(&Widget::read_const)) const_read_mem_fn_type;
typedef decltype(cxx14::mem_fn(&Widget::read)) read_mem_fn_type;
typedef decltype(cxx14::mem_fn(&Widget::value)) data_mem_fn_type;

typedef int (Widget::*widget_const_pmf)() const;
typedef int (Widget::*widget_pmf)();
typedef int Widget::*widget_pmd;

}

TEST(FunctionalCxx14TraitParity, StringHashEqualitySemanticsMatchStd)
{
  const std::string text("cxx14 functional hash");
  const std::string same_text("cxx14 functional hash");
  const std::wstring wide(L"cxx14 functional hash");
  const std::wstring same_wide(L"cxx14 functional hash");

  const cxx14::hash<std::string> string_hash;
  const std::hash<std::string> std_string_hash;
  EXPECT_EQ(string_hash(text), string_hash(same_text));
  EXPECT_EQ(std_string_hash(text), std_string_hash(same_text));
  EXPECT_EQ(string_hash(text) == string_hash(same_text),
            std_string_hash(text) == std_string_hash(same_text));

  const cxx14::hash<std::wstring> wide_hash;
  const std::hash<std::wstring> std_wide_hash;
  EXPECT_EQ(wide_hash(wide), wide_hash(same_wide));
  EXPECT_EQ(std_wide_hash(wide), std_wide_hash(same_wide));
  EXPECT_EQ(wide_hash(wide) == wide_hash(same_wide),
            std_wide_hash(wide) == std_wide_hash(same_wide));
}
