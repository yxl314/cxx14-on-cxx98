// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{
  template <typename T>
  struct FancyPtr
  {
    typedef T element_type;
    typedef short difference_type;
    T *raw;
    FancyPtr() : raw(0) { }
    explicit FancyPtr(T *p) : raw(p) { }
    template <typename U> struct rebind { typedef FancyPtr<U> other; };
    static FancyPtr pointer_to(T &value) { return FancyPtr(cxx14::addressof(value)); }
  };

  template <typename T>
  struct FancyPtrNoDifference
  {
    typedef T element_type;
    T *raw;
    FancyPtrNoDifference() : raw(0) { }
    template <typename U> struct rebind { typedef FancyPtrNoDifference<U> other; };
  };

  template <typename T>
  struct TemplatePointer
  {
    T *raw;
    TemplatePointer() : raw(0) { }
  };

  struct AddressHijacker
  {
    int value;
    AddressHijacker() : value(0) { }
    AddressHijacker *operator&() { return 0; }
  };

  int pointer_kind(int *) { return 1; }
  int pointer_kind(const int *) { return 2; }
}

TEST(MemoryPointerTraits, FancyPointerMembers)
{
  typedef cxx14::pointer_traits<FancyPtr<int> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::pointer, FancyPtr<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Traits::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, short>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::rebind<long>::other,
                              FancyPtr<long> >::value));

  int value = 5;
  FancyPtr<int> p = Traits::pointer_to(value);
  EXPECT_EQ(&value, p.raw);
}

TEST(MemoryPointerTraits, DifferenceTypeFallbackIsPtrdiff)
{
  typedef cxx14::pointer_traits<FancyPtrNoDifference<int> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::pointer,
                              FancyPtrNoDifference<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Traits::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::rebind<long>::other,
                              FancyPtrNoDifference<long> >::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<FancyPtr<int> >::difference_type,
               short>::value));
}

TEST(MemoryPointerTraits, PointerToBypassesOverloadedAddressOperator)
{
  AddressHijacker storage[2];
  EXPECT_EQ(static_cast<AddressHijacker *>(0), &storage[0]);

  AddressHijacker *p = cxx14::pointer_traits<AddressHijacker *>::pointer_to(
    storage[1]);
  EXPECT_EQ(static_cast<AddressHijacker *>(storage + 1), p);
  p->value = 9;
  EXPECT_EQ(9, storage[1].value);

  FancyPtr<AddressHijacker> fp =
    cxx14::pointer_traits<FancyPtr<AddressHijacker> >::pointer_to(storage[0]);
  EXPECT_EQ(static_cast<AddressHijacker *>(storage + 0), fp.raw);
}

TEST(MemoryPointerTraits, BuiltinPointerSpecialization)
{
  typedef cxx14::pointer_traits<int *> Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::pointer, int *>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::rebind<long>::other, long *>::value));

  int value = 3;
  int *p = Traits::pointer_to(value);
  EXPECT_EQ(&value, p);
  *p = 7;
  EXPECT_EQ(7, value);
}

TEST(MemoryPointerTraits, CVQualifiedPointers)
{
  typedef cxx14::pointer_traits<const int *> ConstTraits;
  EXPECT_TRUE((cxx14::is_same<ConstTraits::pointer, const int *>::value));
  EXPECT_TRUE((cxx14::is_same<ConstTraits::element_type, const int>::value));
  EXPECT_TRUE((cxx14::is_same<ConstTraits::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<ConstTraits::rebind<long>::other, long *>::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<volatile int *>::element_type,
               volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<const volatile int *>::element_type,
               const volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<const volatile int *>::rebind<long>::other,
               long *>::value));

  const int const_value = 11;
  const int *cp = ConstTraits::pointer_to(const_value);
  EXPECT_EQ(&const_value, cp);
  EXPECT_EQ(2, pointer_kind(ConstTraits::pointer_to(const_value)));
  int mutable_value = 12;
  EXPECT_EQ(1, pointer_kind(
                 cxx14::pointer_traits<int *>::pointer_to(mutable_value)));
}

TEST(MemoryPointerTraits, TemplatePointerElementTypeBoundary)
{
  typedef cxx14::pointer_traits<TemplatePointer<int> > IntTraits;
  EXPECT_TRUE((cxx14::is_same<IntTraits::pointer, TemplatePointer<int> >::value));
  EXPECT_FALSE((cxx14::is_same<IntTraits::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<IntTraits::difference_type,
                              std::ptrdiff_t>::value));

  typedef cxx14::pointer_traits<TemplatePointer<double> > DoubleTraits;
  EXPECT_FALSE((cxx14::is_same<DoubleTraits::element_type, double>::value));
  EXPECT_TRUE((cxx14::is_same<DoubleTraits::difference_type,
                              std::ptrdiff_t>::value));
}

TEST(MemoryPointerTraits, PtrRebindAlias)
{
  EXPECT_TRUE((cxx14::is_same<cxx14::__ptr_rebind<int *, long>::type,
                              long *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::__ptr_rebind<const int *, long>::type,
                              long *>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::__ptr_rebind<FancyPtr<int>, long>::type,
                              FancyPtr<long> >::value));

  EXPECT_TRUE((cxx14::is_same<
               cxx14::__ptr_rebind<FancyPtr<int>, long>::type,
               cxx14::pointer_traits<FancyPtr<int> >::rebind<long>::other>::value));
}
