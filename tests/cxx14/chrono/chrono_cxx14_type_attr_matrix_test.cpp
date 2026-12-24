// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono · 1.1.10 标准属性（类型/成员/模板属性）审查对拍（C++14 标准模式）：
//   1) 公开类型属性矩阵：duration/time_point/时钟/duration_values/
//      treat_as_floating_point/ratio 族 的 17 项属性与 ::std::chrono/::std::ratio
//      对拍（标准强制可观察语义）；
//   2) 已知 B 边界单独锁定（不与 std 对拍、直接断言本库值）：
//      - duration 默认构造非平凡且非 nothrow（B #11 / 1.1.10 B #61 寄存器）：
//        C++98 兼容层用用户提供 `duration() : __r()` 零初始化 rep；
//      - cv 限定 rep 的 duration 在标准模式仍可默认构造（本库扩展；宿主 std
//        对 `const`/`const volatile` rep 不可默认构造）：B #61；
//      - 时钟/ratio 四则的聚合性差异（基类/空基类布局）只能经探针观测，
//        本文件锁定其余仍与 std 一致的属性（empty/trivial/standard-layout/
//        sizeof==1）并在契约 B #61 记录探针证据。
//   3) 默认模板实参、成员类型 typedef、类型身份与 SFINAE/转换边界对拍。
// 只 include 公开聚合头；不引用 detail 命名空间/内部宏；不写条件编译。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <type_traits>

namespace
{

namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;

struct test_clock
{
  typedef ch::milliseconds duration;
};

typedef ch::time_point<test_clock> test_time_point;

struct std_test_clock
{
  typedef sch::milliseconds duration;
};

typedef sch::time_point<std_test_clock> std_test_time_point;

// 对拍矩阵的类型别名（C 侧 = cxx14，S 侧 = 宿主 std）。
typedef cxx14::ratio<1, 2> cr12;
typedef ::std::ratio<1, 2> sr12;
typedef cxx14::ratio<1, 3> cr13;
typedef ::std::ratio<1, 3> sr13;
typedef cxx14::ratio<3, 4> cr34;
typedef ::std::ratio<3, 4> sr34;
typedef cxx14::ratio<1, 4> cr14;
typedef ::std::ratio<1, 4> sr14;
typedef cxx14::ratio<2, 3> cr23;
typedef ::std::ratio<2, 3> sr23;
typedef cxx14::ratio<3, 2> cr32;
typedef ::std::ratio<3, 2> sr32;

typedef ch::duration<int> DInt;
typedef sch::duration<int> SDInt;
typedef ch::duration<long long> DLL;
typedef sch::duration<long long> SDLL;
typedef ch::duration<double> DDbl;
typedef sch::duration<double> SDDbl;
typedef ch::duration<const int> DCInt;
typedef sch::duration<const int> SDCInt;
typedef ch::duration<volatile int> DVInt;
typedef sch::duration<volatile int> SDVInt;
typedef ch::duration<const volatile int> DCVInt;
typedef sch::duration<const volatile int> SDCVInt;
typedef ch::duration<const double> DCDbl;
typedef sch::duration<const double> SDCDbl;
typedef const ch::duration<int> CDInt;
typedef const sch::duration<int> SCDInt;
typedef const ch::seconds CSeconds;
typedef const sch::seconds SCSeconds;

typedef ch::time_point<ch::system_clock> TPS;
typedef sch::time_point<sch::system_clock> STPS;
typedef ch::time_point<ch::steady_clock, ch::milliseconds> TPSt;
typedef sch::time_point<sch::steady_clock, sch::milliseconds> STPSt;
typedef test_time_point TPM;
typedef std_test_time_point STPM;

typedef ch::duration_values<int> DVI;
typedef sch::duration_values<int> SDVI;
typedef ch::duration_values<double> DVD;
typedef sch::duration_values<double> SDVD;
typedef ch::treat_as_floating_point<int> TAFI;
typedef sch::treat_as_floating_point<int> STAFI;
typedef ch::treat_as_floating_point<double> TAFD;
typedef sch::treat_as_floating_point<double> STAFD;

typedef cxx14::ratio<1, 1000> R1K;
typedef ::std::ratio<1, 1000> SR1K;
typedef cxx14::ratio<2, 4> R24;
typedef ::std::ratio<2, 4> SR24;
typedef cxx14::ratio<1> R1;
typedef ::std::ratio<1> SR1;
typedef cxx14::ratio_add<cr12, cr13> RA;
typedef ::std::ratio_add<sr12, sr13> SRA;
typedef cxx14::ratio_subtract<cr34, cr14> RS;
typedef ::std::ratio_subtract<sr34, sr14> SRS;
typedef cxx14::ratio_multiply<cr23, cr32> RM;
typedef ::std::ratio_multiply<sr23, sr32> SRM;
typedef cxx14::ratio_divide<cr12, cr14> RD;
typedef ::std::ratio_divide<sr12, sr14> SRD;
typedef cxx14::ratio_equal<cr12, cxx14::ratio<2, 4> > RE;
typedef ::std::ratio_equal<sr12, ::std::ratio<2, 4> > SRE;
typedef cxx14::ratio_less<cr13, cr12> RL;
typedef ::std::ratio_less<sr13, sr12> SRL;
typedef cxx14::ratio_greater<cr12, cr13> RG;
typedef ::std::ratio_greater<sr12, sr13> SRG;
typedef cxx14::ratio_less_equal<cr13, cr13> RLE;
typedef ::std::ratio_less_equal<sr13, sr13> SRLE;
typedef cxx14::ratio_greater_equal<cr12, cr12> RGE;
typedef ::std::ratio_greater_equal<sr12, sr12> SRGE;
typedef cxx14::ratio_not_equal<cr12, cr13> RNE;
typedef ::std::ratio_not_equal<sr12, sr13> SRNE;

// 属性对拍（不含 duration 平凡性/默认构造 nothrow：见下方 B 边界 TEST）。
// 这两个属性对 duration 族与 std 存在已知 B #11/#61 差异，故不放进本矩阵；
// 其余 16 项在所有矩阵类型上与宿主 std 一致。
template <typename C, typename S>
struct attr_parity_common
{
  static void check_common()
  {
    EXPECT_EQ((bool)(cxx14::is_empty<C>::value),
              (bool)(::std::is_empty<S>::value));
    EXPECT_EQ((bool)(cxx14::is_trivially_copyable<C>::value),
              (bool)(::std::is_trivially_copyable<S>::value));
    EXPECT_EQ((bool)(cxx14::is_trivially_copy_constructible<C>::value),
              (bool)(::std::is_trivially_copy_constructible<S>::value));
    EXPECT_EQ((bool)(cxx14::is_trivially_move_constructible<C>::value),
              (bool)(::std::is_trivially_move_constructible<S>::value));
    EXPECT_EQ((bool)(cxx14::is_trivially_destructible<C>::value),
              (bool)(::std::is_trivially_destructible<S>::value));
    EXPECT_EQ((bool)(cxx14::is_standard_layout<C>::value),
              (bool)(::std::is_standard_layout<S>::value));
    EXPECT_EQ((bool)(cxx14::is_polymorphic<C>::value),
              (bool)(::std::is_polymorphic<S>::value));
    EXPECT_EQ((bool)(cxx14::is_abstract<C>::value),
              (bool)(::std::is_abstract<S>::value));
    EXPECT_EQ((bool)(cxx14::has_virtual_destructor<C>::value),
              (bool)(::std::has_virtual_destructor<S>::value));
    EXPECT_EQ((bool)(cxx14::is_copy_constructible<C>::value),
              (bool)(::std::is_copy_constructible<S>::value));
    EXPECT_EQ((bool)(cxx14::is_move_constructible<C>::value),
              (bool)(::std::is_move_constructible<S>::value));
    EXPECT_EQ((bool)(cxx14::is_nothrow_copy_constructible<C>::value),
              (bool)(::std::is_nothrow_copy_constructible<S>::value));
    EXPECT_EQ((bool)(cxx14::is_nothrow_destructible<C>::value),
              (bool)(::std::is_nothrow_destructible<S>::value));
    EXPECT_EQ((bool)(cxx14::is_destructible<C>::value),
              (bool)(::std::is_destructible<S>::value));
    EXPECT_EQ((bool)(cxx14::is_signed<C>::value),
              (bool)(::std::is_signed<S>::value));
    EXPECT_EQ((bool)(cxx14::is_unsigned<C>::value),
              (bool)(::std::is_unsigned<S>::value));
  }
};

template <typename C, typename S>
struct attr_parity : attr_parity_common<C, S>
{
  static void check()
  {
    attr_parity_common<C, S>::check_common();
    EXPECT_EQ((bool)(cxx14::is_default_constructible<C>::value),
              (bool)(::std::is_default_constructible<S>::value));
  }
};

// ── 1) 公开类型属性矩阵（与宿主 std 对拍）────────────────────────────
// CONTRACT: chrono:62 —— 类型属性对拍矩阵：公开类/模板类型属性与宿主 std 及 GCC 6.4 一致（除 #61 三类边界）
TEST(ChronoTypeAttrCxx14, PublicTypeAttributeMatrix)
{
  attr_parity<DInt, SDInt>::check();
  attr_parity<DLL, SDLL>::check();
  attr_parity<DDbl, SDDbl>::check();
  attr_parity<ch::seconds, sch::seconds>::check();
  attr_parity<ch::milliseconds, sch::milliseconds>::check();
  attr_parity<ch::nanoseconds, sch::nanoseconds>::check();
  attr_parity<TPS, STPS>::check();
  attr_parity<TPSt, STPSt>::check();
  attr_parity<TPM, STPM>::check();
  attr_parity<ch::system_clock, sch::system_clock>::check();
  attr_parity<ch::steady_clock, sch::steady_clock>::check();
  attr_parity<ch::high_resolution_clock, sch::high_resolution_clock>::check();
  attr_parity<DVI, SDVI>::check();
  attr_parity<DVD, SDVD>::check();
  attr_parity<TAFI, STAFI>::check();
  attr_parity<TAFD, STAFD>::check();
  attr_parity<R1K, SR1K>::check();
  attr_parity<R24, SR24>::check();
  attr_parity<R1, SR1>::check();
  attr_parity<RA, SRA>::check();
  attr_parity<RS, SRS>::check();
  attr_parity<RM, SRM>::check();
  attr_parity<RD, SRD>::check();
  attr_parity<RE, SRE>::check();
  attr_parity<RL, SRL>::check();
  attr_parity<RG, SRG>::check();
  attr_parity<RLE, SRLE>::check();
  attr_parity<RGE, SRGE>::check();
  attr_parity<RNE, SRNE>::check();
  attr_parity<DVInt, SDVInt>::check();
  attr_parity<CDInt, SCDInt>::check();
  attr_parity<CSeconds, SCSeconds>::check();
  // cv 限定 rep：默认构造性属 B 边界（见 CvRepConstructibilityBoundary），
  // 其余 16 项与 std 一致。
  attr_parity_common<DCInt, SDCInt>::check_common();
  attr_parity_common<DCVInt, SDCVInt>::check_common();
  attr_parity_common<DCDbl, SDCDbl>::check_common();
}

// ── 2) B 边界：duration 默认构造非平凡且非 nothrow（B #11 / #61）──────
// GCC 6.4 基准：[time.duration] 的 `constexpr duration() = default;` 在
// C++14 对本库表现为用户提供 `CXX14_DETAIL_CONSTEXPR duration() : __r() { }`
// （C++98 兼容零初始化 rep，B #11）；因此 is_trivial /
// is_trivially_default_constructible / is_nothrow_default_constructible 为
// false，而 copy/dtor 平凡性仍为 true。此处直接断言本库值并锁定与 std 的差异。
// CONTRACT: chrono:61 —— B #11 边界：duration 默认构造用户提供 -> 非平凡；GCC 6.4/宿主 std C++14 为平凡（B-3）
TEST(ChronoTypeAttrCxx14, DurationDefaultCtorTrivialityBoundary)
{
  EXPECT_FALSE((cxx14::is_trivial<DInt>::value));
  EXPECT_FALSE((cxx14::is_trivially_default_constructible<DInt>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<DInt>::value));
  EXPECT_FALSE((cxx14::is_trivial<DLL>::value));
  EXPECT_FALSE((cxx14::is_trivially_default_constructible<DLL>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<DLL>::value));
  EXPECT_FALSE((cxx14::is_trivial<DDbl>::value));
  EXPECT_FALSE((cxx14::is_trivially_default_constructible<DDbl>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<DDbl>::value));
  EXPECT_FALSE((cxx14::is_trivial<ch::seconds>::value));
  EXPECT_FALSE((cxx14::is_trivially_default_constructible<ch::seconds>::value));
  EXPECT_FALSE((cxx14::is_nothrow_default_constructible<ch::seconds>::value));
  EXPECT_FALSE((cxx14::is_trivial<ch::milliseconds>::value));
  EXPECT_FALSE(
      (cxx14::is_trivially_default_constructible<ch::milliseconds>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<ch::milliseconds>::value));
  EXPECT_FALSE((cxx14::is_trivial<ch::nanoseconds>::value));
  EXPECT_FALSE(
      (cxx14::is_trivially_default_constructible<ch::nanoseconds>::value));
  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<ch::nanoseconds>::value));

  // 仍可默认构造；copy/dtor 平凡且 nothrow（与 std 一致）。
  EXPECT_TRUE((cxx14::is_default_constructible<DInt>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<ch::seconds>::value));

  // 与宿主 std 的已知差异：std 的 duration 默认构造为 defaulted（trivial）。
  EXPECT_TRUE((::std::is_trivial<sch::seconds>::value));
  EXPECT_TRUE((::std::is_trivially_default_constructible<sch::seconds>::value));
  EXPECT_TRUE((::std::is_nothrow_default_constructible<sch::seconds>::value));
  EXPECT_TRUE((::std::is_trivial<::std::chrono::duration<long long> >::value));
}

// ── 3) B 边界：cv 限定 rep 的 duration 可默认构造（B #61）─────────────
// 本库 duration 的用户提供构造函数不依赖 `Rep` 的 cv 限定，故
// `duration<const int>` / `duration<const volatile int>` / `duration<const double>`
// 在 C++14 模式仍可默认构造（is_default_constructible true）；宿主 std（本机
// g++ 15 / clang++ 22）对 `const` 与 `const volatile` rep 不可默认构造（false）。
// 该扩展随 B #11 的兼容构造器而来，登记为 B #61 边界；负向
// neg_chrono_duration_cv_rep_std_boundary 锁定此边界。
// CONTRACT: chrono:61 —— 边界：cv 限定 rep（duration<const int> 等）仍可默认构造（区别于宿主 std 收紧），负向 #30 锁定
TEST(ChronoTypeAttrCxx14, CvRepConstructibilityBoundary)
{
  EXPECT_TRUE((cxx14::is_default_constructible<DCInt>::value));
  EXPECT_FALSE((::std::is_default_constructible<SDCInt>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<DCVInt>::value));
  EXPECT_FALSE((::std::is_default_constructible<SDCVInt>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<DCDbl>::value));
  EXPECT_FALSE((::std::is_default_constructible<SDCDbl>::value));
  // volatile 单限定 rep：两库皆可默认构造（对照项）。
  EXPECT_TRUE((cxx14::is_default_constructible<DVInt>::value));
  EXPECT_TRUE((::std::is_default_constructible<SDVInt>::value));
  // cv 限定 rep 的 duration 仍非平凡（沿用 B #11 的构造器形态）。
  EXPECT_FALSE((cxx14::is_trivial<DCInt>::value));
  EXPECT_FALSE((cxx14::is_trivial<DCVInt>::value));
  EXPECT_FALSE((cxx14::is_trivial<DCDbl>::value));
  // const 对象（const duration<int>）非平凡：用户提供默认构造的结果。
  EXPECT_FALSE((cxx14::is_trivial<CDInt>::value));
  EXPECT_FALSE((cxx14::is_trivial<CSeconds>::value));
}

// ── 4) 时钟/ratio 布局与聚合性边界（B #61 的可观察投影）──────────────
// GCC 6.4 的 system_clock/steady_clock 无基类（聚合）；本库为 C++98 共享
// `__clock_steady_flag` 空基类，ratio 四则/比较为 C++98 类模板（GCC 6.4
// C++14 为 alias template → 直接作类型时 `is_same` 为 false 已由 #4–#7 锁定）。
// 由此产生的差异严格限于「是否聚合」；其余可观察属性须与 std 一致并在此锁定：
// empty/trivial/standard-layout、sizeof==1、无多态/虚析构。
// CONTRACT: chrono:61 —— 布局/聚合边界：时钟与 ratio* 继承/非聚合形态 vs GCC 6.4 聚合（标准 C++14 无 is_aggregate 可观察面，探针登记）
TEST(ChronoTypeAttrCxx14, ClockAndRatioLayoutBoundary)
{
  EXPECT_TRUE((cxx14::is_empty<ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_trivial<ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_empty<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_trivial<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_empty<ch::high_resolution_clock>::value));
  EXPECT_TRUE((cxx14::is_trivial<ch::high_resolution_clock>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<ch::high_resolution_clock>::value));
  EXPECT_TRUE((::std::is_trivial<sch::system_clock>::value));
  EXPECT_TRUE((::std::is_trivial<sch::steady_clock>::value));
  EXPECT_EQ(1, (int)sizeof(ch::system_clock));
  EXPECT_EQ(1, (int)sizeof(ch::steady_clock));
  EXPECT_EQ(1, (int)sizeof(ch::high_resolution_clock));
  EXPECT_EQ((size_t)1, sizeof(ch::system_clock));

  // ratio 族：空、平凡、标准布局、1 字节；比较类继承 integral_constant。
  EXPECT_TRUE((cxx14::is_empty<R1K>::value));
  EXPECT_TRUE((cxx14::is_trivial<R1K>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<R1K>::value));
  EXPECT_TRUE((cxx14::is_empty<RA>::value));
  EXPECT_TRUE((cxx14::is_trivial<RA>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<RA>::value));
  EXPECT_TRUE((cxx14::is_empty<RE>::value));
  EXPECT_TRUE((cxx14::is_trivial<RE>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<RE>::value));
  EXPECT_TRUE((::std::is_trivial<::std::ratio<1, 1000> >::value));
  EXPECT_EQ(1, (int)sizeof(R1K));
  EXPECT_EQ(1, (int)sizeof(RA));
  EXPECT_EQ(1, (int)sizeof(RE));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::integral_constant<bool, true>, RE>::value));
  EXPECT_TRUE((cxx14::is_base_of<cxx14::integral_constant<bool, true>,
                                 cxx14::ratio_less<cr13, cr12> >::value));
}

// ── 5) 默认模板实参、成员类型与类型身份 ──────────────────────────────
// CONTRACT: chrono:62 —— 默认模板实参/成员 typedef/成员常量/默认构造约束的公开类型面保持一致
TEST(ChronoTypeAttrCxx14, DefaultTemplateArgumentsAndMemberTypes)
{
  // 默认模板实参（GCC 6.4：duration 的 Period=ratio<1>；time_point 的
  // Duration=Clock::duration；ratio 的 Den=1）。
  EXPECT_TRUE((cxx14::is_same<ch::duration<long long>,
                              ch::duration<long long, cxx14::ratio<1> > >::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>,
                              ch::time_point<ch::system_clock,
                                             ch::system_clock::duration> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<test_clock>,
                              ch::time_point<test_clock,
                                             test_clock::duration> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::high_resolution_clock,
                              ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<1>,
                              cxx14::ratio<1, 1> >::value));

  // ratio 归一化与 ::type。
  EXPECT_TRUE((cxx14::ratio<2, 4>::num == 1));
  EXPECT_TRUE((cxx14::ratio<2, 4>::den == 2));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio<2, 4>::type,
                              cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((::std::ratio<2, 4>::num == 1));
  EXPECT_TRUE((::std::ratio<2, 4>::den == 2));

  // ratio 四则与比较：::type/::num/::den 与 std 同值且同类型。
  EXPECT_TRUE((cxx14::ratio_add<cr12, cr13>::num == 5));
  EXPECT_TRUE((cxx14::ratio_add<cr12, cr13>::den == 6));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio_add<cr12, cr13>::type,
                              cxx14::ratio<5, 6> >::value));
  EXPECT_TRUE((cxx14::ratio_subtract<cr34, cr14>::num == 1));
  EXPECT_TRUE((cxx14::ratio_subtract<cr34, cr14>::den == 2));
  EXPECT_TRUE((cxx14::ratio_multiply<cr23, cr32>::num == 1));
  EXPECT_TRUE((cxx14::ratio_multiply<cr23, cr32>::den == 1));
  EXPECT_TRUE((cxx14::ratio_divide<cr12, cr14>::num == 2));
  EXPECT_TRUE((cxx14::ratio_divide<cr12, cr14>::den == 1));
  EXPECT_TRUE((cxx14::ratio_equal<cr12, cxx14::ratio<2, 4> >::value));
  EXPECT_TRUE((cxx14::ratio_less<cr13, cr12>::value));
  EXPECT_TRUE((cxx14::ratio_greater<cr12, cr13>::value));
  EXPECT_TRUE((cxx14::ratio_less_equal<cr13, cr13>::value));
  EXPECT_TRUE((cxx14::ratio_greater_equal<cr12, cr12>::value));
  EXPECT_TRUE((cxx14::ratio_not_equal<cr12, cr13>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio_equal<cr12, cxx14::ratio<2, 4> >::type,
                              cxx14::true_type>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::ratio_less<cr13, cr12>::type,
                              cxx14::true_type>::value));

  // duration 成员类型。
  EXPECT_TRUE((cxx14::is_same<ch::duration<long long>::rep, long long>::value));
  EXPECT_TRUE((cxx14::is_same<ch::duration<long long>::period,
                              cxx14::ratio<1> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::seconds::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<ch::seconds::period,
                              cxx14::ratio<1> >::value));

  // time_point 成员类型（含自定义时钟的默认 duration）。
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>::clock,
                              ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::steady_clock,
                                             ch::milliseconds>::duration,
                              ch::milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>::rep,
                              cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<ch::time_point<ch::system_clock>::period,
                              cxx14::ratio<1, 1000000000> >::value));
  EXPECT_TRUE((cxx14::is_same<test_time_point::clock, test_clock>::value));
  EXPECT_TRUE((cxx14::is_same<test_time_point::duration,
                              ch::milliseconds>::value));
  EXPECT_TRUE((cxx14::is_same<test_time_point::rep, cxx14::int64_t>::value));

  // 时钟成员类型。
  EXPECT_TRUE((cxx14::is_same<ch::system_clock::duration,
                              ch::nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<ch::system_clock::rep, cxx14::int64_t>::value));
  EXPECT_TRUE((cxx14::is_same<ch::system_clock::period,
                              cxx14::ratio<1, 1000000000> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::system_clock::time_point,
                              ch::time_point<ch::system_clock> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::steady_clock::duration,
                              ch::nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<ch::steady_clock::time_point,
                              ch::time_point<ch::steady_clock> >::value));
  EXPECT_TRUE((cxx14::is_same<ch::high_resolution_clock::duration,
                              ch::nanoseconds>::value));
  EXPECT_TRUE((cxx14::is_same<ch::high_resolution_clock::time_point,
                              ch::time_point<ch::high_resolution_clock> >::value));

  // is_steady 常量类型与值（标准：static constexpr bool）。
  EXPECT_FALSE((ch::system_clock::is_steady));
  EXPECT_TRUE((ch::steady_clock::is_steady));
  EXPECT_FALSE((ch::high_resolution_clock::is_steady));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<decltype(ch::system_clock::is_steady)>::type,
               bool>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::remove_cv<decltype(ch::steady_clock::is_steady)>::type,
               bool>::value));

  // 自然对齐与存储（GCC 6.4 基准：单成员；1.1.8 #21 已锁对齐，这里锁尺寸）。
  EXPECT_EQ(sizeof(cxx14::int64_t), sizeof(ch::seconds));
  EXPECT_EQ(alignof(cxx14::int64_t), alignof(ch::seconds));
  EXPECT_EQ(sizeof(ch::system_clock::duration),
            sizeof(ch::time_point<ch::system_clock>));
  EXPECT_EQ(sizeof(R1K), (size_t)1);
  EXPECT_EQ(alignof(R1K), (size_t)1);
  EXPECT_EQ(sizeof(RA), (size_t)1);
}

// ── 6) SFINAE / 转换 / common_type 边界 ──────────────────────────────
// CONTRACT: chrono:62 —— SFINAE/转换/构造/赋值边界（非等价 rep、不同 period、跨时钟 time_point）与 std 一致
TEST(ChronoTypeAttrCxx14, SfinaeAndConversionBoundaries)
{
  // 隐式转换：整秒→毫秒可隐式，毫秒→整秒不可；time_point 不从 duration
  // 隐式，但可显式/直接构造；跨时钟 time_point 不可构造（C++14 无跨时钟
  // 转换构造；C++20 才引入）。
  EXPECT_FALSE((cxx14::is_convertible<ch::milliseconds, ch::seconds>::value));
  EXPECT_FALSE((::std::is_convertible<sch::milliseconds, sch::seconds>::value));
  EXPECT_TRUE((cxx14::is_convertible<ch::seconds, ch::milliseconds>::value));
  EXPECT_TRUE((::std::is_convertible<sch::seconds, sch::milliseconds>::value));
  EXPECT_FALSE((cxx14::is_convertible<ch::time_point<ch::system_clock>,
                                      ch::duration<long long> >::value));
  EXPECT_FALSE((::std::is_convertible<sch::time_point<sch::system_clock>,
                                      sch::duration<long long> >::value));
  EXPECT_FALSE((cxx14::is_convertible<ch::seconds,
                                      ch::time_point<ch::system_clock> >::value));
  EXPECT_FALSE((::std::is_convertible<sch::seconds,
                                      sch::time_point<sch::system_clock> >::value));
  EXPECT_TRUE((cxx14::is_constructible<ch::time_point<ch::system_clock>,
                                       ch::seconds>::value));
  EXPECT_TRUE((::std::is_constructible<sch::time_point<sch::system_clock>,
                                       sch::seconds>::value));
  EXPECT_FALSE((cxx14::is_constructible<ch::time_point<ch::system_clock>,
                                        ch::time_point<ch::steady_clock> >::value));
  EXPECT_FALSE((::std::is_constructible<sch::time_point<sch::system_clock>,
                                        sch::time_point<sch::steady_clock> >::value));
  EXPECT_FALSE((cxx14::is_constructible<ch::seconds,
                                        ch::time_point<ch::system_clock> >::value));
  EXPECT_FALSE((::std::is_constructible<sch::seconds,
                                        sch::time_point<sch::system_clock> >::value));

  // common_type（duration 对、time_point 同钟对）。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::common_type<ch::seconds, ch::milliseconds>::type,
               ch::milliseconds>::value));
  EXPECT_TRUE((::std::is_same<
               ::std::common_type<sch::seconds, sch::milliseconds>::type,
               sch::milliseconds>::value));
  // 同钟 time_point 对的 common_type 为自身；time_point 与 duration 的组合
  // 是契约 #8 的硬错误边界（GCC 6.4/GCC 13 同形），故此处不实例化。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::common_type<ch::time_point<ch::system_clock>,
                                  ch::time_point<ch::system_clock> >::type,
               ch::time_point<ch::system_clock> >::value));
  EXPECT_TRUE((::std::is_same<
               ::std::common_type<sch::time_point<sch::system_clock>,
                                  sch::time_point<sch::system_clock> >::type,
               sch::time_point<sch::system_clock> >::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::common_type<ch::time_point<test_clock>,
                                  ch::time_point<test_clock> >::type,
               test_time_point>::value));

  // treat_as_floating_point 与 duration_values（1.1.6 #16/#17：#C++14
  // min()==lowest()，浮点 -max；零/极值均由公共接口提供，无额外静态成员）。
  EXPECT_FALSE((ch::treat_as_floating_point<int>::value));
  EXPECT_TRUE((ch::treat_as_floating_point<double>::value));
  EXPECT_TRUE((::std::is_base_of<cxx14::false_type,
                                 TAFI>::value));
  EXPECT_TRUE((::std::is_base_of<cxx14::true_type,
                                 TAFD>::value));
  EXPECT_EQ(0, ch::duration_values<int>::zero());
  EXPECT_EQ(-2147483647 - 1, ch::duration_values<int>::min());
  EXPECT_GT(ch::duration_values<int>::max(), 0);
  EXPECT_EQ(0.0, ch::duration_values<double>::zero());
  EXPECT_LT(ch::duration_values<double>::min(), 0.0);
  EXPECT_GT(ch::duration_values<double>::max(), 0.0);
  EXPECT_TRUE((ch::duration_values<double>::min() ==
               -ch::duration_values<double>::max()));
}

} // namespace
