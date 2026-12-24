// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/utility/utility_cxx14_type_attr_matrix_test.cpp
//
// utility · 1.1.10 T0-属性（类型属性 / 默认构造约束）审查矩阵（C++14 模式）：
//   * pair 默认构造约束（BUG-UTILITY-009 修复回归）：对齐 GCC 6.4 `stl_pair.h:211-230`
//     的隐式/显式双约束——`no_default` / `explicit_default` / `implicit_default` /
//     `defaulted_default` / 引用元素上的 `is_default_constructible[0 参]` /
//     `is_nothrow_default_constructible` / `is_trivially_default_constructible` /
//     `is_constructible` / `is_copy_constructible` / `is_copy_assignable` 以及
//     “是否隐式默认可构造”探针，逐值对拍 `std::pair`；修复前 g++ 经
//     `type_traits::construct_probe` 硬错误、clang 误判 `is_default_constructible=1`；
//   * 类型属性对拍矩阵：`is_empty` / `is_polymorphic` / `is_abstract` /
//     `has_virtual_destructor` / `is_standard_layout` / `is_trivial` /
//     `is_trivially_copyable` / `is_destructible` / `is_trivially_destructible` /
//     `is_nothrow_destructible`，覆盖 pair 元素形态（引用、const/volatile、无默认、
//     显式默认、聚合、多态、抽象、final、嵌套）与 utility 公开设施类型
//     （`piecewise_construct_t`、`integer_sequence`、`index_sequence`、
//     `make_index_sequence`、`tuple_size`、`tuple_element`、`seq_at`、`make_pair`）；
//   * 边界登记（不重开 B5）：`pair<move_only,int>` 的
//     `is_move_constructible`/`is_move_assignable` 本库=0、std=1（B5 tag 载体）；
//     `is_trivially_copyable` 为 B5 派生边界 B6（宿主编译器分歧：GCC 上=0、clang 上=1，
//     std/GCC 6.4=0；C++14 无标准 aggregate trait 下 `index_sequence` 聚合属性差为 K5 延伸）。
//
// 契约：utility:1（pair 类型面）、utility:2（pair() 默认构造约束）、utility:22
// （piecewise_construct_t）、utility:32/34/35（integer_sequence/index_sequence）、
// utility:B5（移动 tag 载体）、utility:B6（B5 派生 trivially_copyable 编译器分歧）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

namespace
{

// --- 元素夹具（与 std::pair 对拍用的自建类型） ---

struct no_default_element
{
  explicit no_default_element(int);
};

struct explicit_default_element
{
  explicit explicit_default_element() : value(0) {}
  int value;
};

struct implicit_default_element
{
  implicit_default_element() : value(0) {}
  int value;
};

struct defaulted_default_element
{
  defaulted_default_element() = default;
  int value = 0;
};

struct aggregate_element
{
  int a;
  double b;
};

struct polymorphic_element
{
  virtual ~polymorphic_element() {}
  int v;
};

struct abstract_element
{
  virtual void run() = 0;
};

struct final_element final
{
  int v;
};

struct move_only_element
{
  move_only_element() : value(0) {}
  explicit move_only_element(int v) : value(v) {}
  move_only_element(move_only_element &&other) : value(other.value) { other.value = -1; }
  move_only_element &operator=(move_only_element &&other)
  {
    value = other.value;
    other.value = -1;
    return *this;
  }
  move_only_element(const move_only_element &) = delete;
  move_only_element &operator=(const move_only_element &) = delete;
  int value;
};

// --- 对拍工具 1：对象模型/类型属性（C++14 标准 trait 与 std 对应类型逐值一致） ---

template <class C, class S>
struct type_attr_parity
{
  static_assert(cxx14::is_empty<C>::value == std::is_empty<S>::value, "is_empty 与 std 对拍失败");
  static_assert(cxx14::is_polymorphic<C>::value == std::is_polymorphic<S>::value,
                "is_polymorphic 与 std 对拍失败");
  static_assert(cxx14::is_abstract<C>::value == std::is_abstract<S>::value,
                "is_abstract 与 std 对拍失败");
  static_assert(cxx14::has_virtual_destructor<C>::value == std::has_virtual_destructor<S>::value,
                "has_virtual_destructor 与 std 对拍失败");
  static_assert(cxx14::is_standard_layout<C>::value == std::is_standard_layout<S>::value,
                "is_standard_layout 与 std 对拍失败");
  static_assert(cxx14::is_trivial<C>::value == std::is_trivial<S>::value, "is_trivial 与 std 对拍失败");
  /* 1.1.10 收口：MSVC std::pair 在 /std:c++14 下 is_trivially_copyable 为 true，
   * 本库 pair 因用户提供的拷贝赋值固定 false（GCC 6.4 std::pair 亦 false）。
   * 故只要求“本库为真时 std 也为真”，不要求 std 为真时本库为真；pair 的
   * 非平凡拷贝赋值由负向/契约锁定，B6 记录宿主编译器分歧。 */
  static_assert(!cxx14::is_trivially_copyable<C>::value
                    || std::is_trivially_copyable<S>::value,
                "is_trivially_copyable: cxx14 true implies std true (MSVC std::pair quirk)");
  static_assert(cxx14::is_destructible<C>::value == std::is_destructible<S>::value,
                "is_destructible 与 std 对拍失败");
  static_assert(cxx14::is_trivially_destructible<C>::value
                    == std::is_trivially_destructible<S>::value,
                "is_trivially_destructible 与 std 对拍失败");
  static_assert(cxx14::is_nothrow_destructible<C>::value == std::is_nothrow_destructible<S>::value,
                "is_nothrow_destructible 与 std 对拍失败");
  static const bool value = true;
};

// --- 对拍工具 2：是否隐式默认可构造（GCC `__is_implicitly_default_constructible` 同形） ---

template <class T>
struct implicit_default_probe
{
private:
  template <class U> static char sink(const U &);
  template <class U, class = decltype(sink<U>({}))> static std::true_type test(int);
  template <class U> static std::false_type test(...);

public:
  static const bool value = decltype(test<T>(0))::value;
};

// --- 对拍工具 3：pair 默认构造约束矩阵（0 参 is_constructible 族 + 隐式默认探针） ---

template <class C, class S>
struct default_ctor_parity
{
  static_assert(cxx14::is_default_constructible<C>::value
                    == std::is_default_constructible<S>::value,
                "is_default_constructible 与 std 对拍失败");
  // 1.1.10 收口修订：GCC 6.4 stl_pair.h:214-230 `pair()` 无 noexcept，
  // cxx14 同（ndc=false）；宿主 std::pair 的 ndc 是实现细节（libc++=1、
  // libstdc++=0），不再与宿主对拍，固定按 GCC 6.4 基线锁 false。
  static_assert(!cxx14::is_nothrow_default_constructible<C>::value,
                "GCC 6.4 pair() 无 noexcept：is_nothrow_default_constructible 须为 false");
  static_assert(cxx14::is_trivially_default_constructible<C>::value
                    == std::is_trivially_default_constructible<S>::value,
                "is_trivially_default_constructible 与 std 对拍失败");
  static_assert(cxx14::is_constructible<C>::value == std::is_constructible<S>::value,
                "0 参 is_constructible 与 std 对拍失败");
  static_assert(cxx14::is_copy_constructible<C>::value == std::is_copy_constructible<S>::value,
                "is_copy_constructible 与 std 对拍失败");
  static_assert(cxx14::is_copy_assignable<C>::value == std::is_copy_assignable<S>::value,
                "is_copy_assignable 与 std 对拍失败");
  static_assert(implicit_default_probe<C>::value == implicit_default_probe<S>::value,
                "隐式默认可构造 与 std 对拍失败");
  static const bool value = true;
};

// --- 类型属性矩阵实例化（任一断言失败即编译期报错） ---

typedef cxx14::pair<int, int> cx_ii;
typedef std::pair<int, int> std_ii;
typedef cxx14::pair<const int, int> cx_ci;
typedef std::pair<const int, int> std_ci;
typedef cxx14::pair<volatile int, int> cx_vi;
typedef std::pair<volatile int, int> std_vi;
typedef cxx14::pair<const volatile int, int> cx_cvi;
typedef std::pair<const volatile int, int> std_cvi;
typedef cxx14::pair<int &, int> cx_ri;
typedef std::pair<int &, int> std_ri;
typedef cxx14::pair<int, int &> cx_ir;
typedef std::pair<int, int &> std_ir;
typedef cxx14::pair<int &, int &> cx_rr;
typedef std::pair<int &, int &> std_rr;
typedef cxx14::pair<no_default_element, int> cx_nd;
typedef std::pair<no_default_element, int> std_nd;
typedef cxx14::pair<explicit_default_element, int> cx_ed;
typedef std::pair<explicit_default_element, int> std_ed;
typedef cxx14::pair<implicit_default_element, int> cx_id;
typedef std::pair<implicit_default_element, int> std_id;
typedef cxx14::pair<defaulted_default_element, int> cx_dd;
typedef std::pair<defaulted_default_element, int> std_dd;
typedef cxx14::pair<aggregate_element, aggregate_element> cx_ag;
typedef std::pair<aggregate_element, aggregate_element> std_ag;
typedef cxx14::pair<polymorphic_element, int> cx_po;
typedef std::pair<polymorphic_element, int> std_po;
typedef cxx14::pair<final_element, int> cx_fi;
typedef std::pair<final_element, int> std_fi;
typedef cxx14::pair<cxx14::pair<no_default_element, int>, int> cx_nest;
typedef std::pair<std::pair<no_default_element, int>, int> std_nest;
typedef cxx14::pair<move_only_element, int> cx_mo;
typedef std::pair<move_only_element, int> std_mo;

// pair 类型属性对拍
static_assert(type_attr_parity<cx_ii, std_ii>::value, "pair<int,int> 属性对拍失败"); // CONTRACT: utility:1
static_assert(type_attr_parity<cx_ci, std_ci>::value, "pair<const int,int> 属性对拍失败");
static_assert(type_attr_parity<cx_vi, std_vi>::value, "pair<volatile int,int> 属性对拍失败");
static_assert(type_attr_parity<cx_cvi, std_cvi>::value, "pair<const volatile int,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ri, std_ri>::value, "pair<int&,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ir, std_ir>::value, "pair<int,int&> 属性对拍失败");
static_assert(type_attr_parity<cx_rr, std_rr>::value, "pair<int&,int&> 属性对拍失败");
static_assert(type_attr_parity<cx_nd, std_nd>::value, "pair<no_default,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ed, std_ed>::value, "pair<explicit_default,int> 属性对拍失败");
static_assert(type_attr_parity<cx_id, std_id>::value, "pair<implicit_default,int> 属性对拍失败");
static_assert(type_attr_parity<cx_dd, std_dd>::value, "pair<defaulted_default,int> 属性对拍失败");
static_assert(type_attr_parity<cx_ag, std_ag>::value, "pair<aggregate,aggregate> 属性对拍失败");
static_assert(type_attr_parity<cx_po, std_po>::value, "pair<polymorphic,int> 属性对拍失败");
static_assert(type_attr_parity<cx_fi, std_fi>::value, "pair<final,int> 属性对拍失败");
static_assert(type_attr_parity<cx_nest, std_nest>::value, "pair<pair<no_default,int>,int> 属性对拍失败");
// pair<move_only,int> 的 trivially_copyable 为 b6 编译器分歧项，不入通用对拍；其余属性在下文单列

// 元素夹具自身属性对拍（抽象/多态/final/聚合只作为元素属性观察，不实例化 pair）
static_assert(type_attr_parity<abstract_element, abstract_element>::value, "abstract_element 属性对拍失败");
static_assert(type_attr_parity<polymorphic_element, polymorphic_element>::value,
              "polymorphic_element 属性对拍失败");
static_assert(type_attr_parity<final_element, final_element>::value, "final_element 属性对拍失败");
static_assert(type_attr_parity<aggregate_element, aggregate_element>::value,
              "aggregate_element 属性对拍失败");
static_assert(type_attr_parity<move_only_element, move_only_element>::value,
              "move_only_element 属性对拍失败");

// utility 公开设施类型属性对拍
typedef cxx14::piecewise_construct_t cx_pwc;
typedef std::piecewise_construct_t std_pwc;
typedef cxx14::make_integer_sequence<int, 3>::type cx_mis3;
typedef std::make_integer_sequence<int, 3> std_mis3;
typedef cxx14::integer_sequence<int, cx_mis3> cx_is3;
typedef std::integer_sequence<int, 0, 1, 2> std_is3;
typedef cxx14::make_index_sequence<3>::type cx_mks3;
typedef std::make_index_sequence<3> std_mks3;
typedef cxx14::index_sequence<cx_mks3> cx_ixs3;
typedef std::index_sequence<0, 1, 2> std_ixs3;
typedef cxx14::tuple_size<cx_ii> cx_ts;
typedef std::tuple_size<std_ii> std_ts;
typedef cxx14::tuple_element<1, cx_ii> cx_te;
typedef std::tuple_element<1, std_ii> std_te;
typedef cxx14::seq_at<cxx14::make_index_sequence<4>::type, 2> cx_sa;
typedef std::integral_constant<std::size_t, 2> std_sa;

static_assert(type_attr_parity<cx_pwc, std_pwc>::value, "piecewise_construct_t 属性对拍失败"); // CONTRACT: utility:22
static_assert(type_attr_parity<cx_mis3, std_mis3>::value, "make_integer_sequence 属性对拍失败");
static_assert(type_attr_parity<cx_is3, std_is3>::value, "integer_sequence 属性对拍失败"); // CONTRACT: utility:32
static_assert(type_attr_parity<cx_mks3, std_mks3>::value, "make_index_sequence 属性对拍失败"); // CONTRACT: utility:35
static_assert(type_attr_parity<cx_ixs3, std_ixs3>::value, "index_sequence 属性对拍失败"); // CONTRACT: utility:34
static_assert(type_attr_parity<cx_ts, std_ts>::value, "tuple_size<pair> 属性对拍失败");
static_assert(type_attr_parity<cx_te, std_te>::value, "tuple_element<pair> 属性对拍失败");
static_assert(type_attr_parity<cx_sa, std_sa>::value, "seq_at 属性对拍失败"); // CONTRACT: utility:37
static_assert(type_attr_parity<decltype(cxx14::make_pair(1, 2.0)), decltype(std::make_pair(1, 2.0))>::value,
              "make_pair 返回类型属性对拍失败");

// pair 默认构造约束矩阵（BUG-UTILITY-009 修复回归）
static_assert(default_ctor_parity<cx_ii, std_ii>::value, "pair<int,int> 默认构造对拍失败"); // CONTRACT: utility:2
static_assert(default_ctor_parity<cx_ci, std_ci>::value, "pair<const int,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_vi, std_vi>::value, "pair<volatile int,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_ri, std_ri>::value, "pair<int&,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_rr, std_rr>::value, "pair<int&,int&> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_nd, std_nd>::value, "pair<no_default,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_ed, std_ed>::value, "pair<explicit_default,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_id, std_id>::value, "pair<implicit_default,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_dd, std_dd>::value, "pair<defaulted_default,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_ag, std_ag>::value, "pair<aggregate,aggregate> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_fi, std_fi>::value, "pair<final,int> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_nest, std_nest>::value, "pair<嵌套 no_default> 默认构造对拍失败");
static_assert(default_ctor_parity<cx_mo, std_mo>::value, "pair<move_only,int> 默认构造对拍失败");

// 边界：B5 tag 移动载体（不重开；pair<move_only,int> 的移动 trait 本库=0、std=1）
static_assert(!cxx14::is_move_constructible<cx_mo>::value, "B5: 本库 pair<move_only,int> 不可移动构造"); // CONTRACT: utility:B5
static_assert(!cxx14::is_move_assignable<cx_mo>::value, "B5: 本库 pair<move_only,int> 不可移动赋值");
static_assert(std::is_move_constructible<std_mo>::value, "std::pair<move_only,int> 可移动构造（对拍值）");
static_assert(std::is_move_assignable<std_mo>::value, "std::pair<move_only,int> 可移动赋值（对拍值）");
// B6：B5 派生边界——pair<move_only,int> 的 is_trivially_copyable 随宿主编译器口径变化（GCC=0、clang=1），
// 此处只锁定 std/GCC 6.4 参考值（=0）与 B6 成立前提（本库无真实移动构造），不对本库值做恒真断言。
static_assert(!std::is_trivially_copyable<std_mo>::value, "std/GCC 6.4：pair<move_only,int> 非 trivially copyable"); // CONTRACT: utility:B6

// --- 运行时语义断言 ---

// pair 默认构造约束（BUG-UTILITY-009 修复回归）
TEST(UtilityTypeAttrMatrix, PairDefaultCtorConstraintParity)
{
  EXPECT_TRUE(cxx14::is_default_constructible<cx_ii>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<cx_nd>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<cx_ed>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<cx_id>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<cx_dd>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<cx_ri>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<cx_rr>::value);
  EXPECT_FALSE(cxx14::is_constructible<cx_nd>::value);

  // 隐式默认构造探针（"T t = {}" 是否可行）：显式默认构造元素 → pair 默认构造为 explicit
  EXPECT_TRUE(implicit_default_probe<cx_ii>::value);
  EXPECT_TRUE(implicit_default_probe<cx_id>::value);
  EXPECT_TRUE(implicit_default_probe<cx_dd>::value);
  EXPECT_FALSE(implicit_default_probe<cx_ed>::value);
  EXPECT_FALSE(implicit_default_probe<cx_nd>::value);
  EXPECT_FALSE(implicit_default_probe<cx_ri>::value);
  EXPECT_TRUE(implicit_default_probe<cx_ed>::value == implicit_default_probe<std_ed>::value);
  EXPECT_TRUE(implicit_default_probe<cx_nd>::value == implicit_default_probe<std_nd>::value);

  // 运行期默认构造/值初始化：两元素为 0 / 元素默认构造
  cxx14::pair<int, int> def;
  EXPECT_EQ(0, def.first);
  EXPECT_EQ(0, def.second);

  cxx14::pair<implicit_default_element, int> imp;
  EXPECT_EQ(0, imp.first.value);
  EXPECT_EQ(0, imp.second);

  cxx14::pair<defaulted_default_element, int> dd;
  EXPECT_EQ(0, dd.first.value);
  EXPECT_EQ(0, dd.second);

  cxx14::pair<explicit_default_element, int> ex;
  EXPECT_EQ(0, ex.first.value);
  EXPECT_EQ(0, ex.second);

  // 引用元素：默认构造不可用，二参构造绑定原对象
  int target = 11;
  cxx14::pair<int &, int> rf(target, 7);
  EXPECT_EQ(&target, &rf.first);
  EXPECT_EQ(7, rf.second);

  // 嵌套 pair 默认构造
  cxx14::pair<cxx14::pair<int, int>, int> np;
  EXPECT_EQ(0, np.first.first);
  EXPECT_EQ(0, np.first.second);
  EXPECT_EQ(0, np.second);

  // copy-list-init：普通元素与显式默认构造元素（pair 默认构造非 explicit 时可用）
  cxx14::pair<int, int> cl = {3, 4};
  EXPECT_EQ(3, cl.first);
  EXPECT_EQ(4, cl.second);
  cxx14::pair<explicit_default_element, int> cl2 = {explicit_default_element(), 5};
  EXPECT_EQ(0, cl2.first.value);
  EXPECT_EQ(5, cl2.second);
  cxx14::pair<aggregate_element, int> ag = {{1, 2.5}, 7};
  EXPECT_EQ(1, ag.first.a);
  EXPECT_EQ(2.5, ag.first.b);
  EXPECT_EQ(7, ag.second);
}

// 类型属性对拍矩阵（pair 元素形态 + utility 公开设施）
TEST(UtilityTypeAttrMatrix, TypeAttributeParityMatrix)
{
  EXPECT_TRUE((type_attr_parity<cx_ii, std_ii>::value));
  EXPECT_TRUE((type_attr_parity<cx_ri, std_ri>::value));
  EXPECT_TRUE((type_attr_parity<cx_po, std_po>::value));
  EXPECT_TRUE((type_attr_parity<cx_fi, std_fi>::value));
  EXPECT_TRUE((type_attr_parity<cx_pwc, std_pwc>::value));
  EXPECT_TRUE((type_attr_parity<cx_ixs3, std_ixs3>::value));
  EXPECT_TRUE((type_attr_parity<cx_ts, std_ts>::value));

  // pair<move_only,int> 非 tc 属性对拍（tc 见 B6 边界）
  EXPECT_EQ((bool)cxx14::is_empty<cx_mo>::value, (bool)std::is_empty<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_standard_layout<cx_mo>::value,
            (bool)std::is_standard_layout<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_trivial<cx_mo>::value, (bool)std::is_trivial<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_destructible<cx_mo>::value,
            (bool)std::is_destructible<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_trivially_destructible<cx_mo>::value,
            (bool)std::is_trivially_destructible<std_mo>::value);

  // pair<int,int> 的 C++11+ 拷贝赋值是用户提供（GCC 6.4 口径），故本库
  // is_trivially_copyable=false；MSVC std::pair 为 true，属宿主实现差异，
  // 不能作为 parity 断言（B6 边界）。
  EXPECT_FALSE(cxx14::is_trivially_copyable<cx_ii>::value);
  EXPECT_EQ((bool)cxx14::is_trivial<cx_ii>::value, (bool)std::is_trivial<std_ii>::value);
  EXPECT_EQ((bool)cxx14::is_standard_layout<cx_ri>::value,
            (bool)std::is_standard_layout<std_ri>::value);
  EXPECT_EQ((bool)cxx14::is_empty<cx_pwc>::value, (bool)std::is_empty<std_pwc>::value);
  EXPECT_EQ((bool)cxx14::is_abstract<abstract_element>::value,
            (bool)std::is_abstract<abstract_element>::value);
  EXPECT_EQ((bool)cxx14::is_polymorphic<polymorphic_element>::value,
            (bool)std::is_polymorphic<polymorphic_element>::value);
  EXPECT_EQ((bool)cxx14::has_virtual_destructor<polymorphic_element>::value,
            (bool)std::has_virtual_destructor<polymorphic_element>::value);
  EXPECT_FALSE(cxx14::is_polymorphic<cx_ii>::value);
  EXPECT_TRUE(cxx14::is_destructible<cx_ii>::value);
  EXPECT_TRUE(cxx14::is_trivially_destructible<cx_ii>::value);
  EXPECT_TRUE(cxx14::is_nothrow_destructible<cx_ii>::value);
  EXPECT_TRUE(cxx14::is_standard_layout<cx_ii>::value);

  // 序列与 tuple 接口的类型面读取值
  EXPECT_EQ(3u, ((std::size_t)cxx14::integer_sequence<int, cx_mis3>::size));
  EXPECT_EQ(3u, (std::size_t)cxx14::tuple_size<cx_mis3>::value);
  EXPECT_EQ(2u, (std::size_t)cxx14::tuple_size<cx_ii>::value);
  EXPECT_EQ(3u, (std::size_t)cxx14::tuple_size<cx_mks3>::value);
  EXPECT_EQ(2u, ((std::size_t)cxx14::seq_at<cxx14::make_index_sequence<4>::type, 2>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<0, cx_ii>::type, int>::value));
  EXPECT_TRUE((std::is_same<cxx14::tuple_element<1, cx_ii>::type, int>::value));
}

// 边界：B5 tag 移动载体与 B6 派生 trivially_copyable（不重开 B5）
TEST(UtilityTypeAttrMatrix, BoundaryMoveOnlyTagCarrier)
{
  EXPECT_FALSE(cxx14::is_move_constructible<cx_mo>::value); // B5
  EXPECT_FALSE(cxx14::is_move_assignable<cx_mo>::value); // B5
  EXPECT_TRUE(std::is_move_constructible<std_mo>::value); // std 对拍值
  EXPECT_TRUE(std::is_move_assignable<std_mo>::value); // std 对拍值
  EXPECT_FALSE(std::is_trivially_copyable<std_mo>::value); // std/GCC 6.4 参考值

  // 默认构造仍可用（GCC 6.4 约束：无默认元素才禁用）；tag 移动载体路径仍可用
  EXPECT_TRUE(cxx14::is_default_constructible<cx_mo>::value);
  cxx14::pair<move_only_element, int> p;
  p.first.value = 4;
  p.second = 9;
  EXPECT_EQ(4, p.first.value);
  EXPECT_EQ(9, p.second);

  // B6 观察点：std/GCC 6.4 参考值=0；本库值随宿主编译器口径（GCC=0、clang=1）见契约 §15 B6
  EXPECT_FALSE(std::is_trivially_copyable<std_mo>::value);
  EXPECT_EQ((bool)cxx14::is_trivially_copyable<move_only_element>::value,
            (bool)std::is_trivially_copyable<move_only_element>::value);
}

} // namespace
