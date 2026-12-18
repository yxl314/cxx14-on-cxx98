// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex 单元测试 · 特殊成员 / delete-default / 访问控制（1.1.3 属性轮）
//
// 契约行：A1（type_info 隐式构造）、A2/A3（隐式拷贝/赋值、不可移动语义差异）、
// A4–A9（六个比较成员公开且 const）、A10（hash_code）、A11（name）、
// A12（hash<type_index> 特化：可默认构造/拷贝、空类、operator() const）、
// A13/A14（作为有序/无序容器键）、A15/A16（派生/访问控制边界）。
//
// 覆盖维度（接口属性审查范围 §2.2 / §2.3 / §2.12 / §3）：
//   1. **隐式特殊成员**：`type_index` 无默认构造（标准 [type.index] 只允许由
//      `const type_info&` 构造）、隐式公开拷贝/移动（C++98 档移动即拷贝）/赋值/
//      析构、平凡可拷贝、非平凡默认构造缺失；`hash<type_index>` 空类、可默认
//      构造/拷贝/赋值/析构、无虚函数/无基类；
//   2. **不可隐式转换边界**：仅 `const type_info&` → `type_index` 隐式转换；
//      `int`/`const char*`/`type_info*` → `type_index` 与 `type_index` →
//      `type_info`/`bool`/`int` 均不可转换；`type_index& = const type_info&`
//      经隐式转换后走拷贝赋值（与 std 同）；`type_index` 非聚合（无默认构造）；
//   3. **访问控制**：`type_index` 可作基类（非 final）、派生类可经基类构造/切片
//      赋值/派生到基类引用转换、派生类无默认构造；`hash<type_index>` 可派生；
//      `_M_target` 私有、`before()`/`raw_name()`/`operator<<` 不提供由既有负向
//      用例锁定（tests/negative/typeindex/），本轮不重复；
//   4. **C++98 表达限制**：`= delete`/`= default` 改写为「缺失/隐式」形态；
//      `type_index` 标准中无任何被删除或默认化的显式特殊成员（全部隐式）。
//
// 纯 C++98：不拼写 `T&&`/`noexcept`/`= delete`；C++11 才可观察的 `noexcept`
// 表达式与 `type_index&&` 构造由 docs/验证/1.1.3/typeindex.md 的标准模式探针
// （145 项：132 项与 std 一致 + 13 项 noexcept 族 P1 登记）承担。
//
// 1.1.5 已修复 noexcept 族 P0：type_index 的构造/六个比较/hash_code/name 与
// hash::operator() 共 10 处无条件 noexcept 已映射为 C++98 `throw()`（异常保证
// 见契约 §1 A1–A12/A16）；C++14 标准模式对拍见
// tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp。本 C++98 测试仍不直接
// 断言这些成员的 nothrow 表达式值（旧编译器 nothrow trait 近似，B 边界）。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <typeinfo>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

typedef cxx14::type_index ti_type;
typedef cxx14::hash<cxx14::type_index> ti_hash;

// 可派生性（标准 type_index 非 final；C++98 无 final 语法，直接派生验证）。
struct derived_index : cxx14::type_index
{
  explicit derived_index(const std::type_info &__type)
    : cxx14::type_index(__type)
  {
  }
};

struct derived_hash : cxx14::hash<cxx14::type_index>
{
};

struct ti_alpha
{
};

struct ti_beta
{
};

} // namespace

// CONTRACT: typeindex:A1
// CONTRACT: typeindex:A2
// CONTRACT: typeindex:A3
TEST(TypeIndexSpecialMembers, ImplicitSpecialMembersAndNoDefaultCtor)
{
  // 无默认构造（标准：只能由 const type_info& 构造）。
  ttfix::static_check<!cxx14::is_default_constructible<ti_type>::value>();
  EXPECT_FALSE((cxx14::is_default_constructible<ti_type>::value));

  // 隐式公开拷贝/移动/赋值/析构（C++98 档移动即拷贝，契约 B11/B20 边界）。
  ttfix::static_check<cxx14::is_copy_constructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_move_constructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_copy_assignable<ti_type>::value>();
  ttfix::static_check<cxx14::is_move_assignable<ti_type>::value>();
  ttfix::static_check<cxx14::is_destructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_constructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_nothrow_move_constructible<ti_type>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_assignable<ti_type>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<ti_type>::value>();

  // 平凡可拷贝（单一私有指针成员 + 隐式特殊成员）；非平凡（无平凡默认构造）。
  ttfix::static_check<cxx14::is_trivially_copyable<ti_type>::value>();
  ttfix::static_check<cxx14::is_trivially_destructible<ti_type>::value>();
  ttfix::static_check<!cxx14::is_trivial<ti_type>::value>();
  ttfix::static_check<!cxx14::is_empty<ti_type>::value>();
  ttfix::static_check<cxx14::is_class<ti_type>::value>();
  ttfix::static_check<!cxx14::is_union<ti_type>::value>();
  ttfix::static_check<!cxx14::is_abstract<ti_type>::value>();
  ttfix::static_check<!cxx14::is_polymorphic<ti_type>::value>();
  ttfix::static_check<!cxx14::has_virtual_destructor<ti_type>::value>();

  EXPECT_TRUE((cxx14::is_copy_constructible<ti_type>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<ti_type>::value));
  EXPECT_TRUE((cxx14::is_destructible<ti_type>::value));
  EXPECT_TRUE((cxx14::is_trivially_copyable<ti_type>::value));
  EXPECT_FALSE((cxx14::is_trivial<ti_type>::value));

  // 运行期：隐式拷贝/赋值保持同一被指类型（相等与 hash 一致）。
  ti_type a(typeid(ti_alpha));
  ti_type b(a);
  ti_type c(typeid(ti_beta));
  EXPECT_TRUE(a == b);
  EXPECT_EQ(a.hash_code(), b.hash_code());
  c = a;
  EXPECT_TRUE(c == a);
  EXPECT_EQ(c.hash_code(), a.hash_code());
}

// CONTRACT: typeindex:A1
TEST(TypeIndexSpecialMembers, ConstructionAndConversionBoundaries)
{
  const std::type_info &alpha = typeid(ti_alpha);

  // 仅 const type_info& 构造；非 explicit（可隐式转换）。
  ttfix::static_check<cxx14::is_constructible<ti_type, const std::type_info &>::value>();
  ttfix::static_check<cxx14::is_constructible<ti_type, std::type_info &>::value>();
  ttfix::static_check<cxx14::is_constructible<ti_type, std::type_info>::value>();
  ttfix::static_check<cxx14::is_convertible<const std::type_info &, ti_type>::value>();
  ttfix::static_check<cxx14::is_convertible<std::type_info &, ti_type>::value>();

  // const volatile type_info& 不能绑定 const type_info& 形参。
  ttfix::static_check<!
      cxx14::is_constructible<ti_type, const volatile std::type_info &>::value>();

  // 其他来源一律不可构造/不可转换（无默认构造、无由整型/指针/字符串构造）。
  ttfix::static_check<!cxx14::is_constructible<ti_type, int>::value>();
  ttfix::static_check<!cxx14::is_constructible<ti_type, const char *>::value>();
  ttfix::static_check<!
      cxx14::is_constructible<ti_type, const std::type_info *>::value>();
  ttfix::static_check<!cxx14::is_convertible<int, ti_type>::value>();
  ttfix::static_check<!cxx14::is_convertible<const char *, ti_type>::value>();

  // 反向：type_index 不转换回 type_info / bool / int。
  ttfix::static_check<!cxx14::is_convertible<ti_type, const std::type_info &>::value>();
  ttfix::static_check<!cxx14::is_convertible<ti_type, bool>::value>();
  ttfix::static_check<!cxx14::is_convertible<ti_type, int>::value>();

  // 隐式转换 + 隐式拷贝赋值：type_index& = const type_info& 合法（std 同）。
  ttfix::static_check<cxx14::is_assignable<ti_type &, const std::type_info &>::value>();
  ttfix::static_check<cxx14::is_assignable<ti_type &, std::type_info &>::value>();
  ttfix::static_check<cxx14::is_assignable<ti_type &, const ti_type &>::value>();
  // 不可从 int / const char* 赋值。
  ttfix::static_check<!cxx14::is_assignable<ti_type &, int>::value>();
  ttfix::static_check<!cxx14::is_assignable<ti_type &, const char *>::value>();

  // 运行期：隐式转换构造与经转换的赋值。
  ti_type implicit = alpha;
  EXPECT_TRUE(implicit == ti_type(alpha));
  ti_type assigned(typeid(ti_beta));
  assigned = alpha;
  EXPECT_TRUE(assigned == ti_type(alpha));
  EXPECT_EQ(assigned.hash_code(), ti_type(alpha).hash_code());
}

// CONTRACT: typeindex:A12
TEST(TypeIndexSpecialMembers, HashFunctorSpecialMembers)
{
  // 空类、可默认构造/拷贝/移动/赋值/析构；无虚函数/无基类。
  ttfix::static_check<cxx14::is_default_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_copy_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_move_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_copy_assignable<ti_hash>::value>();
  ttfix::static_check<cxx14::is_move_assignable<ti_hash>::value>();
  ttfix::static_check<cxx14::is_destructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_nothrow_default_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_constructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_nothrow_copy_assignable<ti_hash>::value>();
  ttfix::static_check<cxx14::is_nothrow_destructible<ti_hash>::value>();
  ttfix::static_check<cxx14::is_empty<ti_hash>::value>();
  ttfix::static_check<cxx14::is_trivially_copyable<ti_hash>::value>();
  ttfix::static_check<cxx14::is_standard_layout<ti_hash>::value>();
  ttfix::static_check<cxx14::is_class<ti_hash>::value>();
  ttfix::static_check<!cxx14::is_polymorphic<ti_hash>::value>();
  ttfix::static_check<!cxx14::is_abstract<ti_hash>::value>();
  ttfix::static_check<!cxx14::has_virtual_destructor<ti_hash>::value>();

  // 标准要求的类型成员（A12）。
  ttfix::static_check<
      cxx14::is_same<ti_hash::result_type, std::size_t>::value>();
  ttfix::static_check<
      cxx14::is_same<ti_hash::argument_type, ti_type>::value>();

  // 运行期：默认构造的函子可调用；拷贝后仍可用。
  const ti_hash hasher = ti_hash();
  const ti_type value(typeid(ti_alpha));
  EXPECT_EQ(value.hash_code(), hasher(value));
  ti_hash copied(hasher);
  EXPECT_EQ(value.hash_code(), copied(value));
  ti_hash assigned;
  assigned = hasher;
  EXPECT_EQ(value.hash_code(), assigned(value));
}

// CONTRACT: typeindex:A1
// CONTRACT: typeindex:A2
// CONTRACT: typeindex:A12
TEST(TypeIndexSpecialMembers, AccessControlAndDerivability)
{
  // type_index 可作基类（标准非 final）；派生类无默认构造（基类无默认构造）。
  ttfix::static_check<cxx14::is_base_of<ti_type, derived_index>::value>();
  ttfix::static_check<cxx14::is_base_of<ti_hash, derived_hash>::value>();
  ttfix::static_check<!cxx14::is_default_constructible<derived_index>::value>();

  // 派生类经基类构造；派生→基类切片构造/赋值/引用转换合法；基类→派生不可。
  ttfix::static_check<
      cxx14::is_constructible<ti_type, const derived_index &>::value>();
  ttfix::static_check<
      cxx14::is_constructible<ti_type, derived_index>::value>();
  ttfix::static_check<cxx14::is_convertible<derived_index &, ti_type &>::value>();
  ttfix::static_check<cxx14::is_convertible<derived_index &, ti_type>::value>();
  ttfix::static_check<!cxx14::is_convertible<ti_type &, derived_index &>::value>();
  ttfix::static_check<!cxx14::is_convertible<ti_type, derived_index>::value>();
  ttfix::static_check<cxx14::is_assignable<ti_type &, const derived_index &>::value>();

  // 运行期：派生对象切片后与基类 type_index 相等（同一 type_info）。
  const std::type_info &alpha = typeid(ti_alpha);
  derived_index derived(alpha);
  ti_type sliced = derived;
  EXPECT_TRUE(sliced == ti_type(alpha));
  EXPECT_EQ(sliced.hash_code(), ti_type(alpha).hash_code());
  ti_type assigned(typeid(ti_beta));
  assigned = derived;
  EXPECT_TRUE(assigned == ti_type(alpha));

  // 派生类经基类继承的观察者/比较可用。
  EXPECT_TRUE(derived == ti_type(alpha));
  EXPECT_STREQ(alpha.name(), derived.name());
  EXPECT_EQ(derived.hash_code(), ti_type(alpha).hash_code());

  // 访问控制：type_index 的私有成员 _M_target 与 type_info 的不可拷贝性
  // （负向编译证据见 docs/验证/1.1.3/typeindex.md §5；既有 tests/negative/
  // typeindex 已锁定无默认构造/无 before/无 raw_name/无 operator<<）。
  ttfix::static_check<CXX14_TT_EXACT_OR(
      !cxx14::is_copy_constructible<std::type_info>::value)>();
  ttfix::static_check<CXX14_TT_EXACT_OR(
      !cxx14::is_default_constructible<std::type_info>::value)>();
  ttfix::static_check<cxx14::is_base_of<ti_type, ti_type>::value>();
}
