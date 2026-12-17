// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：allocator / new_allocator / allocator<void>（契约 docs/test-contract/memory.md）。
//
// 输入只有契约文档的 A/B 契约行与公开聚合头 <cxx14/memory/memory.hpp>；每个 TEST
// 上方用 `// CONTRACT` 标记（一行一个行号）标明它锁定的契约行。纯 C++98、只用 gtest
// 断言、无平台/编译器/标准分支。
//
// 覆盖行：#1 #2 #3 #4 #5 #6 #7 #8 #9 #10 #44。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <new>

namespace
{
  // 重载一元 operator& 的类型：address 必须绕过它返回真实地址。
  struct AddressHijacker
  {
    int value;
    AddressHijacker() : value(0) { }
    AddressHijacker* operator&() { return 0; }
  };

  struct CopyTracked
  {
    static int copies;
    static int destructions;
    int value;
    CopyTracked() : value(0) { }
    CopyTracked(const CopyTracked& other) : value(other.value) { ++copies; }
    ~CopyTracked() { ++destructions; }
  };
  int CopyTracked::copies = 0;
  int CopyTracked::destructions = 0;

  struct ThrowingCopy
  {
    ThrowingCopy() { }
    ThrowingCopy(const ThrowingCopy&) { throw 7; }
  };

  // 通过 type_traits 公开面得到的高对齐类型（>= 64）：用于 over-aligned 分配路径。
  // 只用公开类型，不在测试里写任何编译器对齐扩展/宏，跨编译器语义一致。
  typedef cxx14::aligned_storage<64, 64>::type OverAligned64;

  bool is_aligned(const void* p, std::size_t alignment)
  {
    return reinterpret_cast<std::size_t>(p) % alignment == 0;
  }

  std::size_t over_aligned_max_size()
  {
    const std::size_t align = cxx14::alignment_of<OverAligned64>::value;
    return (static_cast<std::size_t>(-1) - align - sizeof(void *))
           / sizeof(OverAligned64);
  }

  // 契约 #5 允许的 max_size() 取值：非 over-aligned 类型为 SIZE_MAX/sizeof(T)；
  // over-aligned 类型（alignof(T) > alignof(long double)，由 ABI 决定）再扣减
  // (alignof(T) + sizeof(void*)) 头部。两个上界都按平台尺寸算出，不硬编码数值。
  std::size_t plain_max_size(std::size_t element_size)
  {
    return static_cast<std::size_t>(-1) / element_size;
  }

  std::size_t header_deducted_max_size(std::size_t element_size,
                                       std::size_t align)
  {
    return (static_cast<std::size_t>(-1) - align - sizeof(void *))
           / element_size;
  }
}

// CONTRACT: memory:1
TEST(MemoryAllocator, MemberTypesAndRebind)
{
  // cxx14::allocator<T>：value_type/pointer/const_pointer/reference/
  // const_reference/size_type/difference_type + rebind<U>::other。
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::const_pointer,
                              const int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::reference, int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::const_reference,
                              const int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::size_type,
                              std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::rebind<long>::other,
                              cxx14::allocator<long> >::value));

  // cxx14::new_allocator<T>：同一套成员与 rebind（GNU ext 扩展公开化）。
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::const_pointer,
                              const int *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::reference,
                              int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::const_reference,
                              const int &>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::size_type,
                              std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::new_allocator<int>::rebind<long>::other,
                              cxx14::new_allocator<long> >::value));
}

// CONTRACT: memory:2
// CONTRACT: memory:7
TEST(MemoryAllocator, CrossTypeConstructionAndEquality)
{
  cxx14::allocator<int> a;
  cxx14::allocator<int> copied(a);              // allocator(const allocator&)
  cxx14::allocator<short> cross(a);             // template<class U> allocator(const allocator<U>&)
  cxx14::allocator<int> back(cross);

  EXPECT_TRUE(a == copied);
  EXPECT_TRUE(a == cross);                      // 所有 allocator<T> 实例互等
  EXPECT_TRUE(cross == back);
  EXPECT_FALSE(a != copied);
  EXPECT_FALSE(a != cross);
  EXPECT_TRUE(copied == back);

  // 跨 value_type 构造可隐式进行（契约签名非 explicit），且无状态。
  cxx14::allocator<int> implicit_copy = cross;
  EXPECT_TRUE(implicit_copy == a);

  // new_allocator 同类型比较（契约 #10：只承诺同类型比较）。
  cxx14::new_allocator<int> n1;
  cxx14::new_allocator<int> n2;
  EXPECT_TRUE(n1 == n2);
  EXPECT_FALSE(n1 != n2);
}

// CONTRACT: memory:3
// CONTRACT: memory:6
// CONTRACT: memory:10
TEST(MemoryAllocator, AddressConstructDestroy)
{
  cxx14::allocator<AddressHijacker> a;
  AddressHijacker storage[2];
  storage[0].value = 1;
  storage[1].value = 2;

  // address 返回真实地址（绕过重载的 operator&）。
  EXPECT_EQ(static_cast<AddressHijacker *>(0), &storage[0]);
  EXPECT_EQ(storage, a.address(storage[0]));
  EXPECT_EQ(cxx14::addressof(storage[0]), a.address(storage[0]));

  const AddressHijacker &const_ref = storage[1];
  const AddressHijacker *const_addr = a.address(const_ref);
  EXPECT_EQ(static_cast<const AddressHijacker *>(storage + 1), const_addr);
  EXPECT_EQ(2, const_addr->value);

  // construct(p, const T&)：placement-new 拷贝构造；destroy(p)：显式析构。
  cxx14::allocator<CopyTracked> ca;
  CopyTracked *p = ca.allocate(1);
  CopyTracked source;
  source.value = 42;
  CopyTracked::copies = 0;
  CopyTracked::destructions = 0;
  ca.construct(p, source);
  EXPECT_EQ(1, CopyTracked::copies);
  EXPECT_EQ(42, p->value);
  ca.destroy(p);
  EXPECT_EQ(1, CopyTracked::destructions);
  ca.deallocate(p, 1);

  // new_allocator 的同一组成员（契约 #10）。
  cxx14::new_allocator<AddressHijacker> na;
  EXPECT_EQ(storage, na.address(storage[0]));
  cxx14::new_allocator<CopyTracked> nca;
  CopyTracked *np = nca.allocate(1);
  nca.construct(np, source);
  EXPECT_EQ(42, np->value);
  nca.destroy(np);
  nca.deallocate(np, 1);

  // construct 的构造异常必须透传。
  cxx14::allocator<ThrowingCopy> ta;
  ThrowingCopy *tp = ta.allocate(1);
  ThrowingCopy throwing_source;
  EXPECT_THROW(ta.construct(tp, throwing_source), int);
  ta.deallocate(tp, 1);
}

// CONTRACT: memory:4
TEST(MemoryAllocator, AllocateDeallocateRoundTrip)
{
  cxx14::allocator<int> a;
  int *p = a.allocate(4);
  ASSERT_TRUE(p != 0);
  for (int i = 0; i < 4; ++i)
    p[i] = i * 3;
  EXPECT_EQ(0, p[0]);
  EXPECT_EQ(6, p[2]);
  EXPECT_EQ(9, p[3]);
  a.deallocate(p, 4);

  // n == 0 合法：返回空实现或非空实现都可，但必须可交给 deallocate。
  int *zero = a.allocate(0);
  a.deallocate(zero, 0);

  // new_allocator 的分配/释放往返。
  cxx14::new_allocator<long> na;
  long *lp = na.allocate(2);
  ASSERT_TRUE(lp != 0);
  lp[0] = 11;
  lp[1] = 13;
  EXPECT_EQ(24, lp[0] + lp[1]);
  na.deallocate(lp, 2);
}

// CONTRACT: memory:4
TEST(MemoryAllocator, BadAllocPath)
{
  cxx14::allocator<int> a;
  const std::size_t max_n = a.max_size();
  ASSERT_GT(max_n, static_cast<std::size_t>(0));

  // n > max_size 必须抛 bad_alloc（不能回绕/静默小缓冲区）。
  // volatile 阻断编译期常量折叠（巨型 malloc 参数不需要编译期告警）。
  volatile std::size_t too_many = max_n + 1;
  EXPECT_THROW(a.allocate(too_many), std::bad_alloc);

  // n == max_size 同样必须 bad_alloc（契约 #4）。普通类型的该请求会落到通用
  // 分配器（接近 SIZE_MAX 字节的 malloc）：ASan/TSan 分配器在 operator new 抛
  // bad_alloc 之前就中止进程，无法观察异常；用 over-aligned 分配器验证同一上界
  // （其实现有显式上界检查，不会向底层分配器发起巨量请求）。
  cxx14::allocator<OverAligned64> oa;
  volatile std::size_t oa_at_max = oa.max_size();
  EXPECT_THROW(oa.allocate(oa_at_max), std::bad_alloc);

  // new_allocator 同语义（契约 #10 同 #4）。用 int 避免 char 的 max_size==SIZE_MAX
  // 在 +1 时回绕成 0（0 是合法请求）。
  cxx14::new_allocator<int> na;
  volatile std::size_t na_too_many = na.max_size() + 1;
  EXPECT_THROW(na.allocate(na_too_many), std::bad_alloc);
}

// CONTRACT: memory:4
TEST(MemoryAllocator, OverAlignedAllocation)
{
  const std::size_t alignment = cxx14::alignment_of<OverAligned64>::value;
  ASSERT_EQ(static_cast<std::size_t>(64), alignment);

  cxx14::allocator<OverAligned64> a;
  EXPECT_TRUE(a.max_size() > 0);
  OverAligned64 *p = a.allocate(3);
  ASSERT_TRUE(p != 0);
  EXPECT_TRUE(is_aligned(p, alignment));
  EXPECT_TRUE(is_aligned(p + 1, alignment));
  EXPECT_TRUE(is_aligned(p + 2, alignment));
  a.deallocate(p, 3);

  // new_allocator 的 over-aligned 路径同 #4。
  cxx14::new_allocator<OverAligned64> na;
  OverAligned64 *np = na.allocate(2);
  ASSERT_TRUE(np != 0);
  EXPECT_TRUE(is_aligned(np, alignment));
  EXPECT_TRUE(is_aligned(np + 1, alignment));
  na.deallocate(np, 2);
}

// CONTRACT: memory:4
// CONTRACT: memory:5
TEST(MemoryAllocator, OverAlignedMaxSizeDeductsHeader)
{
  cxx14::allocator<OverAligned64> a;
  EXPECT_EQ(over_aligned_max_size(), a.max_size());

  // 头部（对齐值 + void*）扣减：必须严格小于“不扣头部”的朴素上界。
  EXPECT_TRUE(a.max_size() < static_cast<std::size_t>(-1) / sizeof(OverAligned64));

  // max_size() 必须是可传给 allocate 的最大 n；n 再大即 bad_alloc（不能回绕）。
  volatile std::size_t too_many = a.max_size() + 1;
  EXPECT_THROW(a.allocate(too_many), std::bad_alloc);
  volatile std::size_t at_max = a.max_size();
  EXPECT_THROW(a.allocate(at_max), std::bad_alloc);
}

// CONTRACT: memory:5
// CONTRACT: memory:10
TEST(MemoryAllocator, MaxSizeValue)
{
  cxx14::allocator<int> ai;
  cxx14::allocator<char> ac;
  cxx14::allocator<double> ad;

  // 契约 #5：max_size() 是“可传给 allocate 的最大 n”。非 over-aligned 类型为
  // SIZE_MAX/sizeof(T)；over-aligned 类型再扣对齐头部。某类型是否 over-aligned
  // 由 ABI 的 alignof(long double) 决定，故只断契约允许的两个取值之一（两值均按
  // sizeof/alignof 现算），不硬编码平台数值。
  EXPECT_EQ(plain_max_size(sizeof(int)), ai.max_size());
  const std::size_t ad_plain = plain_max_size(sizeof(double));
  const std::size_t ad_deducted =
      header_deducted_max_size(sizeof(double),
                               cxx14::alignment_of<double>::value);
  EXPECT_TRUE(ad.max_size() == ad_plain || ad.max_size() == ad_deducted)
      << "max_size()=" << ad.max_size() << "，契约允许 " << ad_plain << " 或 "
      << ad_deducted;

  // char 的对齐为 1，任何 ABI 下都不会走 over-aligned 扣减路径。
  EXPECT_EQ(plain_max_size(sizeof(char)), ac.max_size());

  // 上界关系：0 < max_size()（且 allocate(max_size()+1) 必抛，见 BadAllocPath）。
  EXPECT_GT(ai.max_size(), static_cast<std::size_t>(0));
  EXPECT_GT(ac.max_size(), static_cast<std::size_t>(0));
  EXPECT_GT(ad.max_size(), static_cast<std::size_t>(0));

  // new_allocator 与 allocator 同口径（契约 #10）。
  cxx14::new_allocator<int> ni;
  EXPECT_EQ(ai.max_size(), ni.max_size());
  EXPECT_EQ(plain_max_size(sizeof(int)), ni.max_size());
}

// CONTRACT: memory:8
// CONTRACT: memory:10
TEST(MemoryAllocator, PropagateAndAlwaysEqualMembers)
{
  // allocator<T> 的 LWG2103 成员与 is_always_equal 均为 true_type。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::allocator<int>::propagate_on_container_move_assignment,
               cxx14::true_type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<int>::is_always_equal,
                              cxx14::true_type>::value));
  EXPECT_TRUE(cxx14::allocator<int>::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator<int>::is_always_equal::value);

  // allocator_traits 透传同值。
  EXPECT_TRUE(cxx14::allocator_traits<
              cxx14::allocator<int> >::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator_traits<cxx14::allocator<int> >::is_always_equal::value);

  // new_allocator 提供 pocma（契约 #10）；无 is_always_equal 成员，traits 按
  // is_empty 回退为 true（空分配器）。
  EXPECT_TRUE(cxx14::new_allocator<int>::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator_traits<
              cxx14::new_allocator<int> >::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator_traits<
              cxx14::new_allocator<int> >::is_always_equal::value);
}

// CONTRACT: memory:9
TEST(MemoryAllocator, VoidAllocatorTypes)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::const_pointer,
                              const void *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::rebind<int>::other,
                              cxx14::allocator<int> >::value));
  EXPECT_TRUE(cxx14::allocator<void>::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator<void>::is_always_equal::value);
}

// CONTRACT: memory:9
TEST(MemoryAllocator, AllocatorVoidTraits)
{
  typedef cxx14::allocator_traits<cxx14::allocator<void> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::const_pointer, const void *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::size_type, std::size_t>::value));
  EXPECT_TRUE(Traits::is_always_equal::value);
}

// CONTRACT: memory:44
TEST(MemoryAllocator, InvalidUsageConstraintsAreCompileTimeOnly)
{
  // 契约行 #44 的负向证据是 tests/negative/memory/ 的编译失败用例（本任务不改）；
  // 此处锁定这些约束赖以成立的正向公开面：traits 的 value_type 由分配器提供、
  // pointer_traits 的 rebind 只在有嵌套 rebind/类模板形态时可用、allocator<void>
  // 的类型面完整（因而其 allocate 缺失是编译期事实而非运行期行为）。
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator_traits<
               cxx14::allocator<int> >::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::allocator<void>::rebind<int>::other,
                              cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::pointer_traits<int *>::rebind<long>::other,
                              long *>::value));
}
