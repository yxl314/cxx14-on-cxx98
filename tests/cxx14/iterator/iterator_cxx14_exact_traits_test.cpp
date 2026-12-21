// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// iterator · C++14 标准模式 · 1.1.5 类类型 trait 精确断言（铁面测试整改迁移）。
//
// 本 TU 承接原 C++98 测试中依赖 C++14 精确类类型 trait 的断言（已迁入本 TU），
// 全部为无条件直接断言/与 std 逐值对拍：
//   * streambuf 迭代器构造的 is_nothrow_* 精确值（N4140 [istreambuf.iterator]
//     /[ostreambuf.iterator] 强制 noexcept 的 trait 推论）；
//   * reverse/move/back_insert/insert 迭代器的 is_constructible 精确值；
//   * move-only 元素的 is_copy_constructible/is_copy_assignable 为假。
// 契约：`docs/test-contract/iterator.md`；证据见
// `docs/验证/1.1.5/iterator.md`（铁面测试整改节）。只经公开聚合头，-std=c++14。

#include <cxx14/iterator/iterator.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <istream>
#include <ostream>
#include <streambuf>
#include <vector>

#include <gtest/gtest.h>

namespace
{

typedef cxx14::istreambuf_iterator<char> exact_istreambuf;
typedef cxx14::ostreambuf_iterator<char> exact_ostreambuf;

// 严格 move-only 元素：拷贝特殊成员私有化，仅可默认/显式构造。
class exact_move_only_elem
{
public:
  exact_move_only_elem() : value(0) {}
  explicit exact_move_only_elem(int v) : value(v) {}

  int value;

private:
  exact_move_only_elem(const exact_move_only_elem&);
  exact_move_only_elem& operator=(const exact_move_only_elem&);
};

} // namespace

/* streambuf 迭代器：标准强制 nothrow 构造的 trait 精确值（直接断言 + std 对拍）。 */
static_assert(cxx14::is_nothrow_default_constructible<exact_istreambuf>::value,
              "标准强制: istreambuf_iterator 默认构造 nothrow");
static_assert((cxx14::is_nothrow_constructible<exact_istreambuf,
                                                std::istream&>::value),
              "标准强制: istreambuf_iterator(istream&) nothrow");
static_assert((cxx14::is_nothrow_constructible<exact_istreambuf,
                                                std::streambuf*>::value),
              "标准强制: istreambuf_iterator(streambuf*) nothrow");
static_assert((cxx14::is_nothrow_constructible<exact_ostreambuf,
                                                std::ostream&>::value),
              "标准强制: ostreambuf_iterator(ostream&) nothrow");
static_assert((cxx14::is_nothrow_constructible<exact_ostreambuf,
                                                std::streambuf*>::value),
              "标准强制: ostreambuf_iterator(streambuf*) nothrow");

static_assert(cxx14::is_nothrow_default_constructible<exact_istreambuf>::value ==
                  std::is_nothrow_default_constructible<
                      std::istreambuf_iterator<char> >::value,
              "trait 对拍: is_nothrow_default_constructible<istreambuf>");
static_assert((cxx14::is_nothrow_constructible<exact_istreambuf,
                                                std::istream&>::value ==
               std::is_nothrow_constructible<std::istreambuf_iterator<char>,
                                             std::istream&>::value),
              "trait 对拍: is_nothrow_constructible<istreambuf, istream&>");
static_assert((cxx14::is_nothrow_constructible<exact_istreambuf,
                                                std::streambuf*>::value ==
               std::is_nothrow_constructible<std::istreambuf_iterator<char>,
                                             std::streambuf*>::value),
              "trait 对拍: is_nothrow_constructible<istreambuf, streambuf*>");
static_assert((cxx14::is_nothrow_constructible<exact_ostreambuf,
                                                std::ostream&>::value ==
               std::is_nothrow_constructible<std::ostreambuf_iterator<char>,
                                             std::ostream&>::value),
              "trait 对拍: is_nothrow_constructible<ostreambuf, ostream&>");
static_assert((cxx14::is_nothrow_constructible<exact_ostreambuf,
                                                std::streambuf*>::value ==
               std::is_nothrow_constructible<std::ostreambuf_iterator<char>,
                                             std::streambuf*>::value),
              "trait 对拍: is_nothrow_constructible<ostreambuf, streambuf*>");

/* 适配器可构造性精确值（原 conversion_safety 对应断言的 C++14 迁移；直接断言 + std 对拍）。 */
static_assert((cxx14::is_constructible<cxx14::reverse_iterator<int*>,
                                        int*>::value),
              "契约: reverse_iterator<int*> 可由 int* 构造");
static_assert((cxx14::is_constructible<cxx14::move_iterator<int*>,
                                        int*>::value),
              "契约: move_iterator<int*> 可由 int* 构造");
static_assert((cxx14::is_constructible<
                   cxx14::back_insert_iterator<std::vector<int> >,
                   std::vector<int>&>::value),
              "契约: back_insert_iterator 可由容器引用构造");
static_assert((cxx14::is_constructible<
                   cxx14::insert_iterator<std::vector<int> >,
                   std::vector<int>&,
                   std::vector<int>::iterator>::value),
              "契约: insert_iterator 可由容器引用与位置迭代器构造");

static_assert((cxx14::is_constructible<cxx14::reverse_iterator<int*>,
                                        int*>::value ==
               std::is_constructible<std::reverse_iterator<int*>,
                                     int*>::value),
              "trait 对拍: is_constructible<reverse_iterator<int*>, int*>");
static_assert((cxx14::is_constructible<cxx14::move_iterator<int*>,
                                        int*>::value ==
               std::is_constructible<std::move_iterator<int*>,
                                     int*>::value),
              "trait 对拍: is_constructible<move_iterator<int*>, int*>");
static_assert((cxx14::is_constructible<
                   cxx14::back_insert_iterator<std::vector<int> >,
                   std::vector<int>&>::value ==
               std::is_constructible<
                   std::back_insert_iterator<std::vector<int> >,
                   std::vector<int>&>::value),
              "trait 对拍: is_constructible<back_insert_iterator, vector&>");
static_assert((cxx14::is_constructible<
                   cxx14::insert_iterator<std::vector<int> >,
                   std::vector<int>&,
                   std::vector<int>::iterator>::value ==
               std::is_constructible<
                   std::insert_iterator<std::vector<int> >,
                   std::vector<int>&,
                   std::vector<int>::iterator>::value),
              "trait 对拍: is_constructible<insert_iterator, vector&, iterator>");

/* move-only 元素：拷贝构造/拷贝赋值不可用（精确值，无 std 对拍对象）。 */
static_assert(!cxx14::is_copy_constructible<exact_move_only_elem>::value,
              "契约: move-only 元素不可拷贝构造");
static_assert(!cxx14::is_copy_assignable<exact_move_only_elem>::value,
              "契约: move-only 元素不可拷贝赋值");

TEST(IteratorCxx14ExactTraits, AdaptersConstructibleAndMoveOnlyRejected)
{
  int values[3] = {1, 2, 3};
  cxx14::reverse_iterator<int*> rev(values + 3);
  cxx14::move_iterator<int*> mov(values);
  EXPECT_EQ(3, *rev);
  EXPECT_EQ(1, *mov);

  std::vector<int> out;
  cxx14::back_insert_iterator<std::vector<int> > back(out);
  *back++ = 7;
  cxx14::insert_iterator<std::vector<int> > ins(out, out.begin());
  *ins++ = 5;
  EXPECT_EQ(2u, out.size());
  EXPECT_EQ(5, out[0]);
  EXPECT_EQ(7, out[1]);

  EXPECT_TRUE((cxx14::is_constructible<cxx14::reverse_iterator<int*>,
                                       int*>::value));
  EXPECT_FALSE(cxx14::is_copy_constructible<exact_move_only_elem>::value);
  EXPECT_FALSE(cxx14::is_copy_assignable<exact_move_only_elem>::value);
}
