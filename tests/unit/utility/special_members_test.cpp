// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：pair / get 特殊成员、delete/default 边界与访问控制
// （1.1.3 特殊成员-delete-default-访问控制轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.3/utility.md）：
//   * pair 特殊成员：默认构造（值初始化）、拷贝构造、拷贝赋值（返回 pair&、
//     自赋值、链式）、引用元素拷贝/赋值写穿 referent、const 元素拷贝构造；
//   * 特殊成员约束边界：元素不可拷贝 → pair 拷贝构造/赋值不可用（traits 为假，
//     与 C++14 条件删除语义一致）；const 元素不可赋值；引用元素可拷贝且可赋值；
//   * 移动载体（C++98 tag）：move-only 元素的 pair tag 移动构造/赋值（C++14
//     pair(pair&&)/operator=(pair&&) 的 C++98 载体）；
//   * 访问控制：pair::first/second 公开可读写、first_type/second_type 公开、
//     可派生；piecewise_construct_t / piecewise_construct 公开；tuple_size /
//     tuple_element / get / swap 公开可访问；
//   * piecewise / 序列类型特殊成员：轻量空类型、可平凡拷贝、explicit 默认构造、
//     integer_sequence / make_index_sequence 的空/平凡/默认构造。
//
// 契约行：utility #1/#2/#3/#4（pair 类型/构造/拷贝/约束）、#7/#8（赋值）、
// #9/#13（tag 移动载体）、#14（free swap）、#15/#16（tuple 接口）、#22（piecewise）、
// #32/#37（integer_sequence / seq_at）、#41（按类型 get）。
// 仅使用公开聚合头 <cxx14/utility/utility.hpp>、<cxx14/type_traits/type_traits.hpp>
// 与宿主 C++98 标准库；无平台/编译器/标准分支。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>

#include "unit/utility/support_utility.hpp"

namespace
{

// 拷贝被私有化封闭的元素：用于验证 pair 拷贝构造/赋值的约束（C++14 中对应
// = delete 的拷贝特殊成员；pair 应不可拷贝/不可拷贝赋值）。
class copy_sealed
{
public:
  copy_sealed() : value(0) {}
  explicit copy_sealed(int value_) : value(value_) {}

  int value;

private:
  copy_sealed(const copy_sealed &);
  copy_sealed &operator=(const copy_sealed &);
};

// 从 pair 派生（访问继承的公开成员）。
class derived_pair : public cxx14::pair<int, int>
{
public:
  derived_pair(int first_value, int second_value)
    : cxx14::pair<int, int>(first_value, second_value)
  {
  }

  int sum() const { return this->first + this->second; }
};

} // namespace

// CONTRACT: utility:1
// CONTRACT: utility:2
// CONTRACT: utility:3
TEST(UtilitySpecialMembers, PairCopyAndAssignment)
{
  // 默认构造：值初始化元素（C++14 pair() 语义）。
  cxx14::pair<int, long> default_pair;
  EXPECT_EQ(0, default_pair.first);
  EXPECT_EQ(0L, default_pair.second);

  // 拷贝构造 + 拷贝赋值（赋值返回 pair&，支持链式）。
  cxx14::pair<int, std::string> source(7, "seven");
  cxx14::pair<int, std::string> copied(source);
  EXPECT_EQ(7, copied.first);
  EXPECT_EQ("seven", copied.second);

  cxx14::pair<int, std::string> assigned;
  cxx14::pair<int, std::string> &assign_result = (assigned = copied);
  EXPECT_EQ(&assigned, &assign_result);
  EXPECT_EQ(7, assigned.first);
  EXPECT_EQ("seven", assigned.second);

  // 链式赋值：a = b = c 返回最左对象的引用。
  cxx14::pair<int, int> a(1, 2), b(3, 4), c(5, 6);
  a = b = c;
  EXPECT_EQ(5, a.first);
  EXPECT_EQ(6, a.second);
  EXPECT_EQ(5, b.first);
  EXPECT_EQ(6, b.second);

  // 自赋值保持值不变。
  a = a;
  EXPECT_EQ(5, a.first);
  EXPECT_EQ(6, a.second);

  // 引用元素：拷贝/赋值写穿同一 referent（C++14 引用成员赋值语义）。
  int x = 10;
  int y = 20;
  cxx14::pair<int &, int> ref_source(x, 2);
  cxx14::pair<int &, int> ref_copy(ref_source);
  EXPECT_EQ(&x, &ref_copy.first);
  ref_copy.second = 22;
  EXPECT_EQ(22, ref_copy.second);

  cxx14::pair<int &, int> ref_target(y, 3);
  ref_target = ref_source;
  EXPECT_EQ(10, x);
  EXPECT_EQ(10, y);          // 赋值写穿 referent（y 被改成 x 的值）
  EXPECT_EQ(10, ref_target.first);
  EXPECT_EQ(2, ref_target.second);

  // const 元素：可拷贝构造；拷贝赋值不可用（由约束 trait 锁定，见下一 TEST）。
  cxx14::pair<const int, int> const_key_source(31, 32);
  cxx14::pair<const int, int> const_key_copy(const_key_source);
  EXPECT_EQ(31, const_key_copy.first);
  EXPECT_EQ(32, const_key_copy.second);

  // 成员 swap / 自由 swap（公开特殊成员）。
  cxx14::pair<int, int> left(1, 2), right(3, 4);
  left.swap(right);
  EXPECT_EQ(3, left.first);
  EXPECT_EQ(4, left.second);
  EXPECT_EQ(1, right.first);
  EXPECT_EQ(2, right.second);
  cxx14::swap(left, right);
  EXPECT_EQ(1, left.first);
  EXPECT_EQ(2, left.second);
  EXPECT_EQ(3, right.first);
  EXPECT_EQ(4, right.second);
}

// CONTRACT: utility:4
// CONTRACT: utility:7
// CONTRACT: utility:8
TEST(UtilitySpecialMembers, PairCopyConstraintBoundary)
{
  // 默认构造：元素可默认构造时 pair 可默认构造。
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<cxx14::pair<int, int> >::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_default_constructible<
                 cxx14::pair<copy_sealed, int> >::value));

  // 元素不可拷贝（私有拷贝）→ pair 拷贝构造/拷贝赋值不可用（C++14 中等价于
  // 隐式删除的拷贝特殊成员；cxx14 以条件形参 SFINAE 表达，traits 为假）。
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_constructible<
                  cxx14::pair<copy_sealed, int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_assignable<
                  cxx14::pair<copy_sealed, int> >::value));

  // const 元素：可拷贝构造、不可拷贝赋值。
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::pair<const int, int> >::value));
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_assignable<
                  cxx14::pair<const int, int> >::value));

  // 引用元素：可拷贝构造、可拷贝赋值（赋值写穿 referent）。
  EXPECT_TRUE((cxx14::is_copy_constructible<
                 cxx14::pair<int &, int> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<
                 cxx14::pair<int &, int> >::value));

  // 普通元素：可拷贝构造、可拷贝赋值。
  EXPECT_TRUE((cxx14::is_copy_constructible<cxx14::pair<int, int> >::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<cxx14::pair<int, int> >::value));

  // 布局/析构属性：pair 为无虚函数的标准布局类型，析构平凡。
  EXPECT_TRUE((cxx14::is_trivially_destructible<cxx14::pair<int, int> >::value));
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_standard_layout<cxx14::pair<int, int> >::value));
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::pair<int, int> >::value));
  EXPECT_FALSE((cxx14::is_polymorphic<cxx14::pair<std::string, int> >::value));
}

// CONTRACT: utility:9
// CONTRACT: utility:13
TEST(UtilitySpecialMembers, PairTagCarrierMoveSpecialMembers)
{
  // move-only 元素：拷贝特殊成员不可用；移动经 C++98 tag 载体（C++14
  // pair(pair&&)/operator=(pair&&) 的等价入口，契约 #9/#13）。
  CXX14_EXPECT_TRAIT_FALSE((cxx14::is_copy_constructible<
                  cxx14::pair<utility_test::move_only, int> >::value));

  utility_test::move_only first_element(71);
  cxx14::tag<utility_test::move_only> first_tag(first_element);
  cxx14::pair<utility_test::move_only, int> source(first_tag, 5);
  EXPECT_EQ(71, source.first.value);

  // tag 移动构造：元素被搬空（源 -1），目标获得值。
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > moved_tag(source);
  cxx14::pair<utility_test::move_only, int> moved(moved_tag);
  EXPECT_EQ(71, moved.first.value);
  EXPECT_EQ(5, moved.second);
  EXPECT_EQ(-1, source.first.value);

  // tag 移动赋值：目标元素被搬空后获得源值。
  utility_test::move_only target_element(99);
  cxx14::tag<utility_test::move_only> target_tag(target_element);
  cxx14::pair<utility_test::move_only, int> target(target_tag, 6);
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > assign_tag(moved);
  target = assign_tag;
  EXPECT_EQ(71, target.first.value);
  EXPECT_EQ(5, target.second);
}

// CONTRACT: utility:1
// CONTRACT: utility:2
TEST(UtilitySpecialMembers, PairAccessControl)
{
  // pair::first / second 公开可读写（与 std::pair 一致，无私有封装）。
  cxx14::pair<int, std::string> value(1, "one");
  value.first = 2;
  value.second = "two";
  EXPECT_EQ(2, value.first);
  EXPECT_EQ("two", value.second);
  EXPECT_EQ(&value.first, &value.first);
  EXPECT_EQ(&value.second, &value.second);

  // 公开嵌套类型。
  typedef cxx14::pair<int, long>::first_type first_type;
  typedef cxx14::pair<int, long>::second_type second_type;
  EXPECT_TRUE((cxx14::is_same<first_type, int>::value));
  EXPECT_TRUE((cxx14::is_same<second_type, long>::value));

  // 可从 pair 派生并访问继承的公开成员。
  derived_pair derived(3, 4);
  derived.first = 10;
  derived.second = 20;
  EXPECT_EQ(30, derived.sum());
  EXPECT_EQ(10, (static_cast<cxx14::pair<int, int> &>(derived).first));
}

// CONTRACT: utility:15
// CONTRACT: utility:16
// CONTRACT: utility:41
TEST(UtilitySpecialMembers, TupleInterfaceAndGetPublicAccess)
{
  // tuple_size / tuple_element 特化公开可访问。
  EXPECT_EQ(static_cast<std::size_t>(2),
            (cxx14::tuple_size<cxx14::pair<int, long> >::value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::tuple_element<0, cxx14::pair<int, long> >::type,
                int>::value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::tuple_element<1, cxx14::pair<int, long> >::type,
                long>::value));

  // get 自由函数（索引 / 按类型 / const）公开可调用。
  cxx14::pair<int, long> value(5, 6L);
  EXPECT_EQ(5, cxx14::get<0>(value));
  EXPECT_EQ(6L, cxx14::get<1>(value));
  EXPECT_EQ(5, cxx14::get<int>(value));
  EXPECT_EQ(6L, cxx14::get<long>(value));
  const cxx14::pair<int, long> &const_value = value;
  EXPECT_EQ(5, cxx14::get<0>(const_value));
  EXPECT_EQ(6L, cxx14::get<long>(const_value));
}

// CONTRACT: utility:22
// CONTRACT: utility:32
// CONTRACT: utility:37
TEST(UtilitySpecialMembers, PiecewiseAndSequenceSpecialMembers)
{
  // piecewise_construct_t：空类型、可平凡拷贝、explicit 默认构造、无 int 隐式转换。
  EXPECT_TRUE((cxx14::is_empty<cxx14::piecewise_construct_t>::value));
  EXPECT_TRUE(
    (cxx14::is_trivially_copyable<cxx14::piecewise_construct_t>::value));
  CXX14_EXPECT_TRAIT_TRUE(
    (cxx14::is_default_constructible<cxx14::piecewise_construct_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::piecewise_construct_t>::value));

  // piecewise_construct 常量对象：公开、可按值拷贝使用。
  const cxx14::piecewise_construct_t piecewise_copy = cxx14::piecewise_construct;
  EXPECT_EQ(sizeof(cxx14::piecewise_construct_t), sizeof(piecewise_copy));

  // integer_sequence / make_index_sequence：空、平凡、可默认构造/拷贝。
  typedef cxx14::make_index_sequence<4>::__type sequence;
  typedef cxx14::integer_sequence<std::size_t, sequence> integer_seq;
  EXPECT_TRUE((cxx14::is_empty<integer_seq>::value));
  EXPECT_TRUE((cxx14::is_trivial<integer_seq>::value));
  EXPECT_TRUE((cxx14::is_default_constructible<integer_seq>::value));
  EXPECT_TRUE((cxx14::is_copy_constructible<integer_seq>::value));
  EXPECT_TRUE((cxx14::is_copy_assignable<integer_seq>::value));
  EXPECT_EQ(static_cast<std::size_t>(4), integer_seq::size);

  EXPECT_TRUE((cxx14::is_empty<cxx14::make_index_sequence<4> >::value));
  EXPECT_TRUE((cxx14::is_trivial<cxx14::make_index_sequence<4> >::value));

  // 序列读取入口（tuple_size / seq_at）公开可访问。
  EXPECT_EQ(static_cast<std::size_t>(4),
            (cxx14::tuple_size<sequence>::value));
  EXPECT_EQ(static_cast<std::size_t>(0), (cxx14::seq_at<sequence, 0>::value));
  EXPECT_EQ(static_cast<std::size_t>(3), (cxx14::seq_at<sequence, 3>::value));
}
