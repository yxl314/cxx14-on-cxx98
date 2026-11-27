// 回归测试：memory_order_consume 可用性 + 窄整型 fetch 的回绕语义。
//
// 覆盖：
//  1) consume 序在 load/store/exchange/CAS/fetch/fence
//  上可用（弱序实现允许更强）； 2) signed char 127+1、unsigned char
//  255+1、short 上界+1、无符号 0-1 等
//     按 std 规定回绕（不得是未定义行为）；
//  3) 复合算符/++ 与 fetch 的回绕结果一致；
//  4) 有符号负值的位运算按位语义（三后端一致）。
#include <cxx14/atomic/atomic.hpp>
#include <cstdio>

namespace
{
int g_checks = 0;
int g_fails = 0;
#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      ++g_checks;                                                              \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          ++g_fails;                                                           \
        }                                                                      \
    }                                                                          \
  while (0)
} // namespace

int
main()
{
  // consume 序：C++14 只允许出现在 load 与 fence 上
  // （store 只允许 relaxed/release/seq_cst；RMW 不让用 consume；
  //  用错是前置条件违反，GCC 会从 __atomic_* 内建产生 -Winvalid-memory-model）
  {
    cxx14::atomic<int> a(1);
    CHECK(a.load(cxx14::memory_order_consume) == 1);
    int x = a.load(cxx14::memory_order_consume);
    CHECK(cxx14::kill_dependency(x) == 1);
    cxx14::atomic_thread_fence(cxx14::memory_order_consume);
    cxx14::atomic_signal_fence(cxx14::memory_order_consume);
    a.store(2);
    CHECK(a.load(cxx14::memory_order_consume) == 2);
  }

  // 窄整型回绕：signed char 127+1 → -128；unsigned char 255+1 → 0；
  // short 上界+1 → 下界；unsigned 下界-1 → 上界
  {
    cxx14::atomic<signed char> sc(static_cast<signed char>(127));
    CHECK(sc.fetch_add(static_cast<signed char>(1))
          == static_cast<signed char>(127));
    CHECK(sc.load() == static_cast<signed char>(-128));
    CHECK(sc.fetch_sub(static_cast<signed char>(1))
          == static_cast<signed char>(-128));
    CHECK(sc.load() == static_cast<signed char>(127));

    // 复合算符/++：与 fetch 回绕一致（值按 T 存储）
    sc.store(static_cast<signed char>(127));
    sc += static_cast<signed char>(1);
    CHECK(sc.load() == static_cast<signed char>(-128));
    sc.store(static_cast<signed char>(127));
    ++sc;
    CHECK(sc.load() == static_cast<signed char>(-128));

    cxx14::atomic<unsigned char> uc(static_cast<unsigned char>(255));
    CHECK(uc.fetch_add(static_cast<unsigned char>(1))
          == static_cast<unsigned char>(255));
    CHECK(uc.load() == static_cast<unsigned char>(0));
    CHECK(uc.fetch_sub(static_cast<unsigned char>(1))
          == static_cast<unsigned char>(0));
    CHECK(uc.load() == static_cast<unsigned char>(255));

    cxx14::atomic<short> sh(static_cast<short>(32767));
    CHECK(sh.fetch_add(static_cast<short>(1)) == static_cast<short>(32767));
    CHECK(sh.load() == static_cast<short>(-32768));
    cxx14::atomic<unsigned short> ush(static_cast<unsigned short>(0));
    CHECK(ush.fetch_sub(static_cast<unsigned short>(1))
          == static_cast<unsigned short>(0));
    CHECK(ush.load() == static_cast<unsigned short>(65535));

    cxx14::atomic<unsigned> u(0U);
    CHECK(u.fetch_sub(1U) == 0U);
    CHECK(u.load() == 0xFFFFFFFFU);

    typedef cxx14::atomic_ullong::value_type ull_t;
    cxx14::atomic_ullong ull(0);
    CHECK(ull.fetch_sub(1) == static_cast<ull_t>(0));
    CHECK(ull.load() == static_cast<ull_t>(-1));
  }

  // 有符号位运算（负值高位）在各后端应为按位语义
  {
    cxx14::atomic<signed char> sc(static_cast<signed char>(-1));
    CHECK(sc.fetch_and(static_cast<signed char>(0x0F))
          == static_cast<signed char>(-1));
    CHECK(sc.load() == static_cast<signed char>(0x0F));
    sc.store(static_cast<signed char>(-16)); // 0xF0
    CHECK(sc.fetch_or(static_cast<signed char>(0x0F))
          == static_cast<signed char>(-16));
    CHECK(sc.load() == static_cast<signed char>(-1));
  }

  std::printf("== bug_atomic_narrow_overflow: %d checks, %d failures ==\n",
              g_checks,
              g_fails);
  return g_fails ? 1 : 0;
}
