// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式测试（1.1.7 virtual/override/final 复审）：
// 正向语言语义（`override` 编译期签名检查、`final` 类正向语义、虚派发、虚析构/
// 多态删除、异常规范）与 final 类 trait 值对拍。
//
// 1.1.7 审计结论（证据见 docs/验证/1.1.7/type_traits.md）：
//   * P0：0 项。`type_traits` 公开面与实现面均无虚函数/虚析构/`override` 站点、
//     无用户类型派生、无 `final`/`override` 关键字；`is_polymorphic` /
//     `is_abstract` / `has_virtual_destructor` 在 C++14 模式经编译器内建精确
//     判定，对 final 类与 std 逐值一致；公开 `is_final` 维持 C 类明确不提供
//     （C25；C++14 模式亦不提供），`__is_final` 兼容入口不进入公开面；
//   * B 类边界：C++98/C++11 模式无 `final`/`override` 关键字
//     （`CXX14_DETAIL_OVERRIDE/FINAL` 展开为空）；`is_polymorphic`/`is_abstract`
//     在无内建平台退回 false 近似（B28/B29）；C++98 无 final 语义（C25）；
//     GCC<4.7 的 `__is_final` 回退只影响库内 final 守卫（tuple/exception/
//     hashtable/smart_ptr），本模块不调用；
//   * 本 TU 锁定 C++14 档语言语义与标准强制 trait 值：final 类的虚 traits 与
//     std 逐值对拍；`override` 编译期签名检查（含协变返回、const 限定、虚析构、
//     异常规范）；基类引用/指针/成员函数指针虚派发；多态删除；`noexcept`
//     规格（虚函数覆盖、`declval` 与 `integral_constant` 辅助不回归）。
//     负向边界（C++14 不提供 `is_final`、override 错签名/非虚函数、final 类
//     不可派生、错 const 限定 override）见 tests/negative/type_traits/ 的 4 个
//     `NEG-STD: c++14` 用例。
//
// 对拍口径：`is_polymorphic`/`is_abstract`/`has_virtual_destructor`/`is_class`/
// `is_empty`/`is_base_of`/`is_convertible` 等为 C++14 标准强制语义，与 std 逐值
// 对拍；不写布局字节数、成员指针表示等实现定义差异断言。
//
// 编译标准：-std=c++14；只经公开聚合头。

#include <cxx14/type_traits/type_traits.hpp>

#include "support_strict_checks.hpp"

#include <gtest/gtest.h>

#include <type_traits>
#include <utility>

namespace
{

/* ── 夹具：final 多态类 / 抽象类 / 非多态类 ── */

// final 多态类：虚析构 + 虚函数；mid 用 override 覆盖，final 叶再用 override 覆盖。
struct poly_base
{
  virtual ~poly_base() {}
  virtual int id() const { return 1; }
};

struct poly_mid : poly_base
{
  int id() const override { return 2; }
};

struct final_poly final : poly_mid
{
  int id() const override { return 3; }
};

// 抽象类（纯虚 + 已实现虚函数；用于抽象/虚析构 trait 对拍）。
// 注：严格档 clang 对「抽象且 final」的类报 -Wabstract-final-class、
// 对 final 类内新声明 virtual 报 -Wunnecessary-virtual-specifier，故夹具把
// 新虚函数声明在基类，final 仅以 override 覆盖（见 final_poly / final_abstract）。
struct abstract_mixed
{
  virtual ~abstract_mixed() {}
  virtual int f() const { return 1; }
  virtual void g() const = 0;
};

// 抽象基类 + 中间实现 + final 具体叶（final 类可从抽象基类派生，只要实现纯虚）。
struct abstract_base
{
  virtual ~abstract_base() {}
  virtual int compute(int x) const = 0;
};

struct abstract_bridge : abstract_base
{
  int compute(int x) const override { return x + 10; }
};

struct final_abstract final : abstract_bridge
{
  int compute(int x) const override { return x + 20; }
};

// 多态但非虚析构的基类 + final 叶；非多态 final 类；final 空类；普通类/联合。
struct poly_nonvirtual_dtor_base
{
  poly_nonvirtual_dtor_base() : pings(0) {}
  virtual int ping() const { return 1; }
  int pings;
};

struct final_poly_nonvirtual_dtor final : poly_nonvirtual_dtor_base
{
};

struct nonpoly_base
{
  ~nonpoly_base() {}
  int b;
  nonpoly_base() : b(0) {}
};

struct final_nonpoly final : nonpoly_base
{
  int data;
  final_nonpoly() : data(0) {}
};

struct final_empty final
{
};

struct nonfinal_empty
{
};

union plain_union
{
  int i;
  float f;
};

/* ── 夹具：override 编译期签名检查（返回/参数/const/协变/虚析构/异常规范）── */

struct override_base
{
  override_base() : touched(0) {}
  virtual ~override_base() {}
  virtual int value() const { return 1; }
  virtual long scale(long x) const { return x; }
  virtual void touch() { touched += 1; }
  virtual override_base* clone() { return 0; }
  virtual int fixed() const noexcept { return 0; }
  int touched;
};

struct override_mid : override_base
{
  ~override_mid() override {}
  int value() const override { return 7; }
  long scale(long x) const override { return x * 2; }
  void touch() override { touched += 10; }
  override_mid* clone() override { return this; }
  int fixed() const noexcept override { return 1; }
};

struct override_leaf final : override_mid
{
  ~override_leaf() override {}
  int value() const override { return 9; }
  void touch() override { touched += 100; }
  override_leaf* clone() override { return this; }
};

/* ── 夹具：虚析构 + 多态删除 ── */

struct delete_base
{
  virtual ~delete_base() {}
  virtual int kind() const { return 0; }
};

struct delete_leaf final : delete_base
{
  explicit delete_leaf(int* counter) : counter_(counter) {}
  ~delete_leaf() override { ++*counter_; }
  int kind() const override { return 1; }
  int* counter_;
};

/* ── 夹具：noexcept 虚函数覆盖 ── */

struct noexcept_base
{
  virtual ~noexcept_base() noexcept {}
  virtual int run(int x) const noexcept { return x; }
};

struct final_noexcept final : noexcept_base
{
  ~final_noexcept() noexcept override {}
  int run(int x) const noexcept override { return x + 1; }
};

/* ── final 类 trait 对拍（编译期，标准强制语义；与 std 逐值/逐型一致）── */

STRICT_VALUE_EQ(is_class, final_poly);
STRICT_VALUE_EQ(is_class, final_abstract);
STRICT_VALUE_EQ(is_class, final_empty);
STRICT_VALUE_EQ(is_class, plain_union);
STRICT_VALUE_EQ(is_polymorphic, poly_base);
STRICT_VALUE_EQ(is_polymorphic, poly_mid);
STRICT_VALUE_EQ(is_polymorphic, final_poly);
STRICT_VALUE_EQ(is_polymorphic, abstract_mixed);
STRICT_VALUE_EQ(is_polymorphic, final_abstract);
STRICT_VALUE_EQ(is_polymorphic, final_poly_nonvirtual_dtor);
STRICT_VALUE_EQ(is_polymorphic, final_nonpoly);
STRICT_VALUE_EQ(is_polymorphic, final_empty);
STRICT_VALUE_EQ(is_polymorphic, plain_union);
STRICT_VALUE_EQ(is_polymorphic, const final_poly);
STRICT_VALUE_EQ(is_abstract, abstract_base);
STRICT_VALUE_EQ(is_abstract, abstract_bridge);
STRICT_VALUE_EQ(is_abstract, abstract_mixed);
STRICT_VALUE_EQ(is_abstract, final_abstract);
STRICT_VALUE_EQ(is_abstract, final_poly);
STRICT_VALUE_EQ(is_abstract, final_nonpoly);
STRICT_VALUE_EQ(is_abstract, plain_union);
STRICT_VALUE_EQ(is_abstract, const abstract_mixed);
STRICT_VALUE_EQ(has_virtual_destructor, poly_base);
STRICT_VALUE_EQ(has_virtual_destructor, final_poly);
STRICT_VALUE_EQ(has_virtual_destructor, abstract_mixed);
STRICT_VALUE_EQ(has_virtual_destructor, final_abstract);
STRICT_VALUE_EQ(has_virtual_destructor, final_poly_nonvirtual_dtor);
STRICT_VALUE_EQ(has_virtual_destructor, final_nonpoly);
STRICT_VALUE_EQ(has_virtual_destructor, final_empty);
STRICT_VALUE_EQ(has_virtual_destructor, plain_union);
STRICT_VALUE_EQ(is_empty, final_empty);
STRICT_VALUE_EQ(is_empty, nonfinal_empty);
STRICT_VALUE_EQ(is_empty, final_nonpoly);
STRICT_VALUE_EQ(is_base_of, poly_base, final_poly);
STRICT_VALUE_EQ(is_base_of, poly_mid, final_poly);
STRICT_VALUE_EQ(is_base_of, final_poly, final_poly);
STRICT_VALUE_EQ(is_base_of, final_poly, poly_base);
STRICT_VALUE_EQ(is_base_of, abstract_base, final_abstract);
STRICT_VALUE_EQ(is_base_of, abstract_bridge, final_abstract);
STRICT_VALUE_EQ(is_convertible, final_poly*, poly_base*);
STRICT_VALUE_EQ(is_convertible, poly_base*, final_poly*);
STRICT_VALUE_EQ(is_convertible, final_abstract*, abstract_base*);
STRICT_VALUE_EQ(is_convertible, final_nonpoly*, nonpoly_base*);
STRICT_VALUE_EQ(is_constructible, final_poly);
STRICT_VALUE_EQ(is_constructible, final_abstract);
STRICT_VALUE_EQ(is_destructible, final_poly);
STRICT_VALUE_EQ(is_destructible, abstract_mixed);
STRICT_VALUE_EQ(is_trivially_destructible, final_empty);
STRICT_VALUE_EQ(is_trivially_destructible, final_nonpoly);

STRICT_TYPE_EQ(remove_cv, const final_poly);
STRICT_TYPE_EQ(remove_cv, const volatile final_abstract);
STRICT_TYPE_EQ(add_pointer, final_poly);
STRICT_TYPE_EQ(remove_pointer, final_poly*);
STRICT_TYPE_EQ(decay, final_poly);
STRICT_TYPE_EQ(decay, const final_poly&);
STRICT_TYPE_EQ(remove_reference, const final_abstract&);
STRICT_TYPE_EQ(common_type, final_poly*, poly_base*);

/* ── 虚函数 override 签名的编译期锁定 ── */

// 以下 static_assert 锁定 override 家族在 C++14 档的签名（返回、const、协变、
// 异常规范），并由 TEST 运行期检查虚派发结果。
static_assert(noexcept(::std::declval<const final_noexcept&>().run(1)),
              "std oracle：noexcept 虚函数覆盖应保持 noexcept");
static_assert(noexcept(::cxx14::declval<const final_noexcept&>().run(1)),
              "cxx14::declval 未求值上下文应保持 noexcept 虚函数覆盖");
static_assert(noexcept(::cxx14::declval<int>()),
              "declval 声明带 CXX14_DETAIL_NOEXCEPT（C++14 下为 noexcept）");
static_assert(noexcept(::cxx14::integral_constant<int, 3>()()),
              "cxx14 integral_constant::operator() 必须 noexcept");
static_assert(noexcept(static_cast<int>(::cxx14::integral_constant<int, 3>())),
              "cxx14 integral_constant 转换运算符必须 noexcept");

// 虚 traits 的 value/tag 形状不因 final 改变。
static_assert(::cxx14::is_polymorphic<final_poly>::value, "final 多态类应判多态");
static_assert(!::cxx14::is_polymorphic<final_nonpoly>::value, "非多态 final 类不应判多态");
static_assert(::cxx14::is_abstract<abstract_mixed>::value, "抽象类应判抽象");
static_assert(!::cxx14::is_abstract<final_abstract>::value,
              "final 具体叶实现了纯虚，不应判抽象");
static_assert(!::cxx14::is_abstract<final_poly>::value, "具体 final 类不应判抽象");
static_assert(::cxx14::has_virtual_destructor<final_noexcept>::value,
              "虚析构 final 类应判 has_virtual_destructor");
static_assert(!::cxx14::has_virtual_destructor<final_poly_nonvirtual_dtor>::value,
              "非虚析构多态 final 类不应判 has_virtual_destructor");

/* ── TEST：final 类虚 trait 对拍（运行期复核）── */

// CONTRACT: type_traits:A26 —— has_virtual_destructor（final 类 / 非虚析构）
// CONTRACT: type_traits:B28 —— is_polymorphic（final 类 / 多态非虚析构叶 / 联合）
// CONTRACT: type_traits:B29 —— is_abstract（抽象类 / 具体 final 叶）
TEST(Cxx14TypeTraitsVirtualFinal, FinalClassVirtualTraitsMatchStd)
{
  EXPECT_TRUE((::cxx14::is_polymorphic<final_poly>::value));
  EXPECT_FALSE((::cxx14::is_polymorphic<final_nonpoly>::value));
  EXPECT_FALSE((::cxx14::is_polymorphic<plain_union>::value));
  EXPECT_TRUE((::cxx14::is_abstract<abstract_mixed>::value));
  EXPECT_FALSE((::cxx14::is_abstract<final_abstract>::value));
  EXPECT_FALSE((::cxx14::is_abstract<final_poly>::value));
  EXPECT_TRUE((::cxx14::has_virtual_destructor<final_noexcept>::value));
  EXPECT_FALSE((::cxx14::has_virtual_destructor<final_poly_nonvirtual_dtor>::value));
  EXPECT_TRUE((::cxx14::is_empty<final_empty>::value));
  EXPECT_TRUE((::cxx14::is_class<final_poly>::value));
  EXPECT_TRUE((::cxx14::is_base_of<poly_base, final_poly>::value));
  EXPECT_TRUE((::cxx14::is_convertible<final_poly*, poly_base*>::value));
}

/* ── TEST：override 编译期签名检查 + 运行期虚派发 ── */

TEST(Cxx14TypeTraitsVirtualFinal, OverrideSignaturesAndDispatchWork)
{
  override_leaf leaf;
  override_base& base = leaf;

  // 返回类型 / const 限定 / 参数列表 / 协变返回指针 / noexcept 均经 override
  // 编译期检查；运行期经基类引用虚派发到 final 叶覆盖。
  EXPECT_EQ(base.value(), 9);
  EXPECT_EQ(base.scale(21), 42);
  base.touch();
  EXPECT_EQ(leaf.touched, 100);
  EXPECT_EQ(base.fixed(), 1);
  EXPECT_EQ(base.clone(), static_cast<override_base*>(&leaf));

  override_base* cloned = base.clone();
  EXPECT_EQ(cloned, static_cast<override_base*>(&leaf));
  override_leaf* leaf_ptr = static_cast<override_leaf*>(cloned);
  EXPECT_EQ(leaf_ptr, &leaf);
  EXPECT_EQ(leaf_ptr->value(), 9);

  override_leaf another;
  EXPECT_EQ(another.value(), 9);
  EXPECT_EQ(another.touched, 0);
}

/* ── TEST：基类引用/指针/成员函数指针虚派发 ── */

TEST(Cxx14TypeTraitsVirtualFinal, PolymorphicDispatchThroughBaseAndMemberPointer)
{
  const final_poly leaf;
  const poly_base& ref = leaf;
  const poly_base* ptr = &leaf;
  int (poly_base::*pmf)() const = &poly_base::id;

  EXPECT_EQ(ref.id(), 3);
  EXPECT_EQ(ptr->id(), 3);
  EXPECT_EQ((leaf.*pmf)(), 3);
  EXPECT_EQ((ptr->*pmf)(), 3);
  EXPECT_EQ((ref.*pmf)(), 3);
  EXPECT_TRUE(pmf == &poly_base::id);

  // 抽象基类引用经虚派发到 final 叶实现（中间类与叶覆盖不同结果）。
  const final_abstract leaf_abstract;
  const abstract_base& abstract_ref = leaf_abstract;
  const abstract_bridge bridge;
  const abstract_base& bridge_ref = bridge;
  EXPECT_EQ(abstract_ref.compute(5), 25);
  EXPECT_EQ(bridge_ref.compute(5), 15);
}

/* ── TEST：虚析构与多态删除 ── */

TEST(Cxx14TypeTraitsVirtualFinal, VirtualDestructorRunsOnPolymorphicDelete)
{
  int destroyed = 0;
  delete_base* p = new delete_leaf(&destroyed);
  EXPECT_EQ(p->kind(), 1);
  EXPECT_EQ(destroyed, 0);
  delete p;
  EXPECT_EQ(destroyed, 1);
}

/* ── TEST：noexcept 虚函数覆盖与 declval/integral_constant 异常规范 ── */

TEST(Cxx14TypeTraitsVirtualFinal, NoexceptVirtualOverrideAndHelpers)
{
  const final_noexcept leaf;
  const noexcept_base& ref = leaf;
  EXPECT_EQ(ref.run(4), 5);
  EXPECT_TRUE(noexcept(ref.run(4)));
  EXPECT_EQ(noexcept(::cxx14::declval<int>()), noexcept(::std::declval<int>()));
  EXPECT_EQ(noexcept(::cxx14::integral_constant<int, 3>()()),
            noexcept(::std::integral_constant<int, 3>()()));
  EXPECT_EQ(noexcept(static_cast<int>(::cxx14::integral_constant<int, 3>())),
            noexcept(static_cast<int>(::std::integral_constant<int, 3>())));
}

/* ── TEST：final 类经其它 trait 变换/关系仍与 std 一致 ── */

TEST(Cxx14TypeTraitsVirtualFinal, FinalClassTransformAndRelationParity)
{
  EXPECT_TRUE((::cxx14::is_same<::cxx14::remove_cv<const final_poly>::type,
                                final_poly>::value));
  EXPECT_TRUE((::cxx14::is_same<::cxx14::add_pointer<final_poly>::type,
                                final_poly*>::value));
  EXPECT_TRUE((::cxx14::is_same<::cxx14::decay<const final_poly&>::type,
                                final_poly>::value));
  EXPECT_TRUE((::cxx14::is_same<::cxx14::common_type<final_poly*,
                                                      poly_base*>::type,
                                poly_base*>::value));
  EXPECT_TRUE((::cxx14::is_constructible<final_poly>::value));
  EXPECT_FALSE((::cxx14::is_constructible<abstract_mixed>::value));
  EXPECT_TRUE((::cxx14::is_constructible<final_abstract>::value));
  EXPECT_TRUE((::cxx14::is_destructible<abstract_mixed>::value));
  EXPECT_TRUE((::cxx14::is_trivially_destructible<final_empty>::value));
  EXPECT_FALSE((::cxx14::is_trivially_destructible<final_nonpoly>::value));
}

} // namespace
