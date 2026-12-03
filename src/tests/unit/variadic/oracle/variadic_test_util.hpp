// ===========================================================================
// src/tests/unit/variadic/oracle/variadic_test_util.hpp
//
// variadic 契约测试共享辅助（纯 C++98，由各 *_test.cpp 在 include 公开头后
// include；oracle/ 子目录自动加入测试 TU 的 include 路径）。
//
// 只依赖公开头暴露的类型/宏，不 include detail/**：
//   * 本地最小 same<A,B>（C++98 无 is_same；不引入 type_traits 模块依赖）；
//   * all_ints<N>：N 个 int 的类型表（元数矩阵用）；
//   * 构造目标类型：支持 0~8 元 int 构造的 variadic_target；
//   * 转发精度目标：引用/数组/函数/volatile/成员指针/tag 消费端；
//   * counted：静态拷贝计数类型（转发拷贝次数断言用）；
//   * in_place 对齐存储：storage<T>。
// ===========================================================================
#ifndef CXX14_TESTS_VARIADIC_TEST_UTIL_HPP
#define CXX14_TESTS_VARIADIC_TEST_UTIL_HPP 1

#include <cstddef>
#include <new>

#include "variadic_oracle_targets.hpp"

namespace vtest
{

// ---- 最小 is_same（编译期常量） ----
/* 老 GCC（4.4.7）的 SFINAE 缺陷：类模板内的匿名枚举直接传给 EXPECT_TRUE 时，
 * gtest 的 AssertionResult 模板构造会被隐式转换探测误禁用（报
 * "no matching function ... <anonymous enum>"）。改用 static const int 编译期
 * 常量（头内 out-of-line 定义；C++98 合法），语义不变。 */
template <typename A, typename B>
struct same
{
  static const int value = 0;
};

template <typename A>
struct same<A, A>
{
  static const int value = 1;
};

template <typename A, typename B>
const int same<A, B>::value;

template <typename A>
const int same<A, A>::value;

// ---- N 个 int 的类型表：all_ints<0> = null_type ----
template <int _N>
struct all_ints
{
  typedef ::cxx14::typelist<int, typename all_ints<_N - 1>::type> type;
};

template <>
struct all_ints<0>
{
  typedef ::cxx14::null_type type;
};

} // namespace vtest

#endif // CXX14_TESTS_VARIADIC_TEST_UTIL_HPP
