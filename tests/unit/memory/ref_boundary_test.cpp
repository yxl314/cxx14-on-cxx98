// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{

struct ref_boundary_fancy
{
  typedef int element_type;
  typedef ref_boundary_fancy pointer;
  typedef ::std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef ref_boundary_fancy other;
  };

  static pointer pointer_to(element_type &r)
  {
    ref_boundary_fancy result;
    result.address = &r;
    return result;
  }

  int *address;
};

struct cv_void_element_fancy
{
  typedef const void element_type;
  typedef cv_void_element_fancy pointer;
  typedef ::std::ptrdiff_t difference_type;

  template <typename U>
  struct rebind
  {
    typedef cv_void_element_fancy other;
  };
};

struct ref_boundary_item
{
  ref_boundary_item() : value(0) {}
  ref_boundary_item(int value_) : value(value_) {}
  int value;
};

typedef int ref_boundary_row[3];

}

TEST(MemoryRefBoundary, PointerTraitsCvVoidInstantiation)
{
  EXPECT_TRUE(sizeof(cxx14::pointer_traits<const void *>) >= 1);
  EXPECT_TRUE(sizeof(cxx14::pointer_traits<volatile void *>) >= 1);
  EXPECT_TRUE(sizeof(cxx14::pointer_traits<const volatile void *>) >= 1);

  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const void *>::pointer,
                              const void *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const void *>::element_type,
                              const void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<volatile void *>::
                                element_type,
                              volatile void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const volatile void *>::
                                element_type,
                              const volatile void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const void *>::
                                difference_type,
                              ::std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<const void *>::
                                rebind<int>::other,
                              int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<
                                const volatile void *>::rebind<long>::other,
                              long *>::value));

  EXPECT_TRUE(sizeof(cxx14::pointer_traits<cv_void_element_fancy>) >= 1);
  EXPECT_TRUE((cxx14::is_same<
                cxx14::pointer_traits<cv_void_element_fancy>::element_type,
                const void>::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<void *>::element_type,
                              void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<void *>::
                                rebind<int>::other,
                              int *>::value));
}

TEST(MemoryRefBoundary, PointerTraitsLvalueRefBinding)
{
  int value = 1;
  const int const_value = 2;

  EXPECT_EQ(&value, cxx14::pointer_traits<int *>::pointer_to(value));
  EXPECT_EQ(&const_value,
            cxx14::pointer_traits<const int *>::pointer_to(const_value));
  EXPECT_EQ(static_cast<const int *>(&value),
            cxx14::pointer_traits<const int *>::pointer_to(value));

  ref_boundary_row row = {1, 2, 3};
  EXPECT_TRUE(cxx14::pointer_traits<ref_boundary_row *>::pointer_to(row) == &row);
  EXPECT_EQ(1, (*cxx14::pointer_traits<ref_boundary_row *>::pointer_to(row))[0]);

  ref_boundary_fancy fancy =
    cxx14::pointer_traits<ref_boundary_fancy>::pointer_to(value);
  EXPECT_EQ(&value, fancy.address);
}

TEST(MemoryRefBoundary, PointerTraitsCvQualifiedLvalueBinding)
{
  int value = 1;
  const int const_value = 2;
  volatile int volatile_value = 3;
  const volatile int cv_value = 4;

  EXPECT_EQ(&const_value,
            cxx14::pointer_traits<const int *>::pointer_to(const_value));
  EXPECT_TRUE(cxx14::pointer_traits<const volatile int *>::pointer_to(cv_value) ==
              &cv_value);
  volatile int *volatile_pointer =
    cxx14::pointer_traits<volatile int *>::pointer_to(volatile_value);
  EXPECT_TRUE(volatile_pointer == &volatile_value);

  int *plain_pointer = cxx14::pointer_traits<int *>::pointer_to(value);
  EXPECT_EQ(&value, plain_pointer);
  EXPECT_EQ(*plain_pointer, value);
}

TEST(MemoryRefBoundary, AllocatorTraitsLvalueRvalueCalls)
{
  typedef cxx14::allocator<ref_boundary_item> item_allocator;
  typedef cxx14::allocator_traits<item_allocator> item_traits;

  item_allocator allocator;
  ref_boundary_item *storage = item_traits::allocate(allocator, 3);
  ASSERT_TRUE(storage != 0);

  item_traits::construct(allocator, storage);
  int lvalue = 7;
  item_traits::construct(allocator, storage + 1, lvalue);
  item_traits::construct(allocator, storage + 2, 9);
  EXPECT_EQ(0, storage[0].value);
  EXPECT_EQ(7, storage[1].value);
  EXPECT_EQ(9, storage[2].value);

  item_traits::destroy(allocator, storage);
  item_traits::destroy(allocator, storage + 1);
  item_traits::destroy(allocator, storage + 2);
  item_traits::deallocate(allocator, storage, 3);

  typedef cxx14::allocator_traits<cxx14::allocator<int> > int_traits;
  const cxx14::allocator<int> const_allocator;
  EXPECT_EQ(const_allocator.max_size(),
            int_traits::max_size(const_allocator));
  cxx14::allocator<int> selected =
    int_traits::select_on_container_copy_construction(const_allocator);
  EXPECT_EQ(const_allocator.max_size(), selected.max_size());

  EXPECT_EQ((std::size_t)-1 / sizeof(int),
            int_traits::max_size(cxx14::allocator<int>()));
  cxx14::allocator<int> selected_from_rvalue =
    int_traits::select_on_container_copy_construction(cxx14::allocator<int>());
  EXPECT_EQ((std::size_t)-1 / sizeof(int),
            selected_from_rvalue.max_size());
}

TEST(MemoryRefBoundary, AlignRefBoundary)
{
  char buffer[64];
  void *pointer = buffer;
  std::size_t space = sizeof(buffer);

  void *aligned = cxx14::align(16, 8, pointer, space);
  ASSERT_TRUE(aligned != 0);
  EXPECT_EQ(aligned, pointer);
  EXPECT_EQ(0u, reinterpret_cast<std::size_t>(aligned) % 16u);
  const std::size_t aligned_offset =
    static_cast<std::size_t>(static_cast<char *>(aligned) - buffer);
  EXPECT_EQ(sizeof(buffer) - aligned_offset, space);

  void *failed_pointer = buffer;
  std::size_t failed_space = 4;
  EXPECT_TRUE(cxx14::align(64, 8, failed_pointer, failed_space) == 0);
  EXPECT_EQ(static_cast<void *>(buffer), failed_pointer);
  EXPECT_EQ(static_cast<std::size_t>(4), failed_space);
}

TEST(MemoryRefBoundary, AddressofRefBoundary)
{
  int value = 1;
  const int const_value = 2;
  volatile int volatile_value = 3;
  const volatile int cv_value = 4;

  EXPECT_EQ(&value, cxx14::addressof(value));
  EXPECT_EQ(&const_value, cxx14::addressof(const_value));
  EXPECT_TRUE(cxx14::addressof(volatile_value) == &volatile_value);
  EXPECT_TRUE(cxx14::addressof(cv_value) == &cv_value);

  ref_boundary_row row = {1, 2, 3};
  EXPECT_TRUE(cxx14::addressof(row) == &row);
}
