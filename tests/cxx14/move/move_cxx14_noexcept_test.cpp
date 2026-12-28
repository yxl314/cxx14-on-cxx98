// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/move/move.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace cxx14_std_mode_selfcheck
{
constexpr int sum_to_six()
{
  int total = 0;
  for (int i = 1; i <= 3; ++i)
    total += i;
  return total;
}
static_assert(sum_to_six() == 6, "必须以 C++14 标准模式编译");
}

namespace
{

struct boom
{
};

struct Tagged
{
  int value;

  Tagged() : value(0) {}
  explicit Tagged(int v) : value(v) {}
  Tagged(const Tagged& other) : value(other.value) {}
  Tagged(const cxx14::tag<Tagged>& other) : value(other.get().value)
  {
    other.get().value = -1;
  }
  Tagged& operator=(const Tagged& other)
  {
    value = other.value;
    return *this;
  }
  Tagged& operator=(const cxx14::tag<Tagged>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

struct TagBase
{
  int value;

  TagBase() : value(0) {}
  explicit TagBase(int v) : value(v) {}
};

struct TagDerived : TagBase
{
  TagDerived() : TagBase() {}
  explicit TagDerived(int v) : TagBase(v) {}
};

struct CarrierLike
{
  int value;

  CarrierLike() : value(0) {}
  explicit CarrierLike(int v) : value(v) {}
  CarrierLike(const CarrierLike& other) : value(other.value) {}
  CarrierLike(const cxx14::tag<CarrierLike>& other) throw()
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  CarrierLike& operator=(const CarrierLike& other)
  {
    value = other.value;
    return *this;
  }
  CarrierLike& operator=(const cxx14::tag<CarrierLike>& other) throw()
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

struct NothrowCopy
{
  int value;

  NothrowCopy() : value(0) {}
  explicit NothrowCopy(int v) : value(v) {}
  NothrowCopy(const NothrowCopy& other) noexcept : value(other.value) {}
  NothrowCopy& operator=(const NothrowCopy& other) noexcept
  {
    value = other.value;
    return *this;
  }
};

struct ThrowingCopy
{
  int value;

  ThrowingCopy() : value(0) {}
  explicit ThrowingCopy(int v) : value(v) {}
  ThrowingCopy(const ThrowingCopy&) { throw boom(); }
  ThrowingCopy& operator=(const ThrowingCopy&)
  {
    throw boom();
  }
};

struct NothrowTagged
{
  int value;

  NothrowTagged() : value(0) {}
  explicit NothrowTagged(int v) : value(v) {}
  NothrowTagged(const NothrowTagged& other) noexcept : value(other.value) {}
  NothrowTagged(const cxx14::tag<NothrowTagged>& other) noexcept
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  NothrowTagged& operator=(const NothrowTagged& other) noexcept
  {
    value = other.value;
    return *this;
  }
  NothrowTagged& operator=(const cxx14::tag<NothrowTagged>& other) noexcept
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

struct DeclaredFallback
{
  int value;

  DeclaredFallback() : value(0) {}
  explicit DeclaredFallback(int v) : value(v) {}
  DeclaredFallback(const DeclaredFallback& other) : value(other.value) {}
  DeclaredFallback(const cxx14::tag<DeclaredFallback>& other)
      : value(other.get().value)
  {
    other.get().value = -1;
  }
  DeclaredFallback& operator=(const DeclaredFallback& other)
  {
    value = other.value;
    return *this;
  }
  DeclaredFallback& operator=(const cxx14::tag<DeclaredFallback>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }
};

struct ThrowTag
{
  int value;

  ThrowTag() : value(0) {}
  explicit ThrowTag(int v) : value(v) {}
  ThrowTag(const cxx14::tag<ThrowTag>&) { throw boom(); }
  ThrowTag& operator=(const cxx14::tag<ThrowTag>&)
  {
    throw boom();
  }
};

int free_function(int v) { return v + 1; }

}

namespace cxx14
{

template<>
struct move_traits<DeclaredFallback> : move_traits_base<DeclaredFallback>
{
  enum { nothrow_move = 0 };
};

}

namespace
{

#define CHECK_NOEXCEPT_EQ(cxx_expr, std_expr) \
  EXPECT_EQ(noexcept(cxx_expr), noexcept(std_expr)) << #cxx_expr

}

TEST(MoveCxx14Noexcept, MoveUnconditionalNoexcept)
{
  int i = 1;
  const int ci = 2;
  volatile int vi = 3;
  const volatile int cvi = 4;
  int* pi = &i;
  int arr[2] = {1, 2};
  const int carr[2] = {3, 4};
  volatile int varr[2] = {5, 6};
  const volatile int cvarr[2] = {7, 8};
  Tagged tagged(1);
  const Tagged ctagged(2);
  volatile Tagged vtagged(3);
  const volatile Tagged cvt(4);
  NothrowCopy nc(1);
  cxx14::tag<Tagged> tag_value(tagged);
  cxx14::rvalue<Tagged> carrier(tagged);

  CHECK_NOEXCEPT_EQ(cxx14::move(i), std::move(i));
  CHECK_NOEXCEPT_EQ(cxx14::move(ci), std::move(ci));
  CHECK_NOEXCEPT_EQ(cxx14::move(vi), std::move(vi));
  CHECK_NOEXCEPT_EQ(cxx14::move(cvi), std::move(cvi));
  CHECK_NOEXCEPT_EQ(cxx14::move(pi), std::move(pi));
  CHECK_NOEXCEPT_EQ(cxx14::move(arr), std::move(arr));
  CHECK_NOEXCEPT_EQ(cxx14::move(carr), std::move(carr));
  CHECK_NOEXCEPT_EQ(cxx14::move(varr), std::move(varr));
  CHECK_NOEXCEPT_EQ(cxx14::move(cvarr), std::move(cvarr));
  CHECK_NOEXCEPT_EQ(cxx14::move(tagged), std::move(tagged));
  CHECK_NOEXCEPT_EQ(cxx14::move(ctagged), std::move(ctagged));
  CHECK_NOEXCEPT_EQ(cxx14::move(vtagged), std::move(vtagged));
  CHECK_NOEXCEPT_EQ(cxx14::move(cvt), std::move(cvt));
  CHECK_NOEXCEPT_EQ(cxx14::move(nc), std::move(nc));
  CHECK_NOEXCEPT_EQ(cxx14::move(tag_value), std::move(tag_value));
  CHECK_NOEXCEPT_EQ(cxx14::move(carrier), std::move(carrier));
  CHECK_NOEXCEPT_EQ(cxx14::move(free_function), std::move(free_function));
  EXPECT_EQ(2, free_function(1));
}

TEST(MoveCxx14Noexcept, MoveIfNoexceptUnconditionalNoexcept)
{
  int i = 1;
  NothrowCopy nc(2);
  ThrowingCopy tc(3);
  Tagged tagged(4);
  DeclaredFallback df(5);

  static_assert(cxx14::move_traits<Tagged>::nothrow_move == 1,
                "tag 入口默认申报 nothrow_move=1");
  static_assert(cxx14::move_traits<DeclaredFallback>::nothrow_move == 0,
                "显式特化应覆盖默认申报");
  static_assert(cxx14::move_traits<int>::nothrow_move == 0,
                "标量无 tag 入口，默认申报为 0");

  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(i), std::move_if_noexcept(i));
  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(nc), std::move_if_noexcept(nc));
  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(tc), std::move_if_noexcept(tc));
  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(tagged),
                    std::move_if_noexcept(tagged));
  CHECK_NOEXCEPT_EQ(cxx14::move_if_noexcept(df), std::move_if_noexcept(df));
}

TEST(MoveCxx14Noexcept, ForwardUnconditionalNoexcept)
{
  Tagged tagged(1);
  const Tagged ctagged(2);
  cxx14::tag<Tagged> tag_value(tagged);
  cxx14::rvalue<Tagged> carrier(tagged);

  CHECK_NOEXCEPT_EQ(cxx14::forward(tag_value), std::forward<Tagged&>(tagged));
  CHECK_NOEXCEPT_EQ(cxx14::forward(carrier),
                    std::forward<Tagged>(std::move(tagged)));
  CHECK_NOEXCEPT_EQ(cxx14::forward(ctagged), std::forward<const Tagged&>(ctagged));

  EXPECT_TRUE(noexcept(cxx14::fwd(tag_value))) << "fwd(tag)";
  EXPECT_TRUE(noexcept(cxx14::fwd(carrier))) << "fwd(rvalue)";
  EXPECT_TRUE(noexcept(cxx14::fwd(ctagged))) << "fwd(const&)";
  EXPECT_TRUE(noexcept(cxx14::forward<Tagged>(
      std::declval<const cxx14::tag<Tagged>&>()))) << "forward<T>(tag)";
  EXPECT_TRUE(noexcept(cxx14::forward<Tagged>(
      std::declval<const cxx14::rvalue<Tagged>&>()))) << "forward<T>(rvalue)";
}

TEST(MoveCxx14Noexcept, SwapConditionalNoexceptOmitted)
{
  NothrowCopy nc1(1), nc2(2);
  ThrowingCopy tc1(1), tc2(2);
  Tagged tg1(1), tg2(2);
  NothrowTagged nt1(1), nt2(2);
  int ia1[2] = {1, 2}, ia2[2] = {3, 4};
  NothrowCopy na1[2], na2[2];
  ThrowingCopy ta1[2], ta2[2];

  EXPECT_FALSE(noexcept(cxx14::swap(nc1, nc2)));
  EXPECT_TRUE(noexcept(std::swap(nc1, nc2)));
  EXPECT_FALSE(noexcept(cxx14::swap(tc1, tc2)));
  EXPECT_FALSE(noexcept(std::swap(tc1, tc2)));
  EXPECT_FALSE(noexcept(cxx14::swap(tg1, tg2)));
  EXPECT_FALSE(noexcept(std::swap(tg1, tg2)));
  EXPECT_FALSE(noexcept(cxx14::swap(nt1, nt2)));
  EXPECT_TRUE(noexcept(std::swap(nt1, nt2)));

  EXPECT_FALSE(noexcept(cxx14::swap(ia1, ia2)));
  EXPECT_TRUE(noexcept(std::swap(ia1, ia2)));
  EXPECT_FALSE(noexcept(cxx14::swap(na1, na2)));
  EXPECT_TRUE(noexcept(std::swap(na1, na2)));
  EXPECT_FALSE(noexcept(cxx14::swap(ta1, ta2)));
  EXPECT_FALSE(noexcept(std::swap(ta1, ta2)));
}

TEST(MoveCxx14Noexcept, ExchangeNoNoexceptPerCxx14)
{
  int i = 1, j = 2;
  NothrowCopy nc1(1), nc2(2);
  Tagged tg1(1), tg2(2);
  NothrowTagged nt1(1), nt2(2);

  EXPECT_FALSE(noexcept(cxx14::exchange(i, j)));
  EXPECT_FALSE(noexcept(cxx14::exchange(nc1, nc2)));
  EXPECT_FALSE(noexcept(cxx14::exchange(tg1, tg2)));
  EXPECT_FALSE(noexcept(cxx14::exchange(nt1, nt2)));
  EXPECT_FALSE(noexcept(cxx14::exchange(tg1, cxx14::tag<Tagged>(tg2))));
  EXPECT_FALSE(
      noexcept(cxx14::exchange(nt1, cxx14::tag<NothrowTagged>(nt2))));
}

TEST(MoveCxx14Noexcept, ThrowingOperationsPropagate)
{
  ThrowingCopy a(1), b(2);
  ThrowingCopy arr1[2], arr2[2];
  ThrowTag t1(1), t2(2);

  EXPECT_THROW(cxx14::swap(a, b), boom);
  EXPECT_THROW(cxx14::swap(arr1, arr2), boom);
  EXPECT_THROW(cxx14::swap(t1, t2), boom);

  EXPECT_THROW(cxx14::exchange(a, b), boom);
  EXPECT_THROW(cxx14::exchange(t1, cxx14::tag<ThrowTag>(t2)), boom);
}

TEST(MoveCxx14Noexcept, TagCarrierConstructorsNoexcept)
{
  Tagged tagged(1);
  TagBase base;
  TagDerived derived;
  CarrierLike carrier(3), carrier2(4);

  EXPECT_TRUE(noexcept(cxx14::tag<Tagged>(tagged)));
  EXPECT_TRUE(noexcept(cxx14::tag<TagBase>(base)));
  EXPECT_TRUE(noexcept(cxx14::tag<TagBase>(derived)));
  EXPECT_TRUE(noexcept(cxx14::tag<TagBase>(cxx14::tag<TagDerived>(derived))));
  EXPECT_TRUE(noexcept(cxx14::tag<Tagged>(cxx14::move(tagged))));

  EXPECT_FALSE((std::is_default_constructible<cxx14::tag<void>>::value));

  EXPECT_TRUE(noexcept(cxx14::move(carrier)));
  EXPECT_TRUE(noexcept(CarrierLike(cxx14::move(carrier))));
  EXPECT_TRUE(noexcept(carrier = cxx14::move(carrier2)));
  EXPECT_TRUE(
      (std::is_nothrow_constructible<CarrierLike, cxx14::tag<CarrierLike>>::value));
  EXPECT_TRUE(
      (std::is_nothrow_assignable<CarrierLike&, cxx14::tag<CarrierLike>>::value));

  EXPECT_TRUE((std::is_nothrow_constructible<cxx14::tag<Tagged>, Tagged&>::value));
  EXPECT_TRUE((std::is_constructible<cxx14::tag<Tagged>, Tagged&>::value));
  EXPECT_FALSE((std::is_convertible<Tagged&, cxx14::tag<Tagged>>::value));
  EXPECT_TRUE(
      (std::is_nothrow_constructible<cxx14::tag<TagBase>, cxx14::tag<TagDerived>>::value));

  EXPECT_FALSE((std::is_nothrow_move_constructible<CarrierLike>::value));
}
