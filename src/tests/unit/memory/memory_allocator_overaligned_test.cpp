// ===========================================================================
// memory_allocator_overaligned_test.cpp —— BUG-MEMORY-001 [P0] 回归用例
//
// 缺陷：`detail/container/allocator.hpp` 的 `__aligned_alloc` 把
// `n * sizeof(T)` 直接交给 `malloc(__bytes + __align + sizeof(void*))`，
// 且 over-aligned 类型的 `max_size()` 未扣减对齐头部开销。n == max_size()
// 时 `__bytes + __align + sizeof(void*)` 在 size_t 上回绕成小值 → 返回过小
// 缓冲区 → 写隐藏的原始指针槽时堆越界（堆破坏）。公开可达路径：
// `vector<over-aligned>::reserve(vector::max_size())`。
//
// 修复契约（本用例锁定）：
//   * over-aligned 的 `max_size()` 扣减 `__align + sizeof(void*)` 头部开销
//     （等于 `(SIZE_MAX - align - sizeof(void*)) / sizeof(T)`，沿用 GCC 6.4
//     的 SIZE_MAX 基线；非 over-aligned 分支不扣减，保持逐字兼容），
//     `max_size() * sizeof(T) + align + sizeof(void*)` 不再回绕；
//   * `allocate(n)` 在 n == max_size()（无法满足的存储）或 n > max_size()
//     时抛 `std::bad_alloc`，绝不返回带外缓冲区；
//   * 小规模 over-aligned 分配（n = 0/1/3）仍正常工作：地址满足对齐、可写、
//     可释放（deallocate 取回原始 malloc 指针，配平无泄漏）；
//   * 非 over-aligned 类型（int / long double）的 `max_size()` 保持 GCC 6.4
//     的 `SIZE_MAX / sizeof(T)` 口径，不被本次修复改变；
//   * `vector<over-aligned>::reserve(max_size())` 必须抛 bad_alloc（或
//     length_error），且失败后容器不变（capacity() == 0）。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>
#include <stdexcept>

#if !CXX14_HAS_ALIGNOF || !CXX14_HAS_ALIGNAS
# error "memory_allocator_overaligned_test 需要 CXX14_ALIGNOF/CXX14_ALIGNAS（不得用跳过冒充通过）"
#endif

namespace
{

// 四档 over-aligned 类型：sizeof == alignof（对齐属性保证 sizeof 补齐到对齐值）
struct CXX14_ALIGNAS(32) Aligned32
{
  char d[32];
};
struct CXX14_ALIGNAS(64) Aligned64
{
  char d[64];
};
struct CXX14_ALIGNAS(128) Aligned128
{
  char d[128];
};
struct CXX14_ALIGNAS(256) Aligned256
{
  char d[256];
};

// ---------------------------------------------------------------------------
// max_size() 的修复不变量：乘法/对齐头部都不允许回绕
// ---------------------------------------------------------------------------
template <typename T>
void
check_max_size_invariant()
{
  cxx14::allocator<T> a;
  const std::size_t n = a.max_size();
  EXPECT_TRUE(n > 0);
  // (1) 元素字节数本身可表示
  EXPECT_TRUE(n <= std::size_t(-1) / sizeof(T));
  const std::size_t bytes = n * sizeof(T);
  EXPECT_TRUE(bytes / sizeof(T) == n);
  // (2) over-aligned 分配路径的额外头部（__align + sizeof(void*)）不会溢
  EXPECT_TRUE(bytes <= std::size_t(-1) - CXX14_ALIGNOF(T) - sizeof(void*));
  // (3) 对齐开销确实已从 max_size() 扣减，且扣减口径为
  //     (SIZE_MAX - align - sizeof(void*)) / sizeof(T)
  //     （旧实现返回 SIZE_MAX / sizeof(T)，n == max_size 时头部相加回绕）。
  EXPECT_TRUE(n < std::size_t(-1) / sizeof(T));
  EXPECT_TRUE(n == (std::size_t(-1) - CXX14_ALIGNOF(T) - sizeof(void*))
                    / sizeof(T));
}

// 小规模分配：地址满足对齐、可写、释放后无泄漏（valgrind/asan 检查）
template <typename T>
void
check_small_allocations()
{
  cxx14::allocator<T> a;

  // n == 0 合法
  T* p0 = a.allocate(0);
  a.deallocate(p0, 0);

  T* p = a.allocate(3);
  EXPECT_TRUE(p != 0);
  EXPECT_TRUE(reinterpret_cast<std::size_t>(p) % CXX14_ALIGNOF(T) == 0);
  for (int i = 0; i < 3; ++i)
    p[i].d[0] = static_cast<char>(i + 1);
  EXPECT_TRUE(p[0].d[0] == 1 && p[1].d[0] == 2 && p[2].d[0] == 3);
  a.deallocate(p, 3);
}

// 无法满足的存储请求必须走 bad_alloc（n == max_size 与 n > max_size）
template <typename T>
void
check_huge_allocations_throw()
{
  cxx14::allocator<T> a;
  EXPECT_THROW(a.allocate(a.max_size()), std::bad_alloc);
  EXPECT_THROW(a.allocate(a.max_size() + 1), std::bad_alloc);

  // 完整版 allocator_traits 的转发路径同样
  EXPECT_THROW(cxx14::allocator_traits<cxx14::allocator<T> >::allocate(
                 a, a.max_size()),
               std::bad_alloc);
}

} // namespace

TEST(MemoryOveralignedAlloc, max_size_deducts_alignment_overhead)
{
  check_max_size_invariant<Aligned32>();
  check_max_size_invariant<Aligned64>();
  check_max_size_invariant<Aligned128>();
  check_max_size_invariant<Aligned256>();
}

TEST(MemoryOveralignedAlloc, allocate_max_size_throws_bad_alloc)
{
  check_huge_allocations_throw<Aligned32>();
  check_huge_allocations_throw<Aligned64>();
  check_huge_allocations_throw<Aligned128>();
  check_huge_allocations_throw<Aligned256>();
}

TEST(MemoryOveralignedAlloc, small_allocations_stay_usable)
{
  check_small_allocations<Aligned32>();
  check_small_allocations<Aligned64>();
  check_small_allocations<Aligned128>();
  check_small_allocations<Aligned256>();
}

TEST(MemoryOveralignedAlloc, non_overaligned_max_size_unchanged)
{
  // 对齐开销只从 over-aligned 分支扣减；基础对齐类型保持 GCC 6.4 口径
  // （SIZE_MAX / sizeof(T)，LWG3190 的 PTRDIFF_MAX 口径不是本次修复范围）。
  cxx14::allocator<int> ai;
  cxx14::allocator<long double> ald;
  cxx14::allocator<Aligned64> a64;
  EXPECT_TRUE(ai.max_size() == std::size_t(-1) / sizeof(int));
  EXPECT_TRUE(ald.max_size() == std::size_t(-1) / sizeof(long double));
  EXPECT_TRUE(a64.max_size() < std::size_t(-1) / sizeof(Aligned64));
}

TEST(MemoryOveralignedAlloc, vector_reserve_max_size_throws)
{
  // 公开容器可达路径：vector<over-aligned>::reserve(vector::max_size())
  cxx14::vector<Aligned64> v;
  EXPECT_TRUE(v.max_size() == cxx14::allocator<Aligned64>().max_size());

  bool threw = false;
  try
  {
    v.reserve(v.max_size());
  }
  catch (const std::bad_alloc&)
  {
    threw = true;
  }
  catch (const std::length_error&)
  {
    threw = true;
  }
  EXPECT_TRUE(threw);
  // 异常后强保证：容器未被修改
  EXPECT_TRUE(v.capacity() == 0);
  EXPECT_TRUE(v.size() == 0);

  // 正常规模的 reserve/push_back 仍然可用，且元素地址满足 over-alignment
  v.reserve(3);
  EXPECT_TRUE(v.capacity() >= 3);
  for (int i = 0; i < 3; ++i)
  {
    Aligned64 x;
    x.d[0] = static_cast<char>(i + 10);
    v.push_back(x);
  }
  EXPECT_TRUE(v.size() == 3);
  EXPECT_TRUE(reinterpret_cast<std::size_t>(&v[0]) % CXX14_ALIGNOF(Aligned64)
              == 0);
  EXPECT_TRUE(v[0].d[0] == 10 && v[1].d[0] == 11 && v[2].d[0] == 12);
}
