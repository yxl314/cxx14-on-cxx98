// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：uses_allocator / allocator_arg / cxx14::memory:: 别名（契约
// docs/test-contract/memory.md 第 38~40 行）。
//
// 输入只有契约文档的 A/B 契约行与公开聚合头 <cxx14/memory/memory.hpp>；每个 TEST
// 上方用 `// CONTRACT` 标记（一行一个行号）标明它锁定的契约行。纯 C++98、只用 gtest
// 断言、无平台/编译器/标准分支。
//
// 覆盖行：#38 #39 #40。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{
  // 带 allocator_type 的 uses-allocator 感知类型。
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

  // 无 allocator_type 的普通类型。
  struct PlainType
  {
    int value;
  };

  // allocator_arg 标签分派探针：标签重载必须优先于普通参数重载。
  int tag_dispatch(cxx14::allocator_arg_t, int) { return 1; }
  int tag_dispatch(long, int) { return 2; }

  template <typename T>
  int tag_generic_dispatch(const T &) { return 3; }
  int tag_generic_dispatch(cxx14::allocator_arg_t) { return 4; }
}

// CONTRACT: memory:38
TEST(MemoryUsesAllocator, UsesAllocatorConversionMatrix)
{
  // T 的嵌套 allocator_type 可从 Alloc 转换 → true。
  EXPECT_TRUE((cxx14::uses_allocator<UsesStdAllocator,
                                     cxx14::allocator<int> >::value));
  // allocator<short> 可经模板转换构造转为 allocator<int> → true。
  EXPECT_TRUE((cxx14::uses_allocator<UsesStdAllocator,
                                     cxx14::allocator<short> >::value));
  // 反向：new_allocator 不可转换为 allocator<int> → false。
  EXPECT_FALSE((cxx14::uses_allocator<UsesStdAllocator,
                                      cxx14::new_allocator<int> >::value));
  // T 无 allocator_type → 恒 false。
  EXPECT_FALSE((cxx14::uses_allocator<PlainType, cxx14::allocator<int> >::value));
  // new_allocator 感知类型 + new_allocator → true。
  EXPECT_TRUE((cxx14::uses_allocator<UsesNewAllocator,
                                     cxx14::new_allocator<int> >::value));
  // allocator<void> 感知类型 + allocator<void> → true。
  EXPECT_TRUE((cxx14::uses_allocator<UsesVoidAllocator,
                                     cxx14::allocator<void> >::value));
  // 别名与顶层同一实体：cxx14::memory::allocator 也要成立。
  EXPECT_TRUE((cxx14::uses_allocator<UsesStdAllocator,
                                     cxx14::memory::allocator<int> >::value));
}

// CONTRACT: memory:38
TEST(MemoryUsesAllocator, UsesAllocatorCvQualified)
{
  // cv 限定的 T 仍可用（allocator_type 的 cv 不影响判定）。
  EXPECT_TRUE((cxx14::uses_allocator<const UsesStdAllocator,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<volatile UsesStdAllocator,
                                     cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<const volatile UsesStdAllocator,
                                     cxx14::allocator<int> >::value));
  // cv 限定的 T 且无 allocator_type → 仍 false。
  EXPECT_FALSE((cxx14::uses_allocator<const PlainType,
                                      cxx14::allocator<int> >::value));
}

// CONTRACT: memory:39
TEST(MemoryUsesAllocator, AllocatorArgTagAndObject)
{
  // 标签类型可默认构造/拷贝构造，且是独立的空标签类型。
  cxx14::allocator_arg_t tag;
  cxx14::allocator_arg_t copy(tag);
  EXPECT_NE(static_cast<const void *>(&tag),
            static_cast<const void *>(&copy));   // 两个独立标签对象

  // 头内标签常量对象可使用、可取地址。
  const cxx14::allocator_arg_t &ref = cxx14::allocator_arg;
  EXPECT_EQ(&ref, &cxx14::allocator_arg);

  // 可作重载分派标签：标签重载优先。
  EXPECT_EQ(1, tag_dispatch(cxx14::allocator_arg, 0));
  EXPECT_EQ(2, tag_dispatch(5L, 0));
  EXPECT_EQ(4, tag_generic_dispatch(cxx14::allocator_arg));
  EXPECT_EQ(3, tag_generic_dispatch(5));
}

// CONTRACT: memory:40
TEST(MemoryUsesAllocator, MemoryNamespaceAliases)
{
  // 聚合头提供 cxx14::memory:: 规范面别名，与顶层是同一实体（同一类型）。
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

  // 标签常量对象经命名空间别名仍指向同一对象。
  EXPECT_EQ(&cxx14::allocator_arg, &cxx14::memory::allocator_arg);

  // uses_allocator 别名可用。
  EXPECT_TRUE((cxx14::memory::uses_allocator<UsesStdAllocator,
                                             cxx14::allocator<int> >::value));

  // 文档化差异：cxx14::memory::pointer_traits 不在别名集；顶层 pointer_traits
  // 可用（契约 #40 的 B 类边界说明）。
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<int *>::pointer,
                              int *>::value));
}
