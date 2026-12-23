// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// smart_ptr 1.1.9 声明 / 链接 / ODR、标准属性与默认实参用例。
//
// 覆盖（契约 §1 L 组 #L1–#L6）：
// - L1：公开 inline/模板函数与公开成员函数跨 TU 同一实体（地址表逐项比较）；
// - L2：P0-1 `hash<unique_ptr>` 的 C++14 Hash 嵌套 typedef（argument_type/
//   result_type）与哈希值，同 `hash<shared_ptr>`/`hash<int*>` 对齐；
// - L3：P0-2 `shared_ptr::owner_before` 继承 `__shared_ptr` 基类的
//   `__shared_ptr`/`__weak_ptr` 两重载（修复前被自有转发器遮蔽）；
// - L4：P0-3 `unique_ptr` → `shared_ptr`/`__shared_ptr` 接管构造约束
//   （LWG 2399；GCC 6.4 shared_ptr.h:261-264 / shared_ptr_base.h:957-966），
//   含自定义 `pointer` 删除器与数组扩展边界；
// - L5：默认实参/模板默认实参跨 TU（make_shared/make_unique 0 元/1 元/数组、
//   `unique_ptr<T>` 默认 `_Dp=default_delete<T>`、`shared_ptr<T>` 默认锁策略、
//   `unique_ptr::reset(pointer = pointer())`）；
// - L6：using 声明、无隐藏友元依赖与跨 TU 调用（`cxx14::memory::make_unique`、
//   非成员比较运算符模板、`swap` 的 using 声明）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 对 cxx14 目录源文件级强制）；
// 只经公开聚合头 <cxx14/smart_ptr/smart_ptr.hpp> 与既有公开头内部类型
// （`__shared_ptr`/`__weak_ptr`，见 §1 B 组）书写。
//
// 第二翻译单元 smart_ptr_cxx14_linkage_test_tu2.cpp 与本文件链接为同一测试
// 可执行文件（tests/CMakeLists.txt 按 <stem>_test_*.cpp 自动收拢，不改 CMake）。

#include "smart_ptr_cxx14_linkage_shared.hpp"

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>

namespace
{

// ---- 辅助类型 ----

struct link_base
{
  virtual ~link_base() { }
};

struct link_derived : link_base
{
};

// 删除器 pointer 类型 = long*：锁定约束按 `unique_ptr<Y,D>::pointer` 判断
// （GCC 6.4 `_Convertible<typename unique_ptr<_Tp1,_Del>::pointer, _Tp*>`），
// 而非按 `Y*` 判断（`int*` 会错误地放行 long* → int* 不存在的转换）。
struct long_pointer_deleter
{
  typedef long* pointer;
  void operator()(long* __p) const { delete __p; }
};

// 删除器 pointer 类型 = void*：void* → int* 不可转换（GCC 6.4 同）。
struct void_pointer_deleter
{
  typedef void* pointer;
  void operator()(void* __p) const { ::operator delete(__p); }
};

// ---- 静态断言：P0-1 hash<unique_ptr> 的 C++14 Hash 契约 ----
// C++14 [unord.hash] 要求 Hash 特化暴露 argument_type / result_type；
// GCC 6.4 unique_ptr.h:760-761 以 `__hash_base<size_t, unique_ptr<_Tp,_Dp>>`
// 提供；修复前我方未继承（仅注释称「不依赖基类成员 typedef」），二者均缺失。

static_assert(
    cxx14::is_same<cxx14::hash<cxx14::unique_ptr<int> >::argument_type,
                   cxx14::unique_ptr<int> >::value,
    "P0-1: hash<unique_ptr<int>>::argument_type 必须为 unique_ptr<int>");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::unique_ptr<int> >::result_type,
                   std::size_t>::value,
    "P0-1: hash<unique_ptr<int>>::result_type 必须为 size_t");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::unique_ptr<int[]> >::argument_type,
                   cxx14::unique_ptr<int[]> >::value,
    "P0-1: hash<unique_ptr<int[]>>::argument_type 必须为 unique_ptr<int[]>");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::unique_ptr<int[]> >::result_type,
                   std::size_t>::value,
    "P0-1: hash<unique_ptr<int[]>>::result_type 必须为 size_t");
static_assert(
    cxx14::is_same<
        cxx14::hash<cxx14::unique_ptr<int,
                                    cxx14::default_delete<int> > >::argument_type,
        cxx14::unique_ptr<int> >::value,
    "P0-1: 显式默认删除器的 hash<unique_ptr> 与默认形式同特化");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::shared_ptr<int> >::argument_type,
                   cxx14::shared_ptr<int> >::value,
    "hash<shared_ptr<int>>::argument_type 与 C++14 Hash 契约一致（对照）");
static_assert(
    cxx14::is_same<cxx14::hash<cxx14::shared_ptr<int> >::result_type,
                   std::size_t>::value,
    "hash<shared_ptr<int>>::result_type 为 size_t（对照）");

// ---- 静态断言：P0-2 shared_ptr::owner_before 继承基类重载 ----
// 修复前 shared_ptr 自有转发器（const shared_ptr& / const weak_ptr&）遮蔽基类
// __shared_ptr 的两个重载（const __shared_ptr& / const __weak_ptr&）；修复后
// 取址解析到基类成员模板，可 static_cast 为基类成员指针类型。

typedef bool (cxx14::__shared_ptr<int>::*owner_before_shared_base_t)(
    const cxx14::__shared_ptr<int>&) const;
typedef bool (cxx14::__shared_ptr<int>::*owner_before_weak_base_t)(
    const cxx14::__weak_ptr<int>&) const;
typedef bool (cxx14::shared_ptr<int>::*owner_before_own_forwarder_t)(
    const cxx14::shared_ptr<int>&) const;

static_assert(
    cxx14::is_same<
        decltype(static_cast<owner_before_shared_base_t>(
            &cxx14::shared_ptr<int>::owner_before<int>)),
        owner_before_shared_base_t>::value,
    "P0-2: shared_ptr::owner_before 的 __shared_ptr 参数重载由基类提供");
static_assert(
    cxx14::is_same<
        decltype(static_cast<owner_before_weak_base_t>(
            &cxx14::shared_ptr<int>::owner_before<int>)),
        owner_before_weak_base_t>::value,
    "P0-2: shared_ptr::owner_before 的 __weak_ptr 参数重载由基类提供");
static_assert(
    !cxx14::is_convertible<
        decltype(static_cast<owner_before_shared_base_t>(
            &cxx14::shared_ptr<int>::owner_before<int>)),
        owner_before_own_forwarder_t>::value,
    "P0-2: 基类 owner_before 不是 shared_ptr 自有转发器类型");

// ---- 静态断言：P0-3 unique_ptr 接管构造约束（LWG 2399） ----
// GCC 6.4 shared_ptr.h:261-264 / shared_ptr_base.h:957-966 以
// `_Convertible<typename unique_ptr<_Tp1,_Del>::pointer, _Tp*>` 约束构造；
// 我方以 element_type* 保留 shared_ptr<T[]> 接受 unique_ptr<T[]> 的既有扩展。

static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<double> > >::value,
    "P0-3: shared_ptr<int> 不得从 unique_ptr<double> 构造（double* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<const int> > >::value,
    "P0-3: shared_ptr<int> 不得从 unique_ptr<const int> 构造（const int* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<int, long_pointer_deleter> > >::value,
    "P0-3: 约束按 unique_ptr<Y,D>::pointer 判断（long* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<int, void_pointer_deleter> > >::value,
    "P0-3: 约束按 unique_ptr<Y,D>::pointer 判断（void* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<link_derived>,
        cxx14::tag<cxx14::unique_ptr<link_base> > >::value,
    "P0-3: 基类 unique_ptr 不得构造派生 shared_ptr（基类* 不可转派生*）");
static_assert(
    !cxx14::is_convertible<cxx14::tag<cxx14::unique_ptr<double> >,
                            cxx14::shared_ptr<int> >::value,
    "P0-3: 不匹配的 unique_ptr 不得隐式转换构造 shared_ptr");
static_assert(
    cxx14::is_constructible<
        cxx14::shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<int> > >::value,
    "shared_ptr<int> 仍可从 unique_ptr<int> 构造");
static_assert(
    cxx14::is_convertible<cxx14::tag<cxx14::unique_ptr<int> >,
                           cxx14::shared_ptr<int> >::value,
    "shared_ptr<int> 从 unique_ptr<int> 的隐式转换保持");
static_assert(
    cxx14::is_constructible<
        cxx14::shared_ptr<const int>,
        cxx14::tag<cxx14::unique_ptr<int> > >::value,
    "shared_ptr<const int> 可从 unique_ptr<int> 构造（int* → const int*）");
static_assert(
    cxx14::is_constructible<
        cxx14::shared_ptr<link_base>,
        cxx14::tag<cxx14::unique_ptr<link_derived> > >::value,
    "shared_ptr<Base> 可从 unique_ptr<Derived> 构造");
static_assert(
    cxx14::is_constructible<
        cxx14::shared_ptr<int[]>,
        cxx14::tag<cxx14::unique_ptr<int[]> > >::value,
    "P0-3 数组扩展（B 边界）：shared_ptr<T[]> 保留接受 unique_ptr<T[]>");
static_assert(
    !cxx14::is_constructible<
        cxx14::shared_ptr<int[]>,
        cxx14::tag<cxx14::unique_ptr<double[]> > >::value,
    "P0-3: 数组形态不匹配仍被拒绝（double* 不可转 int*）");
static_assert(
    !cxx14::is_constructible<
        cxx14::__shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<double> > >::value,
    "P0-3: __shared_ptr<int> 同等约束（double* 不可转 int*）");
static_assert(
    cxx14::is_constructible<
        cxx14::__shared_ptr<int>,
        cxx14::tag<cxx14::unique_ptr<int> > >::value,
    "__shared_ptr<int> 仍可从 unique_ptr<int> 构造");

// ---- 静态断言：L5 模板默认实参 ----

static_assert(
    cxx14::is_same<cxx14::unique_ptr<int>,
                   cxx14::unique_ptr<int, cxx14::default_delete<int> > >::value,
    "unique_ptr<T> 默认 _Dp = default_delete<T>");
static_assert(
    cxx14::is_same<
        cxx14::unique_ptr<int[]>,
        cxx14::unique_ptr<int[], cxx14::default_delete<int[]> > >::value,
    "unique_ptr<T[]> 默认 _Dp = default_delete<T[]>");
static_assert(
    cxx14::is_same<
        cxx14::__shared_ptr<int>,
        cxx14::__shared_ptr<int, cxx14::__default_lock_policy> >::value,
    "__shared_ptr<T> 默认 _Lp = __default_lock_policy");
static_assert(
    cxx14::is_base_of<cxx14::__shared_ptr<int>,
                       cxx14::shared_ptr<int> >::value,
    "shared_ptr<T> 继承 __shared_ptr<T, __default_lock_policy>（默认锁策略）");

// 主 TU 侧取地址表：与 tu2 的 tu2_addresses() 字段逐项比较。
} // namespace

namespace smart_ptr_linkage_test
{

AddressTable main_addresses()
{
  AddressTable __t = {
      &cxx14::make_shared<int>,
      &cxx14::make_shared<int, int>,
      &cxx14::make_unique<int>,
      &cxx14::make_unique<int, int>,
      &cxx14::make_unique<int[]>,
      &cxx14::static_pointer_cast<int, void>,
      &cxx14::const_pointer_cast<const int, int>,
      &cxx14::atomic_is_lock_free<int>,
      &cxx14::swap<int>,
      &cxx14::swap<int>,
      &cxx14::swap<int, cxx14::default_delete<int> >,
      &cxx14::operator==<int, int>,
      &cxx14::operator< <int, int>,
      &cxx14::operator==<int, cxx14::default_delete<int>, int,
                         cxx14::default_delete<int> >,
      &cxx14::operator< <int, cxx14::default_delete<int>, int,
                        cxx14::default_delete<int> >,
      static_cast<bool (cxx14::__shared_ptr<int>::*)(
          const cxx14::__shared_ptr<int>&) const>(
          &cxx14::shared_ptr<int>::owner_before<int>),
      static_cast<bool (cxx14::__shared_ptr<int>::*)(
          const cxx14::__weak_ptr<int>&) const>(
          &cxx14::shared_ptr<int>::owner_before<int>),
      &cxx14::hash<cxx14::shared_ptr<int> >::operator(),
      &cxx14::hash<cxx14::unique_ptr<int> >::operator(),
      &cxx14::less<cxx14::shared_ptr<int> >::operator(),
      &cxx14::shared_ptr<int>::get,
      &cxx14::shared_ptr<int>::use_count,
      &cxx14::unique_ptr<int>::get,
      &cxx14::unique_ptr<int>::release,
  };
  return __t;
}

} // namespace smart_ptr_linkage_test

// CONTRACT: smart_ptr:L1
TEST(SmartPtrCxx14Linkage, InlineTemplatesAndMembersShareOneAddressAcrossTUs)
{
  const smart_ptr_linkage_test::AddressTable __a =
      smart_ptr_linkage_test::main_addresses();
  const smart_ptr_linkage_test::AddressTable& __b =
      smart_ptr_linkage_test::tu2_addresses();

  // 工厂/转换/原子/swap/比较运算符模板：namespace 作用域 inline 函数模板，
  // 跨 TU 取同一特化必须得到同一函数地址（单一实体，无内部链接副本）。
  EXPECT_TRUE(__a.make_shared_int == __b.make_shared_int);
  EXPECT_TRUE(__a.make_shared_int_arg == __b.make_shared_int_arg);
  EXPECT_TRUE(__a.make_unique_int == __b.make_unique_int);
  EXPECT_TRUE(__a.make_unique_int_arg == __b.make_unique_int_arg);
  EXPECT_TRUE(__a.make_unique_array == __b.make_unique_array);
  EXPECT_TRUE(__a.static_pointer_cast_int == __b.static_pointer_cast_int);
  EXPECT_TRUE(__a.const_pointer_cast_const == __b.const_pointer_cast_const);
  EXPECT_TRUE(__a.atomic_is_lock_free_int == __b.atomic_is_lock_free_int);
  EXPECT_TRUE(__a.swap_shared_int == __b.swap_shared_int);
  EXPECT_TRUE(__a.swap_weak_int == __b.swap_weak_int);
  EXPECT_TRUE(__a.swap_unique_int == __b.swap_unique_int);
  EXPECT_TRUE(__a.eq_shared_int == __b.eq_shared_int);
  EXPECT_TRUE(__a.lt_shared_int == __b.lt_shared_int);
  EXPECT_TRUE(__a.eq_unique_int == __b.eq_unique_int);
  EXPECT_TRUE(__a.lt_unique_int == __b.lt_unique_int);
  // P0-2：owner_before 由基类 __shared_ptr 提供的两个成员模板重载。
  EXPECT_TRUE(__a.owner_before_shared_base == __b.owner_before_shared_base);
  EXPECT_TRUE(__a.owner_before_weak_base == __b.owner_before_weak_base);
  // 特化库设施的成员 operator()（hash/less）。
  EXPECT_TRUE(__a.hash_shared_int == __b.hash_shared_int);
  EXPECT_TRUE(__a.hash_unique_int == __b.hash_unique_int);
  EXPECT_TRUE(__a.less_shared_int == __b.less_shared_int);
  // 公开成员函数（模板类成员，取同一特化成员地址）。
  EXPECT_TRUE(__a.shared_get == __b.shared_get);
  EXPECT_TRUE(__a.shared_use_count == __b.shared_use_count);
  EXPECT_TRUE(__a.unique_get == __b.unique_get);
  EXPECT_TRUE(__a.unique_release == __b.unique_release);

  // 跨 TU 行为调用：同一 inline 模板实体在两边语义一致。
  cxx14::shared_ptr<int> __sp = smart_ptr_linkage_test::tu2_make_shared_int(7);
  EXPECT_EQ(*__sp, 7);
  EXPECT_EQ(__sp.use_count(), 1L);
  cxx14::unique_ptr<int> __u(cxx14::make_unique<int>(8));
  EXPECT_EQ(*__u, 8);
  EXPECT_EQ(cxx14::atomic_is_lock_free(&__sp),
            __a.atomic_is_lock_free_int(&__sp));
}

// CONTRACT: smart_ptr:L2
TEST(SmartPtrCxx14Linkage, HashUniquePtrExposesCxx14HashTypedefs)
{
  cxx14::hash<cxx14::unique_ptr<int> > __hu;
  cxx14::hash<cxx14::unique_ptr<int[]> > __hua;
  cxx14::hash<cxx14::shared_ptr<int> > __hs;
  cxx14::hash<int*> __hp;

  cxx14::unique_ptr<int> __u(new int(42));
  cxx14::unique_ptr<int> __v(new int(43));
  EXPECT_EQ(__hp(__u.get()), __hu(__u));
  EXPECT_EQ(__hp(__v.get()), __hu(__v));
  EXPECT_EQ(__hp(static_cast<int*>(0)), __hu(cxx14::unique_ptr<int>()));
  EXPECT_EQ(__hu(__u), __hu(__u));

  // 数组形态：hash 按存储指针 element_type* 计算（非 _Tp* 指向数组）。
  cxx14::unique_ptr<int[]> __au(new int[2]());
  EXPECT_EQ(__hp(__au.get()), __hua(__au));
  EXPECT_EQ(__hp(static_cast<int*>(0)), __hua(cxx14::unique_ptr<int[]>()));

  // 与 shared_ptr 哈希语义对齐：均按 get() 指针值计算。
  cxx14::shared_ptr<int> __sp(new int(44));
  EXPECT_EQ(__hp(__sp.get()), __hs(__sp));
}

// CONTRACT: smart_ptr:L3
TEST(SmartPtrCxx14Linkage, SharedPtrOwnerBeforeInheritsBaseOverloads)
{
  cxx14::shared_ptr<int> __a(new int(1));
  cxx14::shared_ptr<int> __b(new int(2));
  cxx14::weak_ptr<int> __wa(__a);
  cxx14::weak_ptr<int> __wb(__b);

  // 1) 标准实参（shared_ptr / weak_ptr）：保持原有可观察语义。
  EXPECT_FALSE(__a.owner_before(__a));
  EXPECT_FALSE(__a.owner_before(__wa));
  EXPECT_FALSE(__wa.owner_before(__a));
  EXPECT_FALSE(__wa.owner_before(__wa));
  EXPECT_EQ(__a.owner_before(__b), !__b.owner_before(__a));
  EXPECT_EQ(__wa.owner_before(__wb), !__wb.owner_before(__wa));
  EXPECT_EQ(__a.owner_before(__wb), !__wb.owner_before(__a));
  EXPECT_EQ(__a.owner_before(__b), !__b.owner_before(__a));
  EXPECT_TRUE(__a.owner_before(__b) != __b.owner_before(__a));

  // 2) 基类重载（P0-2）：__shared_ptr / __weak_ptr 实参直接命中基类声明；
  //    修复前被 shared_ptr 自有转发器遮蔽 → 编译失败。
  cxx14::__shared_ptr<int> __ba(__a);
  cxx14::__shared_ptr<int> __bb(__b);
  cxx14::__weak_ptr<int> __wba(__wa);
  cxx14::__weak_ptr<int> __wbb(__wb);

  EXPECT_FALSE(__a.owner_before(__ba));
  EXPECT_FALSE(__a.owner_before(__wba));
  EXPECT_FALSE(__ba.owner_before(__a));
  EXPECT_FALSE(__ba.owner_before(__wba));
  EXPECT_EQ(__a.owner_before(__b), __a.owner_before(__bb));
  EXPECT_EQ(__a.owner_before(__b), __a.owner_before(__wbb));
  EXPECT_EQ(__wa.owner_before(__b), __wa.owner_before(__bb));
  EXPECT_EQ(__wa.owner_before(__b), __wa.owner_before(__wbb));
  EXPECT_EQ(__a.owner_before(__bb), !__b.owner_before(__ba));
  EXPECT_EQ(__a.owner_before(__wbb), !__b.owner_before(__wba));
  EXPECT_EQ(__wa.owner_before(__wbb), !__wb.owner_before(__wba));

  // 3) 别名共享同一控制块：owner_before 双向 false（含基类实参）。
  cxx14::shared_ptr<int> __alias(__a, __a.get());
  cxx14::__shared_ptr<int> __balias(__alias);
  EXPECT_FALSE(__a.owner_before(__alias));
  EXPECT_FALSE(__alias.owner_before(__a));
  EXPECT_FALSE(__a.owner_before(__balias));
  EXPECT_FALSE(__balias.owner_before(__a));

  // 4) 空指针：无控制块，owner_before 双向 false。
  cxx14::shared_ptr<int> __empty_a;
  cxx14::shared_ptr<int> __empty_b;
  cxx14::__shared_ptr<int> __bempty(__empty_b);
  EXPECT_FALSE(__empty_a.owner_before(__empty_b));
  EXPECT_FALSE(__empty_a.owner_before(__bempty));
  // 空控制块与非空控制块的相对次序由实现定义，只要求反对称。
  EXPECT_EQ(__empty_a.owner_before(__ba), !__ba.owner_before(__empty_a));

  // 5) owner_less 与 owner_before 一致（标准三元重载）。
  cxx14::owner_less<cxx14::shared_ptr<int> > __less;
  EXPECT_EQ(__a.owner_before(__b), __less(__a, __b));
  EXPECT_EQ(__a.owner_before(__wb), __less(__a, __wb));
  EXPECT_EQ(__wa.owner_before(__b), __less(__wa, __b));

  // 6) 跨 TU 调用 owner_before：与主 TU 结果一致。
  EXPECT_EQ(__a.owner_before(__b),
            smart_ptr_linkage_test::tu2_owner_before(__a, __b));
}

// CONTRACT: smart_ptr:L4
TEST(SmartPtrCxx14Linkage, UniquePtrConversionConstraintsMatchLwg2399)
{
  // 匹配指针：接管并清空源。
  cxx14::unique_ptr<int> __u(new int(7));
  cxx14::shared_ptr<int> __sp(cxx14::move(__u));
  EXPECT_TRUE(__u.get() == 0);
  EXPECT_EQ(*__sp, 7);
  EXPECT_EQ(__sp.use_count(), 1L);

  // __shared_ptr 同名构造受同一约束（P0-3）。
  cxx14::unique_ptr<int> __u2(new int(8));
  cxx14::__shared_ptr<int> __bsp(cxx14::move(__u2));
  EXPECT_TRUE(__u2.get() == 0);
  EXPECT_EQ(*__bsp, 8);

  // 派生 → 基转换接管。
  cxx14::unique_ptr<link_derived> __derived(new link_derived());
  cxx14::shared_ptr<link_base> __base(cxx14::move(__derived));
  EXPECT_TRUE(__base.get() != 0);
  EXPECT_TRUE(__derived.get() == 0);

  // 数组形态保留本库扩展（B 边界）：shared_ptr<T[]> 接受 unique_ptr<T[]>。
  cxx14::unique_ptr<int[]> __au(new int[3]());
  __au[1] = 9;
  cxx14::shared_ptr<int[]> __asp(cxx14::move(__au));
  EXPECT_TRUE(__au.get() == 0);
  EXPECT_EQ(__asp.get()[1], 9);

  // 隐式转换（构造非 explicit）跨 TU：tu2 返回 shared_ptr<int>。
  cxx14::shared_ptr<int> __from_tu2 =
      smart_ptr_linkage_test::tu2_share_from_unique(31);
  EXPECT_EQ(*__from_tu2, 31);

  cxx14::shared_ptr<int[]> __arr_tu2 =
      smart_ptr_linkage_test::tu2_share_array_from_unique(4);
  ASSERT_TRUE(__arr_tu2.get() != 0);
  EXPECT_EQ(__arr_tu2.get()[0], 17);
}

// CONTRACT: smart_ptr:L5
// CONTRACT: smart_ptr:L6
TEST(SmartPtrCxx14Linkage, DefaultArgumentsAndTemplateDefaultsAcrossTUs)
{
  // make_shared 0 元/1 元（默认模板实参与跨 TU 调用）。
  cxx14::shared_ptr<int> __s0 = cxx14::make_shared<int>();
  EXPECT_EQ(*__s0, 0);
  cxx14::shared_ptr<int> __s1 = cxx14::make_shared<int>(12);
  EXPECT_EQ(*__s1, 12);
  cxx14::shared_ptr<int> __s2 = smart_ptr_linkage_test::tu2_make_shared_int(13);
  EXPECT_EQ(*__s2, 13);
  EXPECT_EQ(__s1.use_count(), 1L);

  // make_unique 0 元/1 元/数组（`unique_ptr<T>` 默认删除器 default_delete<T>）。
  cxx14::unique_ptr<int> __u0(cxx14::make_unique<int>());
  EXPECT_EQ(*__u0, 0);
  cxx14::unique_ptr<int> __u1(cxx14::make_unique<int>(14));
  EXPECT_EQ(*__u1, 14);
  cxx14::unique_ptr<int[]> __ua(cxx14::make_unique<int[]>(3));
  __ua[2] = 15;
  EXPECT_EQ(__ua[2], 15);

  // 默认模板实参 unique_ptr<int>（_Dp=default_delete<int>）作为形参跨 TU 转移。
  cxx14::unique_ptr<int> __u(new int(16));
  int* __raw = __u.get();
  cxx14::unique_ptr<int> __dst;
  smart_ptr_linkage_test::tu2_transfer_unique(__dst, __u);
  EXPECT_TRUE(__u.get() == 0);
  EXPECT_EQ(__dst.get(), __raw);
  EXPECT_EQ(*__dst, 16);

  // unique_ptr::reset(pointer __p = pointer()) 的默认实参。
  __dst.reset();
  EXPECT_TRUE(__dst.get() == 0);
  cxx14::unique_ptr<int> __ur(new int(17));
  __ur.reset(static_cast<int*>(0));
  EXPECT_TRUE(__ur.get() == 0);

  // 跨 TU swap（using 声明 + 非成员 swap 模板）；无隐藏友元依赖。
  cxx14::shared_ptr<int> __a = cxx14::make_shared<int>(21);
  cxx14::shared_ptr<int> __b = cxx14::make_shared<int>(22);
  smart_ptr_linkage_test::tu2_swap_shared(__a, __b);
  EXPECT_EQ(*__a, 22);
  EXPECT_EQ(*__b, 21);
  using cxx14::swap;
  swap(__a, __b);
  EXPECT_EQ(*__a, 21);
  EXPECT_EQ(*__b, 22);

  // cxx14::memory 下的 using 声明（make_unique 同名转发）。
  cxx14::unique_ptr<int> __via_memory(cxx14::memory::make_unique<int>(18));
  EXPECT_EQ(*__via_memory, 18);

  // 非成员比较运算符模板经 ADL/限定调用（无隐藏友元）。
  EXPECT_TRUE(cxx14::operator==(__a, __a));
  EXPECT_FALSE(cxx14::operator<(__a, __a));
  EXPECT_TRUE(cxx14::operator<(__a, __b) || cxx14::operator<(__b, __a));
  cxx14::unique_ptr<int> __m(new int(31));
  cxx14::unique_ptr<int> __n(new int(32));
  EXPECT_TRUE(cxx14::operator==(__m, __m));
  EXPECT_TRUE(cxx14::operator<(__m, __m) == false);
  EXPECT_TRUE(cxx14::operator!=(__m, __n));
}
