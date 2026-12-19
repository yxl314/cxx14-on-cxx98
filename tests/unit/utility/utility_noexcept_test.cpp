// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 1.1.5 异常规范单元测试（C++98 口径）：piecewise_construct_t 默认构造
// 与 pair 的 tuple 接口（__pair_get / get / 右值分派辅助）补 throw() 后的
// 「不抛」契约。
//
// 来源：GCC 6.4 <utility>:155-255（__pair_get 6、get(pair) 9 均无条件 noexcept）
// 与 bits/stl_pair.h:76（piecewise_construct_t() = default）；契约行
// docs/test-contract/utility.md #17/#18/#19/#22/#41 的「异常保证：不抛」。
// 口径：C++98 无 noexcept 运算符，本 TU 用「带 throw() 的函数指针目标类型 +
// 运行期可观察行为 + nothrow trait」核对；C++14 档精确 noexcept 对拍见
// tests/cxx14/utility/utility_cxx14_noexcept_test.cpp。
// 只使用公开接口：<cxx14/utility/utility.hpp>。无平台/编译器分支。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include "support/cxx14_trait_exact.hpp"

namespace
{

typedef cxx14::pair<int, long> P;
typedef cxx14::pair<int&, long&> RP;

// 元素类型会抛异常（copy ctor / assign 均无 throw()）；get 只返回引用/tag 载体，
// 不触碰元素构造，故仍必须不抛（P0 回归点：用户 T 可抛不影响 get 的 throw()）。
struct ThrowingElement
{
  int value;

  ThrowingElement() : value(0) {}
  explicit ThrowingElement(int v) : value(v) {}
  ThrowingElement(const ThrowingElement& other) : value(other.value) {}
  ThrowingElement& operator=(const ThrowingElement& other)
  {
    value = other.value;
    return *this;
  }
};

} // namespace

// CONTRACT: utility:17
TEST(UtilityNoexcept, GetIndexThrowSpec)
{
  // #17 get<I>(pair&)：GCC 6.4 <utility>:202/207 无条件 noexcept。
  int& (*p0)(P&) throw() = &cxx14::get<0>;
  long& (*p1)(P&) throw() = &cxx14::get<1>;
  int& (*q0)(RP&) throw() = &cxx14::get<0>;

  P p(1, 2L);
  int& first = p0(p);
  long& second = p1(p);
  EXPECT_EQ(&p.first, &first);
  EXPECT_EQ(&p.second, &second);
  first = 5;
  second = 6L;
  EXPECT_EQ(5, p.first);
  EXPECT_EQ(6L, p.second);

  // 引用元素：get<0>(pair<int&,long&>&) 返回 int&（可写穿 referent）。
  int x = 1;
  long y = 2L;
  RP rp(x, y);
  int& r = q0(rp);
  EXPECT_EQ(&x, &r);
  r = 9;
  EXPECT_EQ(9, x);
}

// CONTRACT: utility:18
TEST(UtilityNoexcept, GetConstThrowSpec)
{
  // #18 get<I>(const pair&)：GCC 6.4 <utility>:212/226/241 无条件 noexcept。
  const int& (*p0)(const P&) throw() = &cxx14::get<0>;
  const long& (*p1)(const P&) throw() = &cxx14::get<1>;
  // 引用元素对：`get<0>(const pair<int&,long&>&)` 经引用折叠仍返回 int&（与
  // C++14 std::get<0>(const pair<int&,long&>&) 同，const 不传染 referent）。
  int& (*q0)(const RP&) throw() = &cxx14::get<0>;

  const P p(1, 2L);
  EXPECT_EQ(1, p0(p));
  EXPECT_EQ(2L, p1(p));
  EXPECT_EQ(&p.first, &p0(p));
  EXPECT_EQ(&p.second, &p1(p));

  int x = 1;
  long y = 2L;
  const RP rp(x, y);
  EXPECT_EQ(&x, &q0(rp));
}

// CONTRACT: utility:19
TEST(UtilityNoexcept, GetTagThrowSpec)
{
  // #19 get<I>(const tag<pair>&)：GCC 6.4 <utility>:207/231/246 无条件 noexcept。
  cxx14::tag<int> (*p0)(const cxx14::tag<P>&) throw() = &cxx14::get<0>;
  cxx14::tag<long> (*p1)(const cxx14::tag<P>&) throw() = &cxx14::get<1>;
  int& (*q0)(const cxx14::tag<RP>&) throw() = &cxx14::get<0>;

  P p(1, 2L);
  cxx14::tag<int> t0 = p0(cxx14::tag<P>(p));
  cxx14::tag<long> t1 = p1(cxx14::tag<P>(p));
  EXPECT_EQ(&p.first, &t0.get());
  EXPECT_EQ(&p.second, &t1.get());
  t0.get() = 7;
  EXPECT_EQ(7, p.first);

  // 引用元素：tag 形态返回原引用（引用折叠），可写穿 referent。
  int x = 1;
  long y = 2L;
  RP rp(x, y);
  int& r = q0(cxx14::tag<RP>(rp));
  EXPECT_EQ(&x, &r);
  r = 8;
  EXPECT_EQ(8, x);
}

// CONTRACT: utility:41
TEST(UtilityNoexcept, GetByTypeThrowSpec)
{
  // #41 get<T>(pair&)/get<T>(const pair&)/get<T>(tag<pair>)：与按类型 std::get
  // 同形，GCC 6.4 <utility>:221-246 无条件 noexcept。
  int& (*a0)(P&) throw() = &cxx14::get<int>;
  long& (*a1)(P&) throw() = &cxx14::get<long>;
  const int& (*b0)(const P&) throw() = &cxx14::get<int>;
  const long& (*b1)(const P&) throw() = &cxx14::get<long>;
  cxx14::tag<int> (*c0)(const cxx14::tag<P>&) throw() = &cxx14::get<int>;
  cxx14::tag<long> (*c1)(const cxx14::tag<P>&) throw() = &cxx14::get<long>;
  int& (*d0)(RP&) throw() = &cxx14::get<int&>;
  int& (*d1)(const cxx14::tag<RP>&) throw() = &cxx14::get<int&>;

  P p(1, 2L);
  const P cp(3, 4L);
  EXPECT_EQ(&p.first, &a0(p));
  EXPECT_EQ(&p.second, &a1(p));
  EXPECT_EQ(3, b0(cp));
  EXPECT_EQ(4L, b1(cp));
  cxx14::tag<int> t0 = c0(cxx14::tag<P>(p));
  cxx14::tag<long> t1 = c1(cxx14::tag<P>(p));
  EXPECT_EQ(&p.first, &t0.get());
  EXPECT_EQ(&p.second, &t1.get());

  int x = 1;
  long y = 2L;
  RP rp(x, y);
  int& r = d0(rp);
  EXPECT_EQ(&x, &r);
  int& r2 = d1(cxx14::tag<RP>(rp));
  EXPECT_EQ(&x, &r2);
  r2 = 11;
  EXPECT_EQ(11, x);
}

// CONTRACT: utility:17
TEST(UtilityNoexcept, InternalGetHelpersThrowSpec)
{
  // GCC 6.4 <utility>:167/172/177/186/191/196：__pair_get 的 __get/__move_get/
  // __const_get 均无条件 noexcept（C++98 载体中为 detail 命名空间，与 pair 同头）。
  int& (*g0)(P&) throw() = &cxx14::detail::__pair_get<0>::__get;
  long& (*g1)(P&) throw() = &cxx14::detail::__pair_get<1>::__get;
  const int& (*c0)(const P&) throw() = &cxx14::detail::__pair_get<0>::__const_get;
  const long& (*c1)(const P&) throw() = &cxx14::detail::__pair_get<1>::__const_get;
  cxx14::tag<int> (*m0)(P&) throw() = &cxx14::detail::__pair_get<0>::__move_get;
  cxx14::tag<long> (*m1)(P&) throw() = &cxx14::detail::__pair_get<1>::__move_get;

  P p(1, 2L);
  const P cp(3, 4L);
  EXPECT_EQ(&p.first, &g0(p));
  EXPECT_EQ(&p.second, &g1(p));
  EXPECT_EQ(3, c0(cp));
  EXPECT_EQ(4L, c1(cp));
  cxx14::tag<int> t0 = m0(p);
  cxx14::tag<long> t1 = m1(p);
  EXPECT_EQ(&p.first, &t0.get());
  EXPECT_EQ(&p.second, &t1.get());

  // C++14 右值分派辅助（get(tag<pair>) 的实现步）：引用元素走 __get，非引用元素
  // 走 __move_get（tag 载体）；两者同样不抛。
  cxx14::tag<int> (*r0)(P&, cxx14::false_type) throw() = &cxx14::detail::__pair_rvalue_get<0>;
  cxx14::tag<long> (*r1)(P&, cxx14::false_type) throw() = &cxx14::detail::__pair_rvalue_get<1>;
  int& (*r2)(RP&, cxx14::true_type) throw() = &cxx14::detail::__pair_rvalue_get<0>;
  cxx14::tag<int> (*f0)(P&, cxx14::false_type) throw() = &cxx14::detail::__pair_bytype_rvalue_get_first;
  cxx14::tag<long> (*s0)(P&, cxx14::false_type) throw() = &cxx14::detail::__pair_bytype_rvalue_get_second;
  int& (*f1)(RP&, cxx14::true_type) throw() = &cxx14::detail::__pair_bytype_rvalue_get_first;

  EXPECT_EQ(&p.first, &r0(p, cxx14::false_type()).get());
  EXPECT_EQ(&p.second, &r1(p, cxx14::false_type()).get());
  int x = 1;
  long y = 2L;
  RP rp(x, y);
  EXPECT_EQ(&x, &r2(rp, cxx14::true_type()));
  EXPECT_EQ(&p.first, &f0(p, cxx14::false_type()).get());
  EXPECT_EQ(&p.second, &s0(p, cxx14::false_type()).get());
  EXPECT_EQ(&x, &f1(rp, cxx14::true_type()));
}

// CONTRACT: utility:41
TEST(UtilityNoexcept, GetOnThrowingElementDoesNotTouchElement)
{
  // get 只返回元素引用 / tag 载体，不构造也不赋值元素：即使用户元素类型可抛
  // （ThrowingElement 的拷贝/赋值无 throw()），get 的各形态也不得触发它。
  typedef cxx14::pair<ThrowingElement, int> TP;
  TP p(ThrowingElement(1), 2);
  ThrowingElement& e0 = cxx14::get<0>(p);
  EXPECT_EQ(1, e0.value);
  const TP& cp = p;
  const ThrowingElement& ce0 = cxx14::get<0>(cp);
  EXPECT_EQ(&p.first, &ce0);
  ThrowingElement& te = cxx14::get<ThrowingElement>(p);
  EXPECT_EQ(&p.first, &te);
  cxx14::tag<ThrowingElement> tag0 =
    cxx14::get<0>(cxx14::tag<TP>(p));
  EXPECT_EQ(&p.first, &tag0.get());
}

// CONTRACT: utility:22
TEST(UtilityNoexcept, PiecewiseConstructTypeNoexceptCtor)
{
  // #22：GCC 6.4 bits/stl_pair.h:76 `explicit piecewise_construct_t() = default;`
  // → 默认构造不抛。C++98 载体用 `throw()` 显式申报；令
  // is_nothrow_default_constructible 对该类型为真（修复前为假）。
  cxx14::piecewise_construct_t pc;
  (void)pc;
  // 旧编译器近似档（CXX14_TEST_TT_TRAIT_EXACT=0）跳过类类型 trait 精确断言。
  CXX14_EXPECT_TRAIT_TRUE(cxx14::is_default_constructible<cxx14::piecewise_construct_t>::value);
  CXX14_EXPECT_TRAIT_TRUE(cxx14::is_nothrow_default_constructible<cxx14::piecewise_construct_t>::value);
  EXPECT_FALSE((cxx14::is_nothrow_constructible<cxx14::piecewise_construct_t, int>::value));

  // 常量对象可用（与 std::piecewise_construct 同形态）。
  const cxx14::piecewise_construct_t& ref = cxx14::piecewise_construct;
  EXPECT_EQ(&cxx14::piecewise_construct, &ref);
}

// CONTRACT: utility:13
TEST(UtilityNoexcept, PairSwapConditionalBoundaryStaysFalse)
{
  // pair::swap 的 C++14 异常规范是条件 noexcept（GCC 6.4 stl_pair.h:415-417
  // `noexcept(__is_nothrow_swappable<_T1>::value && ...)`）；C++98 无法表达条件
  // noexcept，故 pair::swap 与 free swap(pair) 不申报 throw()（否则可抛元素
  // terminate）—— 边界登记为 B（不修改 pair.hpp 的异常规范）。
  // 行为侧：可抛元素 pair 交换仍按元素 swap 的异常语义工作（不 terminate）。
  P a(1, 2L);
  P b(3, 4L);
  cxx14::swap(a, b);
  EXPECT_EQ(3, a.first);
  EXPECT_EQ(4L, a.second);
  EXPECT_EQ(1, b.first);
  EXPECT_EQ(2L, b.second);
}
