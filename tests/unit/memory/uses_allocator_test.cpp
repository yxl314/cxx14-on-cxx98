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
  struct UsesStdAllocator
  {
    typedef cxx14::allocator<int> allocator_type;
  };

  struct UsesNewAllocator
  {
    typedef cxx14::new_allocator<int> allocator_type;
  };

  struct UsesVoidAllocator
  {
    typedef cxx14::allocator<void> allocator_type;
  };

  struct PlainType
  {
    int value;
  };

  int tag_dispatch(cxx14::allocator_arg_t, int) { return 1; }
  int tag_dispatch(long, int) { return 2; }

  template <typename T>
  int tag_generic_dispatch(const T &) { return 3; }
  int tag_generic_dispatch(cxx14::allocator_arg_t) { return 4; }
}

TEST(MemoryUsesAllocator, UsesAllocatorConversionMatrix)
{
  EXPECT_TRUE((cxx14::uses_allocator<UsesStdAllocator,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<UsesStdAllocator,
                                     cxx14::allocator<short> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<UsesStdAllocator,
                                      cxx14::new_allocator<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<PlainType, cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<UsesNewAllocator,
                                     cxx14::new_allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<UsesVoidAllocator,
                                     cxx14::allocator<void> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<UsesStdAllocator,
                                     cxx14::memory::allocator<int> >::value));
}

TEST(MemoryUsesAllocator, UsesAllocatorCvQualified)
{
  EXPECT_TRUE((cxx14::uses_allocator<const UsesStdAllocator,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<volatile UsesStdAllocator,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<const volatile UsesStdAllocator,
                                     cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::uses_allocator<const PlainType,
                                      cxx14::allocator<int> >::value));
}

TEST(MemoryUsesAllocator, AllocatorArgTagAndObject)
{
  cxx14::allocator_arg_t tag;
  cxx14::allocator_arg_t copy(tag);
  EXPECT_NE(static_cast<const void *>(&tag),
            static_cast<const void *>(&copy));

  const cxx14::allocator_arg_t &ref = cxx14::allocator_arg;
  EXPECT_EQ(&ref, &cxx14::allocator_arg);

  EXPECT_EQ(1, tag_dispatch(cxx14::allocator_arg, 0));
  EXPECT_EQ(2, tag_dispatch(5L, 0));
  EXPECT_EQ(4, tag_generic_dispatch(cxx14::allocator_arg));
  EXPECT_EQ(3, tag_generic_dispatch(5));
}

TEST(MemoryUsesAllocator, MemoryNamespaceAliases)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::memory::allocator<int>,
                              cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::memory::new_allocator<int>,
                              cxx14::new_allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::memory::allocator_traits<cxx14::allocator<int> >,
               cxx14::allocator_traits<cxx14::allocator<int> > >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::memory::allocator_arg_t,
                              cxx14::allocator_arg_t>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::memory::__alloc_rebind<cxx14::allocator<int>, char>::type,
               cxx14::allocator<char> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::memory::__alloc_traits<cxx14::allocator<int> >,
               cxx14::__alloc_traits<cxx14::allocator<int> > >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::memory::__alloc_rebind_traits<
                 cxx14::allocator<int>, char>::value_type,
               char>::value));

  EXPECT_EQ(&cxx14::allocator_arg, &cxx14::memory::allocator_arg);

  EXPECT_TRUE((cxx14::memory::uses_allocator<UsesStdAllocator,
                                             cxx14::allocator<int> >::value));

  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<int *>::pointer,
                              int *>::value));
}
