// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <exception>
#include <memory>
#include <type_traits>
#include <utility>

#include <gtest/gtest.h>

namespace
{

template<typename T>
struct DefaultDeleteCxx14Traits
{
  typedef cxx14::default_delete<T> deleter_type;
  typedef std::default_delete<T> oracle_type;

  static_assert(std::is_trivial<deleter_type>::value,
                "default_delete 默认构造为 = default 时必须 trivial");
  static_assert(std::is_trivially_default_constructible<deleter_type>::value,
                "default_delete 必须可平凡默认构造");
  static_assert(std::is_trivially_copyable<deleter_type>::value,
                "default_delete 必须可平凡复制");
  static_assert(std::is_trivially_copy_constructible<deleter_type>::value,
                "default_delete 必须可平凡复制构造");
  static_assert(std::is_trivially_move_constructible<deleter_type>::value,
                "default_delete 必须可平凡移动构造");
  static_assert(std::is_trivially_destructible<deleter_type>::value,
                "default_delete 必须可平凡析构");
  static_assert(std::is_pod<deleter_type>::value,
                "default_delete 必须为 POD");
  static_assert(std::is_standard_layout<deleter_type>::value,
                "default_delete 必须为 standard-layout");
  static_assert(std::is_literal_type<deleter_type>::value,
                "default_delete 必须为 literal type（constexpr 默认构造）");
  static_assert(std::is_empty<deleter_type>::value,
                "default_delete 必须为空类");
  static_assert(std::is_nothrow_default_constructible<deleter_type>::value,
                "default_delete 默认构造必须 noexcept");
  static_assert(noexcept(deleter_type()),
                "default_delete 默认构造表达式必须 noexcept");
  static_assert(sizeof(deleter_type) == 1,
                "空类 default_delete 的 sizeof 必须为 1");
  static_assert(alignof(deleter_type) == 1,
                "空类 default_delete 的 alignof 必须为 1");

  static_assert(std::is_trivial<deleter_type>::value
                  == std::is_trivial<oracle_type>::value,
                "is_trivial 与宿主 std::default_delete 一致");
  static_assert(std::is_pod<deleter_type>::value
                  == std::is_pod<oracle_type>::value,
                "is_pod 与宿主 std::default_delete 一致");
  static_assert(std::is_literal_type<deleter_type>::value
                  == std::is_literal_type<oracle_type>::value,
                "is_literal_type 与宿主 std::default_delete 一致");
  static_assert(std::is_empty<deleter_type>::value
                  == std::is_empty<oracle_type>::value,
                "is_empty 与宿主 std::default_delete 一致");
  static_assert(std::is_nothrow_default_constructible<deleter_type>::value
                  == std::is_nothrow_default_constructible<oracle_type>::value,
                "nothrow 默认构造与宿主 std::default_delete 一致");
};

struct dc_base
{
  static int live;
  dc_base() { ++live; }
  virtual ~dc_base() { --live; }
};

int dc_base::live = 0;

struct dc_derived : dc_base
{
  static int live;
  dc_derived() { ++live; }
  ~dc_derived() { --live; }
};

int dc_derived::live = 0;

struct arr_elem
{
  static int live;
  int value;
  arr_elem() : value(0) { ++live; }
  ~arr_elem() { --live; }
};

int arr_elem::live = 0;

struct esft_probe : cxx14::enable_shared_from_this<esft_probe>
{ };

TEST(SmartPtrCxx14AttrTraits,
     DefaultDeleteDefaultCtorIsTrivialLiteralAndNoexcept)
{
  EXPECT_EQ(1u, sizeof(DefaultDeleteCxx14Traits<int>));
  EXPECT_EQ(1u, sizeof(DefaultDeleteCxx14Traits<const int>));
  EXPECT_EQ(1u, sizeof(DefaultDeleteCxx14Traits<int[]>));
  EXPECT_EQ(1u, sizeof(DefaultDeleteCxx14Traits<const int[]>));

  constexpr cxx14::default_delete<int> kd{};
  constexpr cxx14::default_delete<const int> kdc{};
  constexpr cxx14::default_delete<int[]> kda{};
  constexpr cxx14::default_delete<const int[]> kdac{};
  (void)kd;
  (void)kdc;
  (void)kda;
  (void)kdac;

  cxx14::default_delete<int> d;
  int* one = new int(7);
  d(one);

  cxx14::default_delete<int[]> da;
  int* many = new int[3];
  da(many);

  EXPECT_EQ(1, 1);
}

TEST(SmartPtrCxx14AttrTraits, DefaultDeleteConversionConstraintsGcc64)
{
  static_assert(
      std::is_convertible<cxx14::default_delete<dc_derived>,
                          cxx14::default_delete<dc_base> >::value,
      "derived* → base* 可转换：default_delete<derived> 可转 base");
  static_assert(
      !std::is_convertible<cxx14::default_delete<dc_base>,
                           cxx14::default_delete<dc_derived> >::value,
      "base* → derived* 不可转换：反向必须被约束剔除");
  static_assert(
      std::is_convertible<cxx14::default_delete<int>,
                          cxx14::default_delete<const int> >::value,
      "int* → const int* 可转换：加 const 限定允许");
  static_assert(
      !std::is_convertible<cxx14::default_delete<const int>,
                           cxx14::default_delete<int> >::value,
      "const int* → int* 不可转换：去 const 必须被约束剔除");
  static_assert(
      !std::is_convertible<cxx14::default_delete<double>,
                           cxx14::default_delete<int> >::value,
      "不相关指针类型：转换必须被约束剔除");
  static_assert(
      !std::is_constructible<cxx14::default_delete<int>,
                             const cxx14::default_delete<const int>&>::value,
      "is_constructible 口径与 is_convertible 一致（去 const 拒绝）");
  static_assert(
      std::is_constructible<cxx14::default_delete<const int>,
                            const cxx14::default_delete<int>&>::value,
      "is_constructible 口径与 is_convertible 一致（加 const 允许）");

  static_assert(
      std::is_convertible<cxx14::default_delete<arr_elem[]>,
                          cxx14::default_delete<const arr_elem[]> >::value,
      "元素加 const：default_delete<T[]> 可转 default_delete<const T[]>");
  static_assert(
      !std::is_convertible<cxx14::default_delete<const arr_elem[]>,
                           cxx14::default_delete<arr_elem[]> >::value,
      "元素去 const：数组删除器转换必须被约束剔除");
  static_assert(
      std::is_convertible<cxx14::default_delete<int[]>,
                          cxx14::default_delete<const int[]> >::value,
      "内置元素加 const：default_delete<int[]> 可转 default_delete<const int[]>");
  static_assert(
      !std::is_convertible<cxx14::default_delete<const int[]>,
                           cxx14::default_delete<int[]> >::value,
      "内置元素去 const：数组删除器转换必须被约束剔除");
  static_assert(
      !std::is_convertible<cxx14::default_delete<dc_derived[]>,
                           cxx14::default_delete<dc_base[]> >::value,
      "数组不协变：derived[] 删除器不能转 base[] 删除器");
  static_assert(
      !std::is_convertible<cxx14::default_delete<dc_base[]>,
                           cxx14::default_delete<dc_derived[]> >::value,
      "数组不协变：base[] 删除器不能转 derived[] 删除器");
  static_assert(
      !std::is_convertible<cxx14::default_delete<int[]>,
                           cxx14::default_delete<int> >::value,
      "数组特化与单对象特化互不转换（数组→单对象）");
  static_assert(
      !std::is_convertible<cxx14::default_delete<int>,
                           cxx14::default_delete<int[]> >::value,
      "数组特化与单对象特化互不转换（单对象→数组）");

  dc_base::live = 0;
  dc_derived::live = 0;
  {
    cxx14::default_delete<dc_derived> derived_deleter;
    cxx14::default_delete<dc_base> base_deleter(derived_deleter);
    cxx14::unique_ptr<dc_base, cxx14::default_delete<dc_base> > p(
        new dc_derived(), base_deleter);
    EXPECT_EQ(1, dc_derived::live);
    EXPECT_EQ(1, dc_base::live);
  }
  EXPECT_EQ(0, dc_derived::live);
  EXPECT_EQ(0, dc_base::live);

  {
    cxx14::default_delete<int> di;
    cxx14::default_delete<const int> dci(di);
    dci(new int(9));
  }

  arr_elem::live = 0;
  {
    arr_elem* raw = new arr_elem[3];
    EXPECT_EQ(3, arr_elem::live);
    cxx14::default_delete<arr_elem[]> deleter;
    cxx14::default_delete<const arr_elem[]> const_deleter(deleter);
    const_deleter(raw);
    EXPECT_EQ(0, arr_elem::live);
  }
}

TEST(SmartPtrCxx14AttrTraits, UniquePtrArrayConversionConstraintsGcc64)
{
  typedef cxx14::unique_ptr<arr_elem[]> arr_up;
  typedef cxx14::unique_ptr<const arr_elem[]> const_arr_up;
  typedef cxx14::unique_ptr<dc_derived[]> derived_arr_up;
  typedef cxx14::unique_ptr<dc_base[]> base_arr_up;

  static_assert(
      !cxx14::is_constructible<base_arr_up,
                               const cxx14::tag<derived_arr_up>&>::value,
      "derived[] → base[] 的转换移动必须被数组协变约束剔除");
  static_assert(
      !cxx14::is_constructible<derived_arr_up,
                               const cxx14::tag<base_arr_up>&>::value,
      "base[] → derived[] 的转换移动必须被约束剔除");
  static_assert(
      cxx14::is_constructible<const_arr_up,
                              const cxx14::tag<arr_up>&>::value,
      "arr_elem[] → const arr_elem[] 转换移动必须允许");
  static_assert(
      cxx14::is_constructible<arr_up, const cxx14::tag<arr_up>&>::value,
      "同型数组移动构造必须允许");
  static_assert(
      !cxx14::is_constructible<base_arr_up, dc_derived*>::value,
      "base[] 不能接管 derived*（数组 delete[] 经基类不安全）");
  static_assert(
      cxx14::is_constructible<base_arr_up, dc_base*>::value,
      "base[] 可接管 base*");
  static_assert(
      cxx14::is_constructible<const_arr_up, arr_elem*>::value,
      "const T[] 可接管 T*（加 const 限定）");

  arr_elem::live = 0;
  {
    arr_up src(new arr_elem[2]);
    src[0].value = 5;
    arr_elem* const raw = src.get();
    const_arr_up dst(cxx14::move(src));
    EXPECT_EQ(static_cast<arr_elem*>(0), src.get());
    EXPECT_EQ(raw, dst.get());
    EXPECT_EQ(5, dst[0].value);
    EXPECT_EQ(2, arr_elem::live);
  }
  EXPECT_EQ(0, arr_elem::live);
}

TEST(SmartPtrCxx14AttrTraits, PublicClassesNonFinalAndGcc64Attributes)
{
  static_assert(!std::is_final<cxx14::bad_weak_ptr>::value,
                "bad_weak_ptr 非 final");
  static_assert(!std::is_final<cxx14::shared_ptr<int> >::value,
                "shared_ptr 非 final");
  static_assert(!std::is_final<cxx14::weak_ptr<int> >::value,
                "weak_ptr 非 final");
  static_assert(!std::is_final<cxx14::unique_ptr<int> >::value,
                "unique_ptr 非 final");
  static_assert(!std::is_final<cxx14::unique_ptr<int[]> >::value,
                "unique_ptr<T[]> 非 final");
  static_assert(!std::is_final<cxx14::enable_shared_from_this<esft_probe> >::value,
                "enable_shared_from_this 非 final");
  static_assert(!std::is_final<cxx14::default_delete<int> >::value,
                "default_delete 非 final");
  static_assert(!std::is_final<cxx14::default_delete<int[]> >::value,
                "default_delete<T[]> 非 final");
  static_assert(!std::is_final<cxx14::less<cxx14::shared_ptr<int> > >::value,
                "less<shared_ptr> 非 final");
  static_assert(!std::is_final<cxx14::owner_less<cxx14::shared_ptr<int> > >::value,
                "owner_less<shared_ptr> 非 final");
  static_assert(!std::is_final<cxx14::owner_less<cxx14::weak_ptr<int> > >::value,
                "owner_less<weak_ptr> 非 final");
  static_assert(!std::is_final<cxx14::hash<cxx14::shared_ptr<int> > >::value,
                "hash<shared_ptr> 非 final");
  static_assert(!std::is_final<cxx14::hash<cxx14::unique_ptr<int> > >::value,
                "hash<unique_ptr> 非 final");

  static_assert(std::is_polymorphic<cxx14::bad_weak_ptr>::value,
                "bad_weak_ptr 必须多态（std::exception 派生）");
  static_assert(std::has_virtual_destructor<cxx14::bad_weak_ptr>::value,
                "bad_weak_ptr 必须有虚析构（std::exception 派生）");
  static_assert(std::is_base_of<std::exception, cxx14::bad_weak_ptr>::value,
                "bad_weak_ptr 必须派生自 std::exception");
  static_assert(!std::is_polymorphic<cxx14::shared_ptr<int> >::value,
                "shared_ptr 非多态（无隐藏虚函数）");
  static_assert(!std::is_polymorphic<cxx14::weak_ptr<int> >::value,
                "weak_ptr 非多态");
  static_assert(!std::is_polymorphic<cxx14::unique_ptr<int> >::value,
                "unique_ptr 非多态");
  static_assert(!std::is_polymorphic<cxx14::unique_ptr<int[]> >::value,
                "unique_ptr<T[]> 非多态");
  static_assert(!std::is_polymorphic<cxx14::enable_shared_from_this<esft_probe> >::value,
                "enable_shared_from_this 非多态");
  static_assert(!std::is_polymorphic<cxx14::default_delete<int> >::value,
                "default_delete 非多态");
  static_assert(!std::is_polymorphic<cxx14::less<cxx14::shared_ptr<int> > >::value,
                "less<shared_ptr> 非多态");
  static_assert(!std::is_polymorphic<cxx14::owner_less<cxx14::shared_ptr<int> > >::value,
                "owner_less<shared_ptr> 非多态");
  static_assert(!std::is_polymorphic<cxx14::hash<cxx14::shared_ptr<int> > >::value,
                "hash<shared_ptr> 非多态");
  static_assert(!std::is_polymorphic<cxx14::hash<cxx14::unique_ptr<int> > >::value,
                "hash<unique_ptr> 非多态");
  static_assert(!std::has_virtual_destructor<cxx14::shared_ptr<int> >::value,
                "shared_ptr 无虚析构");
  static_assert(!std::has_virtual_destructor<cxx14::weak_ptr<int> >::value,
                "weak_ptr 无虚析构");
  static_assert(!std::has_virtual_destructor<cxx14::unique_ptr<int> >::value,
                "unique_ptr 无虚析构");
  static_assert(!std::has_virtual_destructor<cxx14::default_delete<int> >::value,
                "default_delete 无虚析构");

  static_assert(std::is_empty<cxx14::default_delete<int> >::value,
                "default_delete 为空类");
  static_assert(std::is_empty<cxx14::default_delete<int[]> >::value,
                "default_delete<T[]> 为空类");
  static_assert(std::is_empty<cxx14::less<cxx14::shared_ptr<int> > >::value,
                "less<shared_ptr> 为空类");
  static_assert(std::is_empty<cxx14::owner_less<cxx14::shared_ptr<int> > >::value,
                "owner_less<shared_ptr> 为空类");
  static_assert(std::is_empty<cxx14::owner_less<cxx14::weak_ptr<int> > >::value,
                "owner_less<weak_ptr> 为空类");
  static_assert(std::is_empty<cxx14::hash<cxx14::shared_ptr<int> > >::value,
                "hash<shared_ptr> 为空类");
  static_assert(std::is_empty<cxx14::hash<cxx14::unique_ptr<int> > >::value,
                "hash<unique_ptr> 为空类");

  bool caught = false;
  try
  {
    throw cxx14::bad_weak_ptr();
  }
  catch (const std::exception&)
  {
    caught = true;
  }
  EXPECT_TRUE(caught);
}

}
