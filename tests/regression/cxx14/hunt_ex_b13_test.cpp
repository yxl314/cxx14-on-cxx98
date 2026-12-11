// 回归：HUNT-EX-B13 —— 定宽整型 / 尺寸·对齐类型必须有公开头。
//
// 缺陷原貌（B 类：公开面缺口，非运行期功能损坏）：
//   `uint32_t/int32_t/uint8_t/max_align_t` 等只存在于 `cxx14::detail`
//   （detail/platform/compiler/stdint.hpp 头注释明示「内部 detail，不新增公开头」），
//   公开面只有 atomic/chrono 顺手 `using` 的少数别名（int_least*_t /
//   int_fast*_t / intptr_t / int64_t / intmax_t / size_t / ptrdiff_t 可用，
//   exact-width 的 int8_t/int32_t/uint32_t 与 max_align_t 无公开路径）。
//   消费方（ConcurrentQueue 等）被迫整组保留宿主 <cstdint>/<cstddef>。
//
// 收口方式：新增公开头 <cxx14/cstdint.hpp> / <cxx14/cstddef.hpp>，由伞头聚合。
// 本用例锁定：
//   1) 只 include 伞头即可使用全部定宽整型 / 尺寸·对齐类型（不再需要宿主头）；
//   2) 与宿主 <stdint.h>/<stddef.h> 的类型同一与取值一致；
//   3) MIN/MAX/常量构造宏在伞头下可用。
//
// 纯 C++98、只用 gtest 断言、无平台/编译器/标准版本分支。

#include <gtest/gtest.h>

#include <cxx14/cxx14.hpp>

#include <stddef.h>
#include <stdint.h>

namespace
{

template <typename A, typename B>
struct same_type
{
  enum { value = 0 };
};

template <typename A>
struct same_type<A, A>
{
  enum { value = 1 };
};

// 宏是否已定义：未定义时字符串化回拼写本身。
#define CXX14_REGRESSION_STRINGIZE_RAW(x) #x
#define CXX14_REGRESSION_STRINGIZE(x) CXX14_REGRESSION_STRINGIZE_RAW(x)
#define CXX14_REGRESSION_EXPECT_MACRO_DEFINED(expr) \
  EXPECT_STRNE(#expr, CXX14_REGRESSION_STRINGIZE(expr))

} // namespace

// REGRESSION: HUNT-EX-B13
TEST(Cxx14Regression, HuntExB13FixedWidthTypesArePublic)
{
  // 精确宽度整型（原缺陷：只有 detail 路径，公开面缺失）。
  EXPECT_TRUE((bool)(same_type<cxx14::int8_t, ::int8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int16_t, ::int16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int32_t, ::int32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int64_t, ::int64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint8_t, ::uint8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint16_t, ::uint16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint32_t, ::uint32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint64_t, ::uint64_t>::value));

  // 最小/最快宽度族与指针/最大宽度族。
  EXPECT_TRUE((bool)(same_type<cxx14::int_least32_t, ::int_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast16_t, ::uint_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intptr_t, ::intptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintptr_t, ::uintptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intmax_t, ::intmax_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintmax_t, ::uintmax_t>::value));
}

// REGRESSION: HUNT-EX-B13
TEST(Cxx14Regression, HuntExB13SizeAndAlignTypesArePublic)
{
  // 尺寸/差值类型与宿主同型（原缺陷：只有 detail 路径）。
  EXPECT_TRUE((bool)(same_type<cxx14::size_t, ::size_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::ptrdiff_t, ::ptrdiff_t>::value));

  // max_align_t（原缺陷：无任何公开路径，也没有任何别名）。
  struct probe
  {
    char prefix;
    cxx14::max_align_t value;
  };
  struct double_probe
  {
    char prefix;
    long double value;
  };
  EXPECT_GE(offsetof(probe, value), offsetof(double_probe, value));
  EXPECT_GE(sizeof(cxx14::max_align_t), sizeof(long double));
}

// REGRESSION: HUNT-EX-B13
TEST(Cxx14Regression, HuntExB13MinMaxMacrosUsableUnderUmbrella)
{
  // MIN/MAX（伞头 include 后即可用；与宿主同值）。
  EXPECT_EQ(INT8_MIN, -128);
  EXPECT_EQ(INT16_MIN, -32768);
  EXPECT_EQ(INT32_MAX, 2147483647);
  EXPECT_EQ(UINT32_MAX, 4294967295u);
  EXPECT_EQ(static_cast<cxx14::size_t>(SIZE_MAX),
            static_cast<cxx14::size_t>(-1));

  // 64 位/最大宽度族：只锁已定义（展开 64 位字面量在 ILP32 + C++98 -pedantic
  // 下与宿主 <stdint.h> 同源地产生 -Wlong-long，本 TU 保持严格档 0 告警）。
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INT64_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INT64_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINT64_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INTMAX_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((INTMAX_MIN));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED((UINTMAX_MAX));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(INT64_C(7));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(UINT64_C(7));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(INTMAX_C(7));
  CXX14_REGRESSION_EXPECT_MACRO_DEFINED(UINTMAX_C(7));
}
