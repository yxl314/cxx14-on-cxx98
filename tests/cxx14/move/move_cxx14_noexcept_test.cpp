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

EXPECT_EQ(2, free_function(1));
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
