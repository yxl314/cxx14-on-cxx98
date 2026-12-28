// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <limits>
#include <new>

namespace
{

class private_hooks_alloc
{
public:
  typedef int value_type;
  typedef int *pointer;
  typedef const int *const_pointer;
  typedef ::std::size_t size_type;
  typedef ::std::ptrdiff_t difference_type;

  int *allocate(::std::size_t count)
  {
    return static_cast<int *>(::operator new(count * sizeof(int)));
  }

  void deallocate(int *pointer_, ::std::size_t) { ::operator delete(pointer_); }

};

class private_allocator_type
{
};

struct private_difference_fancy
{
  typedef int element_type;
  typedef private_difference_fancy pointer;
};

}

TEST(MemorySpecialMembers, AllocatorSpecialMembers)
{
  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::is_trivial<cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_default_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_default_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_copy_constructible<cxx14::allocator<int> >::value));

  cxx14::allocator<int> allocator;
  cxx14::allocator<int> copied(allocator);
  cxx14::allocator<int> assigned;
  assigned = copied;
  cxx14::allocator<long> long_allocator;
  cxx14::allocator<int> cross_type(long_allocator);
  EXPECT_TRUE(allocator == copied);
  EXPECT_TRUE(allocator == assigned);
  EXPECT_TRUE(allocator == cross_type);

  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator<void> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::allocator<void> >::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_copyable<cxx14::allocator<void> >::value));
  EXPECT_TRUE(
    (cxx14::is_default_constructible<cxx14::allocator<void> >::value));

  EXPECT_TRUE((cxx14::is_empty<cxx14::new_allocator<int> >::value));
  EXPECT_FALSE((cxx14::is_trivial<cxx14::new_allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_default_constructible<cxx14::new_allocator<int> >::value));
  cxx14::new_allocator<int> raw_allocator;
  int value = 1;
  EXPECT_EQ(&value, raw_allocator.address(value));
}

TEST(MemorySpecialMembers, AllocatorTraitsAndPointerTraitsSpecialMembers)
{
  typedef cxx14::allocator_traits<cxx14::allocator<int> > int_traits;
  EXPECT_TRUE((cxx14::is_empty<int_traits>::value));
  EXPECT_TRUE((cxx14::is_trivial<int_traits>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<int_traits>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<int_traits>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<int_traits>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<int_traits>::value));
  int_traits default_traits;
  int_traits copied_traits(default_traits);
  default_traits = copied_traits;
  (void)default_traits;

  cxx14::allocator<int> allocator;
  EXPECT_EQ(allocator.max_size(), int_traits::max_size(allocator));
  cxx14::allocator<int> selected =
    int_traits::select_on_container_copy_construction(allocator);
  EXPECT_EQ(allocator.max_size(), selected.max_size());

  EXPECT_TRUE((cxx14::is_empty<cxx14::pointer_traits<int *> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::pointer_traits<int *> >::value));
  EXPECT_TRUE(
    (cxx14::is_trivial<cxx14::pointer_traits<const int *> >::value));
  EXPECT_TRUE(
    (cxx14::is_empty<cxx14::pointer_traits<private_difference_fancy> >::value));
  EXPECT_TRUE(
    (cxx14::is_trivial<cxx14::pointer_traits<private_difference_fancy> >::value));

  int value = 5;
  EXPECT_EQ(&value, cxx14::pointer_traits<int *>::pointer_to(value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::pointer_traits<private_difference_fancy>::difference_type,
                ::std::ptrdiff_t>::value));
}

TEST(MemorySpecialMembers, UsesAllocatorAndAllocatorArgSpecialMembers)
{
  typedef cxx14::uses_allocator<private_allocator_type,
                                cxx14::allocator<int> > false_trait;
  EXPECT_TRUE((cxx14::is_empty<false_trait>::value));
  EXPECT_TRUE((cxx14::is_trivial<false_trait>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<false_trait>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<false_trait>::value));
  false_trait trait;
  false_trait trait_copy(trait);
  trait = trait_copy;
  EXPECT_FALSE(trait.value);
  (void)trait;

  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_copyable<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(
    (cxx14::is_default_constructible<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_default_constructible<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::allocator_arg_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::allocator_arg_t>::value));

  cxx14::allocator_arg_t default_arg;
  cxx14::allocator_arg_t copied_arg(default_arg);
  const cxx14::allocator_arg_t &const_ref = cxx14::allocator_arg;
  cxx14::allocator_arg_t copied_from_const(const_ref);
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(copied_arg));
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(copied_from_const));
}

TEST(MemorySpecialMembers, PointerSafetySpecialMembersAndNothrow)
{
  EXPECT_TRUE(
    (cxx14::is_default_constructible<cxx14::pointer_safety>::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_default_constructible<cxx14::pointer_safety>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::pointer_safety>::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_copy_constructible<cxx14::pointer_safety>::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_destructible<cxx14::pointer_safety>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<cxx14::pointer_safety>::value));
  EXPECT_FALSE((cxx14::is_empty<cxx14::pointer_safety>::value));

  cxx14::pointer_safety default_value;
  EXPECT_TRUE(default_value == cxx14::pointer_safety::relaxed);

  cxx14::pointer_safety strict_value(cxx14::pointer_safety::strict);
  cxx14::pointer_safety copied(strict_value);
  cxx14::pointer_safety assigned;
  assigned = copied;
  EXPECT_TRUE(copied == strict_value);
  EXPECT_TRUE(assigned == cxx14::pointer_safety::strict);
  EXPECT_EQ(2, static_cast<int>(strict_value));
  EXPECT_TRUE(strict_value != default_value);
  EXPECT_TRUE(cxx14::get_pointer_safety() ==
              cxx14::pointer_safety::relaxed);
}
