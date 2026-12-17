// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/regression/smart_ptr/hunt_r1_c4_04_test.cpp
//
// 回归：HUNT-R1-C4-04 —— `hash<shared_ptr<T[]>>` / `hash<shared_ptr<T[N]>>` /
// `hash<__shared_ptr<T[]>>` 曾以 `hash<_Tp*>`（数组类型时是「指向数组的
// 指针」int(*)[]）实例化，与 get() 的 element_type* 不匹配而不可实例化。
// 本用例断言三种形态可实例化，且哈希值与 `hash<element_type*>()(get())`
// 的标准语义一致（同指针同哈希、空值同哈希）。
//
// 纯 C++98、只用公开聚合头、无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/functional/functional.hpp>

// REGRESSION: HUNT-R1-C4-04
TEST(SmartPtrRegression, HuntR1C404ArraySharedHash)
{
  // 标量数组形态 shared_ptr<int[]>。
  cxx14::shared_ptr<int[]> dynamic_array(new int[4]);
  cxx14::shared_ptr<int[]> dynamic_array_copy(dynamic_array);
  cxx14::shared_ptr<int[]> empty;
  cxx14::hash<cxx14::shared_ptr<int[]> > hash_dynamic;

  EXPECT_EQ(hash_dynamic(dynamic_array), hash_dynamic(dynamic_array_copy));
  EXPECT_EQ(cxx14::hash<int *>()(dynamic_array.get()),
            hash_dynamic(dynamic_array));
  EXPECT_EQ(cxx14::hash<int *>()(0), hash_dynamic(empty));

  // 定长数组形态 shared_ptr<int[3]>。
  cxx14::shared_ptr<int[3]> fixed_array(new int[3]);
  cxx14::shared_ptr<int[3]> fixed_array_copy(fixed_array);
  cxx14::hash<cxx14::shared_ptr<int[3]> > hash_fixed;

  EXPECT_EQ(hash_fixed(fixed_array), hash_fixed(fixed_array_copy));
  EXPECT_EQ(cxx14::hash<int *>()(fixed_array.get()), hash_fixed(fixed_array));

  // const 元素形态。
  cxx14::shared_ptr<const int[]> const_array(new int[2]);
  cxx14::hash<cxx14::shared_ptr<const int[]> > hash_const;
  EXPECT_EQ(cxx14::hash<const int *>()(const_array.get()),
            hash_const(const_array));

  // 内部形态 __shared_ptr<T[]>。
  cxx14::__shared_ptr<int[]> internal_array(new int[2]);
  cxx14::__shared_ptr<int[]> internal_array_copy(internal_array);
  cxx14::hash<cxx14::__shared_ptr<int[]> > hash_internal;
  EXPECT_EQ(hash_internal(internal_array), hash_internal(internal_array_copy));
  EXPECT_EQ(cxx14::hash<int *>()(internal_array.get()),
            hash_internal(internal_array));

  // 不同指针不要求不同哈希（仅证明可调用、返回 size_t）。
  cxx14::shared_ptr<int[]> another(new int[4]);
  EXPECT_EQ(sizeof(cxx14::size_t), sizeof(hash_dynamic(another)));
}
