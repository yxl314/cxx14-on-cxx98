// 自动生成（scripts/review_core.py gen_cstdint）：cstdint 85 行 A 复审探针。
// 只包含公开头 <cxx14/cstdint.hpp>：宏/类型必须在消费方未定义
// __STDC_LIMIT_MACROS/__STDC_CONSTANT_MACROS 时仍可用（C++98 宿主门控）。
#include "probe_common.hpp"
#include <cxx14/cstdint.hpp>
#include <wchar.h>

int main()
{
#ifdef INT16_C
  areview::report("cstdint:macro:INT16_C", (intmax_t)INT16_C(5) == (intmax_t)5, "_C value");
#else
  areview::report("cstdint:macro:INT16_C", false, "not defined");
#endif
#ifdef INT16_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int16_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT16_MAX", (intmax_t)(INT16_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT16_MAX", false, "not defined");
#endif
#ifdef INT16_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int16_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT16_MIN", (intmax_t)(INT16_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT16_MIN", false, "not defined");
#endif
#ifdef INT32_C
  areview::report("cstdint:macro:INT32_C", (intmax_t)INT32_C(5) == (intmax_t)5, "_C value");
#else
  areview::report("cstdint:macro:INT32_C", false, "not defined");
#endif
#ifdef INT32_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int32_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT32_MAX", (intmax_t)(INT32_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT32_MAX", false, "not defined");
#endif
#ifdef INT32_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int32_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT32_MIN", (intmax_t)(INT32_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT32_MIN", false, "not defined");
#endif
#ifdef INT64_C
  areview::report("cstdint:macro:INT64_C", (intmax_t)INT64_C(5) == (intmax_t)5, "_C value");
#else
  areview::report("cstdint:macro:INT64_C", false, "not defined");
#endif
#ifdef INT64_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int64_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT64_MAX", (intmax_t)(INT64_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT64_MAX", false, "not defined");
#endif
#ifdef INT64_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int64_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT64_MIN", (intmax_t)(INT64_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT64_MIN", false, "not defined");
#endif
#ifdef INT8_C
  areview::report("cstdint:macro:INT8_C", (intmax_t)INT8_C(5) == (intmax_t)5, "_C value");
#else
  areview::report("cstdint:macro:INT8_C", false, "not defined");
#endif
#ifdef INT8_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int8_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT8_MAX", (intmax_t)(INT8_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT8_MAX", false, "not defined");
#endif
#ifdef INT8_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int8_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT8_MIN", (intmax_t)(INT8_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT8_MIN", false, "not defined");
#endif
#ifdef INTMAX_C
  areview::report("cstdint:macro:INTMAX_C", (intmax_t)INTMAX_C(5) == (intmax_t)5, "_C value");
#else
  areview::report("cstdint:macro:INTMAX_C", false, "not defined");
#endif
#ifdef INTMAX_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::intmax_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INTMAX_MAX", (intmax_t)(INTMAX_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INTMAX_MAX", false, "not defined");
#endif
#ifdef INTMAX_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::intmax_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INTMAX_MIN", (intmax_t)(INTMAX_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INTMAX_MIN", false, "not defined");
#endif
#ifdef INTPTR_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::intptr_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INTPTR_MAX", (intmax_t)(INTPTR_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INTPTR_MAX", false, "not defined");
#endif
#ifdef INTPTR_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::intptr_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INTPTR_MIN", (intmax_t)(INTPTR_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INTPTR_MIN", false, "not defined");
#endif
#ifdef INT_FAST16_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_fast16_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT_FAST16_MAX", (intmax_t)(INT_FAST16_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT_FAST16_MAX", false, "not defined");
#endif
#ifdef INT_FAST16_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_fast16_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT_FAST16_MIN", (intmax_t)(INT_FAST16_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT_FAST16_MIN", false, "not defined");
#endif
#ifdef INT_FAST32_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_fast32_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT_FAST32_MAX", (intmax_t)(INT_FAST32_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT_FAST32_MAX", false, "not defined");
#endif
#ifdef INT_FAST32_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_fast32_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT_FAST32_MIN", (intmax_t)(INT_FAST32_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT_FAST32_MIN", false, "not defined");
#endif
#ifdef INT_FAST64_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_fast64_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT_FAST64_MAX", (intmax_t)(INT_FAST64_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT_FAST64_MAX", false, "not defined");
#endif
#ifdef INT_FAST64_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_fast64_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT_FAST64_MIN", (intmax_t)(INT_FAST64_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT_FAST64_MIN", false, "not defined");
#endif
#ifdef INT_FAST8_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_fast8_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT_FAST8_MAX", (intmax_t)(INT_FAST8_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT_FAST8_MAX", false, "not defined");
#endif
#ifdef INT_FAST8_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_fast8_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT_FAST8_MIN", (intmax_t)(INT_FAST8_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT_FAST8_MIN", false, "not defined");
#endif
#ifdef INT_LEAST16_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_least16_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT_LEAST16_MAX", (intmax_t)(INT_LEAST16_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT_LEAST16_MAX", false, "not defined");
#endif
#ifdef INT_LEAST16_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_least16_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT_LEAST16_MIN", (intmax_t)(INT_LEAST16_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT_LEAST16_MIN", false, "not defined");
#endif
#ifdef INT_LEAST32_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_least32_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT_LEAST32_MAX", (intmax_t)(INT_LEAST32_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT_LEAST32_MAX", false, "not defined");
#endif
#ifdef INT_LEAST32_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_least32_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT_LEAST32_MIN", (intmax_t)(INT_LEAST32_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT_LEAST32_MIN", false, "not defined");
#endif
#ifdef INT_LEAST64_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_least64_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT_LEAST64_MAX", (intmax_t)(INT_LEAST64_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT_LEAST64_MAX", false, "not defined");
#endif
#ifdef INT_LEAST64_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_least64_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT_LEAST64_MIN", (intmax_t)(INT_LEAST64_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT_LEAST64_MIN", false, "not defined");
#endif
#ifdef INT_LEAST8_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_least8_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:INT_LEAST8_MAX", (intmax_t)(INT_LEAST8_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:INT_LEAST8_MAX", false, "not defined");
#endif
#ifdef INT_LEAST8_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(cxx14::int_least8_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:INT_LEAST8_MIN", (intmax_t)(INT_LEAST8_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:INT_LEAST8_MIN", false, "not defined");
#endif
#ifdef PTRDIFF_MAX
  {
    const intmax_t expected = (intmax_t)(((uintmax_t)1 << (sizeof(::std::ptrdiff_t) * 8 - 1)) - 1);
    areview::report("cstdint:macro:PTRDIFF_MAX", (intmax_t)(PTRDIFF_MAX) == expected, "max value");
  }
#else
  areview::report("cstdint:macro:PTRDIFF_MAX", false, "not defined");
#endif
#ifdef PTRDIFF_MIN
  {
    const intmax_t expected = -(intmax_t)(((uintmax_t)1 << (sizeof(::std::ptrdiff_t) * 8 - 1)) - 1) - 1;
    areview::report("cstdint:macro:PTRDIFF_MIN", (intmax_t)(PTRDIFF_MIN) == expected, "min value");
  }
#else
  areview::report("cstdint:macro:PTRDIFF_MIN", false, "not defined");
#endif
#ifdef SIZE_MAX
  {
    const uintmax_t expected = sizeof(::std::size_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(::std::size_t) * 8)) - 1);
    areview::report("cstdint:macro:SIZE_MAX", (uintmax_t)(SIZE_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:SIZE_MAX", false, "not defined");
#endif
#ifdef UINT16_C
  areview::report("cstdint:macro:UINT16_C", (uintmax_t)UINT16_C(5) == (uintmax_t)5u, "_C value");
#else
  areview::report("cstdint:macro:UINT16_C", false, "not defined");
#endif
#ifdef UINT16_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint16_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint16_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT16_MAX", (uintmax_t)(UINT16_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT16_MAX", false, "not defined");
#endif
#ifdef UINT32_C
  areview::report("cstdint:macro:UINT32_C", (uintmax_t)UINT32_C(5) == (uintmax_t)5u, "_C value");
#else
  areview::report("cstdint:macro:UINT32_C", false, "not defined");
#endif
#ifdef UINT32_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint32_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint32_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT32_MAX", (uintmax_t)(UINT32_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT32_MAX", false, "not defined");
#endif
#ifdef UINT64_C
  areview::report("cstdint:macro:UINT64_C", (uintmax_t)UINT64_C(5) == (uintmax_t)5u, "_C value");
#else
  areview::report("cstdint:macro:UINT64_C", false, "not defined");
#endif
#ifdef UINT64_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint64_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint64_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT64_MAX", (uintmax_t)(UINT64_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT64_MAX", false, "not defined");
#endif
#ifdef UINT8_C
  areview::report("cstdint:macro:UINT8_C", (uintmax_t)UINT8_C(5) == (uintmax_t)5u, "_C value");
#else
  areview::report("cstdint:macro:UINT8_C", false, "not defined");
#endif
#ifdef UINT8_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint8_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint8_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT8_MAX", (uintmax_t)(UINT8_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT8_MAX", false, "not defined");
#endif
#ifdef UINTMAX_C
  areview::report("cstdint:macro:UINTMAX_C", (uintmax_t)UINTMAX_C(5) == (uintmax_t)5u, "_C value");
#else
  areview::report("cstdint:macro:UINTMAX_C", false, "not defined");
#endif
#ifdef UINTMAX_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uintmax_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uintmax_t) * 8)) - 1);
    areview::report("cstdint:macro:UINTMAX_MAX", (uintmax_t)(UINTMAX_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINTMAX_MAX", false, "not defined");
#endif
#ifdef UINTPTR_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uintptr_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uintptr_t) * 8)) - 1);
    areview::report("cstdint:macro:UINTPTR_MAX", (uintmax_t)(UINTPTR_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINTPTR_MAX", false, "not defined");
#endif
#ifdef UINT_FAST16_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint_fast16_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint_fast16_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT_FAST16_MAX", (uintmax_t)(UINT_FAST16_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT_FAST16_MAX", false, "not defined");
#endif
#ifdef UINT_FAST32_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint_fast32_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint_fast32_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT_FAST32_MAX", (uintmax_t)(UINT_FAST32_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT_FAST32_MAX", false, "not defined");
#endif
#ifdef UINT_FAST64_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint_fast64_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint_fast64_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT_FAST64_MAX", (uintmax_t)(UINT_FAST64_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT_FAST64_MAX", false, "not defined");
#endif
#ifdef UINT_FAST8_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint_fast8_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint_fast8_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT_FAST8_MAX", (uintmax_t)(UINT_FAST8_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT_FAST8_MAX", false, "not defined");
#endif
#ifdef UINT_LEAST16_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint_least16_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint_least16_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT_LEAST16_MAX", (uintmax_t)(UINT_LEAST16_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT_LEAST16_MAX", false, "not defined");
#endif
#ifdef UINT_LEAST32_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint_least32_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint_least32_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT_LEAST32_MAX", (uintmax_t)(UINT_LEAST32_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT_LEAST32_MAX", false, "not defined");
#endif
#ifdef UINT_LEAST64_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint_least64_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint_least64_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT_LEAST64_MAX", (uintmax_t)(UINT_LEAST64_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT_LEAST64_MAX", false, "not defined");
#endif
#ifdef UINT_LEAST8_MAX
  {
    const uintmax_t expected = sizeof(cxx14::uint_least8_t) >= 8 ? (uintmax_t)-1 : (uintmax_t)(((uintmax_t)1 << (sizeof(cxx14::uint_least8_t) * 8)) - 1);
    areview::report("cstdint:macro:UINT_LEAST8_MAX", (uintmax_t)(UINT_LEAST8_MAX) == expected, "umax value");
  }
#else
  areview::report("cstdint:macro:UINT_LEAST8_MAX", false, "not defined");
#endif
#ifdef WINT_MAX
  areview::report("cstdint:macro:WINT_MAX", (uintmax_t)(WINT_MAX) == (uintmax_t)(wint_t)-1, "wint max");
#else
  areview::report("cstdint:macro:WINT_MAX", false, "not defined");
#endif
#ifdef WINT_MIN
  areview::report("cstdint:macro:WINT_MIN", (uintmax_t)(WINT_MIN) == 0, "wint min");
#else
  areview::report("cstdint:macro:WINT_MIN", false, "not defined");
#endif
  areview::report("cstdint:type:int16_t", areview::same_type_v<cxx14::int16_t, ::int16_t>(), "not same as host ::int16_t");
  areview::report("cstdint:type:int32_t", areview::same_type_v<cxx14::int32_t, ::int32_t>(), "not same as host ::int32_t");
  areview::report("cstdint:type:int64_t", areview::same_type_v<cxx14::int64_t, ::int64_t>(), "not same as host ::int64_t");
  areview::report("cstdint:type:int8_t", areview::same_type_v<cxx14::int8_t, ::int8_t>(), "not same as host ::int8_t");
  areview::report("cstdint:type:int_fast16_t", areview::same_type_v<cxx14::int_fast16_t, ::int_fast16_t>(), "not same as host ::int_fast16_t");
  areview::report("cstdint:type:int_fast32_t", areview::same_type_v<cxx14::int_fast32_t, ::int_fast32_t>(), "not same as host ::int_fast32_t");
  areview::report("cstdint:type:int_fast64_t", areview::same_type_v<cxx14::int_fast64_t, ::int_fast64_t>(), "not same as host ::int_fast64_t");
  areview::report("cstdint:type:int_fast8_t", areview::same_type_v<cxx14::int_fast8_t, ::int_fast8_t>(), "not same as host ::int_fast8_t");
  areview::report("cstdint:type:int_least16_t", areview::same_type_v<cxx14::int_least16_t, ::int_least16_t>(), "not same as host ::int_least16_t");
  areview::report("cstdint:type:int_least32_t", areview::same_type_v<cxx14::int_least32_t, ::int_least32_t>(), "not same as host ::int_least32_t");
  areview::report("cstdint:type:int_least64_t", areview::same_type_v<cxx14::int_least64_t, ::int_least64_t>(), "not same as host ::int_least64_t");
  areview::report("cstdint:type:int_least8_t", areview::same_type_v<cxx14::int_least8_t, ::int_least8_t>(), "not same as host ::int_least8_t");
  areview::report("cstdint:type:intmax_t", areview::same_type_v<cxx14::intmax_t, ::intmax_t>(), "not same as host ::intmax_t");
  areview::report("cstdint:type:intptr_t", areview::same_type_v<cxx14::intptr_t, ::intptr_t>(), "not same as host ::intptr_t");
  areview::report("cstdint:type:uint16_t", areview::same_type_v<cxx14::uint16_t, ::uint16_t>(), "not same as host ::uint16_t");
  areview::report("cstdint:type:uint32_t", areview::same_type_v<cxx14::uint32_t, ::uint32_t>(), "not same as host ::uint32_t");
  areview::report("cstdint:type:uint64_t", areview::same_type_v<cxx14::uint64_t, ::uint64_t>(), "not same as host ::uint64_t");
  areview::report("cstdint:type:uint8_t", areview::same_type_v<cxx14::uint8_t, ::uint8_t>(), "not same as host ::uint8_t");
  areview::report("cstdint:type:uint_fast16_t", areview::same_type_v<cxx14::uint_fast16_t, ::uint_fast16_t>(), "not same as host ::uint_fast16_t");
  areview::report("cstdint:type:uint_fast32_t", areview::same_type_v<cxx14::uint_fast32_t, ::uint_fast32_t>(), "not same as host ::uint_fast32_t");
  areview::report("cstdint:type:uint_fast64_t", areview::same_type_v<cxx14::uint_fast64_t, ::uint_fast64_t>(), "not same as host ::uint_fast64_t");
  areview::report("cstdint:type:uint_fast8_t", areview::same_type_v<cxx14::uint_fast8_t, ::uint_fast8_t>(), "not same as host ::uint_fast8_t");
  areview::report("cstdint:type:uint_least16_t", areview::same_type_v<cxx14::uint_least16_t, ::uint_least16_t>(), "not same as host ::uint_least16_t");
  areview::report("cstdint:type:uint_least32_t", areview::same_type_v<cxx14::uint_least32_t, ::uint_least32_t>(), "not same as host ::uint_least32_t");
  areview::report("cstdint:type:uint_least64_t", areview::same_type_v<cxx14::uint_least64_t, ::uint_least64_t>(), "not same as host ::uint_least64_t");
  areview::report("cstdint:type:uint_least8_t", areview::same_type_v<cxx14::uint_least8_t, ::uint_least8_t>(), "not same as host ::uint_least8_t");
  areview::report("cstdint:type:uintmax_t", areview::same_type_v<cxx14::uintmax_t, ::uintmax_t>(), "not same as host ::uintmax_t");
  areview::report("cstdint:type:uintptr_t", areview::same_type_v<cxx14::uintptr_t, ::uintptr_t>(), "not same as host ::uintptr_t");
  return areview::finish();
}
