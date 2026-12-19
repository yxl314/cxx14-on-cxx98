// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// chrono · 1.1.5 noexcept / throw / 异常规范单元测试（C++98 单一口径）。
//
// C++98 没有 noexcept 运算符，只能经 cxx14::is_nothrow_* / 编译器内建观察
// `throw()` 映射与隐式异常规范；C++14 可观察的 noexcept(expr) 对拍见
// tests/cxx14/chrono/chrono_cxx14_noexcept_parity_test.cpp。本文件核对：
//   - 机器生成成员（拷贝/搬移/析构/赋值）trait 与 C++98 隐式规范一致；
//   - B #11（既有登记）：duration 零初始化默认构造为用户提供 → nothrow-default
//     为 false（C++98 不能 `= default`，不得删零初始化；C++14 侧口径见报告）；
//   - throwing rep：trait 不得虚报 nothrow（声明层诚实），运行期异常可捕获传播；
//   - clock/ratio 等空类/静态类 trait 与参照一致。
//
// 只 include 公开聚合头；无平台/编译器/语言标准分支。

#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include "support/cxx14_trait_exact.hpp"

namespace
{

namespace ch = cxx14::chrono;

// 默认构造 throw()、拷贝可抛的 rep
struct RepThrowCopy
{
  RepThrowCopy() throw() {}
  RepThrowCopy(const RepThrowCopy&) { throw 1; }
  RepThrowCopy& operator=(const RepThrowCopy&) { return *this; }
};

// 拷贝 throw()、赋值可抛的 rep
struct RepThrowAssign
{
  RepThrowAssign() throw() {}
  RepThrowAssign(const RepThrowAssign&) throw() {}
  RepThrowAssign& operator=(const RepThrowAssign&) { throw 1; }
};

// 析构声明为动态异常规范（C++98 可抛 int；运行期实际不抛，仅声明层可观察）
struct RepThrowDtorSpec
{
  RepThrowDtorSpec() throw() {}
  RepThrowDtorSpec(const RepThrowDtorSpec&) throw() {}
  RepThrowDtorSpec& operator=(const RepThrowDtorSpec&) throw()
  {
    return *this;
  }
  ~RepThrowDtorSpec() throw(int) {}
};

typedef ch::duration<RepThrowCopy> DurThrowCopy;
typedef ch::duration<RepThrowAssign> DurThrowAssign;
typedef ch::duration<RepThrowDtorSpec> DurThrowDtor;
typedef ch::time_point<ch::system_clock, ch::seconds> Tp;

} // namespace

// C++98 档的 trait 可观察面：机器生成成员按隐式规范，用户提供成员无 throw()。
TEST(ChronoNoexceptCxx98, MachineGeneratedTraitsAndB11)
{
  // 机器生成的拷贝/搬移/析构/赋值（C++98 下无真正 move，trait 以拷贝近似）
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_assignable<ch::seconds>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<ch::seconds>::value));

  // B #11（既有登记）：用户提供的零初始化默认构造 → nothrow-default 为 false
  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<ch::seconds>::value));

  // 用户提供的 rep 构造 / 转换构造（无 throw()）：trait 如实为 false；
  // 与 GCC 6.4 同（原声明均无 noexcept）。
  EXPECT_FALSE((cxx14::is_nothrow_constructible<ch::seconds, int>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<ch::milliseconds,
                                                 ch::seconds>::value));
  EXPECT_FALSE((cxx14::is_nothrow_constructible<Tp, ch::seconds>::value));

  // time_point：默认构造用户提供（false）；拷贝/搬移/析构机器生成（true）
  EXPECT_FALSE(
      (cxx14::is_nothrow_default_constructible<Tp>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<Tp>::value));
  EXPECT_TRUE((cxx14::is_nothrow_move_constructible<Tp>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<Tp>::value));

  // clock / ratio 空类与静态常量类
  EXPECT_TRUE(
      (cxx14::is_nothrow_default_constructible<ch::system_clock>::value));
  EXPECT_TRUE(
      (cxx14::is_nothrow_copy_constructible<ch::system_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<ch::system_clock>::value));
  EXPECT_TRUE(
      (cxx14::is_nothrow_default_constructible<ch::high_resolution_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_default_constructible<cxx14::ratio<1, 2> >::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<cxx14::ratio<1, 2> >::value));
}

#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
TEST(ChronoNoexceptCxx98, SteadyClockTypeTraits)
{
  EXPECT_TRUE(
      (cxx14::is_nothrow_default_constructible<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<ch::steady_clock>::value));
  EXPECT_TRUE((cxx14::is_nothrow_destructible<ch::steady_clock>::value));
}
#endif

// trait 诚实性：rep 的拷贝/赋值/析构可抛时不得声称 nothrow；运行期可捕获。
TEST(ChronoNoexceptCxx98, ThrowingRepresentationsAreHonest)
{
  EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<DurThrowCopy>::value));
  EXPECT_FALSE((cxx14::is_nothrow_move_constructible<DurThrowCopy>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<DurThrowCopy>::value));

  EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<DurThrowAssign>::value));
  EXPECT_FALSE((cxx14::is_nothrow_copy_assignable<DurThrowAssign>::value));
  EXPECT_FALSE((cxx14::is_nothrow_move_assignable<DurThrowAssign>::value));

  EXPECT_FALSE((cxx14::is_nothrow_destructible<DurThrowDtor>::value));
  // 旧编译器近似档（CXX14_TEST_TT_TRAIT_EXACT=0）跳过：私有拷贝构造的
  // is_nothrow_copy_constructible 在无访问检查内建的旧档为假阳性。
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_nothrow_copy_constructible<DurThrowDtor>::value));

  int caught = 0;
  try
  {
    DurThrowCopy a;
    DurThrowCopy b(a);
    (void)b;
  }
  catch (int)
  {
    ++caught;
  }
  try
  {
    DurThrowAssign a;
    DurThrowAssign b;
    a = b;
  }
  catch (int)
  {
    ++caught;
  }
  EXPECT_EQ(2, caught);
}
