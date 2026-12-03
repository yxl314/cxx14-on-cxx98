// ===========================================================================
// src/tests/move_align_test.cpp —— 载体就地存储的对齐回归（E.4）
//
// 背景
//   cxx14::rvalue<T> 把 T 就地存放在 aligned_buffer<T> 里（对齐 =
//   CXX14_ALIGNOF(T)）。 早期对齐桶只有 1/2/4/8/16 五档，CXX14_ALIGNOF(T) > 16 的
//   over-aligned 类型会 落在错位地址上（placement-new 的未定义行为）。E.4 补齐
//   32/64/128 三档；P21 起 move 的 aligned_buffer 收敛为统一实现
//   detail/aligned_buffer.hpp（底层规范 aligned_storage 的 1..256 桶），本用例
//   同时覆盖 128/256 两档 over-aligned。
//
// 覆盖
//   * aligned_buffer<T> 的地址满足 CXX14_ALIGNOF(T)，且大小 >= sizeof(T)；
//   * rvalue<T> 内就地对象的地址满足 CXX14_ALIGNOF(T)（get() 取地址）；
//   * A1/A8/A16/A32/A64/A128/A256 七档对齐类型；
//   * GNU/Clang（__alignof__/__attribute__）与 MSVC（__alignof/__declspec）
//     都测。CXX14_HAS_ALIGNOF/CXX14_HAS_ALIGNAS 在 GNU/Clang/MSVC 三族均为 1
//     （见 detail/platform/compiler/traits.hpp）；不存在“无对齐设施就跳过”的
//     通过路径，缺设施必须显式构建失败。
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/move/move.hpp>

/* 对齐宏 CXX14_ALIGNOF / CXX14_ALIGNAS 由 move.hpp -> detail/platform/compiler/compiler.hpp
 * 传递提供；测试不直接包含 detail 头，保持公开面纪律。 */
#include <cstdio>
#include <cstddef>

#if !CXX14_HAS_ALIGNOF || !CXX14_HAS_ALIGNAS
# error "move_align_test 需要 CXX14_ALIGNOF/CXX14_ALIGNAS（不得用跳过冒充通过）"
#endif
namespace
{

int g_checks = 0;
int g_failures = 0;

void
check(bool ok, const char *what)
{
  EXPECT_TRUE(ok) << what;
  ++g_checks;
  if (!ok)
    {
      ++g_failures;
      std::printf("FAIL: %s\n", what);
    }
}

struct A1
{
  char c;
};
struct A8
{
  double d;
};
struct CXX14_ALIGNAS(16) A16
{
  int x;
};
struct CXX14_ALIGNAS(32) A32
{
  int x;
};
struct CXX14_ALIGNAS(64) A64
{
  int x;
};
struct CXX14_ALIGNAS(128) A128
{
  int x;
};
struct CXX14_ALIGNAS(256) A256
{
  int x;
};

// 原始存储：地址满足 T 的对齐，容量不小于 sizeof(T)。
template <typename T>
void
check_buffer(const char *name)
{
  cxx14::move_detail::aligned_buffer<T> buf;
  std::size_t addr = reinterpret_cast<std::size_t>(static_cast<void *>(&buf));
  check(addr % static_cast<std::size_t>(CXX14_ALIGNOF(T)) == 0, name);
  check(sizeof(cxx14::move_detail::aligned_buffer<T>) >= sizeof(T), name);
}

// 载体：就地对象地址满足 T 的对齐；拷贝兜底路径可用。
template <typename T>
void
check_rvalue(const char *name, T *src)
{
  cxx14::rvalue<T> r(*src);
  std::size_t addr
    = reinterpret_cast<std::size_t>(static_cast<void *>(&r.get()));
  check(addr % static_cast<std::size_t>(CXX14_ALIGNOF(T)) == 0, name);
  check(sizeof(cxx14::rvalue<T>) >= sizeof(T), name);
  check(!r.empty(), name);
}

} // namespace

TEST(MoveAlign, main_cases)
{
  check_buffer<A1>("aligned_buffer<A1> 地址满足对齐");
  check_buffer<A8>("aligned_buffer<A8> 地址满足对齐");
  check_buffer<A16>("aligned_buffer<A16> 地址满足对齐");
  check_buffer<A32>("aligned_buffer<A32> 地址满足对齐");
  check_buffer<A64>("aligned_buffer<A64> 地址满足对齐");
  check_buffer<A128>("aligned_buffer<A128> 地址满足对齐");
  check_buffer<A256>("aligned_buffer<A256> 地址满足对齐");

  A1 a1;
  a1.c = 'x';
  A8 a8;
  a8.d = 1.0;
  A16 a16;
  a16.x = 16;
  A32 a32;
  a32.x = 32;
  A64 a64;
  a64.x = 64;
  A128 a128;
  a128.x = 128;
  A256 a256;
  a256.x = 256;

  check_rvalue<A1>("rvalue<A1> 内对象地址满足对齐", &a1);
  check_rvalue<A8>("rvalue<A8> 内对象地址满足对齐", &a8);
  check_rvalue<A16>("rvalue<A16> 内对象地址满足对齐", &a16);
  check_rvalue<A32>("rvalue<A32> 内对象地址满足对齐", &a32);
  check_rvalue<A64>("rvalue<A64> 内对象地址满足对齐", &a64);
  check_rvalue<A128>("rvalue<A128> 内对象地址满足对齐", &a128);
  check_rvalue<A256>("rvalue<A256> 内对象地址满足对齐", &a256);

  std::printf("move_align_test: %d checks, %d failures "
              "(sizeof(rvalue<A32>)=%lu, sizeof(rvalue<A64>)=%lu)\n",
              g_checks,
              g_failures,
              (unsigned long)sizeof(cxx14::rvalue<A32>),
              (unsigned long)sizeof(cxx14::rvalue<A64>));
  EXPECT_EQ(g_failures, 0);
}
