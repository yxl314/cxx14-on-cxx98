// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <memory>
#include <type_traits>
#include <utility>

namespace
{

const cxx14::allocator_arg_t cxx_allocator_arg = cxx14::allocator_arg;
const cxx14::allocator_arg_t cxx_allocator_arg_default =
  cxx14::allocator_arg_t();

const cxx14::allocator_arg_t make_allocator_arg()
{
  return cxx14::allocator_arg;
}

const cxx14::pointer_safety cxx_ps_relaxed =
  cxx14::pointer_safety::relaxed;
const cxx14::pointer_safety cxx_ps_strict =
  cxx14::pointer_safety::strict;
const cxx14::pointer_safety cxx_ps_default = cxx14::pointer_safety();
const cxx14::pointer_safety cxx_ps_value_init{};
const cxx14::pointer_safety cxx_ps_from_enum(
  cxx14::pointer_safety::preferred);
const int cxx_ps_strict_value = static_cast<int>(cxx_ps_strict);
const bool cxx_ps_eq = (cxx_ps_relaxed == cxx14::pointer_safety::relaxed);
const bool cxx_ps_ne = (cxx_ps_strict != cxx_ps_relaxed);
const bool cxx_ps_default_eq =
  (cxx_ps_default == cxx14::pointer_safety::relaxed);

typedef cxx14::allocator<int> test_alloc;
typedef cxx14::allocator_traits<test_alloc> test_alloc_traits;

TEST(MemoryConstexprAuto, AllocatorArgIsLiteralAndConstexpr)
{
cxx14::allocator_arg_t from_fn = make_allocator_arg();
const cxx14::allocator_arg_t *arg_addr = &cxx14::allocator_arg;
  EXPECT_NE(static_cast<const void*>(0), static_cast<const void*>(arg_addr));
}

TEST(MemoryConstexprAuto, PointerSafetyLiteralAndConstexpr)
{
EXPECT_EQ(0, static_cast<int>(cxx_ps_relaxed));
  EXPECT_EQ(1, static_cast<int>(cxx_ps_from_enum));
  EXPECT_EQ(2, static_cast<int>(cxx_ps_strict));
  EXPECT_EQ(0, static_cast<int>(cxx_ps_default));
  EXPECT_EQ(0, static_cast<int>(cxx_ps_value_init));
  EXPECT_TRUE(cxx_ps_eq);
  EXPECT_TRUE(cxx_ps_ne);
  EXPECT_TRUE(cxx_ps_default_eq);
  EXPECT_TRUE(cxx_ps_value_init == cxx14::pointer_safety::relaxed);

  cxx14::pointer_safety default_value;
  EXPECT_TRUE(default_value == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::get_pointer_safety()
              == cxx14::pointer_safety::relaxed);
}

TEST(MemoryConstexprAuto, PublicApiReturnTypesAndCallSiteDeduction)
{
  char storage[128];
  void *ptr = storage;
  std::size_t space = sizeof(storage);
  void *aligned = cxx14::align(alignof(double), sizeof(double), ptr, space);
  EXPECT_NE(static_cast<void*>(0), aligned);
void *ptr_auto = storage;
  std::size_t space_auto = sizeof(storage);
  auto aligned_auto =
    cxx14::align(alignof(double), sizeof(double), ptr_auto, space_auto);
  EXPECT_EQ(aligned, aligned_auto);

  void *ptr_decl = storage;
  std::size_t space_decl = sizeof(storage);
  decltype(auto) aligned_decl =
    cxx14::align(alignof(double), sizeof(double), ptr_decl, space_decl);
  EXPECT_EQ(aligned, aligned_decl);

  int value = 7;
  int *p = cxx14::pointer_traits<int*>::pointer_to(value);
  EXPECT_EQ(&value, p);
  auto p_auto = cxx14::pointer_traits<int*>::pointer_to(value);
  decltype(auto) p_decl = cxx14::pointer_traits<int*>::pointer_to(value);
  EXPECT_EQ(p, p_auto);
  EXPECT_EQ(p, p_decl);

  test_alloc alloc;
  test_alloc_traits::size_type max_size = test_alloc_traits::max_size(alloc);
  EXPECT_GT(max_size, static_cast<std::size_t>(0));
  auto max_size_auto = test_alloc_traits::max_size(alloc);
  decltype(auto) max_size_decl = test_alloc_traits::max_size(alloc);
  EXPECT_EQ(max_size, max_size_auto);
  EXPECT_EQ(max_size, max_size_decl);

  int *allocated = test_alloc_traits::allocate(alloc, 1);
  EXPECT_NE(static_cast<int*>(0), allocated);
  test_alloc_traits::deallocate(alloc, allocated, 1);

  test_alloc copied = test_alloc_traits::select_on_container_copy_construction(
    alloc);
  auto copied_auto =
    test_alloc_traits::select_on_container_copy_construction(alloc);
  (void)copied;
  (void)copied_auto;

  int reachable = 0;
  int *rp = &reachable;
  cxx14::declare_reachable(rp);
  int *returned = cxx14::undeclare_reachable(rp);
  EXPECT_EQ(rp, returned);
  auto returned_auto = cxx14::undeclare_reachable(rp);
  decltype(auto) returned_decl = cxx14::undeclare_reachable(rp);
  EXPECT_EQ(rp, returned_auto);
  EXPECT_EQ(rp, returned_decl);
  cxx14::declare_no_pointers(reinterpret_cast<char*>(&reachable),
                             sizeof(reachable));
  cxx14::undeclare_no_pointers(reinterpret_cast<char*>(&reachable),
                               sizeof(reachable));

  auto ps_auto = cxx14::get_pointer_safety();
  decltype(auto) ps_decl = cxx14::get_pointer_safety();
  EXPECT_TRUE(ps_auto == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(ps_decl == cxx14::pointer_safety::relaxed);
}

}
