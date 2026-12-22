// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：explicit / safe-bool / 隐式转换 / move-only
// （1.1.4 explicit/safe-bool/隐式转换/move-only 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.4/utility.md）：
//   * 构造 arity 防护（1.1.4 P0 回归）：pair 的 tag 转发构造、转换构造、std::pair
//     互操作构造不再接受越权的 `0`/指针/整数尾随实参（非法多参调用与 std 同拒）；
//     合法 2 参/1 参构造保持可用（SFINAE 与C++98 模式均验证）；
//   * explicit / 隐式转换：pair 隐式/显式转换构造、std::pair 互操作、二参标准
//     转换、make_pair decay、跨 const 元素、引用元素；piecewise_construct_t 的
//     explicit 默认构造（阻断 `= {}`，允许直接构造/拷贝常量）；
//   * safe-bool：pair / piecewise 无隐式 bool/int/指针/元素转换，布尔语义仅经
//     显式比较运算；tag 载体无 bool 转换；
//   * move-only：move-only 元素的 pair tag 转发构造（tag+值 / tag+tag / 值+tag）、
//     直接初始化 tag 移动构造/赋值、get rvalue（索引/按类型）直接消费、swap、
//     exchange、std::pair 载体互操作、make_pair(tag) 直接转换；
//   * tag 载体边界（B，锁定）：pair(tag<pair>) 显式移动（copy-init 不可隐式）、
//     make_pair(tag) 返回 pair<tag<T>,U> 载体、C++98 copy-init 与 pair 右值转换
//     边界的正向可用形态。
//
// 契约行：utility #2/#3（构造/约束）、#5/#6（转换构造隐式/显式）、#9/#10/#11
// （tag 转发构造）、#12（std::pair 互操作）、#14（free swap）、#17/#18/#19
// （get 左值/const/右值 tag）、#21（make_pair）、#25（tag 移动/exchange）、
// #41（按类型 get）。
// 仅使用公开聚合头 <cxx14/utility/utility.hpp>、<cxx14/move/move.hpp>、
// <cxx14/type_traits/type_traits.hpp> 与宿主 C++98 标准库；不依赖实现差异。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/cstddef.hpp>

#include <cstddef>
#include <string>
#include <utility>

#include "unit/utility/support_utility.hpp"

namespace
{

typedef ::std::pair<short, short> host_short_pair;
typedef ::std::pair<int, int> host_int_pair;

// 可拷贝 + 非 explicit tag 移动入口的元素：对应 C++14 可移动且隐式可移动构造的
// 类型（make_pair/move 载体 copy-init 正向路径与 tag 移动载体用）。
class tag_movable
{
public:
  tag_movable() : value(0) {}
  explicit tag_movable(int v) : value(v) {}

  tag_movable(const tag_movable &other) : value(other.value) {}

  tag_movable(const cxx14::tag<tag_movable>& other)
    : value(other.get().value)
  {
    other.get().value = -1;
  }

  tag_movable &operator=(const tag_movable &other)
  {
    value = other.value;
    return *this;
  }

  tag_movable &operator=(const cxx14::tag<tag_movable>& other)
  {
    value = other.get().value;
    other.get().value = -1;
    return *this;
  }

  int value;
};

// 显式单参构造元素：验证 pair 转换构造的 explicit 分支（C++14
// explicit pair(const pair<U1,U2>&)）与二参转换的显式/隐式边界。
class explicit_elem
{
public:
  explicit explicit_elem(int v) : value(v) {}
  int value;
};

} // namespace

// CONTRACT: utility:2
// CONTRACT: utility:3
// CONTRACT: utility:5
// CONTRACT: utility:6
// CONTRACT: utility:9
// CONTRACT: utility:10
// CONTRACT: utility:11
// CONTRACT: utility:12
TEST(UtilityConversions, PairConstructorArityGuards)
{
  typedef tag_movable movable_type;
  typedef cxx14::tag<movable_type> movable_tag;
  typedef cxx14::pair<movable_type, movable_type> tagged_pair;

  // 1.1.4 P0 回归：越权的尾随实参（0 / int* / int）不得再落入 tag 转发构造、
  // 转换构造或 std::pair 互操作构造的 SFINAE 默认形参（与 std 同拒）。
  EXPECT_FALSE((cxx14::is_constructible<
                  tagged_pair, const movable_tag &, const movable_tag &,
                  int *>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  tagged_pair, const movable_tag &, const movable_tag &,
                  int>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<long, long>, const cxx14::pair<short, short> &,
                  int *>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<long, long>, const cxx14::pair<short, short> &,
                  int>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<long, long>, const host_short_pair &,
                  int *>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<long, long>, const host_short_pair &,
                  int>::value));
  EXPECT_FALSE((cxx14::is_constructible<
                  cxx14::pair<int, int>, int, int, int>::value));

  // 合法 2 参/1 参构造的 SFINAE 保持可用。
  EXPECT_TRUE((cxx14::is_constructible<
                 cxx14::pair<long, long>,
                 const cxx14::pair<short, short> &>::value));
  EXPECT_TRUE((cxx14::is_constructible<
                 cxx14::pair<long, long>,
                 const host_short_pair &>::value));

  // 运行期：合法的 tag 两参 / tag+值 / 值+tag / 转换 / 互操作构造仍工作。
  movable_type first;
  first.value = 11;
  movable_type second;
  second.value = 12;
  movable_tag tag_first(first);
  movable_tag tag_second(second);
  tagged_pair tagged(tag_first, tag_second);
  EXPECT_EQ(11, tagged.first.value);
  EXPECT_EQ(12, tagged.second.value);
  EXPECT_EQ(-1, first.value);
  EXPECT_EQ(-1, second.value);

  // 合法 1 tag + 1 值 / 1 值 + 1 tag 构造直接可用（元素就地移动）。
  {
    movable_type value_first;
    value_first.value = 21;
    movable_tag tag_value_first(value_first);
    cxx14::pair<movable_type, int> tag_plus_value(tag_value_first, 22);
    EXPECT_EQ(21, tag_plus_value.first.value);
    EXPECT_EQ(22, tag_plus_value.second);
    EXPECT_EQ(-1, value_first.value);

    movable_type value_second;
    value_second.value = 23;
    movable_tag tag_value_second(value_second);
    cxx14::pair<int, movable_type> value_plus_tag(24, tag_value_second);
    EXPECT_EQ(24, value_plus_tag.first);
    EXPECT_EQ(23, value_plus_tag.second.value);
    EXPECT_EQ(-1, value_second.value);
  }

  movable_type third;
  third.value = 13;
  movable_tag tag_third(third);
  cxx14::pair<movable_type, int> tag_value(tag_third, 5);
  EXPECT_EQ(13, tag_value.first.value);
  EXPECT_EQ(5, tag_value.second);
  EXPECT_EQ(-1, third.value);

  movable_type fourth;
  fourth.value = 14;
  movable_tag tag_fourth(fourth);
  cxx14::pair<int, movable_type> value_tag(6, tag_fourth);
  EXPECT_EQ(6, value_tag.first);
  EXPECT_EQ(14, value_tag.second.value);
  EXPECT_EQ(-1, fourth.value);

  cxx14::pair<short, short> small(1, 2);
  cxx14::pair<long, long> widened(small);
  EXPECT_EQ(1L, widened.first);
  EXPECT_EQ(2L, widened.second);
  ::std::pair<short, short> host(3, 4);
  cxx14::pair<long, long> interop(host);
  EXPECT_EQ(3L, interop.first);
  EXPECT_EQ(4L, interop.second);
}

// CONTRACT: utility:5
// CONTRACT: utility:6
// CONTRACT: utility:12
// CONTRACT: utility:21
TEST(UtilityConversions, PairImplicitAndExplicitConversions)
{
  typedef cxx14::pair<int, int> int_pair;
  typedef cxx14::pair<explicit_elem, int> explicit_pair;

  // 转换构造的隐式/显式分支（与 C++14 参考实现 的 _ImplicitlyConvertiblePair 一致）。
  EXPECT_TRUE((cxx14::is_convertible<int_pair,
                                     cxx14::pair<long, long> >::value));
  EXPECT_TRUE((cxx14::is_convertible< host_int_pair,
                                     cxx14::pair<long, long> >::value));
  EXPECT_FALSE((cxx14::is_convertible<int_pair, explicit_pair>::value));

  int_pair source(7, 8);
  cxx14::pair<long, long> wide = source; // 隐式转换构造
  EXPECT_EQ(7L, wide.first);
  EXPECT_EQ(8L, wide.second);
  cxx14::pair<long, long> wide_direct(source);
  EXPECT_EQ(7L, wide_direct.first);

  // const 元素：可隐式转换构造。
  cxx14::pair<const int, int> const_key = source;
  EXPECT_EQ(7, const_key.first);
  EXPECT_EQ(8, const_key.second);

  // 显式转换分支：直接初始化可用（显式元素构造只经直接初始化）。
  explicit_pair explicit_built(source);
  EXPECT_EQ(7, explicit_built.first.value);
  EXPECT_EQ(8, explicit_built.second);

  // 二参构造的实参隐式转换（double -> int 等）；MSVC /W4 会把标准窄化转换
  // 报成 C4244，这里用可隐式转换载体保留“实参隐式转换”路径，标准转换本身由
  // is_convertible 断言覆盖（不关告警）。
  struct implicit_int_from_double
  {
    double value;
    explicit implicit_int_from_double(double v) : value(v) {}
    operator int() const { return static_cast<int>(value); }
  };
  EXPECT_TRUE((cxx14::is_convertible<double, int>::value));
  const implicit_int_from_double one_and_a_half(1.5);
  const implicit_int_from_double two_and_a_half(2.5);
  cxx14::pair<int, int> rounded(one_and_a_half, two_and_a_half);
  EXPECT_EQ(1, rounded.first);
  EXPECT_EQ(2, rounded.second);
  cxx14::pair<long, long> from_two_args(1, 2);
  EXPECT_EQ(1L, from_two_args.first);
  EXPECT_EQ(2L, from_two_args.second);

  // std::pair 互操作：直接与拷贝初始化均可用（隐式；契约 #12）。
  ::std::pair<int, ::std::string> host(5, "five");
  cxx14::pair<long, ::std::string> from_host = host;
  EXPECT_EQ(5L, from_host.first);
  EXPECT_EQ("five", from_host.second);
  cxx14::pair<long, ::std::string> from_host_direct(host);
  EXPECT_EQ(5L, from_host_direct.first);

  // make_pair 的 decay 推导与转换构造。
  cxx14::pair<int, double> made = cxx14::make_pair(1, 2.5);
  EXPECT_EQ(1, made.first);
  EXPECT_EQ(2.5, made.second);
  const int constant = 9;
  cxx14::pair<int, int> decayed = cxx14::make_pair(constant, 1);
  EXPECT_EQ(9, decayed.first);

  // tag 转发：直接初始化移动元素（普通值+tag / tag+值）。
  tag_movable element;
  element.value = 21;
  cxx14::tag<tag_movable> tag_element(element);
  cxx14::pair<tag_movable, int> tagged(tag_element, 3);
  EXPECT_EQ(21, tagged.first.value);
  EXPECT_EQ(3, tagged.second);
  EXPECT_EQ(-1, element.value);
}

// CONTRACT: utility:17
// CONTRACT: utility:18
// CONTRACT: utility:19
// CONTRACT: utility:41
TEST(UtilityConversions, PiecewiseAndTupleAccessConversions)
{
  // piecewise_construct_t：explicit 默认构造（阻断 int 隐式转换与 `= {}`，
  // 允许直接构造与常量拷贝）。
  EXPECT_TRUE((cxx14::is_empty<cxx14::piecewise_construct_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::piecewise_construct_t>::value));
  EXPECT_FALSE(
    (cxx14::is_constructible<cxx14::piecewise_construct_t, int>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::piecewise_construct_t, bool>::value));
  cxx14::piecewise_construct_t piecewise_copy = cxx14::piecewise_construct;
  EXPECT_EQ(sizeof(cxx14::piecewise_construct_t), sizeof(piecewise_copy));
  cxx14::piecewise_construct_t piecewise_direct;
  (void)piecewise_direct;

  // tuple_size / tuple_element 公开成员与值。
  EXPECT_EQ(static_cast<cxx14::size_t>(2),
            (cxx14::tuple_size<cxx14::pair<int, long> >::value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::tuple_element<0, cxx14::pair<int, long> >::type,
                int>::value));
  EXPECT_TRUE((cxx14::is_same<
                cxx14::tuple_element<1, cxx14::pair<int, long> >::type,
                long>::value));

  // get 左值/const 返回引用并可写穿；右值返回 tag 载体/引用折叠。
  cxx14::pair<int, long> value(1, 2L);
  int &first_reference = cxx14::get<0>(value);
  first_reference = 10;
  EXPECT_EQ(10, value.first);
  long &second_reference = cxx14::get<long>(value);
  second_reference = 20L;
  EXPECT_EQ(20L, value.second);

  const cxx14::pair<int, long> &const_value = value;
  const int &const_first = cxx14::get<0>(const_value);
  EXPECT_EQ(10, const_first);
  const long &const_second = cxx14::get<long>(const_value);
  EXPECT_EQ(20L, const_second);

  cxx14::tag<int> first_rvalue = cxx14::get<0>(cxx14::move(value));
  EXPECT_EQ(10, first_rvalue.get());
  cxx14::tag<long> second_rvalue = cxx14::get<long>(cxx14::move(value));
  EXPECT_EQ(20L, second_rvalue.get());

  // get 返回值可隐式转换到算术类型。
  cxx14::pair<short, int> narrowed(3, 4);
  int promoted = cxx14::get<0>(narrowed);
  EXPECT_EQ(3, promoted);
}

// CONTRACT: utility:1
// CONTRACT: utility:2
TEST(UtilityConversions, NoImplicitBoolOrValueConversions)
{
  // safe-bool：pair 无 operator bool / int / 指针 / 元素转换（与 std 同：全拒）。
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, bool>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, int>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, const int &>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, int *>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::pair<int, int>, void *>::value));
  EXPECT_TRUE(
    (cxx14::is_convertible<cxx14::pair<int, int>,
                           cxx14::pair<int, int> >::value));

  // 移动载体同样无 bool 转换。
  EXPECT_FALSE(
    (cxx14::is_convertible<cxx14::tag<tag_movable>, bool>::value));
  EXPECT_FALSE((cxx14::is_convertible<cxx14::tag<int>, bool>::value));

  // 布尔语义仅经显式比较运算表达。
  cxx14::pair<int, int> left(1, 2);
  cxx14::pair<int, int> right(1, 3);
  bool less = left < right;
  EXPECT_TRUE(less);
  EXPECT_TRUE(left != right);
  EXPECT_FALSE(left == right);
  EXPECT_TRUE(right > left);
}

// CONTRACT: utility:9
// CONTRACT: utility:10
// CONTRACT: utility:11
// CONTRACT: utility:14
// CONTRACT: utility:17
// CONTRACT: utility:19
// CONTRACT: utility:25
// CONTRACT: utility:41
TEST(UtilityConversions, PairTagMoveAndMoveOnlyElements)
{
  typedef utility_test::move_only move_only_type;
  typedef cxx14::pair<move_only_type, int> move_pair;

  // move-only 元素 pair：拷贝特殊成员不可用；C++98 移动经显式 tag 载体
  // （以显式 tag 载体实现移动；可写性由下方 tag 赋值运行验证）。

  move_only_type first(11);
  cxx14::tag<move_only_type> tag_first(first);
  move_pair source(tag_first, 5);
  EXPECT_EQ(11, source.first.value);
  EXPECT_EQ(5, source.second);
  EXPECT_EQ(-1, first.value);

  // tag 移动构造（直接初始化）：逐元素 tag 移动。
  cxx14::tag<move_pair> source_tag(source);
  move_pair moved(source_tag);
  EXPECT_EQ(11, moved.first.value);
  EXPECT_EQ(5, moved.second);
  EXPECT_EQ(-1, source.first.value);

  // tag 移动赋值。
  move_only_type second(22);
  cxx14::tag<move_only_type> tag_second(second);
  move_pair target(tag_second, 6);
  cxx14::tag<move_pair> moved_tag(moved);
  target = moved_tag;
  EXPECT_EQ(11, target.first.value);
  EXPECT_EQ(5, target.second);
  EXPECT_EQ(-1, moved.first.value);

  // 右值 get（索引）直接消费；by-type 右值 get 直接消费。
  move_only_type third(33);
  cxx14::tag<move_only_type> tag_third(third);
  move_pair indexed(tag_third, 7);
  move_only_type consumed_indexed(cxx14::get<0>(cxx14::move(indexed)));
  EXPECT_EQ(33, consumed_indexed.value);
  EXPECT_EQ(-1, indexed.first.value);

  move_only_type fourth(44);
  cxx14::tag<move_only_type> tag_fourth(fourth);
  move_pair by_type(tag_fourth, 8);
  move_only_type consumed_by_type(
    cxx14::get<move_only_type>(cxx14::move(by_type)));
  EXPECT_EQ(44, consumed_by_type.value);
  EXPECT_EQ(-1, by_type.first.value);

  // map value_type 形态：pair<const move_only, V> 由 tag 就地构造。
  move_only_type key(55);
  cxx14::tag<move_only_type> tag_key(key);
  cxx14::pair<const move_only_type, int> const_pair(tag_key, 9);
  EXPECT_EQ(55, const_pair.first.value);
  EXPECT_EQ(9, const_pair.second);
  EXPECT_EQ(-1, key.value);

  // swap（成员 / 自由）与 exchange 的 pair tag 载体。
  move_only_type s1(1);
  move_only_type s2(2);
  cxx14::tag<move_only_type> tag_s1(s1);
  cxx14::tag<move_only_type> tag_s2(s2);
  move_pair left(tag_s1, 10);
  move_pair right(tag_s2, 20);
  left.swap(right);
  EXPECT_EQ(2, left.first.value);
  EXPECT_EQ(1, right.first.value);
  EXPECT_EQ(20, left.second);
  EXPECT_EQ(10, right.second);
  cxx14::swap(left, right);
  EXPECT_EQ(1, left.first.value);
  EXPECT_EQ(2, right.first.value);

  move_only_type e1(3);
  move_only_type e2(4);
  cxx14::tag<move_only_type> tag_e1(e1);
  cxx14::tag<move_only_type> tag_e2(e2);
  move_pair exchange_target(tag_e1, 30);
  move_pair exchange_new(tag_e2, 40);
  cxx14::rvalue<move_pair> old_value =
    cxx14::exchange(exchange_target, cxx14::move(exchange_new));
  EXPECT_EQ(3, old_value.get().first.value);
  EXPECT_EQ(30, old_value.get().second);
  EXPECT_EQ(4, exchange_target.first.value);
  EXPECT_EQ(40, exchange_target.second);
  EXPECT_EQ(-1, exchange_new.first.value);
}

// CONTRACT: utility:12
// CONTRACT: utility:21
// CONTRACT: utility:25
TEST(UtilityConversions, PairMoveOnlyCarrierBoundaries)
{
  typedef utility_test::move_only move_only_type;

  // 直接初始化：make_pair(tag, 值) 的 tag 对载体可直接转成 move-only 元素 pair。
  move_only_type first(5);
  cxx14::tag<move_only_type> tag_first(first);
  cxx14::pair<move_only_type, int> from_make_pair(
    cxx14::make_pair(cxx14::move(first), 7));
  EXPECT_EQ(5, from_make_pair.first.value);
  EXPECT_EQ(7, from_make_pair.second);
  EXPECT_EQ(-1, first.value);

  // make_pair 对 tag 实参按值形参推导返回 pair<tag<T>, U> 载体（B：C++98 显式
  // tag + 按值推导；C++14 为 pair<T,U>）。直接初始化可消费该载体。
  move_only_type second(6);
  cxx14::tag<move_only_type> tag_second(second);
  EXPECT_TRUE(utility_test::same_type(
    cxx14::make_pair(cxx14::move(second), 8),
    static_cast<cxx14::pair<cxx14::tag<move_only_type>, int> *>(0)));

  // 可拷贝 + 非 explicit tag 入口：make_pair(tag, 值) 拷贝初始化正向可用。
  tag_movable copyable;
  copyable.value = 9;
  cxx14::tag<tag_movable> tag_copyable(copyable);
  cxx14::pair<tag_movable, int> copy_initialized =
    cxx14::make_pair(cxx14::move(copyable), 10);
  EXPECT_EQ(9, copy_initialized.first.value);
  EXPECT_EQ(10, copy_initialized.second);
  EXPECT_EQ(-1, copyable.value);

  // std::pair 互操作 + tag 载体：move-only 元素由 tag 就地移动构造（直接初始化）。
  move_only_type key(11);
  cxx14::tag<move_only_type> tag_key(key);
  const ::std::pair<cxx14::tag<move_only_type>, int> carrier(tag_key, 12);
  cxx14::pair<move_only_type, int> from_host(carrier);
  EXPECT_EQ(11, from_host.first.value);
  EXPECT_EQ(12, from_host.second);
  EXPECT_EQ(-1, key.value);

  // pair(tag<pair>) 为显式 tag 移动构造（B：不参与隐式转换；直接初始化/赋值
  // 可用），避免与容器 insert(pos, tag<value_type>) 的重载争抢。
  typedef cxx14::pair<tag_movable, int> plain_pair;
  EXPECT_FALSE((cxx14::is_convertible<
                  cxx14::tag<plain_pair>, plain_pair>::value));

  tag_movable element;
  element.value = 13;
  cxx14::tag<tag_movable> tag_element(element);
  plain_pair original(tag_element, 14);
  cxx14::tag<plain_pair> original_tag(original);
  plain_pair moved(original_tag);
  EXPECT_EQ(13, moved.first.value);
  EXPECT_EQ(14, moved.second);
  EXPECT_EQ(-1, original.first.value);
}
