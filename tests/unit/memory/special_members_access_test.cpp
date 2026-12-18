// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// memory 单元测试：allocator / pointer_traits 特殊成员、delete/default 边界与
// 访问控制（1.1.3 特殊成员-delete-default-访问控制轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.3/memory.md）：
//   * allocator / new_allocator 特殊成员：默认/拷贝/跨 value_type 构造、拷贝赋值、
//     析构、空基类/平凡性/不抛属性；
//   * allocator_traits / pointer_traits 特殊成员：空、平凡可拷贝、可默认/拷贝/
//     赋值；`pointer_traits<T*>` 偏特化与花式指针主模板；
//   * uses_allocator / allocator_arg_t：空类型、explicit 默认构造（阻断 C++14
//     禁止的 `= {}` 复制列表初始化）、不抛默认构造（1.1.3 修复）、const 常量对象；
//   * pointer_safety：特殊成员（默认/拷贝/赋值/析构、平凡可拷贝、标准布局）、
//     公开枚举常量/`_enum` 类型/`operator _enum()`；载体状态 `_M_e` 私有化
//     （1.1.3 访问控制 P0 修复；负向访问由探针锁定，见报告）；
//   * 访问感知探测回退：分配器私有 max_size/soccc/construct/destroy 钩子 →
//     allocator_traits 回退；私有 allocator_type → uses_allocator=false；
//     私有 difference_type → pointer_traits 回退 ptrdiff_t；
//   * 公开成员访问：allocator_traits 公开静态操作、pointer_traits 公开 typedef/
//     pointer_to、uses_allocator::value、pointer_safety 枚举常量。
//
// 契约行：memory #1/#2/#3/#5（allocator）、#11/#19/#22/#23（allocator_traits）、
// #26/#27（pointer_traits）、#38（uses_allocator）、#39（allocator_arg）、
// #45（pointer_safety）。
// 仅使用公开聚合头 <cxx14/memory/memory.hpp>、<cxx14/type_traits/type_traits.hpp>
// 与宿主 C++98 标准库；无平台/编译器/标准分支。

#include <gtest/gtest.h>

#include <cxx14/memory/memory.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <limits>
#include <new>

namespace
{

// 私有钩子分配器：max_size / soccc / construct / destroy 均不可访问 →
// allocator_traits 必须走标准回退（访问感知 SFINAE，1.1.3 审计项）。
class private_hooks_alloc
{
public:
  typedef int value_type;
  typedef int *pointer;
  typedef const int *const_pointer;
  typedef ::std::size_t size_type;
  typedef ::std::ptrdiff_t difference_type;

  int *allocate(::std::size_t count)
  {
    return static_cast<int *>(::operator new(count * sizeof(int)));
  }

  void deallocate(int *pointer_, ::std::size_t) { ::operator delete(pointer_); }

private:
  size_type max_size() const;
  private_hooks_alloc select_on_container_copy_construction() const;
  template <typename U, typename V>
  void construct(U *, const V &);
  void destroy(int *);
};

// 私有 allocator_type：uses_allocator 必须判假（不得硬错误）。
class private_allocator_type
{
private:
  typedef cxx14::allocator<int> allocator_type;
};

// 私有 difference_type 的花式指针：pointer_traits 回退 ptrdiff_t。
struct private_difference_fancy
{
  typedef int element_type;
  typedef private_difference_fancy pointer;

private:
  typedef ::std::ptrdiff_t difference_type;
};

} // namespace

// CONTRACT: memory:1
// CONTRACT: memory:2
// CONTRACT: memory:3
TEST(MemorySpecialMembers, AllocatorSpecialMembers)
{
  // allocator<int>：空、可默认/拷贝/跨类型构造/拷贝赋值、析构；不抛默认/拷贝。
  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::is_trivial<cxx14::allocator<int> >::value));
  EXPECT_FALSE((cxx14::is_trivially_copyable<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_default_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_copy_assignable<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_default_constructible<cxx14::allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_copy_constructible<cxx14::allocator<int> >::value));

  cxx14::allocator<int> allocator;
  cxx14::allocator<int> copied(allocator);
  cxx14::allocator<int> assigned;
  assigned = copied;
  cxx14::allocator<long> long_allocator;
  cxx14::allocator<int> cross_type(long_allocator);
  EXPECT_TRUE(allocator == copied);
  EXPECT_TRUE(allocator == assigned);
  EXPECT_TRUE(allocator == cross_type);

  // allocator<void>：无状态空类型（std 同：平凡、可默认构造）。
  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator<void> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::allocator<void> >::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_copyable<cxx14::allocator<void> >::value));
  EXPECT_TRUE(
    (cxx14::is_default_constructible<cxx14::allocator<void> >::value));

  // new_allocator<int>：空、非平凡（用户构造）、不抛默认构造。
  EXPECT_TRUE((cxx14::is_empty<cxx14::new_allocator<int> >::value));
  EXPECT_FALSE((cxx14::is_trivial<cxx14::new_allocator<int> >::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_default_constructible<cxx14::new_allocator<int> >::value));
  cxx14::new_allocator<int> raw_allocator;
  int value = 1;
  EXPECT_EQ(&value, raw_allocator.address(value));
}

// CONTRACT: memory:11
// CONTRACT: memory:26
// CONTRACT: memory:27
TEST(MemorySpecialMembers, AllocatorTraitsAndPointerTraitsSpecialMembers)
{
  // allocator_traits：无状态空类型、平凡可拷贝、可默认/拷贝/赋值。
  typedef cxx14::allocator_traits<cxx14::allocator<int> > int_traits;
  EXPECT_TRUE((cxx14::is_empty<int_traits>::value));
  EXPECT_TRUE((cxx14::is_trivial<int_traits>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<int_traits>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<int_traits>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<int_traits>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<int_traits>::value));
  int_traits default_traits;
  int_traits copied_traits(default_traits);
  default_traits = copied_traits;
  (void)default_traits;

  // 公开静态操作可访问。
  cxx14::allocator<int> allocator;
  EXPECT_EQ(allocator.max_size(), int_traits::max_size(allocator));
  cxx14::allocator<int> selected =
    int_traits::select_on_container_copy_construction(allocator);
  EXPECT_EQ(allocator.max_size(), selected.max_size());

  // pointer_traits：T* 偏特化与花式指针主模板均为空平凡类型。
  EXPECT_TRUE((cxx14::is_empty<cxx14::pointer_traits<int *> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::pointer_traits<int *> >::value));
  EXPECT_TRUE(
    (cxx14::is_trivial<cxx14::pointer_traits<const int *> >::value));
  EXPECT_TRUE(
    (cxx14::is_empty<cxx14::pointer_traits<private_difference_fancy> >::value));
  EXPECT_TRUE(
    (cxx14::is_trivial<cxx14::pointer_traits<private_difference_fancy> >::value));

  // 公开 typedef / pointer_to 可访问；私有 difference_type 回退 ptrdiff_t。
  int value = 5;
  EXPECT_EQ(&value, cxx14::pointer_traits<int *>::pointer_to(value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::pointer_traits<private_difference_fancy>::difference_type,
                ::std::ptrdiff_t>::value));
}

// CONTRACT: memory:38
// CONTRACT: memory:39
TEST(MemorySpecialMembers, UsesAllocatorAndAllocatorArgSpecialMembers)
{
  // uses_allocator：空平凡 trait，可默认/拷贝/赋值；公开 value。
  typedef cxx14::uses_allocator<private_allocator_type,
                                cxx14::allocator<int> > false_trait;
  EXPECT_TRUE((cxx14::is_empty<false_trait>::value));
  EXPECT_TRUE((cxx14::is_trivial<false_trait>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<false_trait>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<false_trait>::value));
  false_trait trait;
  false_trait trait_copy(trait);
  trait = trait_copy;
  EXPECT_FALSE(trait.value);
  (void)trait;

  // allocator_arg_t：空、平凡可拷贝、explicit 默认构造、不抛默认构造（1.1.3
  // 修复）、无 int 隐式转换。
  EXPECT_TRUE((cxx14::is_empty<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_copyable<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(
    (cxx14::is_default_constructible<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_default_constructible<cxx14::allocator_arg_t>::value));
  EXPECT_TRUE(
    (cxx14::is_copy_constructible<cxx14::allocator_arg_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::allocator_arg_t>::value));

  cxx14::allocator_arg_t default_arg;
  cxx14::allocator_arg_t copied_arg(default_arg);
  const cxx14::allocator_arg_t &const_ref = cxx14::allocator_arg;
  cxx14::allocator_arg_t copied_from_const(const_ref);
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(copied_arg));
  EXPECT_EQ(sizeof(cxx14::allocator_arg_t), sizeof(copied_from_const));
}

// CONTRACT: memory:45
TEST(MemorySpecialMembers, PointerSafetySpecialMembersAndNothrow)
{
  // pointer_safety 载体：可默认构造（=relaxed，不抛——1.1.3 补 throw()）、
  // 平凡可拷贝/平凡析构、标准布局、可拷贝/赋值。
  EXPECT_TRUE(
    (cxx14::is_default_constructible<cxx14::pointer_safety>::value));
  EXPECT_TRUE(
    (cxx14::is_nothrow_default_constructible<cxx14::pointer_safety>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<cxx14::pointer_safety>::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_copy_constructible<cxx14::pointer_safety>::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_destructible<cxx14::pointer_safety>::value));
  EXPECT_TRUE((cxx14::is_standard_layout<cxx14::pointer_safety>::value));
  EXPECT_FALSE((cxx14::is_empty<cxx14::pointer_safety>::value));

  cxx14::pointer_safety default_value;
  EXPECT_TRUE(default_value == cxx14::pointer_safety::relaxed);

  cxx14::pointer_safety strict_value(cxx14::pointer_safety::strict);
  cxx14::pointer_safety copied(strict_value);
  cxx14::pointer_safety assigned;
  assigned = copied;
  EXPECT_TRUE(copied == strict_value);
  EXPECT_TRUE(assigned == cxx14::pointer_safety::strict);
  EXPECT_EQ(2, static_cast<int>(strict_value));
  EXPECT_TRUE(strict_value != default_value);
  EXPECT_TRUE(cxx14::get_pointer_safety() ==
              cxx14::pointer_safety::relaxed);
}

// CONTRACT: memory:45
TEST(MemorySpecialMembers, PointerSafetyPublicAccessSurface)
{
  // 公开访问面：枚举常量、`_enum` 类型、operator _enum()、get_pointer_safety。
  // （载体状态 `_M_e` 已私有化：外部 `p._M_e` 不可访问，见报告探针。）
  cxx14::pointer_safety::_enum relaxed_enum = cxx14::pointer_safety::relaxed;
  cxx14::pointer_safety::_enum preferred_enum =
    cxx14::pointer_safety::preferred;
  cxx14::pointer_safety::_enum strict_enum = cxx14::pointer_safety::strict;
  EXPECT_EQ(0, static_cast<int>(relaxed_enum));
  EXPECT_EQ(1, static_cast<int>(preferred_enum));
  EXPECT_EQ(2, static_cast<int>(strict_enum));

  // operator _enum() 隐式转换仍公开可用（C++14 写法：比较/整型转换）。
  cxx14::pointer_safety value = cxx14::get_pointer_safety();
  cxx14::pointer_safety::_enum converted = value;
  EXPECT_EQ(0, static_cast<int>(converted));
  EXPECT_EQ(sizeof(cxx14::pointer_safety),
            sizeof(cxx14::pointer_safety::_enum));
}

// CONTRACT: memory:22
// CONTRACT: memory:38
// CONTRACT: memory:45
TEST(MemorySpecialMembers, AccessAwareDetectionFallback)
{
  // 私有 max_size / soccc / construct / destroy 钩子 → allocator_traits 回退
  // （访问感知探测不得硬错误）。
  typedef cxx14::allocator_traits<private_hooks_alloc> hooks_traits;
  private_hooks_alloc hooks_allocator;

  typedef hooks_traits::size_type hooks_size_type;
  EXPECT_EQ(
    static_cast<hooks_size_type>((::std::numeric_limits<hooks_size_type>::max)()
                                 / sizeof(int)),
    hooks_traits::max_size(hooks_allocator));

  private_hooks_alloc selected =
    hooks_traits::select_on_container_copy_construction(hooks_allocator);
  (void)selected;

  int *storage = hooks_traits::allocate(hooks_allocator, 2);
  ASSERT_TRUE(storage != 0);
  hooks_traits::construct(hooks_allocator, storage, 7);
  hooks_traits::construct(hooks_allocator, storage + 1, 8);
  EXPECT_EQ(7, storage[0]);
  EXPECT_EQ(8, storage[1]);
  hooks_traits::destroy(hooks_allocator, storage);
  hooks_traits::destroy(hooks_allocator, storage + 1);
  hooks_traits::deallocate(hooks_allocator, storage, 2);

  // 私有 allocator_type → uses_allocator 判假（不硬错误）。
  EXPECT_FALSE(
    (cxx14::uses_allocator<private_allocator_type,
                           cxx14::allocator<int> >::value));
}
