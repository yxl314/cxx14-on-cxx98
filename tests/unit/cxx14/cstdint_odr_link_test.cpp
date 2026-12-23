// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cstdint 模块 · 1.1.9 声明与链接 ODR 回归（C++98 严格档正向 2-TU 测试）。
//
// 契约行：`docs/test-contract/cxx14.md` §1 #18（`<cxx14/cstdint.hpp>` 定宽整型
// 公开面：28 别名 + 55 个 MIN/MAX/常量构造宏）。
//
// 1.1.9 声明与链接口径（本 TU 锁定）：
//   * cstdint 公开面只有 `using` 转发与 `#ifndef` 守卫宏，没有函数/变量/类/
//     模板/静态数据成员/占位符/默认实参/`extern "C"`/`inline` 变量 —— 没有
//     类外定义/显式实例化/占位符链接缺口；2-TU 链接成功 + 类型同型 + 宏取值
//     跨 TU 一致即证明 ODR 与声明一致；
//   * 28 别名与宿主 `<stdint.h>` 逐一同一、代表类型指针跨 TU 往返同一地址，
//     证明跨 TU 实体唯一（无平行类型定义）；
//   * 主 TU 先 `<cxx14/cstdint.hpp>` 后宿主 `<stdint.h>`；辅助 TU 先宿主
//     `<stdint.h>` 后 `<cxx14/cstdint.hpp>`（旧 glibc 的 C++98 门控用空宏前置
//     定义，兼容 libc++/libstdc++ 无重定义告警），两种顺序跨 TU 混链无冲突；
//   * C++98 严格档取值校验只用 8/16/32 位宏与 `INT32_C`/`UINT32_C`：64 位/
//     最大宽度/指针/尺寸宏只锁「已定义」（`INT64_MAX` 等在 LLP64 展开 `long
//     long`、ILP32 + C++98 `-pedantic` 下 `-Wlong-long` 与宿主 `<stdint.h>`
//     同源，测试 TU 保持 0 告警；其取值由 C++14 迁移测试覆盖）。
//
// 2-TU 约定：本文件（主 TU）+ `cstdint_odr_link_test_tu2.cpp`（辅助 TU，由
// tests/CMakeLists.txt 按 `<stem>_*.cpp` 自动链接，不改 CMake）。public-only，
// 不引用实现细节名（铁面测试规范 R14），不做条件编译分支。

#include <gtest/gtest.h>

#include <cxx14/cstdint.hpp>

#include <cstddef>
#include <stdint.h>

namespace cstdint_odr98
{

// 28 别名在辅助 TU 侧逐一与宿主 <stdint.h> 同型（C++98 运行期布尔证据）。
bool all_aliases_match_host_tu2();

// 指针身份往返：主 TU 以宿主全局类型取址传入，辅助 TU 以 cxx14:: 类型接收并
// 原样返回；两侧别名同型则编译通过且地址一致，跨 TU 实体一致则链接唯一。
cxx14::int8_t *int8_identity_tu2(cxx14::int8_t *p);
cxx14::uint16_t *uint16_identity_tu2(cxx14::uint16_t *p);
cxx14::int32_t *int32_identity_tu2(cxx14::int32_t *p);
cxx14::uint64_t *uint64_identity_tu2(cxx14::uint64_t *p);
cxx14::int_least8_t *least8_identity_tu2(cxx14::int_least8_t *p);
cxx14::uint_least32_t *uleast32_identity_tu2(cxx14::uint_least32_t *p);
cxx14::int_fast16_t *fast16_identity_tu2(cxx14::int_fast16_t *p);
cxx14::uint_fast64_t *ufast64_identity_tu2(cxx14::uint_fast64_t *p);
cxx14::intptr_t *intptr_identity_tu2(cxx14::intptr_t *p);
cxx14::uintptr_t *uintptr_identity_tu2(cxx14::uintptr_t *p);
cxx14::intmax_t *intmax_identity_tu2(cxx14::intmax_t *p);
cxx14::uintmax_t *uintmax_identity_tu2(cxx14::uintmax_t *p);

// MIN/MAX/常量构造宏跨 TU 取值：8/16/32 位安全集归一化为 long/unsigned long。
long int8_min_tu2();
long int8_max_tu2();
long int16_min_tu2();
long int16_max_tu2();
long int32_min_tu2();
long int32_max_tu2();
long int_least16_max_tu2();
long int_least32_max_tu2();
long int32_c_value_tu2();
unsigned long uint8_max_tu2();
unsigned long uint16_max_tu2();
unsigned long uint32_max_tu2();
unsigned long uint_least16_max_tu2();
unsigned long uint_least32_max_tu2();
unsigned long uint32_c_value_tu2();

// 尺寸/对齐读数（辅助 TU 侧先 include 宿主 <stdint.h> 与库头；C++98 无
// alignof，对齐以 `offsetof(结构体{char; T;}, 成员)` 探测）。
unsigned long size_of_int_fast16_tu2();
unsigned long size_of_int_least32_tu2();
unsigned long size_of_int64_tu2();
unsigned long size_of_intptr_tu2();
unsigned long size_of_intmax_tu2();
unsigned long align_of_int64_tu2();
unsigned long align_of_int_fast16_tu2();

} // namespace cstdint_odr98

namespace
{

// 类型同一性判定（不依赖 type_traits 模块，保证本 TU 只含公开头与标准头）。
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
#define CSTDINT_ODR_STRINGIZE_RAW(x) #x
#define CSTDINT_ODR_STRINGIZE(x) CSTDINT_ODR_STRINGIZE_RAW(x)

// 对齐探测结构体（C++98 无 alignof；offsetof 要求标准布局 POD）。
struct align_probe_int64
{
  char c;
  cxx14::int64_t v;
};

struct align_probe_int_fast16
{
  char c;
  cxx14::int_fast16_t v;
};

} // namespace

// 契约 #18 / 1.1.9：cstdint 公开面只有 using 转发与宏 —— 28 别名与宿主
// <stdint.h> 同型（主/辅 TU 双侧），代表类型指针跨 TU 往返同一地址，证明跨 TU
// 实体唯一（无平行类型定义 / 无 ODR 冲突）。
// CONTRACT: cxx14:18
TEST(CstdintOdrLink, AliasFamiliesMatchHostAndRoundTripAcrossTUs)
{
  EXPECT_TRUE(cstdint_odr98::all_aliases_match_host_tu2());

  // 28 别名与宿主全局 typedef 逐一同一（exact/least/fast/ptr/max）。
  EXPECT_TRUE((bool)(same_type<cxx14::int8_t, ::int8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int16_t, ::int16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int32_t, ::int32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int64_t, ::int64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint8_t, ::uint8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint16_t, ::uint16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint32_t, ::uint32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint64_t, ::uint64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least8_t, ::int_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least16_t, ::int_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least32_t, ::int_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_least64_t, ::int_least64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least8_t, ::uint_least8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least16_t, ::uint_least16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least32_t, ::uint_least32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_least64_t, ::uint_least64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast8_t, ::int_fast8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast16_t, ::int_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast32_t, ::int_fast32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::int_fast64_t, ::int_fast64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast8_t, ::uint_fast8_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast16_t, ::uint_fast16_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast32_t, ::uint_fast32_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uint_fast64_t, ::uint_fast64_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intptr_t, ::intptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintptr_t, ::uintptr_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::intmax_t, ::intmax_t>::value));
  EXPECT_TRUE((bool)(same_type<cxx14::uintmax_t, ::uintmax_t>::value));

  // 指针身份跨 TU 往返：主 TU 以全局类型取址传入、以全局指针接收；若两侧别名
  // 不同型则编译失败，若跨 TU 实体不唯一则地址不相等。
  ::int8_t v_int8 = -5;
  EXPECT_EQ(&v_int8, cstdint_odr98::int8_identity_tu2(&v_int8));
  ::uint16_t v_uint16 = 7;
  EXPECT_EQ(&v_uint16, cstdint_odr98::uint16_identity_tu2(&v_uint16));
  ::int32_t v_int32 = -9;
  EXPECT_EQ(&v_int32, cstdint_odr98::int32_identity_tu2(&v_int32));
  ::uint64_t v_uint64 = 11;
  EXPECT_EQ(&v_uint64, cstdint_odr98::uint64_identity_tu2(&v_uint64));
  ::int_least8_t v_least8 = -3;
  EXPECT_EQ(&v_least8, cstdint_odr98::least8_identity_tu2(&v_least8));
  ::uint_least32_t v_uleast32 = 13;
  EXPECT_EQ(&v_uleast32, cstdint_odr98::uleast32_identity_tu2(&v_uleast32));
  ::int_fast16_t v_fast16 = -15;
  EXPECT_EQ(&v_fast16, cstdint_odr98::fast16_identity_tu2(&v_fast16));
  ::uint_fast64_t v_ufast64 = 17;
  EXPECT_EQ(&v_ufast64, cstdint_odr98::ufast64_identity_tu2(&v_ufast64));
  ::intptr_t v_intptr = -19;
  EXPECT_EQ(&v_intptr, cstdint_odr98::intptr_identity_tu2(&v_intptr));
  ::uintptr_t v_uintptr = 21;
  EXPECT_EQ(&v_uintptr, cstdint_odr98::uintptr_identity_tu2(&v_uintptr));
  ::intmax_t v_intmax = -23;
  EXPECT_EQ(&v_intmax, cstdint_odr98::intmax_identity_tu2(&v_intmax));
  ::uintmax_t v_uintmax = 25;
  EXPECT_EQ(&v_uintmax, cstdint_odr98::uintmax_identity_tu2(&v_uintmax));

  // 值语义跨 TU 传递（同一实体上的往返读写）。
  ::int32_t roundtrip = 12345;
  ::int32_t *same = cstdint_odr98::int32_identity_tu2(&roundtrip);
  ASSERT_TRUE(same != 0);
  EXPECT_EQ(12345, *same);
}

// 契约 #18 / 1.1.9：MIN/MAX 与 `*_C` 宏跨 TU 同值（8/16/32 位安全集），并与
// 二进制补码标准值一致；64 位/最大宽度/指针/尺寸宏只锁「已定义」（严格档
// C++98 的 long long 口径见文件头）。
// CONTRACT: cxx14:18
TEST(CstdintOdrLink, WidthAndConstantMacrosAgreeAcrossTUs)
{
  // 有符号 8/16/32 位宏：跨 TU 同值 + 标准二进制补码值。
  EXPECT_EQ(static_cast<long>(INT8_MIN), cstdint_odr98::int8_min_tu2());
  EXPECT_EQ(-128L, cstdint_odr98::int8_min_tu2());
  EXPECT_EQ(static_cast<long>(INT8_MAX), cstdint_odr98::int8_max_tu2());
  EXPECT_EQ(127L, cstdint_odr98::int8_max_tu2());
  EXPECT_EQ(static_cast<long>(INT16_MIN), cstdint_odr98::int16_min_tu2());
  EXPECT_EQ(-32768L, cstdint_odr98::int16_min_tu2());
  EXPECT_EQ(static_cast<long>(INT16_MAX), cstdint_odr98::int16_max_tu2());
  EXPECT_EQ(32767L, cstdint_odr98::int16_max_tu2());
  EXPECT_EQ(static_cast<long>(INT32_MIN), cstdint_odr98::int32_min_tu2());
  EXPECT_EQ(-2147483647L - 1L, cstdint_odr98::int32_min_tu2());
  EXPECT_EQ(static_cast<long>(INT32_MAX), cstdint_odr98::int32_max_tu2());
  EXPECT_EQ(2147483647L, cstdint_odr98::int32_max_tu2());

  // 无符号 8/16/32 位宏：跨 TU 同值 + 标准值。
  EXPECT_EQ(static_cast<unsigned long>(UINT8_MAX),
            cstdint_odr98::uint8_max_tu2());
  EXPECT_EQ(255UL, cstdint_odr98::uint8_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT16_MAX),
            cstdint_odr98::uint16_max_tu2());
  EXPECT_EQ(65535UL, cstdint_odr98::uint16_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT32_MAX),
            cstdint_odr98::uint32_max_tu2());
  EXPECT_EQ(4294967295UL, cstdint_odr98::uint32_max_tu2());

  // least 16/32 位宏：跨 TU 同值 + 最小宽度语义（MAX 不小于 exact 的 MAX）。
  EXPECT_EQ(static_cast<long>(INT_LEAST16_MAX),
            cstdint_odr98::int_least16_max_tu2());
  EXPECT_EQ(static_cast<long>(INT16_MAX),
            cstdint_odr98::int_least16_max_tu2());
  EXPECT_EQ(static_cast<long>(INT_LEAST32_MAX),
            cstdint_odr98::int_least32_max_tu2());
  EXPECT_EQ(static_cast<long>(INT32_MAX),
            cstdint_odr98::int_least32_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT_LEAST16_MAX),
            cstdint_odr98::uint_least16_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT16_MAX),
            cstdint_odr98::uint_least16_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT_LEAST32_MAX),
            cstdint_odr98::uint_least32_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT32_MAX),
            cstdint_odr98::uint_least32_max_tu2());

  // `*_C` 常量构造宏：值跨 TU 一致（8/16/32 位安全集；字面量类型由 C++14
  // 迁移测试锁）。
  EXPECT_EQ(static_cast<long>(INT32_C(123456)),
            cstdint_odr98::int32_c_value_tu2());
  EXPECT_EQ(123456L, cstdint_odr98::int32_c_value_tu2());

  // 64 位/最大宽度/指针/尺寸宏：只锁「已定义」（值来自宿主 <stdint.h>；C++98
  // 严格档下 64 位字面量可能展开为 long long，避免引入宿主同源告警）。
  EXPECT_STRNE("(INT64_MIN)", CSTDINT_ODR_STRINGIZE((INT64_MIN)));
  EXPECT_STRNE("(INT64_MAX)", CSTDINT_ODR_STRINGIZE((INT64_MAX)));
  EXPECT_STRNE("(UINT64_MAX)", CSTDINT_ODR_STRINGIZE((UINT64_MAX)));
  EXPECT_STRNE("(INTMAX_MIN)", CSTDINT_ODR_STRINGIZE((INTMAX_MIN)));
  EXPECT_STRNE("(INTMAX_MAX)", CSTDINT_ODR_STRINGIZE((INTMAX_MAX)));
  EXPECT_STRNE("(UINTMAX_MAX)", CSTDINT_ODR_STRINGIZE((UINTMAX_MAX)));
  EXPECT_STRNE("(INTPTR_MIN)", CSTDINT_ODR_STRINGIZE((INTPTR_MIN)));
  EXPECT_STRNE("(INTPTR_MAX)", CSTDINT_ODR_STRINGIZE((INTPTR_MAX)));
  EXPECT_STRNE("(UINTPTR_MAX)", CSTDINT_ODR_STRINGIZE((UINTPTR_MAX)));
  EXPECT_STRNE("(PTRDIFF_MIN)", CSTDINT_ODR_STRINGIZE((PTRDIFF_MIN)));
  EXPECT_STRNE("(PTRDIFF_MAX)", CSTDINT_ODR_STRINGIZE((PTRDIFF_MAX)));
  EXPECT_STRNE("(SIZE_MAX)", CSTDINT_ODR_STRINGIZE((SIZE_MAX)));
  EXPECT_STRNE("INT64_C(42)", CSTDINT_ODR_STRINGIZE(INT64_C(42)));
  EXPECT_STRNE("UINT64_C(42)", CSTDINT_ODR_STRINGIZE(UINT64_C(42)));
  EXPECT_STRNE("INTMAX_C(42)", CSTDINT_ODR_STRINGIZE(INTMAX_C(42)));
  EXPECT_STRNE("UINTMAX_C(42)", CSTDINT_ODR_STRINGIZE(UINTMAX_C(42)));
}

// 契约 #18 / 1.1.9：主 TU（库头在前）与辅助 TU（宿主 <stdint.h> 在前）两种
// include 顺序跨 TU 混链 —— 类型同型、尺寸/对齐、宏取值一致（无重定义 / 无
// ODR 冲突）。
// CONTRACT: cxx14:18
TEST(CstdintOdrLink, DifferentHostIncludeOrdersAgreeAcrossTUs)
{
  EXPECT_TRUE(cstdint_odr98::all_aliases_match_host_tu2());

  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::int_fast16_t)),
            cstdint_odr98::size_of_int_fast16_tu2());
  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::int_least32_t)),
            cstdint_odr98::size_of_int_least32_tu2());
  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::int64_t)),
            cstdint_odr98::size_of_int64_tu2());
  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::intptr_t)),
            cstdint_odr98::size_of_intptr_tu2());
  EXPECT_EQ(static_cast<unsigned long>(sizeof(cxx14::intmax_t)),
            cstdint_odr98::size_of_intmax_tu2());
  EXPECT_EQ(static_cast<unsigned long>(offsetof(align_probe_int64, v)),
            cstdint_odr98::align_of_int64_tu2());
  EXPECT_EQ(static_cast<unsigned long>(offsetof(align_probe_int_fast16, v)),
            cstdint_odr98::align_of_int_fast16_tu2());

  EXPECT_EQ(static_cast<long>(INT32_MIN),
            cstdint_odr98::int32_min_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT32_MAX),
            cstdint_odr98::uint32_max_tu2());
  EXPECT_EQ(static_cast<long>(INT_LEAST16_MAX),
            cstdint_odr98::int_least16_max_tu2());
  EXPECT_EQ(static_cast<unsigned long>(UINT_LEAST32_MAX),
            cstdint_odr98::uint_least32_max_tu2());

  ::int32_t roundtrip = -77;
  EXPECT_EQ(&roundtrip, cstdint_odr98::int32_identity_tu2(&roundtrip));
  EXPECT_EQ(-77, roundtrip);
}
