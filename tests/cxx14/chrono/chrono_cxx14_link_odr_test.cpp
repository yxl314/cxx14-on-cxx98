// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// [C++14 链接/ODR 对拍] chrono · 1.1.9 声明与链接审查（task-225）：
//   1. ratio 静态常量（ratio::num/den、ratio_add/multiply/divide/subtract 的
//      num/den）为 `static const CXX14_DETAIL_CONSTEXPR` + 类外定义；本 TU 与
//      同目录 *_tu2.cpp 同时取址（ODR-use），-O0 多 TU 链接必须成功且为同一
//      实体（地址一致）。C++98 无 inline 变量，类模板静态成员类外定义是 ODR
//      唯一可移植载体（GCC 6.4 ratio:279-283/306-309/329-332/482-485/503-506
//      同形）。
//   2. 时钟 is_steady 由内部基类模板 __clock_steady_flag<false/true> 提供并
//      类外定义（非模板静态成员在 MinGW PE/COFF 弱符号不可靠；GCC 6.4 直接
//      static constexpr 成员亦不可直接移植），跨 TU 取址必须同一实体；
//      now()/to_time_t/from_time_t 为头内 inline（单头库无库目标；GCC 6.4
//      为类内声明 + libstdc++ 库定义），跨 TU 调用与取址可用、结果一致。
//   3. 构造约束以尾随默认实参（__chrono_ctor_pass 标签 + enable_if* = 0）
//      模拟 C++14 函数模板默认实参；标准强制的 is_constructible/
//      is_convertible 矩阵与 GCC 6.4/标准一致（宿主 ::std 仅作补充对照）；
//      额外接受 `{}` 标签与第三实参 0 属 B 类边界（报告 §5 B-1），标准禁止
//      的 `(1, 0)` 形态由负向 neg_chrono_duration_ctor_second_arg_int.cpp 等锁定。
//   4. 自由运算符为命名空间作用域 inline（非 hidden friend），限定名可用；
//      ratio 位于 cxx14 命名空间（GCC 6.4 ratio 在 std，chrono 内不注入），
//      `cxx14::chrono::ratio` 由负向 neg_chrono_ratio_not_in_chrono_namespace.cpp
//      锁定。
// 参考：本地 GCC 6.4 源码为唯一基准；宿主 ::std 仅作标准强制可观察语义补充。
// 编译标准：-std=c++14；只经公开聚合头。
#include <cxx14/chrono/chrono.hpp>

#include <gtest/gtest.h>

#include <chrono>
#include <type_traits>

namespace cxx14_test_chrono_link
{
// 同目录辅助 TU（chrono_cxx14_link_odr_test_tu2.cpp）提供：
const cxx14::intmax_t* ratio_num_address_from_other_tu();
const cxx14::intmax_t* ratio_den_address_from_other_tu();
const cxx14::intmax_t* ratio_add_num_address_from_other_tu();
const cxx14::intmax_t* ratio_multiply_den_address_from_other_tu();
const cxx14::intmax_t* ratio_divide_num_address_from_other_tu();
const cxx14::intmax_t* ratio_subtract_den_address_from_other_tu();
const bool* system_is_steady_address_from_other_tu();
const bool* steady_is_steady_address_from_other_tu();
cxx14::chrono::system_clock::time_point system_now_from_other_tu();
cxx14::chrono::steady_clock::time_point steady_now_from_other_tu();
long long system_roundtrip_time_from_other_tu(long long seconds);
cxx14::chrono::nanoseconds duration_cast_from_other_tu(cxx14::chrono::seconds s);
cxx14::chrono::time_point<cxx14::chrono::system_clock, cxx14::chrono::milliseconds>
time_point_cast_from_other_tu(cxx14::chrono::seconds s);
} // namespace cxx14_test_chrono_link

namespace
{
namespace ch = cxx14::chrono;
namespace sch = ::std::chrono;
typedef ch::system_clock sys_clock;
typedef ch::steady_clock steady_clock_type;
typedef ch::milliseconds ms;
typedef ch::seconds sec;
typedef ch::time_point<sys_clock, ms> sys_tp_ms;
typedef ch::time_point<sys_clock, sec> sys_tp_s;
typedef ch::time_point<steady_clock_type, ms> steady_tp_ms;
typedef cxx14::ratio<1, 2> r_half;
typedef cxx14::ratio_add<cxx14::ratio<1, 3>, cxx14::ratio<1, 6> > r_add;
typedef cxx14::ratio_multiply<cxx14::ratio<2, 3>, cxx14::ratio<3, 4> > r_mul;
typedef cxx14::ratio_divide<cxx14::ratio<1, 2>, cxx14::ratio<3, 4> > r_div;
typedef cxx14::ratio_subtract<cxx14::ratio<1, 2>, cxx14::ratio<1, 3> > r_sub;
} // namespace

// ---------------------------------------------------------------------------
// 1. ratio 静态常量：类外定义 + 跨 TU ODR-use
// ---------------------------------------------------------------------------
// CONTRACT: chrono:2
TEST(ChronoLinkOdr, RatioStaticMembersAreOdrUsableAcrossTus)
{
  // 取址即 ODR-use：-O0 多 TU 链接必须成功且指向同一实体。
  const cxx14::intmax_t* half_num = &r_half::num;
  const cxx14::intmax_t* half_den = &r_half::den;
  const cxx14::intmax_t* add_num = &r_add::num;
  const cxx14::intmax_t* mul_den = &r_mul::den;
  const cxx14::intmax_t* div_num = &r_div::num;
  const cxx14::intmax_t* sub_den = &r_sub::den;

  EXPECT_EQ(1, *half_num);
  EXPECT_EQ(2, *half_den);
  EXPECT_EQ(1, *add_num);
  EXPECT_EQ(2, *mul_den);
  EXPECT_EQ(2, *div_num);
  EXPECT_EQ(6, *sub_den);

  // 同一实体跨 TU 地址一致（类外定义唯一）。
  EXPECT_EQ(half_num, cxx14_test_chrono_link::ratio_num_address_from_other_tu());
  EXPECT_EQ(half_den, cxx14_test_chrono_link::ratio_den_address_from_other_tu());
  EXPECT_EQ(add_num, cxx14_test_chrono_link::ratio_add_num_address_from_other_tu());
  EXPECT_EQ(mul_den, cxx14_test_chrono_link::ratio_multiply_den_address_from_other_tu());
  EXPECT_EQ(div_num, cxx14_test_chrono_link::ratio_divide_num_address_from_other_tu());
  EXPECT_EQ(sub_den, cxx14_test_chrono_link::ratio_subtract_den_address_from_other_tu());

  // 四则结果类型身份与 GCC 6.4/标准一致（1/3+1/6=1/2、2/3*3/4=1/2、
  // (1/2)/(3/4)=2/3、1/2-1/3=1/6）。
  EXPECT_TRUE((::std::is_same<r_add::type, r_half>::value));
  EXPECT_TRUE((::std::is_same<r_mul::type, r_half>::value));
  EXPECT_TRUE((::std::is_same<r_div::type, cxx14::ratio<2, 3> >::value));
  EXPECT_TRUE((::std::is_same<r_sub::type, cxx14::ratio<1, 6> >::value));
}

// ---------------------------------------------------------------------------
// 2. 时钟 is_steady / now() / to_time_t / from_time_t 跨 TU 链接与 inline 模型
// ---------------------------------------------------------------------------
// CONTRACT: chrono:35
// CONTRACT: chrono:36
// CONTRACT: chrono:38
TEST(ChronoLinkOdr, ClockIsSteadyAndNowLinkAcrossTus)
{
  // is_steady 经内部基类模板 __clock_steady_flag 提供，取址类型仍 const bool*。
  const bool* sys_flag = &sys_clock::is_steady;
  const bool* steady_flag = &steady_clock_type::is_steady;
  EXPECT_FALSE(*sys_flag);
  EXPECT_TRUE(*steady_flag);
  EXPECT_EQ(sys_flag,
            cxx14_test_chrono_link::system_is_steady_address_from_other_tu());
  EXPECT_EQ(steady_flag,
            cxx14_test_chrono_link::steady_is_steady_address_from_other_tu());

  // GCC 6.4 chrono:777：high_resolution_clock 为 system_clock 别名。
  EXPECT_TRUE((::std::is_same<ch::high_resolution_clock, sys_clock>::value));

  // 跨 TU 调用头内 inline 的 now()/to_time_t/from_time_t（单头库无库目标）。
  const sys_clock::time_point other_sys_now =
      cxx14_test_chrono_link::system_now_from_other_tu();
  const sys_clock::time_point local_sys_now = sys_clock::now();
  EXPECT_TRUE((::std::is_same<sys_clock::time_point,
                              ::std::decay<decltype(other_sys_now)>::type>::value));
  EXPECT_GT(static_cast<long long>(sys_clock::to_time_t(other_sys_now)), 0LL);
  EXPECT_GT(static_cast<long long>(sys_clock::to_time_t(local_sys_now)), 0LL);
  // from_time_t/to_time_t 往返：同一 time_t 秒值（32 位 time_t 亦在范围内）不变。
  EXPECT_EQ(1234567890LL,
            cxx14_test_chrono_link::system_roundtrip_time_from_other_tu(1234567890LL));

  // steady_clock 跨 TU now() 落在本地前后取值之间（单调源，不比较绝对时刻）。
  const steady_clock_type::time_point before = steady_clock_type::now();
  const steady_clock_type::time_point other_steady =
      cxx14_test_chrono_link::steady_now_from_other_tu();
  const steady_clock_type::time_point after = steady_clock_type::now();
  EXPECT_TRUE(before <= other_steady);
  EXPECT_TRUE(other_steady <= after);

  // 跨 TU 的 inline 模板 duration_cast / time_point_cast。
  EXPECT_EQ(3000000000LL,
            cxx14_test_chrono_link::duration_cast_from_other_tu(sec(3)).count());
  const sys_tp_ms cast_tp =
      cxx14_test_chrono_link::time_point_cast_from_other_tu(sec(3));
  EXPECT_EQ(3000, cast_tp.time_since_epoch().count());

  // 静态成员函数 now() 取址可用且可调用（inline 弱符号，链接不缺失）。
  sys_clock::time_point (*now_fn)() = &sys_clock::now;
  EXPECT_GT(static_cast<long long>(sys_clock::to_time_t(now_fn())), 0LL);
}

// ---------------------------------------------------------------------------
// 3. 构造/转换约束矩阵（默认实参载体）与标准/GCC 6.4 一致性
// ---------------------------------------------------------------------------
// CONTRACT: chrono:12
// CONTRACT: chrono:13
// CONTRACT: chrono:28
TEST(ChronoLinkOdr, ConstructorConstraintMatrixMatchesGcc64AndStandard)
{
  // A 类：标准强制的 is_constructible / is_convertible 矩阵，本库与宿主
  // ::std::chrono 逐项同值（宿主仅作标准强制可观察语义补充对照）。
  // duration 显式 rep 构造（#12）：整型 rep 接受显式构造但不可隐式转换。
  EXPECT_TRUE((::std::is_constructible<ch::duration<int>, int>::value));
  EXPECT_TRUE((::std::is_constructible<sch::duration<int>, int>::value));
  EXPECT_FALSE((::std::is_convertible<int, ch::duration<int> >::value));
  EXPECT_FALSE((::std::is_convertible<int, sch::duration<int> >::value));
  // 浮点→整型 rep 构造/隐式转换均不允许。
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, double>::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, double>::value));
  EXPECT_TRUE((::std::is_constructible<ch::duration<double>, int>::value));
  EXPECT_FALSE((::std::is_convertible<int, ch::duration<double> >::value));
  EXPECT_FALSE((::std::is_convertible<int, sch::duration<double> >::value));
  // duration 转换构造（#13）：浮点/扩大单位方向可隐式；收窄方向必须 duration_cast。
  EXPECT_TRUE((::std::is_constructible<ch::duration<int>, ch::duration<int> >::value));
  EXPECT_TRUE((::std::is_convertible<ch::duration<int>, ch::duration<int> >::value));
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, ch::duration<double> >::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, sch::duration<double> >::value));
  EXPECT_TRUE((::std::is_constructible<ch::duration<double>, ch::duration<int> >::value));
  EXPECT_TRUE((::std::is_convertible<ch::duration<int>, ch::duration<double> >::value));
  EXPECT_FALSE((::std::is_convertible<ch::duration<double>, ch::duration<int> >::value));
  EXPECT_FALSE((::std::is_convertible<sch::duration<double>, sch::duration<int> >::value));
  EXPECT_TRUE((::std::is_constructible<ch::duration<long long>, ch::duration<int> >::value));
  EXPECT_TRUE((::std::is_convertible<ch::duration<int>, ch::duration<long long> >::value));
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, ms>::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, sch::milliseconds>::value));
  EXPECT_TRUE((::std::is_constructible<ms, ch::duration<int> >::value));
  EXPECT_TRUE((::std::is_convertible<ch::duration<int>, ms>::value));
  // 默认实参载体不得让 (int, int)/(int, long) 变成可构造（标准无此构造）。
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, int, int>::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, int, int>::value));
  EXPECT_FALSE((::std::is_constructible<ch::duration<int>, int, long>::value));
  EXPECT_FALSE((::std::is_constructible<sch::duration<int>, int, long>::value));

  // time_point 构造（#27/#28）：duration 构造显式；同 clock 可转换；跨 clock 拒绝。
  EXPECT_TRUE((::std::is_constructible<sys_tp_ms, ms>::value));
  EXPECT_FALSE((::std::is_convertible<ms, sys_tp_ms>::value));
  EXPECT_FALSE((::std::is_convertible<sch::milliseconds,
                                       sch::time_point<sch::system_clock,
                                                       sch::milliseconds> >::value));
  EXPECT_TRUE((::std::is_constructible<sys_tp_ms, sys_tp_s>::value));
  EXPECT_TRUE((::std::is_convertible<sys_tp_s, sys_tp_ms>::value));
  EXPECT_TRUE((::std::is_convertible<sch::time_point<sch::system_clock, sch::seconds>,
                                     sch::time_point<sch::system_clock,
                                                     sch::milliseconds> >::value));
  EXPECT_FALSE((::std::is_constructible<sys_tp_s, sys_tp_ms>::value));
  EXPECT_FALSE((::std::is_constructible<sch::time_point<sch::system_clock, sch::seconds>,
                                        sch::time_point<sch::system_clock,
                                                        sch::milliseconds> >::value));
  EXPECT_FALSE((::std::is_convertible<sys_tp_ms, sys_tp_s>::value));
  EXPECT_FALSE((::std::is_constructible<steady_tp_ms, sys_tp_ms>::value));
  EXPECT_FALSE((::std::is_constructible<sch::time_point<sch::steady_clock,
                                                       sch::milliseconds>,
                                        sch::time_point<sch::system_clock,
                                                        sch::milliseconds> >::value));
  EXPECT_FALSE((::std::is_constructible<sys_tp_ms, steady_tp_ms>::value));
  EXPECT_FALSE((::std::is_constructible<sys_tp_ms, sys_tp_s, int>::value));
  EXPECT_FALSE((::std::is_constructible<sch::time_point<sch::system_clock,
                                                       sch::milliseconds>,
                                        sch::time_point<sch::system_clock, sch::seconds>,
                                        int>::value));

  // B 类边界（报告 §5 B-1）：C++98 用尾随默认实参模拟 C++14 函数模板默认实参，
  // 额外接受 `{}` 标签与第三实参 0 的非标准调用形态（GCC 6.4/宿主 std 拒绝）。
  // 标准要求的拒绝形态由负向 neg_chrono_duration_ctor_second_arg_int.cpp 等锁定。
  const ch::duration<int> d_tag(1, {});
  EXPECT_EQ(1, d_tag.count());
  const ch::duration<int> d_tag_third(2, {}, 0);
  EXPECT_EQ(2, d_tag_third.count());
  const sys_tp_ms tp_tag(sys_tp_s(sec(1)), {});
  EXPECT_EQ(1000, tp_tag.time_since_epoch().count());
  const sys_tp_ms tp_tag_third(sys_tp_s(sec(2)), {}, 0);
  EXPECT_EQ(2000, tp_tag_third.time_since_epoch().count());
}

// ---------------------------------------------------------------------------
// 4. 命名空间作用域的运算符与 ratio 别名（限定名可见，ratio 不在 chrono 内）
// ---------------------------------------------------------------------------
// CONTRACT: chrono:1
// CONTRACT: chrono:21
// CONTRACT: chrono:33
TEST(ChronoLinkOdr, QualifiedOperatorsAndRatioAliasesResolveAtNamespaceScope)
{
  // 自由运算符声明于 cxx14::chrono 命名空间作用域（非 hidden friend），
  // 限定名可直接调用（GCC 6.4 chrono 自由运算符同形）。
  EXPECT_TRUE(cxx14::chrono::operator==(sec(1), ms(1000)));
  EXPECT_FALSE(cxx14::chrono::operator!=(sec(1), ms(1000)));
  EXPECT_TRUE(cxx14::chrono::operator<(sec(1), ms(1001)));
  EXPECT_TRUE(cxx14::chrono::operator<=(sec(1), ms(1000)));
  EXPECT_TRUE(cxx14::chrono::operator>(ms(1001), sec(1)));
  EXPECT_TRUE(cxx14::chrono::operator>=(ms(1000), sec(1)));
  EXPECT_EQ(1500, cxx14::chrono::operator+(sec(1), ms(500)).count());
  EXPECT_EQ(500, cxx14::chrono::operator-(sec(1), ms(500)).count());
  // operator*(duration, Rep) 保持单位、只乘计数（GCC 6.4 同形）：1s*3 == 3s。
  EXPECT_EQ(3, cxx14::chrono::operator*(sec(1), 3).count());
  EXPECT_EQ(3, cxx14::chrono::operator*(3, sec(1)).count());

  // time_point 自由运算符（同 clock；混合 duration 使用公共类型）。
  EXPECT_TRUE(cxx14::chrono::operator==(sys_tp_s(sec(1)), sys_tp_ms(ms(1000))));
  EXPECT_EQ(1500,
            cxx14::chrono::operator+(sys_tp_s(sec(1)), ms(500))
                .time_since_epoch()
                .count());
  EXPECT_EQ(500,
            cxx14::chrono::operator-(sys_tp_s(sec(1)), ms(500))
                .time_since_epoch()
                .count());
  EXPECT_EQ(1,
            cxx14::chrono::operator-(sys_tp_s(sec(2)), sys_tp_s(sec(1))).count());

  // duration_cast / time_point_cast 限定名显式模板实参调用。
  EXPECT_EQ(1000, cxx14::chrono::duration_cast<ms>(sec(1)).count());
  EXPECT_EQ(1000,
            cxx14::chrono::time_point_cast<ms>(sys_tp_s(sec(1)))
                .time_since_epoch()
                .count());

  // ratio 位于 cxx14 命名空间（非 cxx14::chrono）；四则别名与标准一致。
  EXPECT_EQ(1, (cxx14::ratio<1, 2>::num));
  EXPECT_EQ(2, (cxx14::ratio<1, 2>::den));
  EXPECT_TRUE((::std::is_same<cxx14::ratio_add<cxx14::ratio<1, 3>,
                                               cxx14::ratio<1, 6> >::type,
                              cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((::std::is_same<cxx14::ratio_multiply<cxx14::ratio<2, 3>,
                                                    cxx14::ratio<3, 4> >::type,
                              cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((::std::is_same<cxx14::ratio_divide<cxx14::ratio<1, 2>,
                                                  cxx14::ratio<3, 4> >::type,
                              cxx14::ratio<2, 3> >::value));
  EXPECT_TRUE((::std::is_same<cxx14::ratio_subtract<cxx14::ratio<1, 2>,
                                                    cxx14::ratio<1, 3> >::type,
                              cxx14::ratio<1, 6> >::value));
}
