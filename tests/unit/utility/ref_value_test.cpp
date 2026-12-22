// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：pair / get 的左值右值调用与 ref 返回/绑定
// （1.1.2 ref 限定轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.2/utility.md）：
//   * 索引形态右值 get（`get<I>(tag<pair>)` = C++14 `get<I>(pair&&)` 载体）：
//     引用元素经引用折叠返回**原引用**（int& / const int&，可写穿 referent），
//     非引用元素返回 tag<T> 载体（1.1.2 P0 回归：修前引用元素被套成 tag<T&>，
//     C++14 合法的 `int& r = get<0>(move(pair<int&,U>))` 绑定失败）；
//   * 按类型右值 get（`get<T>(tag<pair>)` = C++14 `get<T>(pair&&)` 载体）：
//     1.1.2 补齐（修前完全缺失）；引用元素返回原引用，非引用元素返回 tag<T>；
//   * 左值/const 形态（get<I>(pair&)、get<I>(const pair&)、get<T>(pair&)、
//     get<T>(const pair&)）与引用折叠保持不变；
//   * const pair 作为右值（`move(const pair&)` 降级 const 引用）→ const 元素引用；
//   * 非引用元素的 tag 载体边界（C++14 T&& 的 C++98 等价）与 tag 消费路径。
//
// 契约行：utility #17/#18（get 可变/const 形态）、#19（tag 载体右值形态）、
// #41（按类型 get）。仅使用公开聚合头 <cxx14/utility/utility.hpp>、
// <cxx14/type_traits/type_traits.hpp> 与宿主 C++98 标准库；不依赖实现差异。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>

#include "unit/utility/support_utility.hpp"

namespace
{

// 引用 const 归属探针：C++98 无 decltype，用「指向元素的指针」重载精确匹配
// 判断 get 返回的是否为真正的引用（tag<T&> 的地址无法匹配任何重载 → 编译失败）。
// 返回 0 = const 元素引用，1 = 可写元素引用。
inline int ref_kind(const int *) { return 0; }
inline int ref_kind(int *) { return 1; }

} // namespace

// CONTRACT: utility:19
TEST(UtilityRefValue, IndexRvalueGetReferenceElements)
{
  // 引用元素：get<0>(move(pair<int&,long>)) == int&（C++14 tuple_element::type&&
  // 经引用折叠为原引用），写穿 referent。
  int x = 1;
  cxx14::pair<int &, long> p(x, 2L);
  int &first = cxx14::get<0>(cxx14::move(p));
  EXPECT_EQ(&x, &first);
  EXPECT_EQ(1, ref_kind(&first));
  first = 42;
  EXPECT_EQ(42, x);

  // 第二位置引用元素同样折叠为 referent 引用。
  int y = 3;
  cxx14::pair<long, int &> q(4L, y);
  int &second = cxx14::get<1>(cxx14::move(q));
  EXPECT_EQ(&y, &second);
  second = 43;
  EXPECT_EQ(43, y);

  // const 引用元素：返回 const int&（只读），地址指向同一 referent。
  const int z = 5;
  cxx14::pair<const int &, int> r(z, 6);
  // 取址验证返回的是引用（C++98 不可对纯右值取址），指针类型区分 const/非 const；
  // 直接绑定 const 引用会触发 GCC 13 -Wdangling-reference 对 move(pair) 临时量的
  // 误报（实际引用指向 z，不指向临时量）。
  const int *const_reference = &cxx14::get<0>(cxx14::move(r));
  EXPECT_EQ(&z, const_reference);
  EXPECT_EQ(5, *const_reference);
  EXPECT_EQ(0, ref_kind(const_reference));
}

// CONTRACT: utility:19
TEST(UtilityRefValue, IndexRvalueGetNonReferenceElements)
{
  // 非引用元素：仍是 tag<T> 载体（C++14 T&& 的 C++98 等价），可写穿原元素。
  cxx14::pair<int, double> p(3, 4.0);
  cxx14::tag<int> first = cxx14::get<0>(cxx14::move(p));
  EXPECT_TRUE(utility_test::same_type(first, (cxx14::tag<int> *)0));
  EXPECT_EQ(&p.first, &first.get());
  first.get() = 30;
  EXPECT_EQ(30, p.first);

  cxx14::pair<int, double> q(5, 6.0);
  cxx14::tag<double> second = cxx14::get<1>(cxx14::move(q));
  EXPECT_TRUE(utility_test::same_type(second, (cxx14::tag<double> *)0));
  EXPECT_EQ(&q.second, &second.get());

  // const 元素（map value_type 的 pair<const K,V> 形态）：tag<const int>。
  cxx14::pair<const int, int> key_pair(7, 8);
  cxx14::tag<const int> key = cxx14::get<0>(cxx14::move(key_pair));
  EXPECT_TRUE(utility_test::same_type(key, (cxx14::tag<const int> *)0));
  EXPECT_EQ(&key_pair.first, &key.get());
  EXPECT_EQ(7, key.get());
}

// CONTRACT: utility:41
TEST(UtilityRefValue, ByTypeRvalueGetNonReferenceElements)
{
  // 按类型右值 get（1.1.2 补齐）：非引用元素返回 tag<T>。
  cxx14::pair<int, double> p(3, 4.0);
  cxx14::tag<int> first = cxx14::get<int>(cxx14::move(p));
  EXPECT_TRUE(utility_test::same_type(first, (cxx14::tag<int> *)0));
  EXPECT_EQ(&p.first, &first.get());
  first.get() = 33;
  EXPECT_EQ(33, p.first);

  // T 在第二位：命中 second。
  cxx14::pair<double, int> q(5.0, 6);
  cxx14::tag<int> second = cxx14::get<int>(cxx14::move(q));
  EXPECT_EQ(&q.second, &second.get());

  // 类元素。
  cxx14::pair<utility_test::counted_movable, int> class_pair;
  cxx14::tag<utility_test::counted_movable> class_element =
    cxx14::get<utility_test::counted_movable>(cxx14::move(class_pair));
  EXPECT_EQ(&class_pair.first, &class_element.get());

  // const 元素（const K）按类型右值 get：tag<const int>。
  cxx14::pair<const int, int> key_pair(9, 10);
  cxx14::tag<const int> key = cxx14::get<const int>(cxx14::move(key_pair));
  EXPECT_TRUE(utility_test::same_type(key, (cxx14::tag<const int> *)0));
  EXPECT_EQ(&key_pair.first, &key.get());
}

// CONTRACT: utility:41
TEST(UtilityRefValue, ByTypeRvalueGetReferenceElements)
{
  // 按类型右值 get 的引用元素：引用折叠返回原引用（可写穿）。
  int x = 1;
  cxx14::pair<int &, long> p(x, 2L);
  int &first = cxx14::get<int &>(cxx14::move(p));
  EXPECT_EQ(&x, &first);
  EXPECT_EQ(1, ref_kind(&first));
  first = 21;
  EXPECT_EQ(21, x);

  int y = 3;
  cxx14::pair<long, int &> q(4L, y);
  int &second = cxx14::get<int &>(cxx14::move(q));
  EXPECT_EQ(&y, &second);
  second = 22;
  EXPECT_EQ(22, y);

  // const 引用元素：返回 const int&，只读。
  const int z = 5;
  cxx14::pair<const int &, int> r(z, 6);
  const int *const_reference = &cxx14::get<const int &>(cxx14::move(r));
  EXPECT_EQ(&z, const_reference);
  EXPECT_EQ(5, *const_reference);
  EXPECT_EQ(0, ref_kind(const_reference));
}

// CONTRACT: utility:17
// CONTRACT: utility:18
TEST(UtilityRefValue, LvalueConstAndConstRvalueGet)
{
  // 左值 / const 形态保持不变：引用折叠、写穿、const 只读。
  cxx14::pair<int, long> p(1, 2L);
  int &mutable_first = cxx14::get<0>(p);
  EXPECT_EQ(&p.first, &mutable_first);
  mutable_first = 10;
  EXPECT_EQ(10, p.first);

  const cxx14::pair<int, long> &const_p = p;
  const int &const_first = cxx14::get<0>(const_p);
  EXPECT_EQ(&p.first, &const_first);
  long &mutable_second = cxx14::get<1>(p);
  EXPECT_EQ(&p.second, &mutable_second);

  // 按类型左值/const 形态。
  EXPECT_EQ(10, cxx14::get<int>(p));
  EXPECT_EQ(2L, cxx14::get<long>(const_p));

  // const pair 作为右值：move(const pair&) 降级为 const pair& → const 元素引用。
  const cxx14::pair<int, long> const_pair(3, 4L);
  const int &const_rvalue_first = cxx14::get<0>(cxx14::move(const_pair));
  EXPECT_EQ(&const_pair.first, &const_rvalue_first);
  const long &const_rvalue_second = cxx14::get<1>(cxx14::move(const_pair));
  EXPECT_EQ(&const_pair.second, &const_rvalue_second);
}

// CONTRACT: utility:19
TEST(UtilityRefValue, TagCarrierBoundary)
{
  // 非引用类元素：右值 get 返回 tag<T>（C++14 T&& 的载体）；tag 消费路径
  // 可写穿原元素，且不复制元素。
  cxx14::pair<utility_test::counted_movable, int> p;
  p.first.value = 7;
  utility_test::reset_counts();
  cxx14::tag<utility_test::counted_movable> element =
    cxx14::get<0>(cxx14::move(p));
  EXPECT_EQ(&p.first, &element.get());
  EXPECT_EQ(7, element.get().value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());

  // 引用元素：返回 referent 原引用（非 tag），可直接写。
  int x = 1;
  cxx14::pair<int &, int> r(x, 2);
  int &referent = cxx14::get<0>(cxx14::move(r));
  referent = 11;
  EXPECT_EQ(11, x);
}
