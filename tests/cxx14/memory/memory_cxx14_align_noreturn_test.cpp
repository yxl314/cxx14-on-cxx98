// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 1.1.8 标准属性/对齐/TLS 审查 C++14 对拍测试（task-197）。
//
// 输入只有公开聚合头 <cxx14/memory/memory.hpp> + 标准头 + gtest；不引用
// CXX14_* 宏、cxx14::detail::、平台/编译器/标准分支；不写宿主 std 实现定义
// 差异断言。每个 TEST 上方用 `// CONTRACT` 标明它锁定的契约行。
//
// 覆盖契约行：#4（allocator over-aligned 分配 / max_size 扣减 / 越界 bad_alloc）、
// #5（max_size）、#10（new_allocator over-aligned 路径）、#26/#27（pointer_traits
// <T*>::pointer_to noexcept）、#30（align 的 C++14 noexcept 与对齐语义）、
// #45（pointer_safety 族异常规范）、#31/#32/#34/#38/#39/#41（公开面属性哨兵）。
//
// 1.1.8 审计要点（详见 docs/验证/1.1.8/memory.md）：
//   * C++14 档 `CXX14_ALIGNOF` 展开为标准 `alignof`，over-aligned 分支按标准
//     拼写生效：`alignas(32/64/128/256)` 类型经 allocator/new_allocator 分配
//     得到的地址满足 `alignof(T)`；`allocate(max_size())` 经上界检查抛
//     `std::bad_alloc`（不静默回绕）。`alignas(512)` 超出 `type_traits`
//     `aligned_storage` 的 1..256 对齐桶上限，但 memory 自己的分配/对齐路径
//     只做地址算术与 `operator new`/`malloc`，不受该桶限制（契约 #4/#5）。
//   * `CXX14_NORETURN` 展开为 `[[noreturn]]` 的消费点只在
//     detail/error/throw_helpers（memory 越界路径调用 `__throw_bad_alloc`）：
//     C++14 严格档 `-Werror` 下声明/调用点零诊断；异常开启时抛 bad_alloc、
//     -fno-exceptions 时 abort（探针验证，见报告 §6）。
//     memory 公开面本身无 `[[noreturn]]`/`[[deprecated]]`/`[[carries_dependency]]`
//     消费点（B 类登记）；`PublicSurfaceIsUsableWithoutAttributeConsumption`
//     在 `-Werror` 下完整调用公开面作为属性哨兵。
//   * `align()` 为 C++14 `noexcept`（[ptr.align]；GCC 6.4 <memory>:115）；非 2 的
//     幂/0 为文档化 B 边界（返回空且不改参数）。
//   * `declare_reachable` / `undeclare_reachable` / `declare_no_pointers` /
//     `undeclare_no_pointers` 与 GCC 6.4 <memory>:131-142 一致未标 `noexcept`；
//     `get_pointer_safety()` 为 `noexcept`（GCC 6.4 <memory>:147）。
//   * TLS：memory 公开面无 `thread_local` API、实现无内部 TLS 载体（B 类登记，
//     不伪造公开 TLS API）；C++14 用户侧可用标准 `thread_local` 自建每线程
//     `cxx14::pointer_safety` / `cxx14::allocator` 实例，每线程实例独立。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>

#include <cstddef>
#include <new>
#include <thread>
#include <type_traits>

namespace
{
  // 标准 C++14 alignas 拼写的高对齐类型（over-aligned：alignof > alignof(long double)）。
  // 尺寸由标准对齐规则强制为对齐值的整数倍（struct 含 char 成员 + alignas(N)）。
  struct OverAligned32 { alignas(32) char c; };
  struct OverAligned64 { alignas(64) char c; };
  struct OverAligned128 { alignas(128) char c; };
  struct OverAligned256 { alignas(256) char c; };
  // 超出 aligned_storage 1..256 桶上限（alignas(512)）：memory 的 allocator/
  // new_allocator/align 仍必须正确工作（不依赖对齐桶；super 对齐由 __aligned_alloc
  // 手工对齐路径负责）。
  struct OverAligned512 { alignas(512) char c; };

  // 非 over-aligned 对照组：double 的自然对齐 <= long double 对齐，任何 ABI 下
  // 都不会走 __aligned_alloc 分支（契约 #4/#5 的普通路径）。
  struct Plain { double d; };

  // uses_allocator 的正向探针类型（有嵌套 allocator_type）。
  struct AllocAware
  {
    typedef cxx14::allocator<int> allocator_type;
  };

  // 用户侧 thread_local memory 对象（B 类登记：memory 公开面无 TLS API，
  // 标准 thread_local 可直接承载其公开类型）。命名空间级每线程实例。
  thread_local cxx14::pointer_safety g_tls_safety = cxx14::pointer_safety::relaxed;
  thread_local cxx14::allocator<int> g_tls_alloc;
  thread_local int* g_tls_main_slot = 0;

  bool is_aligned(const void* p, std::size_t alignment)
  {
    return reinterpret_cast<std::size_t>(p) % alignment == 0;
  }

  // 契约 #5（K2）：over-aligned 类型的 max_size 扣减对齐头部
  // (SIZE_MAX - align - sizeof(void*)) / sizeof(T)。
  template <typename T>
  std::size_t over_aligned_max_size()
  {
    return (static_cast<std::size_t>(-1) - alignof(T) - sizeof(void*)) / sizeof(T);
  }

  // 对一种 over-aligned 类型验证 allocator / new_allocator / allocator_traits
  // 三条分配路径：地址满足 alignof(T)、可读写、可释放；并验证 max_size 与越界
  // bad_alloc。所有断言无条件执行。
  template <typename T>
  void check_over_aligned_type()
  {
    // 标准 C++14：alignas(N) 类型 alignof 必为 N，sizeof 为 N 的整数倍。
    static_assert(alignof(T) == 32 || alignof(T) == 64
                      || alignof(T) == 128 || alignof(T) == 256
                      || alignof(T) == 512,
                  "test types must be standard alignas over-aligned types");
    static_assert(sizeof(T) % alignof(T) == 0,
                  "sizeof of alignas type is a multiple of its alignment");

    // 1) allocator<T>::allocate/deallocate（契约 #4）
    cxx14::allocator<T> a;
    T* p = a.allocate(3);
    ASSERT_TRUE(p != 0);
    EXPECT_TRUE(is_aligned(p, alignof(T)));
    EXPECT_TRUE(is_aligned(p + 1, alignof(T)));
    EXPECT_TRUE(is_aligned(p + 2, alignof(T)));
    p[0].c = 11;
    p[1].c = 22;
    p[2].c = 33;
    EXPECT_EQ(p[0].c, 11);
    EXPECT_EQ(p[2].c, 33);
    a.deallocate(p, 3);

    // n == 0 合法（[allocator.requirements]；返回值未指定，只要求可 deallocate）。
    T* z = a.allocate(0);
    if (z != 0)
      {
        EXPECT_TRUE(is_aligned(z, alignof(T)));
      }
    a.deallocate(z, 0);

    // 2) new_allocator<T> 直连路径（契约 #10）
    cxx14::new_allocator<T> na;
    T* np = na.allocate(2);
    ASSERT_TRUE(np != 0);
    EXPECT_TRUE(is_aligned(np, alignof(T)));
    EXPECT_TRUE(is_aligned(np + 1, alignof(T)));
    np[0].c = 44;
    np[1].c = 55;
    EXPECT_EQ(np[1].c, 55);
    na.deallocate(np, 2);

    // 3) allocator_traits 分配 + construct/destroy（契约 #4/#11 组合路径）
    typedef cxx14::allocator_traits<cxx14::allocator<T> > traits;
    cxx14::allocator<T> ta;
    T* mem = traits::allocate(ta, 2);
    ASSERT_TRUE(mem != 0);
    EXPECT_TRUE(is_aligned(mem, alignof(T)));
    traits::construct(ta, mem);
    traits::construct(ta, mem + 1);
    mem[0].c = 66;
    EXPECT_EQ(mem[0].c, 66);
    traits::destroy(ta, mem);
    traits::destroy(ta, mem + 1);
    traits::deallocate(ta, mem, 2);

    // 4) max_size 扣减对齐头部（契约 #5 / K2）与越界 bad_alloc（契约 #4）。
    EXPECT_EQ(a.max_size(), over_aligned_max_size<T>());
    EXPECT_EQ(na.max_size(), over_aligned_max_size<T>());
    EXPECT_EQ(traits::max_size(ta), over_aligned_max_size<T>());
    EXPECT_LT(a.max_size(), static_cast<std::size_t>(-1) / sizeof(T));

    // volatile 阻断 -O2 常量折叠（R2-S1 诊断面）；over-aligned 分支先做上界检查，
    // 必抛 std::bad_alloc，不会把 ~SIZE_MAX 字节交给 malloc。
    bool threw = false;
    try
    {
      volatile std::size_t at_max = a.max_size();
      T* q = traits::allocate(ta, at_max);
      traits::deallocate(ta, q, at_max);
    }
    catch (const std::bad_alloc&)
    {
      threw = true;
    }
    EXPECT_TRUE(threw);
  }
} // namespace

// 契约 #4 / #5 / #10 / #11：标准 alignas 高对齐类型的分配、对齐与 max_size。
// CONTRACT: memory:4
// CONTRACT: memory:5
// CONTRACT: memory:10
TEST(MemoryCxx14Align, OverAlignedTypesThroughAllocatorPaths)
{
  // 标准强制：alignas(N) 类型对齐为 N、尺寸为 N 的整数倍。
  static_assert(alignof(OverAligned32) == 32, "alignas(32) sets alignment 32");
  static_assert(alignof(OverAligned64) == 64, "alignas(64) sets alignment 64");
  static_assert(alignof(OverAligned128) == 128, "alignas(128) sets alignment 128");
  static_assert(alignof(OverAligned256) == 256, "alignas(256) sets alignment 256");
  static_assert(alignof(OverAligned512) == 512, "alignas(512) sets alignment 512");
  static_assert(sizeof(OverAligned32) == 32, "alignas(32) struct size 32");
  static_assert(sizeof(OverAligned64) == 64, "alignas(64) struct size 64");
  static_assert(sizeof(OverAligned128) == 128, "alignas(128) struct size 128");
  static_assert(sizeof(OverAligned256) == 256, "alignas(256) struct size 256");
  static_assert(sizeof(OverAligned512) == 512, "alignas(512) struct size 512");

  // 阈值分支：alignof(T) > alignof(long double) 时 allocator 才走 __aligned_alloc
  // 手工对齐路径；上述类型在 x86-64（long double 16）与 i386（long double 4）均命中。
  static_assert(alignof(OverAligned32) > alignof(long double),
                "OverAligned32 must exceed the allocator over-aligned threshold");
  static_assert(alignof(OverAligned512) > alignof(long double),
                "OverAligned512 must exceed the allocator over-aligned threshold");

  check_over_aligned_type<OverAligned32>();
  check_over_aligned_type<OverAligned64>();
  check_over_aligned_type<OverAligned128>();
  check_over_aligned_type<OverAligned256>();
  check_over_aligned_type<OverAligned512>();

  // 普通类型对照组：max_size 保持 GCC 6.4 口径 SIZE_MAX / sizeof(T)（K1），
  // 不走 over-aligned 扣减路径（K2）。
  cxx14::allocator<Plain> pa;
  cxx14::new_allocator<Plain> pna;
  EXPECT_EQ(pa.max_size(), static_cast<std::size_t>(-1) / sizeof(Plain));
  EXPECT_EQ(pna.max_size(), static_cast<std::size_t>(-1) / sizeof(Plain));
  EXPECT_GT(pa.max_size(), over_aligned_max_size<OverAligned64>());
  Plain* pp = pa.allocate(2);
  ASSERT_TRUE(pp != 0);
  pp[0].d = 1.5;
  pp[1].d = 2.5;
  EXPECT_EQ(pp[1].d, 2.5);
  pa.deallocate(pp, 2);
}

// 契约 #30：align() 在标准对齐值（1..256）下的语义、noexcept 与 B 边界。
// CONTRACT: memory:30
TEST(MemoryCxx14Align, AlignHelperStandardAlignmentsAndBoundaries)
{
  alignas(64) unsigned char buffer[8192];

  // 成功路径：任意未对齐基址都能在缓冲区内找到对齐地址，ptr 前移、space 扣减
  // 对齐开销（不扣 size）；返回地址满足 alignment。
  const std::size_t alignments[] = {1, 2, 4, 8, 16, 32, 64, 128, 256};
  for (std::size_t i = 0; i < sizeof(alignments) / sizeof(alignments[0]); ++i)
  {
    const std::size_t a = alignments[i];
    for (std::size_t off = 0; off < 8; ++off)
    {
      void* ptr = buffer + off;
      std::size_t space = sizeof(buffer) - off;
      void* r = cxx14::align(a, 16, ptr, space);
      EXPECT_TRUE(r != 0);
      EXPECT_TRUE(is_aligned(r, a));
      EXPECT_EQ(ptr, r);
      EXPECT_GE(space, static_cast<std::size_t>(16));
    }
  }

  // 精确贴合：buffer 按 64 对齐（alignas(64)），从 buffer+1 起对齐到 64 需要
  // 63 字节开销；size=8 时 space=63+8-1 必失败且不改参数，space=63+8 成功。
  {
    void* ptr = buffer + 1;
    std::size_t space = 63 + 8 - 1;
    EXPECT_EQ(cxx14::align(64, 8, ptr, space), static_cast<void*>(0));
    EXPECT_EQ(ptr, static_cast<void*>(buffer + 1));
    EXPECT_EQ(space, static_cast<std::size_t>(70));

    ptr = buffer + 1;
    space = 63 + 8;
    void* r = cxx14::align(64, 8, ptr, space);
    EXPECT_EQ(r, static_cast<void*>(buffer + 64));
    EXPECT_EQ(ptr, r);
    EXPECT_EQ(space, static_cast<std::size_t>(8));
  }

  // 空间不足：失败返回空且 ptr/space 均不变。
  {
    void* ptr = buffer + 1;
    std::size_t space = 4;
    EXPECT_EQ(cxx14::align(64, 8, ptr, space), static_cast<void*>(0));
    EXPECT_EQ(ptr, static_cast<void*>(buffer + 1));
    EXPECT_EQ(space, static_cast<std::size_t>(4));
  }

  // B 边界（契约 #30）：非 2 的幂与 0 alignment 属 UB；本库文档化返回空且不改参数。
  {
    void* ptr = buffer + 1;
    std::size_t space = 4096;
    EXPECT_EQ(cxx14::align(3, 8, ptr, space), static_cast<void*>(0));
    EXPECT_EQ(ptr, static_cast<void*>(buffer + 1));
    EXPECT_EQ(space, static_cast<std::size_t>(4096));

    EXPECT_EQ(cxx14::align(0, 8, ptr, space), static_cast<void*>(0));
    EXPECT_EQ(ptr, static_cast<void*>(buffer + 1));
    EXPECT_EQ(space, static_cast<std::size_t>(4096));
  }

  // alignment == 1 为恒等操作（开销 0）。
  {
    void* ptr = buffer + 5;
    std::size_t space = 10;
    void* r = cxx14::align(1, 8, ptr, space);
    EXPECT_EQ(r, static_cast<void*>(buffer + 5));
    EXPECT_EQ(ptr, r);
    EXPECT_EQ(space, static_cast<std::size_t>(10));
  }

  // 返回块可实际写入（对齐后的地址可用）。
  {
    void* ptr = buffer + 3;
    std::size_t space = sizeof(buffer) - 3;
    unsigned char* r = static_cast<unsigned char*>(cxx14::align(256, 32, ptr, space));
    ASSERT_TRUE(r != 0);
    EXPECT_TRUE(is_aligned(r, 256));
    for (std::size_t i = 0; i < 32; ++i)
      r[i] = static_cast<unsigned char>(i + 1);
    EXPECT_EQ(r[0], static_cast<unsigned char>(1));
    EXPECT_EQ(r[31], static_cast<unsigned char>(32));
  }

  // 超过 aligned_storage 桶上限（256）的分析：align() 只做地址算术与空间检查，
  // 支持任意 2 的幂对齐（GCC 6.4 bits/align.h 同形）；512/1024/4096 均成功。
  {
    alignas(4096) static unsigned char big_buffer[16384];
    const std::size_t wide[] = {512, 1024, 2048, 4096};
    for (std::size_t i = 0; i < sizeof(wide) / sizeof(wide[0]); ++i)
    {
      for (std::size_t off = 0; off < 8; ++off)
      {
        void* ptr = big_buffer + off;
        std::size_t space = sizeof(big_buffer) - off;
        void* r = cxx14::align(wide[i], 16, ptr, space);
        ASSERT_TRUE(r != 0);
        EXPECT_TRUE(is_aligned(r, wide[i]));
        EXPECT_EQ(ptr, r);
        EXPECT_GE(space, static_cast<std::size_t>(16));
      }
    }
  }
}

// 契约 #30 / #45 / #26 / #27：C++14 异常规范与 GCC 6.4 基准逐项对齐。
// CONTRACT: memory:26
// CONTRACT: memory:27
// CONTRACT: memory:30
// CONTRACT: memory:39
// CONTRACT: memory:45
TEST(MemoryCxx14Align, ExceptionSpecificationsMatchGCC64Reference)
{
  // [ptr.align] / GCC 6.4 <memory>:115：align(...) noexcept。
  void* vp = 0;
  std::size_t sp = 0;
  static_assert(noexcept(cxx14::align(64, 8, vp, sp)),
                "align() must be noexcept (C++14 [ptr.align], GCC 6.4 memory:115)");

  // [util.dynamic.safety] / GCC 6.4 <memory>:146-147：get_pointer_safety() noexcept。
  static_assert(noexcept(cxx14::get_pointer_safety()),
                "get_pointer_safety() must be noexcept (GCC 6.4 memory:147)");

  // 4 个 GC 钩子在 GCC 6.4 <memory>:131-142 未标 noexcept，标准 20.6.4 亦无
  // noexcept 要求；本库保持同形（不额外收紧异常规范）。
  static_assert(!noexcept(cxx14::declare_reachable(static_cast<void*>(0))),
                "declare_reachable is not noexcept (GCC 6.4 memory:131)");
  int reachable = 0;
  static_assert(!noexcept(cxx14::undeclare_reachable(&reachable)),
                "undeclare_reachable is not noexcept (GCC 6.4 memory:134-136)");
  static_assert(!noexcept(cxx14::declare_no_pointers(static_cast<char*>(0), 0)),
                "declare_no_pointers is not noexcept (GCC 6.4 memory:138-139)");
  static_assert(!noexcept(cxx14::undeclare_no_pointers(static_cast<char*>(0), 0)),
                "undeclare_no_pointers is not noexcept (GCC 6.4 memory:141-142)");

  // GCC 6.4 bits/ptr_traits.h:141：pointer_traits<T*>::pointer_to noexcept。
  int x = 0;
  static_assert(noexcept(cxx14::pointer_traits<int*>::pointer_to(x)),
                "pointer_traits<T*>::pointer_to must be noexcept (GCC 6.4 ptr_traits.h:141)");
  EXPECT_EQ(cxx14::pointer_traits<int*>::pointer_to(x), &x);

  // GCC 6.4 bits/alloc_traits.h:366：allocator_traits<A>::max_size noexcept；
  // allocator::max_size 自身为 CXX14_DETAIL_NOEXCEPT（C++14 即 noexcept）。
  cxx14::allocator<OverAligned64> oa;
  cxx14::new_allocator<OverAligned64> ona;
  cxx14::allocator_traits<cxx14::allocator<OverAligned64> > otr;
  static_assert(noexcept(otr.max_size(oa)),
                "allocator_traits::max_size must be noexcept (GCC 6.4 alloc_traits.h:366)");
  static_assert(noexcept(oa.max_size()), "allocator::max_size must be noexcept");
  static_assert(noexcept(ona.max_size()), "new_allocator::max_size must be noexcept");

  // 运行期语义：钩子为空操作、返回类型符合契约 #45。
  cxx14::declare_reachable(&reachable);
  int* same = cxx14::undeclare_reachable(&reachable);
  EXPECT_EQ(same, &reachable);
  char bytes[4] = {0, 0, 0, 0};
  cxx14::declare_no_pointers(bytes, sizeof(bytes));
  cxx14::undeclare_no_pointers(bytes, sizeof(bytes));
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::pointer_safety::relaxed);
}

// 契约 #4（与 smart_ptr 组合）：over-aligned 元素经 allocate_shared 走
// allocator 的 over-aligned 分配路径，元素地址满足 alignof(T)。
// CONTRACT: memory:4
// CONTRACT: memory:10
TEST(MemoryCxx14Align, AllocateSharedOverAlignedThroughAllocatorPath)
{
  cxx14::shared_ptr<OverAligned64> sp =
      cxx14::allocate_shared<OverAligned64>(cxx14::allocator<OverAligned64>());
  ASSERT_TRUE(sp.get() != 0);
  EXPECT_TRUE(is_aligned(sp.get(), alignof(OverAligned64)));
  sp->c = 7;
  EXPECT_EQ(sp->c, 7);
  sp.reset();
  EXPECT_TRUE(sp.get() == 0);

  cxx14::shared_ptr<OverAligned256> sp256 =
      cxx14::allocate_shared<OverAligned256>(cxx14::allocator<OverAligned256>());
  ASSERT_TRUE(sp256.get() != 0);
  EXPECT_TRUE(is_aligned(sp256.get(), alignof(OverAligned256)));
}

// 契约 #45：TLS 用户侧载体（B 类登记：memory 公开面无 thread_local API、实现
// 无内部 TLS 载体）。标准 thread_local 可承载 cxx14::pointer_safety /
// cxx14::allocator<int>：每线程实例独立（初值不继承主线程写入）、地址/状态互不
// 串扰；本 TEST 同时验证线程内分配可正常释放。
// CONTRACT: memory:45
TEST(MemoryCxx14Tls, ThreadLocalStorageCarriesIndependentMemoryObjects)
{
  static_assert(std::is_same<decltype(g_tls_safety), cxx14::pointer_safety>::value,
                "thread_local cxx14::pointer_safety keeps the public type");
  static_assert(std::is_same<decltype(g_tls_alloc), cxx14::allocator<int> >::value,
                "thread_local cxx14::allocator<int> keeps the public type");
  static_assert(alignof(decltype(g_tls_safety)) == alignof(cxx14::pointer_safety),
                "thread_local instance has the type's alignment");

  // 主线程：初值 relaxed，随后改为 strict；子线程必须看到自己的初值 relaxed。
  EXPECT_TRUE(g_tls_safety == cxx14::pointer_safety::relaxed);
  g_tls_safety = cxx14::pointer_safety::strict;

  g_tls_main_slot = g_tls_alloc.allocate(1);
  ASSERT_TRUE(g_tls_main_slot != 0);
  *g_tls_main_slot = 42;

  const cxx14::allocator<int>::size_type expected_max =
      static_cast<cxx14::allocator<int>::size_type>(-1) / sizeof(int);
  bool worker_initially_relaxed = false;
  bool worker_state_preferred = false;
  bool worker_values_ok = false;
  int* worker_slot_seen = 0;
  std::thread worker([&]() {
    worker_initially_relaxed = (g_tls_safety == cxx14::pointer_safety::relaxed);
    g_tls_safety = cxx14::pointer_safety::preferred;
    worker_state_preferred = (g_tls_safety == cxx14::pointer_safety::preferred);
    int* p = g_tls_alloc.allocate(2);
    worker_slot_seen = p;
    if (p != 0)
    {
      p[0] = 7;
      p[1] = 8;
      worker_values_ok = (p[0] == 7 && p[1] == 8);
      g_tls_alloc.deallocate(p, 2);
    }
  });
  worker.join();

  EXPECT_TRUE(worker_initially_relaxed);
  EXPECT_TRUE(worker_state_preferred);
  EXPECT_TRUE(worker_values_ok);
  EXPECT_TRUE(worker_slot_seen != 0);
  // 子线程写入不污染主线程实例：主线程仍是 strict，主线程槽值仍是 42。
  EXPECT_TRUE(g_tls_safety == cxx14::pointer_safety::strict);
  EXPECT_EQ(*g_tls_main_slot, 42);
  // 两个线程里的 allocator<int> 都是同一无状态分配器语义（max_size 同值）。
  EXPECT_EQ(g_tls_alloc.max_size(), expected_max);
  g_tls_alloc.deallocate(g_tls_main_slot, 1);
  g_tls_main_slot = 0;
}

// 契约 #31/#32/#34/#38/#39/#41/#45：标准属性哨兵。memory 公开面 0 个
// [[noreturn]]/[[deprecated]]/[[carries_dependency]] 消费点（唯一 [[noreturn]]
// 在 detail/error 的 __throw_bad_alloc，由越界分配路径间接覆盖，见
// OverAlignedTypesThroughAllocatorPaths）；本 TEST 在严格档（含 -Werror）下完整
// 调用公开面：未来若给公开 API 加 [[deprecated]]（默认 deprecated 告警）或误加
// [[noreturn]]（noreturn 诊断）即编译失败。全部调用无条件执行。
// CONTRACT: memory:31
// CONTRACT: memory:32
// CONTRACT: memory:34
// CONTRACT: memory:38
// CONTRACT: memory:39
// CONTRACT: memory:41
// CONTRACT: memory:45
TEST(MemoryCxx14Attr, PublicSurfaceIsUsableWithoutAttributeConsumption)
{
  // default_delete / make_unique（memory.hpp 转发；契约 #41）
  cxx14::default_delete<int> del;
  int* raw_heap = new int(5);
  del(raw_heap);
  cxx14::unique_ptr<int> up(cxx14::make_unique<int>(9));
  EXPECT_EQ(*up, 9);

  // allocator / new_allocator / allocator_traits（契约 #4/#5/#10/#11）
  cxx14::allocator<int> a;
  cxx14::new_allocator<int> na;
  int* p = a.allocate(2);
  ASSERT_TRUE(p != 0);
  a.construct(p, 3);
  a.construct(p + 1, 4);
  EXPECT_EQ(p[0], 3);
  EXPECT_EQ(p[1], 4);
  a.destroy(p);
  a.destroy(p + 1);
  a.deallocate(p, 2);
  int* np = na.allocate(1);
  ASSERT_TRUE(np != 0);
  na.deallocate(np, 1);
  typedef cxx14::allocator_traits<cxx14::allocator<int> > int_traits;
  int_traits::pointer tp = int_traits::allocate(a, 1);
  ASSERT_TRUE(tp != 0);
  int_traits::construct(a, tp, 6);
  EXPECT_EQ(*tp, 6);
  int_traits::destroy(a, tp);
  int_traits::deallocate(a, tp, 1);
  EXPECT_GT(int_traits::max_size(a), static_cast<int_traits::size_type>(0));

  // pointer_traits / addressof（契约 #26/#27/#31）
  int target = 11;
  EXPECT_EQ(cxx14::pointer_traits<int*>::pointer_to(target), &target);
  EXPECT_EQ(cxx14::addressof(target), &target);

  // align（契约 #30）
  alignas(32) unsigned char buf[128];
  void* ap = buf + 1;
  std::size_t aps = sizeof(buf) - 1;
  EXPECT_TRUE(cxx14::align(32, 16, ap, aps) != 0);

  // uninitialized_* / destroy（契约 #32/#34/#37）
  int raw[2] = {0, 0};
  int src[2] = {5, 6};
  cxx14::uninitialized_copy(src, src + 2, raw);
  EXPECT_EQ(raw[0], 5);
  EXPECT_EQ(raw[1], 6);
  cxx14::uninitialized_fill(raw, raw + 2, 8);
  EXPECT_EQ(raw[0], 8);
  EXPECT_EQ(raw[1], 8);
  cxx14::destroy(raw, raw + 2);

  // uses_allocator / allocator_arg（契约 #38/#39）
  EXPECT_FALSE((cxx14::uses_allocator<int, cxx14::allocator<int> >::value));
  EXPECT_TRUE((cxx14::uses_allocator<AllocAware, cxx14::allocator<int> >::value));
  cxx14::allocator_arg_t alloc_tag;
  const cxx14::allocator_arg_t& alloc_tag_ref = cxx14::allocator_arg;
  EXPECT_EQ(&alloc_tag_ref, &cxx14::allocator_arg);
  EXPECT_EQ(sizeof(alloc_tag), sizeof(cxx14::allocator_arg_t));

  // pointer_safety 族（契约 #45）：4 个钩子空操作 + get_pointer_safety noexcept
  cxx14::declare_reachable(&target);
  int* same = cxx14::undeclare_reachable(&target);
  EXPECT_EQ(same, &target);
  char bytes[4] = {0, 0, 0, 0};
  cxx14::declare_no_pointers(bytes, sizeof(bytes));
  cxx14::undeclare_no_pointers(bytes, sizeof(bytes));
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::pointer_safety::relaxed);

  // 工厂（契约 #4/#42）：make_shared / allocate_shared
  cxx14::shared_ptr<int> sp = cxx14::make_shared<int>(13);
  ASSERT_TRUE(sp.get() != 0);
  EXPECT_EQ(*sp, 13);
  cxx14::shared_ptr<int> asp = cxx14::allocate_shared<int>(cxx14::allocator<int>());
  ASSERT_TRUE(asp.get() != 0);
  *asp = 14;
  EXPECT_EQ(*asp, 14);
}
