// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：exchange（值 / tag 载体两入口）、move 族、move_if_noexcept、
// forward、declval、泛型 swap（类/联合 + 数组）。
//
// 来源：docs/test-contract/utility.md §1 的 A/B 契约行（#24–#31）。
// 只使用公开接口：<cxx14/utility/utility.hpp>。不依赖实现差异。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>

#include "unit/utility/support_utility.hpp"

namespace
{

// union 属于 class type：泛型 swap（契约 #30）应接受它。
union number
{
  int integer;
};

// std::exchange 的值语义参考实现（C++98 手写；自交换形态由库契约单列，见
// ValueSemantics 用例）。
template <typename T>
T reference_exchange(T& object, const T& new_value)
{
  T old(object);
  object = new_value;
  return old;
}

} // namespace

// CONTRACT: utility:24
TEST(UtilityExchange, ValueSemantics)
{
  // #24 返回旧值，把新值赋给对象。
  int value = 3;
  const int old_value = cxx14::exchange(value, 7);
  EXPECT_EQ(3, old_value);
  EXPECT_EQ(7, value);

  std::string text("old");
  const std::string old_text = cxx14::exchange(text, std::string("new"));
  EXPECT_EQ("old", old_text);
  EXPECT_EQ("new", text);

  bool flag = false;
  const bool old_flag = cxx14::exchange(flag, true);
  EXPECT_FALSE(old_flag);
  EXPECT_TRUE(flag);

  // #24 自交换保护：new_value 就是 obj 自身时，只搬旧值、不再自赋值。
  int self = 5;
  const int self_old = cxx14::exchange(self, self);
  EXPECT_EQ(5, self_old);
  EXPECT_EQ(5, self);

  utility_test::counted_value object(9);
  utility_test::reset_counts();
  const utility_test::counted_value copied_old =
    cxx14::exchange(object, object);
  EXPECT_EQ(9, copied_old.value);
  EXPECT_EQ(9, object.value);
  EXPECT_EQ(0, utility_test::copy_assign_count()); // 自交换不执行赋值
}

// CONTRACT: utility:24
TEST(UtilityExchange, OracleMatchesStd)
{
  // #24 与 std::exchange 的值语义差分（自交换形态是契约单列的 C++98 近似，
  // 不进本矩阵）：对每个 (旧值, 新值) 组合核对“返回旧值 + 对象为新值”。
  const int starts[3] = { 0, -5, 42 };
  const int fresh[4] = { 1, 7, 0, -9 };

  for (int i = 0; i < 3; ++i)
    {
      for (int j = 0; j < 4; ++j)
        {
          int actual = starts[i];
          int expected = starts[i];
          const int actual_old = cxx14::exchange(actual, fresh[j]);
          const int expected_old = reference_exchange(expected, fresh[j]);
          EXPECT_EQ(expected_old, actual_old);
          EXPECT_EQ(expected, actual);
        }
    }

  const std::string start_texts[2] = { "", "abc" };
  const std::string fresh_texts[2] = { "xyz", "q" };
  for (int i = 0; i < 2; ++i)
    {
      for (int j = 0; j < 2; ++j)
        {
          std::string actual = start_texts[i];
          std::string expected = start_texts[i];
          const std::string actual_old = cxx14::exchange(actual, fresh_texts[j]);
          const std::string expected_old =
            reference_exchange(expected, fresh_texts[j]);
          EXPECT_EQ(expected_old, actual_old);
          EXPECT_EQ(expected, actual);
        }
    }
}

// CONTRACT: utility:25
TEST(UtilityExchange, TagCarrierMoveOnly)
{
  // #25 tag 入口：旧值经 rvalue<T> 载体交付（零拷贝），新值经 tag 移动赋值。
  utility_test::move_only first(1);
  utility_test::move_only second(2);
  cxx14::tag<utility_test::move_only> second_tag(second);
  cxx14::rvalue<utility_test::move_only> old =
    cxx14::exchange(first, second_tag);
  EXPECT_EQ(1, old.get().value);   // 旧值在载体里
  EXPECT_EQ(2, first.value);       // 对象拿到新值
  EXPECT_EQ(-1, second.value);     // 新值源被搬空

  // #25 自交换（new_value 即 obj 自身）：只搬旧值，不再赋值。
  utility_test::move_only self(3);
  cxx14::tag<utility_test::move_only> self_tag(self);
  cxx14::rvalue<utility_test::move_only> self_old =
    cxx14::exchange(self, self_tag);
  EXPECT_EQ(3, self_old.get().value);
  EXPECT_EQ(-1, self.value);

  // #25 可拷贝元素的 tag 入口：走 tag 移动赋值（计数可观察）。
  utility_test::counted_movable a(4);
  utility_test::counted_movable b(5);
  cxx14::tag<utility_test::counted_movable> b_tag(b);
  utility_test::reset_counts();
  cxx14::rvalue<utility_test::counted_movable> a_old =
    cxx14::exchange(a, b_tag);
  EXPECT_EQ(4, a_old.get().value);
  EXPECT_EQ(5, a.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());
}

// CONTRACT: utility:25
TEST(UtilityExchange, PairTagCarrier)
{
  // #25 FIND-UTILITY-002：move-only 元素 pair 可经 tag 载体 exchange。
  utility_test::move_only key(1);
  cxx14::tag<utility_test::move_only> key_tag(key);
  cxx14::pair<utility_test::move_only, int> source(key_tag, 10);

  utility_test::move_only next_key(2);
  cxx14::tag<utility_test::move_only> next_key_tag(next_key);
  cxx14::pair<utility_test::move_only, int> replacement(next_key_tag, 20);

  cxx14::tag<cxx14::pair<utility_test::move_only, int> > replacement_tag(
    replacement);
  cxx14::rvalue<cxx14::pair<utility_test::move_only, int> > old =
    cxx14::exchange(source, replacement_tag);
  EXPECT_EQ(1, old.get().first.value);
  EXPECT_EQ(10, old.get().second);
  EXPECT_EQ(2, source.first.value);
  EXPECT_EQ(20, source.second);
  EXPECT_EQ(-1, replacement.first.value);

  // #25 “explicit tag 构造 + 仅拷贝赋值”元素 pair：新值经拷贝赋值回退，
  // 源 pair 保持原值（登记 B 边界）。
  utility_test::tag_ctor_copy_assign first(3);
  cxx14::tag<utility_test::tag_ctor_copy_assign> first_tag(first);
  cxx14::pair<utility_test::tag_ctor_copy_assign, int> lhs(first_tag, 30);

  utility_test::tag_ctor_copy_assign second(4);
  cxx14::tag<utility_test::tag_ctor_copy_assign> second_tag(second);
  cxx14::pair<utility_test::tag_ctor_copy_assign, int> rhs(second_tag, 40);

  cxx14::tag<cxx14::pair<utility_test::tag_ctor_copy_assign, int> > rhs_tag(rhs);
  cxx14::rvalue<cxx14::pair<utility_test::tag_ctor_copy_assign, int> > lhs_old =
    cxx14::exchange(lhs, rhs_tag);
  EXPECT_EQ(3, lhs_old.get().first.value);
  EXPECT_EQ(30, lhs_old.get().second);
  EXPECT_EQ(4, lhs.first.value);
  EXPECT_EQ(40, lhs.second);
  EXPECT_EQ(4, rhs.first.value); // 拷贝赋值回退：源保持原值
  EXPECT_EQ(40, rhs.second);

  // #25 pair 自交换：只搬旧值，不再赋值。
  utility_test::move_only solo_key(5);
  cxx14::tag<utility_test::move_only> solo_tag(solo_key);
  cxx14::pair<utility_test::move_only, int> solo(solo_tag, 50);
  cxx14::tag<cxx14::pair<utility_test::move_only, int> > solo_pair_tag(solo);
  cxx14::rvalue<cxx14::pair<utility_test::move_only, int> > solo_old =
    cxx14::exchange(solo, solo_pair_tag);
  EXPECT_EQ(5, solo_old.get().first.value);
  EXPECT_EQ(50, solo_old.get().second);
  EXPECT_EQ(-1, solo.first.value);
}

// CONTRACT: utility:26
// CONTRACT: utility:27
// CONTRACT: utility:28
TEST(UtilityExchange, ReachabilityAndForms)
{
  // #26 平凡类型：move 返回副本，源不变。
  int trivial = 5;
  const int trivial_copy = cxx14::move(trivial);
  EXPECT_EQ(5, trivial_copy);
  EXPECT_EQ(5, trivial);

  // #26 类类型：move 返回 tag<T>，只记录引用，消费点才转移。
  utility_test::move_only resource(1);
  cxx14::tag<utility_test::move_only> marker = cxx14::move(resource);
  EXPECT_EQ(&resource, &marker.get());
  EXPECT_EQ(1, resource.value);
  utility_test::move_only consumed(marker);
  EXPECT_EQ(1, consumed.value);
  EXPECT_EQ(-1, resource.value);

  // #26 move(tag<T>) 幂等；move(rvalue<T>) 转基类标记。
  cxx14::tag<utility_test::move_only> again = cxx14::move(marker);
  EXPECT_EQ(&resource, &again.get());
  utility_test::move_only carrier_source(2);
  cxx14::tag<utility_test::move_only> carrier_marker(carrier_source);
  cxx14::rvalue<utility_test::move_only> carrier(carrier_marker);
  cxx14::tag<utility_test::move_only> from_carrier = cxx14::move(carrier);
  EXPECT_EQ(&carrier.get(), &from_carrier.get());

  // #26 const / 数组 / 函数 / volatile 左值降级为引用（no-op）。
  const int const_value = 6;
  const int& const_ref = cxx14::move(const_value);
  EXPECT_EQ(&const_value, &const_ref);

  int array_value[3] = { 1, 2, 3 };
  int (&array_ref)[3] = cxx14::move(array_value);
  EXPECT_EQ(&array_value[0], &array_ref[0]);
  EXPECT_EQ(3, array_ref[2]);

  int (&function_ref)(int) = cxx14::move(utility_test::free_function);
  EXPECT_EQ(&utility_test::free_function, &function_ref);
  EXPECT_EQ(8, function_ref(7));

  volatile int volatile_value = 8;
  volatile int& volatile_ref = cxx14::move(volatile_value);
  EXPECT_TRUE(&volatile_value == &volatile_ref);

  // #27 move_if_noexcept：可移动且“不抛” → tag<T>；否则 const T&（拷贝回退）。
  int copied = 9;                                  // 无 tag 入口 -> const&
  const int& copied_ref = cxx14::move_if_noexcept(copied);
  EXPECT_EQ(&copied, &copied_ref);

  utility_test::copy_only copyable(10);            // 无 tag 入口 -> const&
  const utility_test::copy_only& copyable_ref =
    cxx14::move_if_noexcept(copyable);
  EXPECT_EQ(&copyable, &copyable_ref);

  utility_test::move_only movable(11);             // 有 tag 入口 -> tag<T>
  cxx14::tag<utility_test::move_only> movable_marker =
    cxx14::move_if_noexcept(movable);
  EXPECT_EQ(&movable, &movable_marker.get());
  utility_test::move_only movable_consumed(movable_marker);
  EXPECT_EQ(11, movable_consumed.value);
  EXPECT_EQ(-1, movable.value);

  utility_test::throwing_move throwing(12);        // move_traits 申报不抛=false
  const utility_test::throwing_move& throwing_ref =
    cxx14::move_if_noexcept(throwing);
  EXPECT_EQ(&throwing, &throwing_ref);

  // #28 forward：tag / rvalue 载体保持“可移动标记”，const 左值转发为 const&。
  utility_test::move_only forwarded_resource(13);
  cxx14::tag<utility_test::move_only> forwarded_tag =
    cxx14::forward(cxx14::move(forwarded_resource));
  EXPECT_EQ(&forwarded_resource, &forwarded_tag.get());

  cxx14::tag<utility_test::move_only> forwarded_again =
    cxx14::forward(forwarded_tag);
  EXPECT_EQ(&forwarded_resource, &forwarded_again.get());
  EXPECT_EQ(13, forwarded_resource.value); // tag 转发不窃取

  cxx14::tag<utility_test::move_only> forward_source(forwarded_resource);
  cxx14::rvalue<utility_test::move_only> forward_carrier(forward_source);
  cxx14::tag<utility_test::move_only> from_forward =
    cxx14::forward(forward_carrier);
  EXPECT_EQ(&forward_carrier.get(), &from_forward.get());

  const int plain = 14;
  const int& plain_forwarded = cxx14::forward(plain);
  EXPECT_EQ(&plain, &plain_forwarded);

  // #28 forward<T>(...) 的显式模板实参形态：tag / rvalue 两个受限入口。
  cxx14::tag<utility_test::move_only> explicit_tag =
    cxx14::forward<utility_test::move_only>(forwarded_tag);
  EXPECT_EQ(&forwarded_resource, &explicit_tag.get());

  cxx14::tag<utility_test::move_only> forward_source2(forwarded_resource);
  cxx14::rvalue<utility_test::move_only> forward_carrier2(forward_source2);
  cxx14::tag<utility_test::move_only> explicit_from_carrier =
    cxx14::forward<utility_test::move_only>(forward_carrier2);
  EXPECT_EQ(&forward_carrier2.get(), &explicit_from_carrier.get());
}

// CONTRACT: utility:29
TEST(UtilityExchange, ReferenceCollapsing)
{
  // #29 declval<T>() -> T&（左值引用形态）；declval<void>() -> void。
  // 用重载决议区分：int& 形参比 const int& 形参更优；若返回的是值类型，
  // 第一个重载不可行，sizeof 结果变成 sizeof(long)。
  EXPECT_EQ(sizeof(char),
            sizeof(utility_test::probe_int_lref(cxx14::declval<int>())));
  EXPECT_EQ(sizeof(long),
            sizeof(utility_test::probe_int_lref(
                     cxx14::declval<const int&>())));

  // #29 引用类型先剥引用再加 &：declval<int&>() 不形成引用的引用。
  EXPECT_EQ(sizeof(char),
            sizeof(utility_test::probe_int_lref(cxx14::declval<int&>())));

  // 与对象尺寸一致（未求值上下文，只做类型推导）。
  typedef ::std::string host_string;
  EXPECT_EQ(sizeof(host_string),
            sizeof(cxx14::declval<host_string>()));

  // #29 declval<void>() 是良构的 void 表达式；逗号表达式可放进 sizeof。
  EXPECT_EQ(sizeof(int), sizeof((cxx14::declval<void>(), 0)));
  EXPECT_EQ(sizeof(int), sizeof((cxx14::declval<const void>(), 0)));
}

// CONTRACT: utility:30
// CONTRACT: utility:31
TEST(UtilityExchange, Reachability)
{
  // #30 类类型 swap：有 tag 移动入口 -> 三次 tag 移动（零拷贝）。
  utility_test::counted_movable a(1);
  utility_test::counted_movable b(2);
  utility_test::reset_counts();
  cxx14::swap(a, b);
  EXPECT_EQ(2, a.value);
  EXPECT_EQ(1, b.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());

  // #30 类类型 swap：无 tag 入口 -> 三次拷贝。
  utility_test::copy_only c(3);
  utility_test::copy_only d(4);
  utility_test::reset_counts();
  cxx14::swap(c, d);
  EXPECT_EQ(4, c.value);
  EXPECT_EQ(3, d.value);
  EXPECT_EQ(0, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::tag_assign_count());
  EXPECT_TRUE(utility_test::copy_ctor_count() +
              utility_test::copy_assign_count() > 0);

  // #30 自 swap：地址相同则不交换、不做任何操作。
  utility_test::counted_movable self(5);
  utility_test::reset_counts();
  cxx14::swap(self, self);
  EXPECT_EQ(5, self.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());
  EXPECT_EQ(0, utility_test::tag_ctor_count());
  EXPECT_EQ(0, utility_test::tag_assign_count());

  // #30 union 属于 class type，可参与泛型 swap。
  number first;
  first.integer = 6;
  number second;
  second.integer = 7;
  cxx14::swap(first, second);
  EXPECT_EQ(7, first.integer);
  EXPECT_EQ(6, second.integer);

  // #31 标量数组：逐元素交换。
  int left[3] = { 1, 2, 3 };
  int right[3] = { 4, 5, 6 };
  cxx14::swap(left, right);
  EXPECT_EQ(4, left[0]);
  EXPECT_EQ(5, left[1]);
  EXPECT_EQ(6, left[2]);
  EXPECT_EQ(1, right[0]);
  EXPECT_EQ(2, right[1]);
  EXPECT_EQ(3, right[2]);

  // #31 类元素数组：逐元素走各自的 swap 分派。
  utility_test::counted_movable left_classes[2] = {
    utility_test::counted_movable(1),
    utility_test::counted_movable(2)
  };
  utility_test::counted_movable right_classes[2] = {
    utility_test::counted_movable(3),
    utility_test::counted_movable(4)
  };
  utility_test::reset_counts();
  cxx14::swap(left_classes, right_classes);
  EXPECT_EQ(3, left_classes[0].value);
  EXPECT_EQ(4, left_classes[1].value);
  EXPECT_EQ(1, right_classes[0].value);
  EXPECT_EQ(2, right_classes[1].value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, utility_test::copy_assign_count());

  // #31 二维数组：递归到最内层元素。
  int matrix_a[2][2] = { { 1, 2 }, { 3, 4 } };
  int matrix_b[2][2] = { { 5, 6 }, { 7, 8 } };
  cxx14::swap(matrix_a, matrix_b);
  EXPECT_EQ(5, matrix_a[0][0]);
  EXPECT_EQ(8, matrix_a[1][1]);
  EXPECT_EQ(1, matrix_b[0][0]);
  EXPECT_EQ(4, matrix_b[1][1]);

  // #31 非平凡元素数组（std::string）。
  std::string text_left[2];
  text_left[0] = "a";
  text_left[1] = "b";
  std::string text_right[2];
  text_right[0] = "c";
  text_right[1] = "d";
  cxx14::swap(text_left, text_right);
  EXPECT_EQ("c", text_left[0]);
  EXPECT_EQ("d", text_left[1]);
  EXPECT_EQ("a", text_right[0]);
  EXPECT_EQ("b", text_right[1]);
}
