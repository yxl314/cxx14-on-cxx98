// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator · C++14 标准模式 · 1.1.9 拷贝赋值声明与行为（C++11+ 档显式默认化）。
//
// 1.1.9 审计：reverse_iterator / ostream_iterator 有用户提供的同型拷贝构造；
// C++14 档若沿用隐式拷贝赋值，宿主 GCC>=9/Clang 的 -Wdeprecated-copy
// （Clang 为 -Wdeprecated-copy-with-user-provided-copy）会使消费方 `a = b`
// 在 -Werror 严格档编译失败（GCC 6.4 无该诊断）。头文件在 C++11+ 档显式
// `operator=(const T&) = default`，与 GCC 6.4 的隐式逐成员赋值等价：平凡、
// noexcept；1.1.5 的「拷贝构造非 noexcept」结论保持不变。
// 本 TU 在 C++14 严格档以同型赋值表达式覆盖上述修复，并断言赋值侧 trait
// 及与宿主 std 的可观察一致值：
//   * reverse_iterator 同型赋值 / 链式赋值 / 跨 const 转换后赋值；
//   * ostream_iterator 同型赋值携带流指针与分隔符（写穿同一 ostream）；
//   * 九类适配器 is_copy_assignable / is_trivially_copy_assignable /
//     is_nothrow_copy_assignable 均为真（GCC 6.4 隐式赋值可观察语义一致）。
// 契约：`docs/test-contract/iterator.md`；证据见 `docs/验证/1.1.9/iterator.md`。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <iterator>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::reverse_iterator<int *> reverse_int;
typedef cxx14::reverse_iterator<const int *> reverse_const_int;
typedef cxx14::ostream_iterator<int> ostream_int;

// 赋值侧 trait：cxx14 与宿主 std 的可观察值应一致（GCC 6.4 隐式逐成员赋值
// 平凡且 noexcept；显式默认化不改变这一语义）。
template <typename T>
void check_copy_assignable()
{
  static_assert(cxx14::is_copy_assignable<T>::value,
                "copy assignable expected");
  static_assert(cxx14::is_trivially_copy_assignable<T>::value,
                "copy assignment expected to stay trivial");
  static_assert(cxx14::is_nothrow_copy_assignable<T>::value,
                "copy assignment expected to stay noexcept");
}

// CONTRACT: iterator:44
TEST(IteratorCxx14CopyAssign, ReverseIteratorAssignmentIsTrivialAndUsable)
{
  // 1.1.5 结论保持（拷贝构造用户提供：非平凡、非 noexcept）。
  static_assert(!cxx14::is_trivially_copy_constructible<reverse_int>::value,
                "user-provided copy ctor stays non-trivial");
  static_assert(!cxx14::is_nothrow_copy_constructible<reverse_int>::value,
                "user-provided copy ctor stays potentially throwing in 1.1.5");
  // 1.1.9 赋值侧：平凡、noexcept，与宿主 std 一致。
  static_assert(cxx14::is_trivially_copy_assignable<reverse_int>::value ==
                    std::is_trivially_copy_assignable<reverse_int>::value,
                "trivial copy assign parity with std");
  static_assert(cxx14::is_nothrow_copy_assignable<reverse_int>::value ==
                    std::is_nothrow_copy_assignable<reverse_int>::value,
                "nothrow copy assign parity with std");
  check_copy_assignable<reverse_int>();

  int values[5] = {10, 20, 30, 40, 50};
  reverse_int at_end(values + 5);
  reverse_int at_third(values + 3);
  at_third = at_end; // base(values+5) 解引用 values[4] == 50
  EXPECT_TRUE(at_third.base() == values + 5);
  EXPECT_EQ(50, *at_third);

  // 链式赋值：operator= 返回 *this 引用。
  (at_third = at_end) = reverse_int(values + 2); // base(values+2) -> values[1] == 20
  EXPECT_TRUE(at_third.base() == values + 2);
  EXPECT_EQ(20, *at_third);

  // 跨 const 转换：源 reverse_iterator<int*> 经转换构造再同型赋值。
  reverse_const_int const_view(values + 5);
  const_view = reverse_int(values + 4); // base(values+4) -> values[3] == 40
  EXPECT_TRUE(const_view.base() == values + 4);
  EXPECT_EQ(40, *const_view);
}

// CONTRACT: iterator:44
TEST(IteratorCxx14CopyAssign, OstreamIteratorAssignmentCopiesStreamAndDelimiter)
{
  static_assert(
      !cxx14::is_trivially_copy_constructible<ostream_int>::value,
      "user-provided copy ctor stays non-trivial");
  static_assert(cxx14::is_trivially_copy_assignable<ostream_int>::value ==
                    std::is_trivially_copy_assignable<ostream_int>::value,
                "trivial copy assign parity with std");
  static_assert(cxx14::is_nothrow_copy_assignable<ostream_int>::value ==
                    std::is_nothrow_copy_assignable<ostream_int>::value,
                "nothrow copy assign parity with std");
  check_copy_assignable<ostream_int>();

  std::ostringstream output;
  ostream_int target(output, "?");
  ostream_int source(output, ",");
  target = source; // 流指针与分隔符一并复制
  *target = 7;
  *target = 8;
  EXPECT_EQ("7,8,", output.str());

  // 链式赋值：同型赋值返回左值引用，可继续经 operator=(const int&) 写值。
  ostream_int second(output, "|");
  (second = source) = 9;
  EXPECT_EQ("7,8,9,", output.str());
  second = source;
  *second = 10;
  EXPECT_EQ("7,8,9,10,", output.str());
}

// CONTRACT: iterator:44
TEST(IteratorCxx14CopyAssign, AllAdaptersAreCopyAssignableAndNothrow)
{
  check_copy_assignable<cxx14::reverse_iterator<int *> >();
  check_copy_assignable<cxx14::move_iterator<int *> >();
  check_copy_assignable<cxx14::back_insert_iterator<std::vector<int> > >();
  check_copy_assignable<cxx14::front_insert_iterator<std::vector<int> > >();
  check_copy_assignable<cxx14::insert_iterator<std::vector<int> > >();
  check_copy_assignable<cxx14::istream_iterator<int> >();
  check_copy_assignable<cxx14::ostream_iterator<int> >();
  check_copy_assignable<cxx14::istreambuf_iterator<char> >();
  check_copy_assignable<cxx14::ostreambuf_iterator<char> >();

  // 与宿主 std 赋值侧三 trait 逐值对拍（GCC 6.4 隐式赋值可观察值）。
  static_assert(
      cxx14::is_trivially_copy_assignable<
          cxx14::move_iterator<int *> >::value ==
          std::is_trivially_copy_assignable<
              std::move_iterator<int *> >::value &&
      cxx14::is_trivially_copy_assignable<
          cxx14::istream_iterator<int> >::value ==
          std::is_trivially_copy_assignable<
              std::istream_iterator<int> >::value &&
      cxx14::is_trivially_copy_assignable<
          cxx14::istreambuf_iterator<char> >::value ==
          std::is_trivially_copy_assignable<
              std::istreambuf_iterator<char> >::value,
      "stream iterator assignment trivial parity with std");
}

} // namespace
