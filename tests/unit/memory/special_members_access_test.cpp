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

TEST(MemorySpecialMembers, PointerSafetyPublicAccessSurface)
{
  cxx14::pointer_safety::_enum relaxed_enum = cxx14::pointer_safety::relaxed;
  cxx14::pointer_safety::_enum preferred_enum =
    cxx14::pointer_safety::preferred;
  cxx14::pointer_safety::_enum strict_enum = cxx14::pointer_safety::strict;
  EXPECT_EQ(0, static_cast<int>(relaxed_enum));
  EXPECT_EQ(1, static_cast<int>(preferred_enum));
  EXPECT_EQ(2, static_cast<int>(strict_enum));

  cxx14::pointer_safety value = cxx14::get_pointer_safety();
  cxx14::pointer_safety::_enum converted = value;
  EXPECT_EQ(0, static_cast<int>(converted));
  EXPECT_EQ(sizeof(cxx14::pointer_safety),
            sizeof(cxx14::pointer_safety::_enum));
}

TEST(MemorySpecialMembers, AccessAwareDetectionFallback)
{
  typedef cxx14::allocator_traits<private_hooks_alloc> hooks_traits;
  private_hooks_alloc hooks_allocator;

  typedef hooks_traits::size_type hooks_size_type;
  EXPECT_EQ(
    static_cast<hooks_size_type>((::std::numeric_limits<hooks_size_type>::max)()
                                 / sizeof(int)),
    hooks_traits::max_size(hooks_allocator));

  private_hooks_alloc selected =
    hooks_traits::select_on_container_copy_construction(hooks_allocator);
  (void)selected;

  int *storage = hooks_traits::allocate(hooks_allocator, 2);
  ASSERT_TRUE(storage != 0);
  hooks_traits::construct(hooks_allocator, storage, 7);
  hooks_traits::construct(hooks_allocator, storage + 1, 8);
  EXPECT_EQ(7, storage[0]);
  EXPECT_EQ(8, storage[1]);
  hooks_traits::destroy(hooks_allocator, storage);
  hooks_traits::destroy(hooks_allocator, storage + 1);
  hooks_traits::deallocate(hooks_allocator, storage, 2);

  EXPECT_FALSE(
    (cxx14::uses_allocator<private_allocator_type,
                           cxx14::allocator<int> >::value));
}
