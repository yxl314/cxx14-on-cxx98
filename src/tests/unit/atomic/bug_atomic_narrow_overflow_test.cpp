// 回归测试：窄整型 fetch 的回绕语义（T1 单序政策：不再有 order 形参）。
//
// 覆盖：
//  1) 默认（seq_cst）load/store/exchange/CAS/fetch 可用；
//  2) signed char 127+1、unsigned char 255+1、short 上界+1、无符号 0-1 等
//     按 std 规定回绕（不得是未定义行为）；
//  3) 复合算符/++ 与 fetch 的回绕结果一致；
//  4) 有符号负值的位运算按位语义（三后端一致）。
#include <gtest/gtest.h>
#include <cxx14/atomic/atomic.hpp>
#include <cstdio>

namespace
{
} // namespace

TEST(BugAtomicNarrowOverflow, main_cases)
{

  // 默认序（即 seq_cst）的 load/store/exchange/CAS/fetch 冒烟
  {
    cxx14::atomic<int> a(1);
    EXPECT_TRUE(a.load() == 1);
    int x = a.load();
    EXPECT_TRUE(x == 1);
    a.store(2);
    EXPECT_TRUE(a.load() == 2);
    EXPECT_TRUE(a.exchange(3) == 2);
    int expected = 3;
    EXPECT_TRUE(a.compare_exchange_strong(expected, 4));
    EXPECT_TRUE(a.fetch_add(1) == 4);
    EXPECT_TRUE(a.load() == 5);
  }

  // 窄整型回绕：signed char 127+1 → -128；unsigned char 255+1 → 0；
  // short 上界+1 → 下界；unsigned 下界-1 → 上界
  {
    cxx14::atomic<signed char> sc(static_cast<signed char>(127));
    EXPECT_TRUE(sc.fetch_add(static_cast<signed char>(1))
          == static_cast<signed char>(127));
    EXPECT_TRUE(sc.load() == static_cast<signed char>(-128));
    EXPECT_TRUE(sc.fetch_sub(static_cast<signed char>(1))
          == static_cast<signed char>(-128));
    EXPECT_TRUE(sc.load() == static_cast<signed char>(127));

    // 复合算符/++：与 fetch 回绕一致（值按 T 存储）
    sc.store(static_cast<signed char>(127));
    sc += static_cast<signed char>(1);
    EXPECT_TRUE(sc.load() == static_cast<signed char>(-128));
    sc.store(static_cast<signed char>(127));
    ++sc;
    EXPECT_TRUE(sc.load() == static_cast<signed char>(-128));

    cxx14::atomic<unsigned char> uc(static_cast<unsigned char>(255));
    EXPECT_TRUE(uc.fetch_add(static_cast<unsigned char>(1))
          == static_cast<unsigned char>(255));
    EXPECT_TRUE(uc.load() == static_cast<unsigned char>(0));
    EXPECT_TRUE(uc.fetch_sub(static_cast<unsigned char>(1))
          == static_cast<unsigned char>(0));
    EXPECT_TRUE(uc.load() == static_cast<unsigned char>(255));

    cxx14::atomic<short> sh(static_cast<short>(32767));
    EXPECT_TRUE(sh.fetch_add(static_cast<short>(1)) == static_cast<short>(32767));
    EXPECT_TRUE(sh.load() == static_cast<short>(-32768));
    cxx14::atomic<unsigned short> ush(static_cast<unsigned short>(0));
    EXPECT_TRUE(ush.fetch_sub(static_cast<unsigned short>(1))
          == static_cast<unsigned short>(0));
    EXPECT_TRUE(ush.load() == static_cast<unsigned short>(65535));

    cxx14::atomic<unsigned> u(0U);
    EXPECT_TRUE(u.fetch_sub(1U) == 0U);
    EXPECT_TRUE(u.load() == 0xFFFFFFFFU);

    typedef cxx14::atomic_ullong::value_type ull_t;
    cxx14::atomic_ullong ull(0);
    EXPECT_TRUE(ull.fetch_sub(1) == static_cast<ull_t>(0));
    EXPECT_TRUE(ull.load() == static_cast<ull_t>(-1));
  }

  // 有符号位运算（负值高位）在各后端应为按位语义
  {
    cxx14::atomic<signed char> sc(static_cast<signed char>(-1));
    EXPECT_TRUE(sc.fetch_and(static_cast<signed char>(0x0F))
          == static_cast<signed char>(-1));
    EXPECT_TRUE(sc.load() == static_cast<signed char>(0x0F));
    sc.store(static_cast<signed char>(-16)); // 0xF0
    EXPECT_TRUE(sc.fetch_or(static_cast<signed char>(0x0F))
          == static_cast<signed char>(-16));
    EXPECT_TRUE(sc.load() == static_cast<signed char>(-1));
  }

}

