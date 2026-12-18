// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility 单元测试：const / volatile / mutable 属性族与 const pair/tuple 访问
// （1.1.1 const-volatile-mutable 轮次）。
//
// 覆盖维度（对齐 docs/验证/1.1.1/utility.md）：
//   * const pair 对象 API：直接成员读取、get<0>/get<1>(const pair&)、比较、拷贝/转换、
//     make_pair 对 const 实参的 decay；
//   * const / 非 const 重载对：get<I>(pair&) vs get<I>(const pair&)、按类型 get 的
//     非 const/const 形态；非 const pair 经 const 引用视角只读；
//   * const 传播：const pair 的元素引用带 const（类元素读取不产生副本）；
//     引用元素按 C++14 [pair.astuple] 保持可写（cv 不能限定引用）；
//   * tag 载体的 const 传播：pair<const K,V>（map value_type 形态）与
//     pair<const E&,int> 的 get(Int)(tag) 返回 tag<const 元素>、只读；
//   * tuple_size / tuple_element 的 const / volatile / const volatile 转发；
//   * 静态 const 常量：piecewise_construct_t 的 explicit、integer_sequence::size /
//     seq_at 的常量表达式可用性（契约 #32/#37 的 C++98 载体）。
//
// 契约行：utility #15/#16（tuple 接口）、#17/#18（get 可变/const 形态）、#19（tag
// 载体）、#22（piecewise 常量）、#32/#37（integer_sequence 载体）、#41（按类型 get）。
//
// 只使用公开接口：<cxx14/utility/utility.hpp>、<cxx14/type_traits/type_traits.hpp>。
// 无平台/编译器/语言标准分支。

#include <gtest/gtest.h>

#include "support/cxx14_trait_exact.hpp"

#include <cxx14/utility/utility.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <string>

#include "unit/utility/support_utility.hpp"

namespace
{

// 地址 const 归属探针：C++98 无 decltype，用「指向元素的指针」的重载精确匹配
// 判断 get 返回引用是否带 const。返回 0 = 指向 const 元素（只读），1 = 可写。
inline int element_ptr_kind(const int*) { return 0; }
inline int element_ptr_kind(int*) { return 1; }
inline int element_ptr_kind(const long*) { return 0; }
inline int element_ptr_kind(long*) { return 1; }
inline int element_ptr_kind(const std::string*) { return 0; }
inline int element_ptr_kind(std::string*) { return 1; }
inline int element_ptr_kind(const utility_test::counted_movable*) { return 0; }
inline int element_ptr_kind(utility_test::counted_movable*) { return 1; }

} // namespace

// CONTRACT: utility:17
// CONTRACT: utility:18
TEST(UtilityConst, ConstPairObjectApi)
{
  // const pair 对象：公开数据成员直接读取（C++14 pair 成员即 public，无 mutable）。
  const cxx14::pair<int, std::string> p(7, "seven");
  EXPECT_EQ(7, p.first);
  EXPECT_EQ("seven", p.second);

  // get<0>/get<1>(const pair&) 返回 const 元素引用：地址与成员一致、const 归属正确。
  const int& first = cxx14::get<0>(p);
  const std::string& second = cxx14::get<1>(p);
  EXPECT_EQ(&p.first, &first);
  EXPECT_EQ(&p.second, &second);
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<0>(p)));
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<1>(p)));

  // const pair 参与全套比较（比较运算符取 const 引用）。
  const cxx14::pair<int, std::string> same(7, "seven");
  const cxx14::pair<int, std::string> greater(8, "eight");
  EXPECT_TRUE(p == same);
  EXPECT_FALSE(p != same);
  EXPECT_TRUE(p < greater);
  EXPECT_TRUE(greater > p);
  EXPECT_TRUE(p <= same);
  EXPECT_TRUE(p >= same);

  // const pair 可拷贝/转换构造（源只读）。
  cxx14::pair<int, std::string> copied(p);
  EXPECT_EQ(7, copied.first);
  EXPECT_EQ("seven", copied.second);

  // 默认构造的 const pair：值初始化元素。
  const cxx14::pair<int, long> zero;
  EXPECT_EQ(0, zero.first);
  EXPECT_EQ(0L, zero.second);

  // make_pair 对 const 实参做 decay（顶层 const 去除）。
  const int constant_value = 9;
  cxx14::pair<int, int> decayed =
    cxx14::make_pair(constant_value, constant_value);
  EXPECT_EQ(9, decayed.first);
  EXPECT_EQ(9, decayed.second);
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, cxx14::pair<int, int> >::type,
                              int>::value));
}

// CONTRACT: utility:17
// CONTRACT: utility:18
// CONTRACT: utility:41
TEST(UtilityConst, ConstOverloadSelection)
{
  // 非 const pair：get<I>(pair&) 返回可写引用。
  cxx14::pair<int, int> p(1, 2);
  EXPECT_EQ(1, element_ptr_kind(&cxx14::get<0>(p)));
  cxx14::get<0>(p) = 10;
  EXPECT_EQ(10, p.first);
  EXPECT_EQ(&p.first, &cxx14::get<0>(p));

  // const 引用视角：同一重载族选中 const 形态，只读。
  const cxx14::pair<int, int>& cp = p;
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<0>(cp)));
  EXPECT_EQ(10, cxx14::get<0>(cp));
  EXPECT_EQ(&p.first, &cxx14::get<0>(cp));

  // 按类型 get：非 const/const 两形态（契约 #41）。
  cxx14::pair<int, long> q(3, 4L);
  EXPECT_EQ(3, cxx14::get<int>(q));
  EXPECT_EQ(&q.first, &cxx14::get<int>(q));
  EXPECT_EQ(1, element_ptr_kind(&cxx14::get<int>(q)));
  EXPECT_EQ(4L, cxx14::get<long>(q));
  EXPECT_EQ(&q.second, &cxx14::get<long>(q));

  const cxx14::pair<int, long>& cq = q;
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<int>(cq)));
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<long>(cq)));
  EXPECT_EQ(3, cxx14::get<int>(cq));
  EXPECT_EQ(4L, cxx14::get<long>(cq));

  // T 在第二位：顺序无关，命中 second。
  cxx14::pair<long, int> r(5L, 6);
  EXPECT_EQ(6, cxx14::get<int>(r));
  EXPECT_EQ(&r.second, &cxx14::get<int>(r));
}

// CONTRACT: utility:17
// CONTRACT: utility:18
TEST(UtilityConst, ConstPairReferenceElementWriteThrough)
{
  // 引用元素：cv 限定不能作用于引用，C++14 [pair.astuple] 的 const pair 形态仍返回
  // 可写引用 —— const pair<int&,int> 的 get 写穿 referent。
  int x = 1;
  const cxx14::pair<int&, int> reference_pair(x, 2);
  EXPECT_EQ(&x, &cxx14::get<0>(reference_pair));
  EXPECT_EQ(1, element_ptr_kind(&cxx14::get<0>(reference_pair)));
  cxx14::get<0>(reference_pair) = 42;
  EXPECT_EQ(42, x);
  EXPECT_EQ(42, reference_pair.first);

  // 按类型 get 同样折叠为引用并写穿。
  EXPECT_EQ(42, cxx14::get<int&>(reference_pair));
  cxx14::get<int&>(reference_pair) = 43;
  EXPECT_EQ(43, x);

  // const 引用元素：仍只读 const int&，地址指向同一 referent。
  const cxx14::pair<const int&, int> const_reference_pair(x, 2);
  const int& cref = cxx14::get<0>(const_reference_pair);
  EXPECT_EQ(&x, &cref);
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<0>(const_reference_pair)));
  EXPECT_EQ(&x, &cxx14::get<0>(const_reference_pair));
}

// CONTRACT: utility:15
// CONTRACT: utility:16
TEST(UtilityConst, CvTupleTraits)
{
  typedef cxx14::pair<int, long> plain_pair;

  // tuple_size 的 const / volatile / const volatile 转发（C++14 [tuple.helper]）。
  EXPECT_EQ(static_cast<std::size_t>(2), cxx14::tuple_size<plain_pair>::value);
  EXPECT_EQ(static_cast<std::size_t>(2),
            cxx14::tuple_size<const plain_pair>::value);
  EXPECT_EQ(static_cast<std::size_t>(2),
            cxx14::tuple_size<volatile plain_pair>::value);
  EXPECT_EQ(static_cast<std::size_t>(2),
            cxx14::tuple_size<const volatile plain_pair>::value);
  EXPECT_TRUE((cxx14::is_base_of<cxx14::integral_constant<std::size_t, 2>,
                                 cxx14::tuple_size<const plain_pair> >::value));

  // tuple_element 的 cv 转发：元素类型带相同顶层 cv。
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const plain_pair>::type,
                              const int>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<1, const plain_pair>::type,
                              const long>::value));
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, volatile plain_pair>::type,
                              volatile int>::value));
  EXPECT_TRUE(
    (cxx14::is_same<cxx14::tuple_element<0, const volatile plain_pair>::type,
                    const volatile int>::value));

  // 引用元素的 cv 忽略规则：引用不能被 cv 限定，元素仍是 T&。
  typedef cxx14::pair<int&, int> reference_pair;
  EXPECT_TRUE((cxx14::is_same<cxx14::tuple_element<0, const reference_pair>::type,
                              int&>::value));
  EXPECT_TRUE(
    (cxx14::is_same<cxx14::tuple_element<0, volatile reference_pair>::type,
                    int&>::value));

  // 类元素的 const 转发：const T（不复制元素类型）。
  typedef cxx14::pair<utility_test::counted_movable, int> class_pair;
  EXPECT_TRUE(
    (cxx14::is_same<cxx14::tuple_element<0, const class_pair>::type,
                    const utility_test::counted_movable>::value));
}

// CONTRACT: utility:17
// CONTRACT: utility:18
TEST(UtilityConst, ConstClassElementNoCopy)
{
  utility_test::counted_movable element(5);
  cxx14::tag<utility_test::counted_movable> element_tag(element);
  cxx14::pair<utility_test::counted_movable, int> p(element_tag, 1);
  const cxx14::pair<utility_test::counted_movable, int>& cp = p;

  // const pair 的类元素读取必须是引用（不产生副本），const 归属正确。
  utility_test::reset_counts();
  const utility_test::counted_movable& by_index = cxx14::get<0>(cp);
  const utility_test::counted_movable& by_type =
    cxx14::get<utility_test::counted_movable>(cp);
  EXPECT_EQ(&p.first, &by_index);
  EXPECT_EQ(&p.first, &by_type);
  EXPECT_EQ(5, by_index.value);
  EXPECT_EQ(0, utility_test::copy_ctor_count());
  EXPECT_EQ(0, element_ptr_kind(&cxx14::get<0>(cp)));
  EXPECT_TRUE(
    (cxx14::is_same<cxx14::tuple_element<
         0, cxx14::pair<utility_test::counted_movable, int> >::type,
     utility_test::counted_movable>::value));
}

// CONTRACT: utility:19
TEST(UtilityConst, TagGetConstPropagation)
{
  // 非 const 元素：tag get 返回 tag<int>，写穿原元素。
  cxx14::pair<int, int> p(1, 2);
  cxx14::tag<int> first_tag =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int, int> >(p));
  EXPECT_EQ(&p.first, &first_tag.get());
  first_tag.get() = 10;
  EXPECT_EQ(10, p.first);

  // const 元素（map value_type 的 pair<const K,V> 形态）：tag<const int>，
  // get() 返回 const int&，只读。
  cxx14::pair<const int, int> const_key_pair(3, 4);
  cxx14::tag<const int> const_key_tag =
    cxx14::get<0>(cxx14::tag<cxx14::pair<const int, int> >(const_key_pair));
  EXPECT_EQ(&const_key_pair.first, &const_key_tag.get());
  EXPECT_EQ(3, const_key_tag.get());
  EXPECT_EQ(0, element_ptr_kind(&const_key_tag.get()));

  // const 引用元素（1.1.2 ref 轮）：经引用折叠返回 const int&（不再是
  // tag<const int&>），指向同一 referent 且只读。
  int x = 5;
  cxx14::pair<const int&, int> const_reference_pair(x, 6);
  const int& const_reference_ref = cxx14::get<0>(
    cxx14::tag<cxx14::pair<const int&, int> >(const_reference_pair));
  EXPECT_EQ(&x, &const_reference_ref);
  EXPECT_EQ(0, element_ptr_kind(&const_reference_ref));

  // 非 const 引用元素：经引用折叠返回 int&，写穿 referent。
  cxx14::pair<int&, int> reference_pair(x, 7);
  int& reference_ref =
    cxx14::get<0>(cxx14::tag<cxx14::pair<int&, int> >(reference_pair));
  reference_ref = 50;
  EXPECT_EQ(50, x);
}

// CONTRACT: utility:22
// CONTRACT: utility:32
// CONTRACT: utility:37
TEST(UtilityConst, ConstStaticAndConstants)
{
  // piecewise_construct_t：C++14 explicit 默认构造；无 int 隐式转换。
  CXX14_EXPECT_TRAIT_TRUE((cxx14::is_constructible<cxx14::piecewise_construct_t>::value));
  EXPECT_FALSE(
    (cxx14::is_convertible<int, cxx14::piecewise_construct_t>::value));
  // const 常量对象可按值拷贝（C++14 constexpr 对象的可用性）。
  const cxx14::piecewise_construct_t piecewise_copy = cxx14::piecewise_construct;
  cxx14::piecewise_construct_t piecewise_value(piecewise_copy);
  EXPECT_EQ(sizeof(cxx14::piecewise_construct_t), sizeof(piecewise_value));

  // integer_sequence::size 是静态 const（契约 #32 的 C++98 载体），可作常量表达式。
  typedef cxx14::make_index_sequence<4>::__type sequence;
  EXPECT_EQ(static_cast<std::size_t>(4),
            (cxx14::integer_sequence<std::size_t, sequence>::size));
  int constant_bound[cxx14::integer_sequence<std::size_t, sequence>::size];
  EXPECT_EQ(4u, sizeof(constant_bound) / sizeof(constant_bound[0]));

  // 静态 const 成员经 const 对象读取（C++14 size() 的载体形态）。
  const cxx14::integer_sequence<std::size_t, sequence> const_sequence =
      cxx14::integer_sequence<std::size_t, sequence>();
  EXPECT_EQ(static_cast<std::size_t>(4), const_sequence.size);

  // seq_at<I>::value 是常量表达式。
  EXPECT_EQ(static_cast<std::size_t>(0), (cxx14::seq_at<sequence, 0>::value));
  EXPECT_EQ(static_cast<std::size_t>(2), (cxx14::seq_at<sequence, 2>::value));
  EXPECT_EQ(static_cast<std::size_t>(3), (cxx14::seq_at<sequence, 3>::value));
}
