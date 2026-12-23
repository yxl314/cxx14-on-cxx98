// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tests/cxx14/utility/utility_cxx14_decl_link_test.cpp
//
// utility · 1.1.9「声明与链接」回归（C++14 档，只含公开聚合头）：
//   P0-1 `piecewise_construct_t` 默认构造在 C++11+ 按 [pair.piecewise] /
//        GCC 6.4 stl_pair.h:75-79 为 `explicit ... = default`：平凡默认构造、
//        平凡可拷贝、隐式 constexpr、noexcept；此前用户提供 `{}` 使默认构造
//        非平凡，本测试以宿主 std 为 oracle 锁定声明面；
//   P0-2 `pair` 拷贝构造/拷贝赋值在 C++11+ 对齐 GCC 6.4 stl_pair.h:288-289 /
//        362-378 语义：`pair<int,int>`/引用元素/const 首元素/不可拷贝/
//        不可赋值元素六类元素的 trait 与 std 逐项对拍；const 首元素 pair 的
//        拷贝赋值删除（由负向 neg_cxx14_pair_copy_assign_deleted 锁定）；
//   P0-3 1.1.5 B-1/B-2 已登记项不回退：条件 noexcept 载体（NMA 的 cxx14=false，
//        对应 std=true 属 B-1）与 tag 移动载体（native move-only 元素的
//        MC/MA 在 cxx14=false，对应 std=true 属 B-2）保持原状；
//   P0-4 `index_sequence::size` / `seq_at<...>::value` 类外定义跨 TU 单一地址
//        （ODR）；`integer_sequence::size` 静态数据成员载体（1.1.6 B#32）不变；
//        `piecewise_construct` 在 C++14 档保持内部链接（每 TU 一份 const 对象，
//        与 GCC 6.4 一致），不变成跨 TU 共享实体。
//
// 跨 TU 声明见同目录 utility_cxx14_decl_link_test_tu2.cpp（随 <stem>_*.cpp
// 自动链入；只含公开聚合头 <cxx14/utility/utility.hpp> 与标准头）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace utility_cxx14_decl_link_test
{

typedef cxx14::make_index_sequence<4>::type index_enc;
typedef cxx14::index_sequence<index_enc> index_seq;
typedef cxx14::make_integer_sequence<int, 3>::type int_enc;

// 不可拷贝元素（删除拷贝构造/赋值；默认构造与 int 构造可用）。
struct non_copy_element
{
  non_copy_element() : value(0) {}
  explicit non_copy_element(int v) : value(v) {}
  non_copy_element(const non_copy_element &) = delete;
  non_copy_element &operator=(const non_copy_element &) = delete;

  int value;
};

// 可拷贝构造、不可赋值元素（拷贝赋值删除）。
struct non_assign_element
{
  non_assign_element() : value(0) {}
  explicit non_assign_element(int v) : value(v) {}
  non_assign_element(const non_assign_element &) = default;
  non_assign_element &operator=(const non_assign_element &) = delete;

  int value;
};

// C++14 原生 move-only 元素（无 tag 载体接口）：用于锁定 1.1.5 B-2 的
// “move 走 tag 载体”现状（std 的 pair(pair&&)=default 可隐式移动，本库不能）。
struct native_move_only
{
  native_move_only() : value(0) {}
  explicit native_move_only(int v) : value(v) {}
  native_move_only(native_move_only &&other) : value(other.value)
  {
    other.value = -1;
  }
  native_move_only &operator=(native_move_only &&other)
  {
    value = other.value;
    other.value = -1;
    return *this;
  }
  native_move_only(const native_move_only &) = delete;
  native_move_only &operator=(const native_move_only &) = delete;

  int value;
};

// 以 cxx14::tag<T> 为载体移动的元素（本库 C++98 兼容移动模型；运行期
// tag 构造/移动测试用；与 _tu2.cpp 中的定义 ODR 一致）。
struct tag_move_only
{
  tag_move_only() : value(0) {}
  explicit tag_move_only(int v) : value(v) {}
  explicit tag_move_only(const cxx14::tag<tag_move_only> &marker)
    : value(marker.get().value)
  {
    marker.get().value = -1;
  }
  tag_move_only &operator=(const cxx14::tag<tag_move_only> &marker)
  {
    value = marker.get().value;
    marker.get().value = -1;
    return *this;
  }
  tag_move_only(const tag_move_only &) = delete;
  tag_move_only &operator=(const tag_move_only &) = delete;

  int value;
};

typedef cxx14::piecewise_construct_t dl_pwc;
typedef cxx14::pair<int, int> dl_ip;
typedef cxx14::pair<const int, int> dl_cip;
typedef cxx14::pair<int &, int> dl_rip;
typedef cxx14::pair<non_copy_element, int> dl_ncp;
typedef cxx14::pair<non_assign_element, int> dl_nap;
typedef cxx14::pair<native_move_only, int> dl_mop;
typedef std::pair<native_move_only, int> std_mop;

// ---- 跨 TU 声明（实现见 utility_cxx14_decl_link_test_tu2.cpp）----------
const void *tu2_piecewise_construct_address();
const std::type_info *tu2_piecewise_construct_typeinfo();
const std::type_info *tu2_pair_int_typeinfo();
const std::type_info *tu2_index_seq_typeinfo();
const void *tu2_index_seq_size_address();
const void *tu2_seq_at_value_address();
std::size_t tu2_index_seq_size_value();
std::size_t tu2_seq_at_value();
int tu2_int_seq_at1_value();
int &(*tu2_get0_function())(cxx14::pair<int, int> &);
int tu2_get0_read(cxx14::pair<int, int> &p);
int tu2_get_by_type_read(cxx14::pair<long, int> &p);
cxx14::pair<int, int> tu2_make_pair_value(int a, int b);
int tu2_tag_move_value(int seed);

// =========================================================================
// P0-1：piecewise_construct_t 声明面（C++11+ `explicit = default`）
// =========================================================================
static_assert(std::is_default_constructible<dl_pwc>::value,
              "piecewise_construct_t 应可默认构造");
static_assert(cxx14::is_default_constructible<dl_pwc>::value,
              "cxx14 trait 应可默认构造");
static_assert(std::is_trivially_default_constructible<dl_pwc>::value,
              "P0-1：piecewise_construct_t 应平凡默认构造（GCC 6.4 = default）");
static_assert(cxx14::is_trivially_default_constructible<dl_pwc>::value,
              "P0-1：cxx14::is_trivially_default_constructible 与 std 一致");
static_assert(std::is_trivially_constructible<dl_pwc>::value,
              "P0-1：piecewise_construct_t 应平凡可构造（零参）");
static_assert(cxx14::is_trivially_constructible<dl_pwc>::value,
              "P0-1：cxx14::is_trivially_constructible 与 std 一致");
static_assert(std::is_nothrow_default_constructible<dl_pwc>::value,
              "P0-1：piecewise_construct_t 默认构造应 noexcept");
static_assert(cxx14::is_nothrow_default_constructible<dl_pwc>::value,
              "P0-1：cxx14::is_nothrow_default_constructible 与 std 一致");
static_assert(std::is_trivially_copyable<dl_pwc>::value,
              "P0-1：piecewise_construct_t 应平凡可拷贝");
static_assert(std::is_standard_layout<dl_pwc>::value,
              "P0-1：piecewise_construct_t 应标准布局");
static_assert(std::is_empty<dl_pwc>::value,
              "P0-1：piecewise_construct_t 应为空类");
static_assert(std::is_literal_type<dl_pwc>::value,
              "P0-1：piecewise_construct_t 应为字面类型（隐式 constexpr）");
static_assert(!std::is_constructible<dl_pwc, int>::value,
              "piecewise_construct_t 不得由 int 构造");
static_assert(!std::is_convertible<int, dl_pwc>::value,
              "piecewise_construct_t 不得由 int 隐式转换");
static_assert(
    std::is_same<decltype(cxx14::piecewise_construct), const dl_pwc>::value,
    "piecewise_construct 类型应为 const piecewise_construct_t");

// =========================================================================
// P0-2：pair 拷贝构造/拷贝赋值（C++11+ 对齐 GCC 6.4 的 default 语义）
// =========================================================================
// pair<int,int>：非 const 元素；平凡拷贝构造 + 条件形参拷贝赋值（非平凡、
// 非 noexcept，与 std/GCC 的条件形参载体一致）。
static_assert(std::is_copy_constructible<dl_ip>::value,
              "pair<int,int> 应可拷贝构造");
static_assert(cxx14::is_copy_constructible<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 可拷贝构造");
static_assert(std::is_trivially_copy_constructible<dl_ip>::value,
              "P0-2：pair<int,int> 应平凡拷贝构造（GCC 6.4 stl_pair.h:288）");
static_assert(cxx14::is_trivially_copy_constructible<dl_ip>::value,
              "P0-2：cxx14::is_trivially_copy_constructible 与 std 一致");
static_assert(std::is_nothrow_copy_constructible<dl_ip>::value,
              "P0-2：pair<int,int> 拷贝构造应 noexcept");
static_assert(cxx14::is_nothrow_copy_constructible<dl_ip>::value,
              "P0-2：cxx14::is_nothrow_copy_constructible 与 std 一致");
static_assert(std::is_copy_assignable<dl_ip>::value,
              "pair<int,int> 应可拷贝赋值");
static_assert(cxx14::is_copy_assignable<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 可拷贝赋值");
static_assert(!std::is_trivially_copy_assignable<dl_ip>::value,
              "pair 拷贝赋值为用户提供（GCC 6.4 条件形参），非平凡");
static_assert(!cxx14::is_trivially_copy_assignable<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 拷贝赋值非平凡");
static_assert(!std::is_nothrow_copy_assignable<dl_ip>::value,
              "GCC 6.4 pair 拷贝赋值非条件 noexcept（1.1.5 B-1 载体）");
static_assert(!cxx14::is_nothrow_copy_assignable<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 拷贝赋值非 noexcept");
static_assert(std::is_move_constructible<dl_ip>::value,
              "pair<int,int> 应可从右值构造（经 const pair&）");
static_assert(cxx14::is_move_constructible<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 可从右值构造");
static_assert(std::is_trivially_move_constructible<dl_ip>::value,
              "pair<int,int> 平凡移动构造（= default 拷贝构造承接右值）");
static_assert(cxx14::is_trivially_move_constructible<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 平凡移动构造");
static_assert(std::is_nothrow_move_constructible<dl_ip>::value,
              "pair<int,int> 不抛移动构造");
static_assert(cxx14::is_nothrow_move_constructible<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 不抛移动构造");
static_assert(std::is_move_assignable<dl_ip>::value,
              "pair<int,int> 应可移动赋值（经拷贝赋值）");
static_assert(cxx14::is_move_assignable<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 可移动赋值");
static_assert(!std::is_trivially_move_assignable<dl_ip>::value,
              "pair 移动赋值为用户提供载体，非平凡");
static_assert(!cxx14::is_trivially_move_assignable<dl_ip>::value,
              "cxx14 trait 一致：pair<int,int> 移动赋值非平凡");
static_assert(!cxx14::is_nothrow_move_assignable<dl_ip>::value,
              "1.1.5 B-1：pair 移动赋值非条件 noexcept（不回退）");

// pair<const int,int>：拷贝构造平凡且不抛；拷贝/移动赋值删除。
static_assert(std::is_copy_constructible<dl_cip>::value,
              "pair<const int,int> 应可拷贝构造");
static_assert(cxx14::is_copy_constructible<dl_cip>::value,
              "cxx14 trait 一致：pair<const int,int> 可拷贝构造");
static_assert(std::is_trivially_copy_constructible<dl_cip>::value,
              "P0-2：pair<const int,int> 应平凡拷贝构造");
static_assert(cxx14::is_trivially_copy_constructible<dl_cip>::value,
              "P0-2：cxx14 trait 一致：pair<const int,int> 平凡拷贝构造");
static_assert(std::is_nothrow_copy_constructible<dl_cip>::value,
              "P0-2：pair<const int,int> 拷贝构造应 noexcept");
static_assert(cxx14::is_nothrow_copy_constructible<dl_cip>::value,
              "P0-2：cxx14 trait 一致：pair<const int,int> 拷贝构造 noexcept");
static_assert(std::is_trivially_move_constructible<dl_cip>::value,
              "P0-2：pair<const int,int> 平凡移动构造（= default 拷贝构造）");
static_assert(cxx14::is_trivially_move_constructible<dl_cip>::value,
              "P0-2：cxx14 trait 一致：pair<const int,int> 平凡移动构造");
static_assert(!std::is_copy_assignable<dl_cip>::value,
              "P0-2：pair<const int,int> 拷贝赋值应删除（const 首元素）");
static_assert(!cxx14::is_copy_assignable<dl_cip>::value,
              "P0-2：cxx14 trait 一致：pair<const int,int> 拷贝赋值删除");
static_assert(!std::is_move_assignable<dl_cip>::value,
              "P0-2：pair<const int,int> 移动赋值应删除");
static_assert(!cxx14::is_move_assignable<dl_cip>::value,
              "P0-2：cxx14 trait 一致：pair<const int,int> 移动赋值删除");

// pair<int&,int>：引用首元素；拷贝构造平凡不抛、拷贝/移动赋值可用（非平凡）。
static_assert(std::is_trivially_copy_constructible<dl_rip>::value,
              "P0-2：pair<int&,int> 应平凡拷贝构造");
static_assert(cxx14::is_trivially_copy_constructible<dl_rip>::value,
              "P0-2：cxx14 trait 一致：pair<int&,int> 平凡拷贝构造");
static_assert(std::is_nothrow_copy_constructible<dl_rip>::value,
              "P0-2：pair<int&,int> 拷贝构造应 noexcept");
static_assert(cxx14::is_nothrow_copy_constructible<dl_rip>::value,
              "P0-2：cxx14 trait 一致：pair<int&,int> 拷贝构造 noexcept");
static_assert(std::is_copy_assignable<dl_rip>::value,
              "pair<int&,int> 应可拷贝赋值（写入 referent，不重新绑定）");
static_assert(cxx14::is_copy_assignable<dl_rip>::value,
              "cxx14 trait 一致：pair<int&,int> 可拷贝赋值");
static_assert(!std::is_trivially_copy_assignable<dl_rip>::value,
              "pair<int&,int> 拷贝赋值用户提供（条件形参），非平凡");
static_assert(!cxx14::is_trivially_copy_assignable<dl_rip>::value,
              "cxx14 trait 一致：pair<int&,int> 拷贝赋值非平凡");
static_assert(std::is_move_assignable<dl_rip>::value,
              "pair<int&,int> 应可移动赋值（经拷贝赋值）");
static_assert(cxx14::is_move_assignable<dl_rip>::value,
              "cxx14 trait 一致：pair<int&,int> 可移动赋值");

// pair<non_copy_element,int>：不可拷贝构造/赋值（拷贝构造 = default 隐式删除）。
static_assert(!std::is_copy_constructible<dl_ncp>::value,
              "pair<不可拷贝元素,int> 不得可拷贝构造");
static_assert(!cxx14::is_copy_constructible<dl_ncp>::value,
              "cxx14 trait 一致：pair<不可拷贝元素,int> 不可拷贝构造");
static_assert(!std::is_move_constructible<dl_ncp>::value,
              "pair<不可拷贝元素,int> 不得可移动构造");
static_assert(!cxx14::is_move_constructible<dl_ncp>::value,
              "cxx14 trait 一致：pair<不可拷贝元素,int> 不可移动构造");
static_assert(!std::is_copy_assignable<dl_ncp>::value,
              "pair<不可拷贝元素,int> 不得可拷贝赋值");
static_assert(!cxx14::is_copy_assignable<dl_ncp>::value,
              "cxx14 trait 一致：pair<不可拷贝元素,int> 不可拷贝赋值");

// pair<non_assign_element,int>：可拷贝构造（平凡不抛），不可赋值。
static_assert(std::is_trivially_copy_constructible<dl_nap>::value,
              "pair<不可赋值元素,int> 应平凡拷贝构造");
static_assert(cxx14::is_trivially_copy_constructible<dl_nap>::value,
              "cxx14 trait 一致：pair<不可赋值元素,int> 平凡拷贝构造");
static_assert(std::is_nothrow_copy_constructible<dl_nap>::value,
              "pair<不可赋值元素,int> 拷贝构造应 noexcept");
static_assert(cxx14::is_nothrow_copy_constructible<dl_nap>::value,
              "cxx14 trait 一致：pair<不可赋值元素,int> 拷贝构造 noexcept");
static_assert(!std::is_copy_assignable<dl_nap>::value,
              "pair<不可赋值元素,int> 不得可拷贝赋值");
static_assert(!cxx14::is_copy_assignable<dl_nap>::value,
              "cxx14 trait 一致：pair<不可赋值元素,int> 不可拷贝赋值");
static_assert(!std::is_move_assignable<dl_nap>::value,
              "pair<不可赋值元素,int> 不得可移动赋值");
static_assert(!cxx14::is_move_assignable<dl_nap>::value,
              "cxx14 trait 一致：pair<不可赋值元素,int> 不可移动赋值");

// pair<native_move_only,int>：1.1.5 B-2 tag 移动载体（不回退）。
// std 的 pair(pair&&)=default 使 MC/MA 为真；本库移动必须显式经 tag 载体，
// native move-only 元素无可用的 tag 移动构造，故 cxx14 MC/MA 为假。
static_assert(std::is_copy_constructible<dl_mop>::value ==
                  cxx14::is_copy_constructible<dl_mop>::value,
              "B-2：native move-only 元素下拷贝构造 trait 与 std 一致（均假）");
static_assert(!cxx14::is_copy_constructible<dl_mop>::value,
              "B-2：pair<native_move_only,int> 不可拷贝构造");
static_assert(!cxx14::is_copy_assignable<dl_mop>::value,
              "B-2：pair<native_move_only,int> 不可拷贝赋值");
static_assert(std::is_move_constructible<std_mop>::value,
              "std oracle：pair<native_move_only,int> 经 pair(pair&&) 可移动构造");
static_assert(!cxx14::is_move_constructible<dl_mop>::value,
              "1.1.5 B-2：cxx14 pair 移动走 tag 载体，native move-only 元素不可移动构造");
static_assert(std::is_move_assignable<std_mop>::value,
              "std oracle：pair<native_move_only,int> 可移动赋值");
static_assert(!cxx14::is_move_assignable<dl_mop>::value,
              "1.1.5 B-2：cxx14 pair 移动走 tag 载体，native move-only 元素不可移动赋值");

// =========================================================================
// 运行期测试
// =========================================================================

// CONTRACT: utility:22
// CONTRACT: utility:4
TEST(UtilityCxx14DeclLink, PiecewiseConstructTypeTraitsMatchStd)
{
  // 隐式 constexpr：默认构造与复制构造均可在常量表达式求值中使用。
  constexpr dl_pwc tag_default = dl_pwc();
  constexpr dl_pwc tag_copy(tag_default);
  (void)tag_copy;

  EXPECT_TRUE(std::is_default_constructible<dl_pwc>::value);
  EXPECT_TRUE(std::is_trivially_default_constructible<dl_pwc>::value);
  EXPECT_TRUE(std::is_trivially_constructible<dl_pwc>::value);
  EXPECT_TRUE(std::is_nothrow_default_constructible<dl_pwc>::value);
  EXPECT_TRUE(std::is_trivially_copyable<dl_pwc>::value);
  EXPECT_TRUE(std::is_standard_layout<dl_pwc>::value);
  EXPECT_TRUE(std::is_empty<dl_pwc>::value);
  EXPECT_TRUE(std::is_literal_type<dl_pwc>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<dl_pwc>::value);
  EXPECT_TRUE(cxx14::is_trivially_constructible<dl_pwc>::value);
  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<dl_pwc>::value);
  EXPECT_EQ(1u, sizeof(dl_pwc));
  EXPECT_EQ(1u, static_cast<std::size_t>(alignof(dl_pwc)));
  EXPECT_TRUE((std::is_same<decltype(cxx14::piecewise_construct),
                           const dl_pwc>::value));

  // 对象可默认构造并经引用传递；常量对象地址可用且非空。
  dl_pwc local_tag;
  const dl_pwc &const_ref = cxx14::piecewise_construct;
  EXPECT_EQ(static_cast<const void *>(&local_tag),
            static_cast<const void *>(&local_tag));
  EXPECT_NE(static_cast<const void *>(0), static_cast<const void *>(&const_ref));
  EXPECT_NE(static_cast<const void *>(0),
            static_cast<const void *>(&cxx14::piecewise_construct));
}

// CONTRACT: utility:22
TEST(UtilityCxx14DeclLink, PiecewiseConstantCrossTuTypeAndLinkage)
{
  const void *local_constant =
      static_cast<const void *>(&cxx14::piecewise_construct);
  const void *remote_constant = tu2_piecewise_construct_address();

  EXPECT_NE(static_cast<const void *>(0), local_constant);
  EXPECT_NE(static_cast<const void *>(0), remote_constant);

  // C++14 档：支持头以 `static constexpr const piecewise_construct_t
  // piecewise_construct` 定义（内部链接，每 TU 一份 const 对象），与 GCC 6.4
  // C++14 namespace-scope constexpr 对象的内部链接一致；两 TU 各自取址得到
  // 不同完整对象（不能退化为 C++17 inline 变量式的跨 TU 单一实体）。
  EXPECT_NE(local_constant, remote_constant);

  EXPECT_EQ(&typeid(cxx14::piecewise_construct_t),
            tu2_piecewise_construct_typeinfo());
  EXPECT_EQ(&typeid(cxx14::pair<int, int>), tu2_pair_int_typeinfo());
  EXPECT_EQ(&typeid(index_seq), tu2_index_seq_typeinfo());
}

// CONTRACT: utility:32
// CONTRACT: utility:37
TEST(UtilityCxx14DeclLink, IntegerSequenceStaticMembersOdrUseAcrossTu)
{
  // index_sequence<make_index_sequence<4>::type>：size 为基类
  // integer_sequence::size 的 static const 数据成员（1.1.6 B#32 载体）。
  EXPECT_EQ(static_cast<std::size_t>(4), index_seq::size);
  EXPECT_EQ(static_cast<std::size_t>(4), tu2_index_seq_size_value());
  EXPECT_EQ(static_cast<const void *>(&index_seq::size),
            tu2_index_seq_size_address());

  // seq_at<编码,I>::value：类外定义的静态常量，跨 TU 单一定义/单一地址。
  EXPECT_EQ(static_cast<std::size_t>(2),
            static_cast<std::size_t>(cxx14::seq_at<index_enc, 2>::value));
  EXPECT_EQ(static_cast<std::size_t>(2), tu2_seq_at_value());
  EXPECT_EQ(static_cast<const void *>(&cxx14::seq_at<index_enc, 2>::value),
            tu2_seq_at_value_address());

  // signed 整数序列（make_integer_sequence<int,3>）第 1 项。
  EXPECT_EQ(1, (cxx14::seq_at<int_enc, 1>::value));
  EXPECT_EQ(1, tu2_int_seq_at1_value());
  EXPECT_EQ(static_cast<std::size_t>(3), (cxx14::tuple_size<int_enc>::value));
}

// CONTRACT: utility:4
// CONTRACT: utility:7
TEST(UtilityCxx14DeclLink, PairCopyConstructionAndAssignmentRuntime)
{
  // 平凡拷贝构造（= default）与条件形参拷贝赋值可用。
  dl_ip a(11, 22);
  dl_ip b(a);
  EXPECT_EQ(11, b.first);
  EXPECT_EQ(22, b.second);

  dl_ip c(0, 0);
  c = a;
  EXPECT_EQ(11, c.first);
  EXPECT_EQ(22, c.second);

  // const 首元素 pair：拷贝构造可用（从同型左值 / 右值）。
  dl_cip cip(5, 6);
  dl_cip cip_copy(cip);
  EXPECT_EQ(5, cip_copy.first);
  EXPECT_EQ(6, cip_copy.second);

  // 引用首元素：拷贝构造绑定同一 referent；拷贝赋值写入 referent（不重绑定）。
  int x = 7;
  int y = 8;
  dl_rip r(x, 3);
  dl_rip rc(r);
  EXPECT_EQ(&x, &rc.first);
  EXPECT_EQ(3, rc.second);

  dl_rip r2(y, 4);
  rc = r2;
  EXPECT_EQ(&x, &rc.first);
  EXPECT_EQ(y, x);
  EXPECT_EQ(4, rc.second);

  // 不可赋值元素 pair 可拷贝构造。
  non_assign_element na(9);
  dl_nap nap(na, 10);
  dl_nap nap_copy(nap);
  EXPECT_EQ(9, nap_copy.first.value);
  EXPECT_EQ(10, nap_copy.second);
}

// CONTRACT: utility:9
// CONTRACT: utility:25
TEST(UtilityCxx14DeclLink, TagMoveCarrierNotRegressedByDefaultedCopy)
{
  // 1.1.5 B-2：move 仍走 tag 载体；拷贝构造改 `= default` 后 tag 构造/移动
  // 路径不变（不可拷贝但可 tag 移动的元素可构造 pair，源被标记搬走）。
  tag_move_only src(9);
  cxx14::tag<tag_move_only> marker(src);
  cxx14::pair<tag_move_only, int> p(marker, 3);
  EXPECT_EQ(9, p.first.value);
  EXPECT_EQ(3, p.second);
  EXPECT_EQ(-1, src.value);

  // 跨 TU 走同一 tag 载体路径（tu2 内构造并读回编码值）。
  EXPECT_EQ(9 * 100 + 3 + 1, tu2_tag_move_value(9));
  EXPECT_EQ(0 * 100 + 3 + 1, tu2_tag_move_value(0));
}

// CONTRACT: utility:17
// CONTRACT: utility:41
// CONTRACT: utility:21
TEST(UtilityCxx14DeclLink, GetMakePairAndFunctionIdentityAcrossTu)
{
  dl_ip p(11, 22);
  EXPECT_EQ(11, tu2_get0_read(p));
  EXPECT_EQ(11, cxx14::get<0>(p));
  EXPECT_EQ(22, cxx14::get<1>(p));

  // by-type get：对 int/int 特化与 std 一样在显式 get<int> 下二义（故用
  // pair<long,int> 经第二元素类型取回 int）；cxx14 与 std 均接受该调用。
  cxx14::pair<long, int> lp(100L, 7);
  std::pair<long, int> sp(100L, 7);
  EXPECT_EQ(7, tu2_get_by_type_read(lp));
  EXPECT_EQ(7, cxx14::get<int>(lp));
  EXPECT_EQ(7, std::get<int>(sp));

  // get<0,int,int> 模板实体跨 TU 同一函数地址。
  int &(*local_get0)(dl_ip &) =
      static_cast<int &(*)(dl_ip &)>(&cxx14::get<0, int, int>);
  EXPECT_EQ(local_get0, tu2_get0_function());
  dl_ip *pp = &p;
  EXPECT_EQ(11, local_get0(*pp));

  // make_pair 在另一 TU 构造的值与类型。
  dl_ip made = tu2_make_pair_value(5, 6);
  EXPECT_EQ(5, made.first);
  EXPECT_EQ(6, made.second);
  EXPECT_EQ(5, cxx14::get<0>(made));
  EXPECT_EQ(6, cxx14::get<1>(made));
}

} // namespace utility_cxx14_decl_link_test
