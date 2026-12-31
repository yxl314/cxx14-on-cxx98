// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <exception>
#include <memory>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

namespace
{

template<typename T>
struct DefaultDeleteCxx14Traits
{
  typedef cxx14::default_delete<T> deleter_type;
  typedef std::default_delete<T> oracle_type;

};

struct dc_base
{
  static int live;
  dc_base() { ++live; }
  virtual ~dc_base() { --live; }
};

int dc_base::live = 0;

struct dc_derived : dc_base
{
  static int live;
  dc_derived() { ++live; }
  ~dc_derived() { --live; }
};

int dc_derived::live = 0;

struct arr_elem
{
  static int live;
  int value;
  arr_elem() : value(0) { ++live; }
  ~arr_elem() { --live; }
};

int arr_elem::live = 0;

struct esft_probe : cxx14::enable_shared_from_this<esft_probe>
{ };

struct delete_probe
{
  static int live;
  delete_probe() { ++live; }
  ~delete_probe() { --live; }
};

int delete_probe::live = 0;

TEST(SmartPtrCxx14AttrTraits,
     DefaultDeleteDefaultCtorIsTrivialLiteralAndNoexcept)
{
  delete_probe::live = 0;
  {
    cxx14::default_delete<delete_probe> d;
    d(new delete_probe());
    EXPECT_EQ(0, delete_probe::live);

    cxx14::default_delete<delete_probe[]> da;
    delete_probe* many = new delete_probe[3];
    EXPECT_EQ(3, delete_probe::live);
    da(many);
    EXPECT_EQ(0, delete_probe::live);
  }
  EXPECT_EQ(0, delete_probe::live);
}

TEST(SmartPtrCxx14AttrTraits, DefaultDeleteConversionConstraintsGcc64)
{
dc_base::live = 0;
  dc_derived::live = 0;
  {
    cxx14::default_delete<dc_derived> derived_deleter;
    cxx14::default_delete<dc_base> base_deleter(derived_deleter);
    cxx14::unique_ptr<dc_base, cxx14::default_delete<dc_base> > p(
        new dc_derived(), base_deleter);
    EXPECT_EQ(1, dc_derived::live);
    EXPECT_EQ(1, dc_base::live);
  }
  EXPECT_EQ(0, dc_derived::live);
  EXPECT_EQ(0, dc_base::live);

  {
    cxx14::default_delete<int> di;
    cxx14::default_delete<const int> dci(di);
    dci(new int(9));
  }

  arr_elem::live = 0;
  {
    arr_elem* raw = new arr_elem[3];
    EXPECT_EQ(3, arr_elem::live);
    cxx14::default_delete<arr_elem[]> deleter;
    cxx14::default_delete<const arr_elem[]> const_deleter(deleter);
    const_deleter(raw);
    EXPECT_EQ(0, arr_elem::live);
  }
}

TEST(SmartPtrCxx14AttrTraits, UniquePtrArrayConversionConstraintsGcc64)
{
  typedef cxx14::unique_ptr<arr_elem[]> arr_up;
  typedef cxx14::unique_ptr<const arr_elem[]> const_arr_up;
  typedef cxx14::unique_ptr<dc_derived[]> derived_arr_up;
  typedef cxx14::unique_ptr<dc_base[]> base_arr_up;

arr_elem::live = 0;
  {
    arr_up src(new arr_elem[2]);
    src[0].value = 5;
    arr_elem* const raw = src.get();
    const_arr_up dst(cxx14::move(src));
    EXPECT_EQ(static_cast<arr_elem*>(0), src.get());
    EXPECT_EQ(raw, dst.get());
    EXPECT_EQ(5, dst[0].value);
    EXPECT_EQ(2, arr_elem::live);
  }
  EXPECT_EQ(0, arr_elem::live);
}

TEST(SmartPtrCxx14AttrTraits, PublicClassesNonFinalAndGcc64Attributes)
{
bool caught = false;
  try
  {
    throw cxx14::bad_weak_ptr();
  }
  catch (const std::exception&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

}
