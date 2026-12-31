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

namespace
{

int addressof_kind(int *) { return 1; }
int addressof_kind(const int *) { return 2; }
int addressof_kind(volatile int *) { return 3; }
int addressof_kind(const volatile int *) { return 4; }

class const_hooks_alloc
{
public:
  typedef int value_type;

  explicit const_hooks_alloc(int max_size_value_ = 0)
    : _M_max_size(max_size_value_) {}

  const_hooks_alloc(const const_hooks_alloc &other)
    : _M_max_size(other._M_max_size) {}

  template <typename U>
  struct rebind
  {
    typedef const_hooks_alloc other;
  };

  int max_size() const { return _M_max_size; }

  const_hooks_alloc select_on_container_copy_construction() const
  {
    return const_hooks_alloc(_M_max_size + 1);
  }

private:
  int _M_max_size;
};

class nonconst_hooks_alloc
{
public:
  typedef int value_type;

  nonconst_hooks_alloc() : _M_max_size(7) {}

  template <typename U>
  struct rebind
  {
    typedef nonconst_hooks_alloc other;
  };

  int max_size() { return _M_max_size; }

  nonconst_hooks_alloc select_on_container_copy_construction()
  {
    return nonconst_hooks_alloc();
  }

private:
  int _M_max_size;
};

class uses_alloc_type
{
public:
  typedef cxx14::allocator<int> allocator_type;
};

class plain_type
{
};

}

TEST(MemoryConst, ConstAllocatorOperations)
{
  const cxx14::allocator<int> const_alloc;
  EXPECT_EQ((std::size_t)-1 / sizeof(int), const_alloc.max_size());

  int value = 1;
  EXPECT_EQ(&value, const_alloc.address(value));
  const int const_value = 2;
  EXPECT_EQ(&const_value, const_alloc.address(const_value));

  cxx14::allocator<int> copied_from_const(const_alloc);
  EXPECT_TRUE(const_alloc == copied_from_const);
  EXPECT_FALSE(const_alloc != copied_from_const);

  const cxx14::allocator<long> const_long_alloc;
  cxx14::allocator<int> cross_type(const_long_alloc);
  EXPECT_TRUE(const_alloc == cross_type);

  const cxx14::new_allocator<int> const_new_alloc;
  EXPECT_EQ((std::size_t)-1 / sizeof(int), const_new_alloc.max_size());
  EXPECT_EQ(&value, const_new_alloc.address(value));
  EXPECT_EQ(&const_value, const_new_alloc.address(const_value));
}

TEST(MemoryConst, ConstAllocatorTraitsOperations)
{
  typedef cxx14::allocator_traits<const_hooks_alloc> const_traits;
  const const_hooks_alloc const_alloc(9);
  EXPECT_EQ(static_cast<std::size_t>(9), const_traits::max_size(const_alloc));

  const_hooks_alloc selected =
    const_traits::select_on_container_copy_construction(const_alloc);
  EXPECT_EQ(10, selected.max_size());

  const const_traits const_traits_object = const_traits();
  EXPECT_EQ(static_cast<std::size_t>(9),
            const_traits_object.max_size(const_alloc));

  typedef cxx14::allocator_traits<nonconst_hooks_alloc> fallback_traits;
  const nonconst_hooks_alloc nonconst_alloc;
  typedef fallback_traits::size_type fallback_size_type;
  EXPECT_EQ(
    static_cast<fallback_size_type>((std::numeric_limits<fallback_size_type>::max)()
                                    / sizeof(int)),
    fallback_traits::max_size(nonconst_alloc));

  nonconst_hooks_alloc fallback_selected =
    fallback_traits::select_on_container_copy_construction(nonconst_alloc);
  EXPECT_EQ(7, fallback_selected.max_size());
}

TEST(MemoryConst, ConstPointerTraitsAndAddressofCv)
{
  typedef cxx14::pointer_traits<const int *> const_pointer_traits;
  EXPECT_TRUE(
    (cxx14::is_same<const_pointer_traits::pointer, const int *>::value));
  EXPECT_TRUE(
    (cxx14::is_same<const_pointer_traits::element_type, const int>::value));
  EXPECT_TRUE(
    (cxx14::is_same<const_pointer_traits::difference_type,
                    std::ptrdiff_t>::value));
  EXPECT_TRUE(
    (cxx14::is_same<const_pointer_traits::rebind<long>::other, long *>::value));

  const int const_value = 5;
  EXPECT_EQ(&const_value, const_pointer_traits::pointer_to(const_value));

  const const_pointer_traits const_pointer_traits_object = const_pointer_traits();
  EXPECT_EQ(&const_value,
            const_pointer_traits_object.pointer_to(const_value));

  typedef cxx14::pointer_traits<volatile int *> volatile_pointer_traits;
  EXPECT_TRUE((cxx14::is_same<volatile_pointer_traits::element_type,
                              volatile int>::value));
  typedef cxx14::pointer_traits<const volatile int *> cv_pointer_traits;
  EXPECT_TRUE((cxx14::is_same<cv_pointer_traits::element_type,
                              const volatile int>::value));
  EXPECT_TRUE(
    (cxx14::is_same<cv_pointer_traits::rebind<long>::other, long *>::value));

  int plain_value = 1;
  const int const_object = 2;
  volatile int volatile_object = 3;
  const volatile int cv_object = 4;
  EXPECT_EQ(1, addressof_kind(cxx14::addressof(plain_value)));
  EXPECT_EQ(2, addressof_kind(cxx14::addressof(const_object)));
  EXPECT_EQ(3, addressof_kind(cxx14::addressof(volatile_object)));
  EXPECT_EQ(4, addressof_kind(cxx14::addressof(cv_object)));
}

TEST(MemoryConst, CvQualifiedUsesAllocator)
{
  EXPECT_TRUE((cxx14::uses_allocator<uses_alloc_type,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<const uses_alloc_type,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<volatile uses_alloc_type,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<const volatile uses_alloc_type,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<uses_alloc_type,
                                     const cxx14::allocator<int> >::value));

  EXPECT_FALSE((cxx14::uses_allocator<plain_type,
                                      cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<const plain_type,
                                      cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<volatile plain_type,
                                      cxx14::allocator<int> >::value));
}

TEST(MemoryConst, ConstPointerSafetyObject)
{
  const cxx14::pointer_safety from_getter = cxx14::get_pointer_safety();
  const cxx14::pointer_safety relaxed_constant =
    cxx14::pointer_safety::relaxed;

  EXPECT_TRUE(from_getter == relaxed_constant);
  EXPECT_TRUE(relaxed_constant == from_getter);
  EXPECT_TRUE(relaxed_constant == cxx14::pointer_safety::relaxed);
  EXPECT_TRUE(cxx14::pointer_safety::relaxed == relaxed_constant);
  EXPECT_FALSE(relaxed_constant != from_getter);
  EXPECT_TRUE(from_getter != cxx14::pointer_safety::strict);
  EXPECT_EQ(0, static_cast<int>(from_getter));

  cxx14::pointer_safety copy_of_const(from_getter);
  EXPECT_TRUE(copy_of_const == relaxed_constant);

  const cxx14::pointer_safety default_const;
  EXPECT_TRUE(default_const == cxx14::pointer_safety::relaxed);
  EXPECT_FALSE(default_const == cxx14::pointer_safety::preferred);
}

TEST(MemoryConst, ConstAllocatorArgTag)
{
  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator_arg_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::allocator_arg_t>::value));

  const cxx14::allocator_arg_t &arg_ref = cxx14::allocator_arg;
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(arg_ref));

  cxx14::allocator_arg_t copied_from_const(cxx14::allocator_arg);
  const cxx14::allocator_arg_t const_copied(copied_from_const);
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(const_copied));
}
