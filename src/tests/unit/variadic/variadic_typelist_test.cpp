// ===========================================================================
// src/tests/unit/variadic/variadic_typelist_test.cpp
//
// 契约簇：类型表（typelist）查询与变换 —— [meta] 20.15 的 C++98 编码 +
// 本库 scoped 承诺（typelist.hpp 头注释）：
//   * null_type / typelist<H, T=null_type> 基础结构（head/tail）；
//   * tuple_size：空表 0、N 元、cv 限定表转发；
//   * tuple_element：0..7、深表、cv 限定表（元素加同顶层 cv）；
//   * contains：头/中/尾命中、未命中、cv 表转发、重复类型取"包含"语义；
//   * index_of：命中取首个下标、未命中 = 表长、npos == 表长（哨兵非 -1）、
//     cv 表转发、命中即止（深表首元命中可编译）；
//   * push_front / push_back / concat：空表/非空表、N 元、深表；
//   * 类型表无元数上限（64/96 元查询可编译；construct 才有 0~8 上限）。
// ===========================================================================

#include <cxx14/variadic/variadic.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include "variadic_test_util.hpp"

namespace
{

typedef ::cxx14::null_type null_type;
typedef ::cxx14::typelist<int, null_type> list1;
typedef ::cxx14::typelist<int,
                          ::cxx14::typelist<char, null_type> > list2;
typedef ::cxx14::typelist<int,
                          ::cxx14::typelist<char,
                                            ::cxx14::typelist<double,
                                                              null_type> > >
    list3;

// 64 元深表：0..63 依次为 int/char/double/long 循环（查询算法深度验证）。
template <int _N>
struct deep_list_impl;
template <>
struct deep_list_impl<0>
{
  typedef null_type type;
};
template <int _N>
struct deep_list_impl
{
  typedef typename deep_list_impl<_N - 1>::type tail;
  typedef ::cxx14::typelist<long, tail> type; // 统一用 long 便于 index_of 验证
};

} // namespace

// ---------------------------------------------------------------------------
// 基础结构
// ---------------------------------------------------------------------------
TEST(VariadicTypelist, BasicStructure)
{
  // null_type 只是终结符；typelist<H,T> 暴露 head/tail 结构
  EXPECT_TRUE((vtest::same<
               ::cxx14::typelist<int>::head, int>::value));
  EXPECT_TRUE((vtest::same<
               ::cxx14::typelist<int>::tail, null_type>::value));
  EXPECT_TRUE((vtest::same<
               ::cxx14::typelist<int, ::cxx14::typelist<
                                          char> >::head, int>::value));
  EXPECT_TRUE((vtest::same<
               ::cxx14::typelist<int, ::cxx14::typelist<
                                          char> >::tail,
               ::cxx14::typelist<char> >::value));
}

// ---------------------------------------------------------------------------
// tuple_size
// ---------------------------------------------------------------------------
TEST(VariadicTypelist, TupleSize)
{
  EXPECT_TRUE((::cxx14::tuple_size<null_type>::value == 0u));
  EXPECT_TRUE((::cxx14::tuple_size<list1>::value == 1u));
  EXPECT_TRUE((::cxx14::tuple_size<list2>::value == 2u));
  EXPECT_TRUE((::cxx14::tuple_size<list3>::value == 3u));
  EXPECT_TRUE((::cxx14::tuple_size<vtest::all_ints<8>::type>::value == 8u));
  EXPECT_TRUE((::cxx14::tuple_size<deep_list_impl<64>::type>::value == 64u));

  // cv 限定类型表：长度不变（对齐标准 tuple_size 的 cv 转发语义）
  EXPECT_TRUE((::cxx14::tuple_size<const list2>::value == 2u));
  EXPECT_TRUE((::cxx14::tuple_size<volatile list2>::value == 2u));
  EXPECT_TRUE((::cxx14::tuple_size<const volatile list2>::value == 2u));
}

// ---------------------------------------------------------------------------
// tuple_element
// ---------------------------------------------------------------------------
TEST(VariadicTypelist, TupleElement)
{
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<0, list3>::type,
                           int>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<1, list3>::type,
                           char>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<2, list3>::type,
                           double>::value));

  typedef vtest::all_ints<8>::type list8;
  EXPECT_TRUE(
      (vtest::same< ::cxx14::tuple_element<0, list8>::type, int>::value));
  EXPECT_TRUE(
      (vtest::same< ::cxx14::tuple_element<7, list8>::type, int>::value));

  // 深表第 63 元
  typedef deep_list_impl<64>::type deep64;
  EXPECT_TRUE(
      (vtest::same< ::cxx14::tuple_element<63, deep64>::type, long>::value));
  EXPECT_TRUE(
      (vtest::same< ::cxx14::tuple_element<0, deep64>::type, long>::value));

  // cv 限定表：元素带相同的顶层 cv（对齐标准 tuple_element 语义）
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<1, const list3>::type,
                           const char>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<1, volatile list3>::type,
                           volatile char>::value));
  EXPECT_TRUE((vtest::same<
               ::cxx14::tuple_element<1, const volatile list3>::type,
               const volatile char>::value));
  // 已带 cv 的元素不再叠加（add_const/add_volatile 幂等）
  typedef ::cxx14::typelist<const int, ::cxx14::typelist<volatile char> > cv_list;
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<0, const cv_list>::type,
                           const int>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<1, volatile cv_list>::type,
                           volatile char>::value));
}

// ---------------------------------------------------------------------------
// contains
// ---------------------------------------------------------------------------
TEST(VariadicTypelist, Contains)
{
  typedef ::cxx14::typelist<int,
                            ::cxx14::typelist<char,
                                              ::cxx14::typelist<double,
                                                                null_type> > >
      tl;
  EXPECT_TRUE((::cxx14::contains<tl, int>::value == true)); // 头部命中
  EXPECT_TRUE((::cxx14::contains<tl, char>::value == true)); // 中段命中
  EXPECT_TRUE((::cxx14::contains<tl, double>::value == true)); // 尾部命中
  EXPECT_FALSE((::cxx14::contains<tl, long>::value == true)); // 未命中
  EXPECT_FALSE((::cxx14::contains<null_type, int>::value == true));
  EXPECT_FALSE((::cxx14::contains<list1, const int>::value == true)); // 恒等匹配，不忽略 cv

  // 重复类型：包含语义为真；index_of 取首次出现
  typedef ::cxx14::typelist<int, ::cxx14::typelist<char,
                                                   ::cxx14::typelist<int> > >
      dup;
  EXPECT_TRUE((::cxx14::contains<dup, int>::value == true));
  EXPECT_TRUE((::cxx14::index_of<dup, int>::value == 0u));
  EXPECT_TRUE((::cxx14::contains<dup, char>::value == true));
  EXPECT_FALSE((::cxx14::contains<dup, double>::value == true));

  // cv 限定表转发（元素按恒等匹配，表 cv 不影响结果）
  EXPECT_TRUE((::cxx14::contains<const tl, char>::value == true));
  EXPECT_TRUE((::cxx14::contains<volatile tl, double>::value == true));
  EXPECT_TRUE((::cxx14::contains<const volatile tl, int>::value == true));
  EXPECT_FALSE((::cxx14::contains<const tl, long>::value == true));
}

// ---------------------------------------------------------------------------
// index_of（未命中哨兵 = 表长，不是 -1）
// ---------------------------------------------------------------------------
TEST(VariadicTypelist, IndexOf)
{
  typedef ::cxx14::typelist<int,
                            ::cxx14::typelist<char,
                                              ::cxx14::typelist<double,
                                                                null_type> > >
      tl;
  EXPECT_TRUE((::cxx14::index_of<tl, int>::value == 0u));
  EXPECT_TRUE((::cxx14::index_of<tl, char>::value == 1u));
  EXPECT_TRUE((::cxx14::index_of<tl, double>::value == 2u));
  EXPECT_TRUE((::cxx14::index_of<tl, long>::value == 3u)); // 未命中 = 表长
  EXPECT_TRUE((::cxx14::index_of<null_type, int>::value == 0u));

  // npos 是延迟定义的静态常量：命中/未命中/空表都等于表长
  EXPECT_TRUE((::cxx14::index_of<tl, int>::npos == 3u));
  EXPECT_TRUE((::cxx14::index_of<tl, long>::npos == 3u));
  EXPECT_TRUE((::cxx14::index_of<null_type, int>::npos == 0u));
  EXPECT_TRUE((::cxx14::index_of<list1, int>::npos == 1u));

  // cv 限定表转发
  EXPECT_TRUE((::cxx14::index_of<const tl, char>::value == 1u));
  EXPECT_TRUE((::cxx14::index_of<volatile tl, double>::value == 2u));
  EXPECT_TRUE((::cxx14::index_of<const volatile tl, long>::value == 3u));

  // 重复类型取首次出现；命中即止（96 元深表首元命中可编译，不展开整表）
  typedef ::cxx14::typelist<long, deep_list_impl<95>::type> deep96;
  EXPECT_TRUE((::cxx14::index_of<deep96, long>::value == 0u));
  typedef ::cxx14::typelist<int,
                            ::cxx14::typelist<int,
                                              ::cxx14::typelist<int> > >
      dup3;
  EXPECT_TRUE((::cxx14::index_of<dup3, int>::value == 0u));
}

// ---------------------------------------------------------------------------
// push_front / push_back / concat
// ---------------------------------------------------------------------------
TEST(VariadicTypelist, Transforms)
{
  // push_front：空表/非空表/结果结构
  typedef ::cxx14::push_front<null_type, int>::type pf0;
  EXPECT_TRUE((::cxx14::tuple_size<pf0>::value == 1u));
  EXPECT_TRUE((vtest::same<pf0, list1>::value));

  typedef ::cxx14::push_front<list2, double>::type pf2;
  EXPECT_TRUE((::cxx14::tuple_size<pf2>::value == 3u));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<0, pf2>::type,
                           double>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<1, pf2>::type,
                           int>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<2, pf2>::type,
                           char>::value));

  // push_back：空表/非空表
  typedef ::cxx14::push_back<null_type, int>::type pb0;
  EXPECT_TRUE((vtest::same<pb0, list1>::value));

  typedef ::cxx14::push_back<list2, double>::type pb2;
  EXPECT_TRUE((::cxx14::tuple_size<pb2>::value == 3u));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<0, pb2>::type,
                           int>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<1, pb2>::type,
                           char>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<2, pb2>::type,
                           double>::value));

  // concat：空+空/空+表/表+空/表+表
  typedef ::cxx14::concat<null_type, null_type>::type c00;
  EXPECT_TRUE((::cxx14::tuple_size<c00>::value == 0u));
  typedef ::cxx14::concat<list2, null_type>::type c20;
  EXPECT_TRUE((::cxx14::tuple_size<c20>::value == 2u));
  typedef ::cxx14::concat<null_type, list2>::type c02;
  EXPECT_TRUE((vtest::same<c02, list2>::value));
  typedef ::cxx14::concat<list1, list2>::type c12;
  EXPECT_TRUE((::cxx14::tuple_size<c12>::value == 3u));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<0, c12>::type,
                           int>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<1, c12>::type,
                           int>::value));
  EXPECT_TRUE((vtest::same< ::cxx14::tuple_element<2, c12>::type,
                           char>::value));

  // 8+8 拼接 = 16 元（类型表无元数上限）
  typedef vtest::all_ints<8>::type l8;
  typedef ::cxx14::concat<l8, l8>::type l16;
  EXPECT_TRUE((::cxx14::tuple_size<l16>::value == 16u));

  // 深表尾插：64 元 + push_back
  typedef deep_list_impl<64>::type d64;
  typedef ::cxx14::push_back<d64, int>::type d65;
  EXPECT_TRUE((::cxx14::tuple_size<d65>::value == 65u));
  EXPECT_TRUE(
      (vtest::same< ::cxx14::tuple_element<64, d65>::type, int>::value));
}
