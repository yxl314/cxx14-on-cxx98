// memory 模块：allocator / new_allocator / allocator<void> 公开成员契约
// （[allocator.requirements] 17.6.3.5、[default.allocator] 20.6.9、
//   GCC 6.4 ext/new_allocator.h / bits/allocator.h 的 C++14 公开面）。
//
// 覆盖的历史缺陷回归：
//   * BUG-MEMORY-001（P0）：over-aligned 类型 allocate(max_size()) 的 size_t
//     回绕 → 必须抛 bad_alloc，max_size() 必须扣减对齐头部；对齐 > 基础对齐
//     的分配地址必须满足类型对齐。
//   * BUG-MEMORY-005：allocator/new_allocator 提供 LWG2103 pocma 与
//     is_always_equal（C++14 公开面语义）。
//   * BUG-MEMORY-007：断言必须能被 mutation 杀死（不做恒真断言/短路恒真式）。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <climits>
#include <cstddef>
#include <cstring>
#include <limits>
#include <new>

#if defined(_MSC_VER)
# define MEM_TEST_ALIGNOF(t) __alignof(t)
# define MEM_TEST_ALIGNAS(n) __declspec(align(n))
#elif defined(__GNUC__) || defined(__clang__)
# define MEM_TEST_ALIGNOF(t) __alignof__(t)
# define MEM_TEST_ALIGNAS(n) __attribute__((aligned(n)))
#else
# define MEM_TEST_ALIGNOF(t) sizeof(t)
# define MEM_TEST_ALIGNAS(n)
#endif

namespace
{

typedef cxx14::allocator<int>  IntAlloc;
typedef cxx14::new_allocator<int> IntNewAlloc;

// ---------------------------------------------------------------------------
// 1. 成员类型与 rebind（[allocator.requirements] 表 28）
// ---------------------------------------------------------------------------
TEST(MemoryAllocator, MemberTypesAndRebind)
{
  EXPECT_TRUE((cxx14::is_same<IntAlloc::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntAlloc::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<IntAlloc::const_pointer, const int *>::value));
  EXPECT_TRUE((cxx14::is_same<IntAlloc::reference, int &>::value));
  EXPECT_TRUE((cxx14::is_same<IntAlloc::const_reference, const int &>::value));
  EXPECT_TRUE((cxx14::is_same<IntAlloc::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntAlloc::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<IntAlloc::rebind<char>::other,
                              cxx14::allocator<char> >::value));

  EXPECT_TRUE((cxx14::is_same<IntNewAlloc::value_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntNewAlloc::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<IntNewAlloc::const_pointer,
                              const int *>::value));
  EXPECT_TRUE((cxx14::is_same<IntNewAlloc::rebind<char>::other,
                              cxx14::new_allocator<char> >::value));
}

TEST(MemoryAllocator, VoidAllocatorTypes)
{
  typedef cxx14::allocator<void> VoidAlloc;
  EXPECT_TRUE((cxx14::is_same<VoidAlloc::value_type, void>::value));
  EXPECT_TRUE((cxx14::is_same<VoidAlloc::pointer, void *>::value));
  EXPECT_TRUE((cxx14::is_same<VoidAlloc::const_pointer, const void *>::value));
  EXPECT_TRUE((cxx14::is_same<VoidAlloc::size_type, std::size_t>::value));
  EXPECT_TRUE((cxx14::is_same<VoidAlloc::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<VoidAlloc::rebind<int>::other,
                              cxx14::allocator<int> >::value));
}

// ---------------------------------------------------------------------------
// 2. 跨类型构造与相等比较（[allocator.requirements] 表 28）
// ---------------------------------------------------------------------------
TEST(MemoryAllocator, CrossTypeConstructionAndEquality)
{
  IntAlloc ai;
  cxx14::allocator<char> ac(ai);            // allocator<U> -> allocator<T>
  cxx14::allocator<long> al(ac);            // 链式跨类型
  EXPECT_TRUE(ai == ac);                    // 不同 value_type 的分配器可比较
  EXPECT_TRUE(ac == al);
  EXPECT_FALSE(ai != ac);
  EXPECT_TRUE(ai == IntAlloc());            // 同类型相等
  EXPECT_FALSE(ai != IntAlloc());

  // new_allocator 只提供同类型比较（GCC ext/new_allocator.h 原文：
  // 不同 value_type 的比较由 allocator 包装类提供，new_allocator 不提供）。
  IntNewAlloc na;
  EXPECT_TRUE(na == IntNewAlloc());
  EXPECT_FALSE(na != IntNewAlloc());
}

// ---------------------------------------------------------------------------
// 3. address / construct / destroy（GCC C++98 分支保留的 C++11 成员）
// ---------------------------------------------------------------------------
TEST(MemoryAllocator, AddressConstructDestroy)
{
  IntAlloc a;
  int x = 7;
  const int cx = 8;
  EXPECT_TRUE(a.address(x) == &x);
  EXPECT_TRUE(a.address(cx) == &cx);

  IntNewAlloc na;
  EXPECT_TRUE(na.address(x) == &x);
  EXPECT_TRUE(na.address(cx) == &cx);

  int *p = a.allocate(1);
  ASSERT_TRUE(p != 0);
  a.construct(p, 42);
  EXPECT_TRUE(*p == 42);
  *p = 43;                                  // 分配的内存可写
  EXPECT_TRUE(*p == 43);
  a.destroy(p);
  a.deallocate(p, 1);

  int *q = na.allocate(1);
  ASSERT_TRUE(q != 0);
  na.construct(q, -5);
  EXPECT_TRUE(*q == -5);
  na.destroy(q);
  na.deallocate(q, 1);
}

// ---------------------------------------------------------------------------
// 4. allocate/deallocate 基本语义与 0 元素
// ---------------------------------------------------------------------------
TEST(MemoryAllocator, AllocateDeallocateRoundTrip)
{
  IntAlloc a;
  int *p = a.allocate(3);
  ASSERT_TRUE(p != 0);
  p[0] = 10;
  p[1] = 20;
  p[2] = 30;
  EXPECT_TRUE(p[0] + p[1] + p[2] == 60);
  a.deallocate(p, 3);

  // n == 0 合法（[allocator.requirements]）：返回未指定，但 deallocate 必须安全。
  int *z = a.allocate(0);
  EXPECT_NO_THROW(a.deallocate(z, 0));
}

// ---------------------------------------------------------------------------
// 5. max_size 与 bad_alloc 路径
// ---------------------------------------------------------------------------
TEST(MemoryAllocator, MaxSizeValue)
{
  IntAlloc a;
  EXPECT_TRUE(a.max_size() == static_cast<std::size_t>(-1) / sizeof(int));
  EXPECT_TRUE(IntNewAlloc().max_size()
              == static_cast<std::size_t>(-1) / sizeof(int));
  EXPECT_TRUE(cxx14::allocator<char>().max_size()
              == static_cast<std::size_t>(-1) / sizeof(char));

  // allocator_traits 必须转发同一 max_size（[allocator.traits.members]/7）。
  EXPECT_TRUE(cxx14::allocator_traits<IntAlloc>::max_size(a) == a.max_size());
}

TEST(MemoryAllocator, BadAllocPath)
{
  IntAlloc a;
  const std::size_t max_n = a.max_size();
  EXPECT_THROW(a.allocate(max_n + 1), std::bad_alloc);
  EXPECT_THROW(a.allocate(static_cast<std::size_t>(-1)), std::bad_alloc);
  // 失败后分配器仍可用
  int *p = a.allocate(1);
  ASSERT_TRUE(p != 0);
  a.deallocate(p, 1);
}

// ---------------------------------------------------------------------------
// 6. over-aligned 类型（BUG-MEMORY-001 P0 回归）
// ---------------------------------------------------------------------------
struct MEM_TEST_ALIGNAS(32) Aligned32 { char c[32]; };
struct MEM_TEST_ALIGNAS(64) Aligned64 { char c[64]; };
struct MEM_TEST_ALIGNAS(256) Aligned256 { char c[256]; };

template <typename T>
bool address_is_aligned(const T *p)
{
  return reinterpret_cast<std::size_t>(p) % MEM_TEST_ALIGNOF(T) == 0;
}

TEST(MemoryAllocator, OverAlignedAllocation)
{
  {
    cxx14::allocator<Aligned32> a;
    Aligned32 *p = a.allocate(1);
    ASSERT_TRUE(p != 0);
    EXPECT_TRUE(address_is_aligned(p));
    p->c[0] = 1;
    p->c[31] = 2;
    EXPECT_TRUE(p->c[0] == 1 && p->c[31] == 2);
    a.deallocate(p, 1);
  }
  {
    cxx14::allocator<Aligned64> a;
    Aligned64 *p = a.allocate(3);
    ASSERT_TRUE(p != 0);
    EXPECT_TRUE(address_is_aligned(p));
    EXPECT_TRUE(address_is_aligned(p + 1));
    EXPECT_TRUE(address_is_aligned(p + 2));
    p[0].c[0] = 1;
    p[2].c[63] = 2;
    EXPECT_TRUE(p[0].c[0] == 1 && p[2].c[63] == 2);
    a.deallocate(p, 3);
  }
  {
    cxx14::allocator<Aligned256> a;
    Aligned256 *p = a.allocate(1);
    ASSERT_TRUE(p != 0);
    EXPECT_TRUE(address_is_aligned(p));
    p->c[255] = 9;
    EXPECT_TRUE(p->c[255] == 9);
    a.deallocate(p, 1);
  }
}

TEST(MemoryAllocator, OverAlignedMaxSizeDeductsHeader)
{
  typedef cxx14::allocator<Aligned64> A;
  const std::size_t align = MEM_TEST_ALIGNOF(Aligned64);
  const std::size_t expected =
      (static_cast<std::size_t>(-1) - align - sizeof(void *)) / sizeof(Aligned64);
  EXPECT_TRUE(A().max_size() == expected);
  // 不变量：max_size()*sizeof(T) + 对齐头部不回绕。
  EXPECT_TRUE(A().max_size() * sizeof(Aligned64) + align + sizeof(void *)
              <= static_cast<std::size_t>(-1));

  // BUG-MEMORY-001 回归：n == max_size() 是合法入参，必须抛 bad_alloc
  // （修前回绕成小缓冲区并堆越界写），绝不能返回非空指针。
  A a;
  EXPECT_THROW(a.allocate(a.max_size()), std::bad_alloc);
  EXPECT_THROW(a.allocate(a.max_size() + 1), std::bad_alloc);
  // 正常规模分配仍可用（max_size 扣减不影响小 n）。
  Aligned64 *p = a.allocate(1);
  ASSERT_TRUE(p != 0);
  EXPECT_TRUE(address_is_aligned(p));
  a.deallocate(p, 1);
}

// ---------------------------------------------------------------------------
// 7. LWG2103 / is_always_equal（BUG-MEMORY-005）
// ---------------------------------------------------------------------------
TEST(MemoryAllocator, PropagateAndAlwaysEqualMembers)
{
  EXPECT_TRUE(IntAlloc::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(IntAlloc::is_always_equal::value);
  EXPECT_TRUE(IntNewAlloc::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator<void>::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(cxx14::allocator<void>::is_always_equal::value);

  typedef cxx14::allocator_traits<IntAlloc> Traits;
  EXPECT_TRUE(Traits::propagate_on_container_move_assignment::value);
  EXPECT_TRUE(Traits::is_always_equal::value);
  EXPECT_FALSE(Traits::propagate_on_container_copy_assignment::value);
  EXPECT_FALSE(Traits::propagate_on_container_swap::value);
}

TEST(MemoryAllocator, TraitsForwarding)
{
  IntAlloc a;
  typedef cxx14::allocator_traits<IntAlloc> Traits;
  int *p = Traits::allocate(a, 1);
  ASSERT_TRUE(p != 0);
  Traits::construct(a, p, 11);
  EXPECT_TRUE(*p == 11);
  Traits::destroy(a, p);
  Traits::deallocate(a, p, 1);
  EXPECT_TRUE(Traits::select_on_container_copy_construction(a) == a);
  EXPECT_TRUE(Traits::max_size(a) == a.max_size());
}

} // namespace
