// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/functional/functional.hpp>

TEST(SmartPtrRegression, HuntR1C404ArraySharedHash)
{
  cxx14::shared_ptr<int[]> dynamic_array(new int[4]);
  cxx14::shared_ptr<int[]> dynamic_array_copy(dynamic_array);
  cxx14::shared_ptr<int[]> empty;
  cxx14::hash<cxx14::shared_ptr<int[]> > hash_dynamic;

  EXPECT_EQ(hash_dynamic(dynamic_array), hash_dynamic(dynamic_array_copy));
  EXPECT_EQ(cxx14::hash<int *>()(dynamic_array.get()),
            hash_dynamic(dynamic_array));
  EXPECT_EQ(cxx14::hash<int *>()(0), hash_dynamic(empty));

  cxx14::shared_ptr<int[3]> fixed_array(new int[3]);
  cxx14::shared_ptr<int[3]> fixed_array_copy(fixed_array);
  cxx14::hash<cxx14::shared_ptr<int[3]> > hash_fixed;

  EXPECT_EQ(hash_fixed(fixed_array), hash_fixed(fixed_array_copy));
  EXPECT_EQ(cxx14::hash<int *>()(fixed_array.get()), hash_fixed(fixed_array));

  cxx14::shared_ptr<const int[]> const_array(new int[2]);
  cxx14::hash<cxx14::shared_ptr<const int[]> > hash_const;
  EXPECT_EQ(cxx14::hash<const int *>()(const_array.get()),
            hash_const(const_array));

  cxx14::__shared_ptr<int[]> internal_array(new int[2]);
  cxx14::__shared_ptr<int[]> internal_array_copy(internal_array);
  cxx14::hash<cxx14::__shared_ptr<int[]> > hash_internal;
  EXPECT_EQ(hash_internal(internal_array), hash_internal(internal_array_copy));
  EXPECT_EQ(cxx14::hash<int *>()(internal_array.get()),
            hash_internal(internal_array));

  cxx14::shared_ptr<int[]> another(new int[4]);
  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(hash_dynamic(another)));
}
