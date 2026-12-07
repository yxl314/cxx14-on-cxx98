/* ===========================================================================
 * 宿主 min/max 宏安全（Windows <windows.h> 默认定义的 min/max 宏）
 *
 * 契约：**先定义 min/max 宏、再包含伞头**，库头必须仍然编译通过且功能正确。
 * std 的标准库头对此是宏安全的（对 min/max 调用采用 `(min)` / `(max)` 括号化
 * 写法，绕开函数式宏展开）；本库此前在 cxx14/chrono 的
 * `numeric_limits<_Rep>::min()`、`duration::min()` 等处未括号化，导致
 * `#include <windows.h>` 之后包含伞头会 C2059（MSVC 实测，见 MATRIX-WIN11 报告）。
 *
 * 本 TU 在 Linux/Windows 上都可编译：宏定义放最前，包含伞头后立刻 #undef，
 * 再包含 gtest（避免污染 gtest）。
 * =========================================================================== */

#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))

#include <cxx14/cxx14.hpp>

#undef min
#undef max

#include <gtest/gtest.h>

#include <climits>

namespace
{

typedef cxx14::chrono::duration<int> SecDuration;
typedef cxx14::chrono::time_point<cxx14::chrono::steady_clock, SecDuration> SecPoint;

} // namespace

TEST(UmbrellaMinMaxMacro, DurationNumericLimitsUsable)
{
  // duration::min()/max() 内部走 numeric_limits<>::min()/max()，是原缺陷点。
  EXPECT_EQ(INT_MIN, SecDuration::min().count());
  EXPECT_EQ(INT_MAX, SecDuration::max().count());
  EXPECT_LT(SecDuration::min(), SecDuration::zero());
  EXPECT_GT(SecDuration::max(), SecDuration::zero());
}

TEST(UmbrellaMinMaxMacro, TimePointMinMaxUsable)
{
  EXPECT_LT(SecPoint::min(), SecPoint::max());
  EXPECT_EQ(SecPoint::min(), SecPoint::min());
}

TEST(UmbrellaMinMaxMacro, AlgorithmMinMaxUsable)
{
  // 显式括号化调用，证明即使宿主重新定义宏也能取到库内函数。
  EXPECT_EQ(3, (cxx14::min)(3, 5));
  EXPECT_EQ(5, (cxx14::max)(3, 5));
  /* 反向序：min 返回 comp(b,a)?b:a → greater(9,7)=true → 9；
     max 返回 comp(a,b)?b:a → greater(7,9)=false → 7。 */
  EXPECT_EQ(9, (cxx14::min)(7, 9, cxx14::greater<int>()));
  EXPECT_EQ(7, (cxx14::max)(7, 9, cxx14::greater<int>()));

  // 宏在包含伞头后已被本 TU 显式 #undef；普通调用同样可用。
  EXPECT_EQ(1, cxx14::min(1, 2));
  EXPECT_EQ(2, cxx14::max(1, 2));
}

TEST(UmbrellaMinMaxMacro, ContainerGrowthStillWorks)
{
  // vector/deque 的增长路径内部用 cxx14::max(...)，确保未被宏破坏。
  cxx14::vector<int> v;
  for (int i = 0; i != 100; ++i)
    v.push_back(i);
  ASSERT_EQ(100u, v.size());
  EXPECT_EQ(0, v.front());
  EXPECT_EQ(99, v.back());

  cxx14::deque<int> d;
  for (int i = 0; i != 64; ++i)
    d.push_back(i);
  ASSERT_EQ(64u, d.size());
  EXPECT_EQ(0, d.front());
  EXPECT_EQ(63, d.back());
}
