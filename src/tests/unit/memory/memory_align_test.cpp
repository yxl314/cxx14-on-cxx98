// memory 模块：std::align（C++11 [ptr.align]，<memory> 转发）契约。
//
// 语义（N4140 [ptr.align]）：若在 [ptr, ptr+space) 内能容纳 size 字节、且
// 对齐到 alignment，则返回对齐后的指针，把 ptr 更新为它、space 减去用于对齐的
// 字节数（**不扣 size**）；否则返回空并保持 ptr/space 不变。
// B 类边界：非 2 的幂 alignment 是 UB，本库文档化返回空（测试固定该行为，
// 不进 std 差分 oracle）。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#if defined(_MSC_VER)
# define MEM_ALIGN_TEST_ALIGNAS(n) __declspec(align(n))
#else
# define MEM_ALIGN_TEST_ALIGNAS(n) __attribute__((aligned(n)))
#endif

namespace
{

// 显式对齐的探针缓冲：不同字长/ABI 下 `double` 对齐（i386 为 4）不同，若依赖
// union 的自然对齐，`align(8,...)` 的“已对齐→space 不变”等断言在 -m32 上会假红。
// 显式 64 对齐使输入地址模对齐值可复现（-m32/x86-64 双字长均验证）。
struct MEM_ALIGN_TEST_ALIGNAS(64) AlignBuffer
{
  double force_align;
  char bytes[4096];
};

std::size_t round_up(std::size_t value, std::size_t alignment)
{
  return (value + alignment - 1) & ~(alignment - 1);
}

} // namespace

TEST(MemoryAlign, AlreadyAlignedKeepsPointerAndSpace)
{
  AlignBuffer buffer;
  void *p = buffer.bytes;
  std::size_t space = sizeof(buffer.bytes);
  void *const before = p;
  std::size_t const space_before = space;
  void *r = cxx14::align(1, 64, p, space);
  EXPECT_TRUE(r == before);
  EXPECT_TRUE(p == before);
  EXPECT_TRUE(space == space_before); // 对齐开销为 0；size 不扣减

  void *r2 = cxx14::align(8, 1, p, space);
  EXPECT_TRUE(r2 != 0);
  EXPECT_TRUE(reinterpret_cast<std::size_t>(r2) % 8 == 0);
  EXPECT_TRUE(space == space_before);
}

TEST(MemoryAlign, GridMatchesFormula)
{
  static const std::size_t alignments[] = {1, 2, 4, 8, 16, 32, 64, 128, 256};
  static const std::size_t offsets[] = {0, 1, 3, 7, 13, 64, 255};
  for (std::size_t ai = 0; ai < sizeof(alignments) / sizeof(alignments[0]);
       ++ai)
  {
    for (std::size_t oi = 0; oi < sizeof(offsets) / sizeof(offsets[0]); ++oi)
    {
      AlignBuffer buffer;
      const std::size_t alignment = alignments[ai];
      const std::size_t offset = offsets[oi];
      void *p = buffer.bytes + offset;
      std::size_t space = sizeof(buffer.bytes) - offset;
      const std::size_t base = reinterpret_cast<std::size_t>(p);
      const std::size_t expected_addr = round_up(base, alignment);
      const std::size_t expected_diff = expected_addr - base;
      void *r = cxx14::align(alignment, 1, p, space);
      ASSERT_TRUE(r != 0);
      EXPECT_TRUE(reinterpret_cast<std::size_t>(r) == expected_addr);
      EXPECT_TRUE(p == r);
      EXPECT_TRUE(space
                  == sizeof(buffer.bytes) - offset - expected_diff);
      EXPECT_TRUE(reinterpret_cast<std::size_t>(r) % alignment == 0);
    }
  }
}

TEST(MemoryAlign, InsufficientSpaceReturnsNullAndLeavesArguments)
{
  AlignBuffer buffer;
  {
    // 对齐需要 56 字节，但只剩 8 字节 → 失败。
    void *p = buffer.bytes + 8;
    std::size_t space = 8;
    void *const p_before = p;
    std::size_t const space_before = space;
    void *r = cxx14::align(64, 8, p, space);
    EXPECT_TRUE(r == 0);
    EXPECT_TRUE(p == p_before);
    EXPECT_TRUE(space == space_before);
  }
  {
    // 对齐后空间够，但 size 放不下 → 失败。
    void *p = buffer.bytes;
    std::size_t space = 64;
    void *const p_before = p;
    std::size_t const space_before = space;
    void *r = cxx14::align(1, 65, p, space);
    EXPECT_TRUE(r == 0);
    EXPECT_TRUE(p == p_before);
    EXPECT_TRUE(space == space_before);
  }
  {
    // 对齐需求本身超过 space → 失败。
    void *p = buffer.bytes + 1;
    std::size_t space = 32;
    void *r = cxx14::align(1024, 1, p, space);
    EXPECT_TRUE(r == 0);
  }
}

TEST(MemoryAlign, ExactFitBoundary)
{
  AlignBuffer buffer;
  // 构造一个“对齐差异 + size == space”的精确边界：用 alignment=1 时
  // 对齐开销恒 0；size == space 必须成功。
  void *p = buffer.bytes;
  std::size_t space = 100;
  void *r = cxx14::align(1, 100, p, space);
  EXPECT_TRUE(r == buffer.bytes);
  EXPECT_TRUE(space == 100);
  // size == space - 对齐开销 的边界（先对齐到 8，剩余 space 恰好够 size）。
  p = buffer.bytes;   // union 起始地址至少 8 对齐 → 对齐开销 0
  space = 64;
  r = cxx14::align(8, 64, p, space);
  EXPECT_TRUE(r != 0);
  EXPECT_TRUE(space == 64);
}

TEST(MemoryAlign, NonPowerOfTwoIsDocumentedBoundary)
{
  // [ptr.align] 前置条件是 2 的幂；非 2 的幂/0 是 UB。本库文档化返回空且不改
  // 参数（B 类边界，见契约 §7；不进 std 差分 oracle 因为 std 侧是 UB 域）。
  AlignBuffer buffer;
  void *p = buffer.bytes + 1;
  std::size_t space = 128;
  void *const p_before = p;
  std::size_t const space_before = space;

  EXPECT_TRUE(cxx14::align(0, 1, p, space) == 0);
  EXPECT_TRUE(p == p_before && space == space_before);
  EXPECT_TRUE(cxx14::align(3, 1, p, space) == 0);
  EXPECT_TRUE(p == p_before && space == space_before);
  EXPECT_TRUE(cxx14::align(24, 1, p, space) == 0);
  EXPECT_TRUE(p == p_before && space == space_before);
}

TEST(MemoryAlign, AddressWrapReturnsNull)
{
  // 实现防御分支：base + alignment - 1 回绕时返回空（整数运算，不解引用）。
  void *p = reinterpret_cast<void *>(static_cast<std::size_t>(-4));
  std::size_t space = 64;
  void *const p_before = p;
  std::size_t const space_before = space;
  void *r = cxx14::align(8, 1, p, space);
  EXPECT_TRUE(r == 0);
  EXPECT_TRUE(p == p_before);
  EXPECT_TRUE(space == space_before);
}
