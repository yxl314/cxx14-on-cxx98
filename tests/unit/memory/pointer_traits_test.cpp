// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：pointer_traits 与 __ptr_rebind（契约 docs/test-contract/memory.md）。
//
// 输入只有契约文档的 A/B 契约行与公开聚合头 <cxx14/memory/memory.hpp>；每个 TEST
// 上方用 `// CONTRACT` 标记（一行一个行号）标明它锁定的契约行。纯 C++98、只用 gtest
// 断言、无平台/编译器/标准分支。
//
// 覆盖行：#26 #27 #28 #29。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

namespace
{
  // 全成员花式指针：element_type / difference_type / rebind<U>::other / pointer_to。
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

  // 缺 difference_type 成员的花式指针：difference_type 回退 ptrdiff_t。
  template <typename T>
  struct FancyPtrNoDifference
  {
    typedef T element_type;
    T *raw;
    FancyPtrNoDifference() : raw(0) { }
    template <typename U> struct rebind { typedef FancyPtrNoDifference<U> other; };
  };

  // 无 element_type 成员的类模板指针（C++98 边界 K3）：用于第 28 行。
  template <typename T>
  struct TemplatePointer
  {
    T *raw;
    TemplatePointer() : raw(0) { }
  };

  // 重载一元 operator& 的类型：pointer_to 必须返回真实地址。
  struct AddressHijacker
  {
    int value;
    AddressHijacker() : value(0) { }
    AddressHijacker *operator&() { return 0; }
  };

  // 通过重载决议观察 addressof/pointer_to 结果的精确 cv 类型：
  // 返回 1 = 非 const 指针重载，返回 2 = const 指针重载。
  int pointer_kind(int *) { return 1; }
  int pointer_kind(const int *) { return 2; }
}

// CONTRACT: memory:26
TEST(MemoryPointerTraits, FancyPointerMembers)
{
  typedef cxx14::pointer_traits<FancyPtr<int> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::pointer, FancyPtr<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Traits::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, short>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::rebind<long>::other,
                              FancyPtr<long> >::value));

  // pointer_to 调用 P::pointer_to（返回成员指针，不改写）。
  int value = 5;
  FancyPtr<int> p = Traits::pointer_to(value);
  EXPECT_EQ(&value, p.raw);
}

// CONTRACT: memory:26
TEST(MemoryPointerTraits, DifferenceTypeFallbackIsPtrdiff)
{
  // 主模板：difference_type 成员缺失 → 回退 ptrdiff_t。
  typedef cxx14::pointer_traits<FancyPtrNoDifference<int> > Traits;
  EXPECT_TRUE((cxx14::is_same<Traits::pointer,
                              FancyPtrNoDifference<int> >::value));
  EXPECT_TRUE((cxx14::is_same<Traits::element_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::difference_type, std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<Traits::rebind<long>::other,
                              FancyPtrNoDifference<long> >::value));

  // 有 difference_type 成员时用成员（short），不回退。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<FancyPtr<int> >::difference_type,
               short>::value));
}

// CONTRACT: memory:26
// CONTRACT: memory:27
TEST(MemoryPointerTraits, PointerToBypassesOverloadedAddressOperator)
{
  AddressHijacker storage[2];
  // 前置事实：该类型的 operator& 确实被重载（返回空指针）。
  EXPECT_EQ(static_cast<AddressHijacker *>(0), &storage[0]);

  // pointer_traits<T*>::pointer_to 必须用 addressof 绕过重载，返回真实地址。
  AddressHijacker *p = cxx14::pointer_traits<AddressHijacker *>::pointer_to(
    storage[1]);
  EXPECT_EQ(static_cast<AddressHijacker *>(storage + 1), p);
  p->value = 9;
  EXPECT_EQ(9, storage[1].value);

  // 主模板的花式指针 pointer_to 也不经 operator&（P::pointer_to 语义由 P 决定）。
  FancyPtr<AddressHijacker> fp =
    cxx14::pointer_traits<FancyPtr<AddressHijacker> >::pointer_to(storage[0]);
  EXPECT_EQ(static_cast<AddressHijacker *>(storage + 0), fp.raw);
}

// CONTRACT: memory:27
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

// CONTRACT: memory:27
TEST(MemoryPointerTraits, CVQualifiedPointers)
{
  // const T*：element_type 保留 const，rebind 剥 cv。
  typedef cxx14::pointer_traits<const int *> ConstTraits;
  EXPECT_TRUE((cxx14::is_same<ConstTraits::pointer, const int *>::value));
  EXPECT_TRUE((cxx14::is_same<ConstTraits::element_type, const int>::value));
  EXPECT_TRUE((cxx14::is_same<ConstTraits::difference_type,
                              std::ptrdiff_t>::value));
  EXPECT_TRUE((cxx14::is_same<ConstTraits::rebind<long>::other, long *>::value));

  // volatile T* / const volatile T* 同样支持。
  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<volatile int *>::element_type,
               volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<const volatile int *>::element_type,
               const volatile int>::value));
  EXPECT_TRUE((cxx14::is_same<
               cxx14::pointer_traits<const volatile int *>::rebind<long>::other,
               long *>::value));

  // pointer_to 保持 cv：const 对象必须返回 const T*。
  const int const_value = 11;
  const int *cp = ConstTraits::pointer_to(const_value);
  EXPECT_EQ(&const_value, cp);
  EXPECT_EQ(2, pointer_kind(ConstTraits::pointer_to(const_value)));
  int mutable_value = 12;
  EXPECT_EQ(1, pointer_kind(
                 cxx14::pointer_traits<int *>::pointer_to(mutable_value)));
}

// CONTRACT: memory:28
TEST(MemoryPointerTraits, TemplatePointerElementTypeBoundary)
{
  // 无 element_type 成员的类模板指针：C++98 无法对任意 Template<T, Args...>
  // 偏特化，element_type 为内部占位类型，不是首模板实参 T（已知差异 K3）。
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

// CONTRACT: memory:29
TEST(MemoryPointerTraits, PtrRebindAlias)
{
  // __ptr_rebind<P,T>::type == pointer_traits<P>::rebind<T>::other。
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
