// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// utility · C++14 标准模式测试（1.1.6 constexpr / auto / 返回类型审计）
//
// 1.1.6 审计结论（证据见 docs/验证/1.1.6/utility.md）：
//   * constexpr（P0 已修）：C++14 [pairs.pair] 规定 pair 默认/二参/拷贝/转换
//     构造与 make_pair 为 constexpr，[pairs.spec] 规定 ==/!=/</<=/>/>= 六比较
//     为 constexpr，[pair.piecewise] 规定 piecewise_construct_t 与
//     piecewise_construct 为 constexpr；本库 1.1.5 前全部缺标（静默不可常量
//     求值），1.1.6 用 CXX14_DETAIL_CONSTEXPR 补齐（C++14+ 落成 constexpr，
//     C++98/11 展开为空）。`pair::swap`/`operator=` 与 `swap(pair&,pair&)` 在
//     C++14 标准中不是 constexpr，保持不标。
//   * get 返回类型：索引 get 3 形态 + 按类型 get 6 形态与 std 逐项同型
//     （左值 T& / 常左值 const T& / 引用元素折叠；非引用元素右值返回 tag<T>
//     载体，对应 C++14 T&& 的 C++98 等价，不引入顶层 const）。
//   * auto / 尾置返回：utility.hpp 无 auto / decltype(auto) / 尾置返回；piecewise
//     常量类型为 `const piecewise_construct_t`、make_pair 返回 pair<decay...>。
//   * integer_sequence：size 为静态数据成员（非 size() 函数，契约 #32 要求可
//     ODR），seq_at::value 为静态常量成员；两者在 C++14 即常量表达式，保持
//     不改（B 类：访问器形态与 GCC 6.4 的 constexpr size() 函数不同，能力等价）。
//   * exchange/swap/forward/move 属 move 模块（task-117），本 TU 只做运行期
//     对照，不把其 constexpr 列为 utility 的验收面。
//
// 对拍口径：same-expression / same-argument 与 std 逐值对拍；类型断言与
// `decltype(std::get<...>)` 逐项同型（std::get 的 const& 返回类型在两标准库
// 一致）；右值载体 tag<T> 不与 std 的 T&& 做类型同型断言，只断言映射形态并
// 运行期取值对拍。分类行来源：docs/test-contract/utility.md（A 类 + 1.1.6 补行）。

#include <gtest/gtest.h>

#include <cxx14/utility/utility.hpp>

#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>

namespace
{

namespace cx = cxx14;

typedef cx::pair<int, long> pair_il;
typedef std::pair<int, long> std_pair_il;

// ---- 编译期：构造 / get / make_pair / 比较 / 引用元素 / piecewise ----

constexpr pair_il default_pair;
constexpr std_pair_il std_default_pair;
static_assert(default_pair.first == std_default_pair.first
                  && default_pair.second == std_default_pair.second,
              "constexpr pair() 常量求值，与 std 默认值一致");
static_assert(std::is_literal_type<pair_il>::value
                  == std::is_literal_type<std_pair_il>::value,
              "pair 的字面类型性与 std 对拍");

constexpr pair_il p_il(1, 2L);
constexpr std_pair_il std_p_il(1, 2L);
static_assert(p_il.first == 1 && p_il.second == 2L,
              "constexpr pair(const T1&, const T2&) 常量求值");
static_assert(cx::get<0>(p_il) == std::get<0>(std_p_il),
              "const 左值索引 get<0> 常量求值，与 std 对拍");
static_assert(cx::get<1>(p_il) == std::get<1>(std_p_il),
              "const 左值索引 get<1> 常量求值，与 std 对拍");
static_assert(cx::get<int>(p_il) == std::get<int>(std_p_il),
              "const 左值按类型 get<int> 常量求值，与 std 对拍");
static_assert(cx::get<long>(p_il) == std::get<long>(std_p_il),
              "const 左值按类型 get<long> 常量求值，与 std 对拍");

constexpr pair_il copy_pair(p_il);
static_assert(copy_pair.first == p_il.first && copy_pair.second == p_il.second,
              "constexpr 拷贝构造");

constexpr cx::pair<long, long> wide_pair(p_il);
constexpr std::pair<long, long> std_wide_pair(std_p_il);
static_assert(wide_pair.first == std_wide_pair.first
                  && wide_pair.second == std_wide_pair.second,
              "constexpr 转换构造，与 std 对拍");

constexpr pair_il made_pair = cx::make_pair(3, 4L);
constexpr std_pair_il std_made_pair = std::make_pair(3, 4L);
static_assert(made_pair.first == std_made_pair.first
                  && made_pair.second == std_made_pair.second,
              "constexpr make_pair 常量求值，与 std 对拍");
static_assert(std::is_same<decltype(made_pair), const pair_il>::value,
              "make_pair 返回 pair<decay(T1), decay(T2)>");

constexpr pair_il ord_lo(1, 2L);
constexpr pair_il ord_eq(1, 2L);
constexpr pair_il ord_hi(1, 3L);
constexpr pair_il ord_first_lt(2, 0L);
constexpr std_pair_il std_ord_lo(1, 2L);
constexpr std_pair_il std_ord_eq(1, 2L);
constexpr std_pair_il std_ord_hi(1, 3L);
constexpr std_pair_il std_ord_first_lt(2, 0L);
static_assert((ord_lo == ord_eq) == (std_ord_lo == std_ord_eq), "== constexpr 对拍");
static_assert((ord_lo != ord_eq) == (std_ord_lo != std_ord_eq), "!= constexpr 对拍");
static_assert((ord_lo < ord_hi) == (std_ord_lo < std_ord_hi), "< constexpr 对拍");
static_assert((ord_lo <= ord_hi) == (std_ord_lo <= std_ord_hi), "<= constexpr 对拍");
static_assert((ord_hi > ord_lo) == (std_ord_hi > std_ord_lo), "> constexpr 对拍");
static_assert((ord_hi >= ord_lo) == (std_ord_hi >= std_ord_lo), ">= constexpr 对拍");
static_assert((ord_lo < ord_first_lt) == (std_ord_lo < std_ord_first_lt),
              "首元素定序比较与 std 对拍");
static_assert(!(ord_lo < ord_eq), "相等对不满足 <");

// 引用元素：const 引用可绑定常量对象子对象；get 返回 const T& 且地址可常量取得。
constexpr cx::pair<const int &, const long &> cref_pair(p_il.first, p_il.second);
static_assert(cx::get<0>(cref_pair) == 1, "引用元素 get<0> 常量求值");
static_assert(cx::get<1>(cref_pair) == 2L, "引用元素 get<1> 常量求值");
static_assert(&cx::get<0>(cref_pair) == &p_il.first, "引用元素 get<0> 返回同一 referent");
static_assert(&cx::get<1>(cref_pair) == &p_il.second, "引用元素 get<1> 返回同一 referent");

// get 返回类型与 std 逐项同型（左值 / 常左值 / 按类型）。
static_assert(std::is_same<decltype(cx::get<0>(std::declval<pair_il &>())),
                           decltype(std::get<0>(std::declval<std_pair_il &>()))>::value,
              "get<0>(pair&) 返回类型与 std 同型（T&）");
static_assert(std::is_same<decltype(cx::get<0>(std::declval<const pair_il &>())),
                           decltype(std::get<0>(std::declval<const std_pair_il &>()))>::value,
              "get<0>(const pair&) 返回类型与 std 同型（const T&）");
static_assert(std::is_same<decltype(cx::get<int>(std::declval<const pair_il &>())),
                           decltype(std::get<int>(std::declval<const std_pair_il &>()))>::value,
              "按类型 get<int>(const pair&) 返回类型与 std 同型");
static_assert(std::is_same<decltype(cx::get<long>(std::declval<const pair_il &>())),
                           decltype(std::get<long>(std::declval<const std_pair_il &>()))>::value,
              "按类型 get<long>(const pair&) 返回类型与 std 同型");
static_assert(std::is_same<
                  decltype(cx::get<0>(cx::move(std::declval<pair_il &>()))),
                  cx::tag<int> >::value,
              "非引用元素右值 get<0> 返回 tag<T> 载体（C++14 T&& 的 C++98 等价）");
static_assert(std::is_same<
                  decltype(cx::get<0>(cx::move(std::declval<cx::pair<int &, long &> &>()))),
                  decltype(std::get<0>(std::declval<std::pair<int &, long &> &&>()))>::value,
              "引用元素右值 get<0> 返回原引用，与 std 同型");

// piecewise_construct_t / piecewise_construct 的 constexpr 与 cv 形态。
constexpr cx::piecewise_construct_t pw_flag = cx::piecewise_construct_t();
constexpr cx::piecewise_construct_t pw_default;
constexpr const cx::piecewise_construct_t &pw_ref = cx::piecewise_construct;
static_assert(std::is_empty<cx::piecewise_construct_t>::value
                  == std::is_empty<std::piecewise_construct_t>::value,
              "piecewise_construct_t 空类性与 std 对拍");
static_assert(std::is_default_constructible<cx::piecewise_construct_t>::value
                  == std::is_default_constructible<std::piecewise_construct_t>::value,
              "piecewise_construct_t 默认可构造性与 std 对拍");
static_assert(std::is_const<std::remove_reference<decltype((cx::piecewise_construct))>::type>::value
                  == std::is_const<std::remove_reference<decltype((std::piecewise_construct))>::type>::value,
              "piecewise_construct 的 const 性与 std 对拍");
static_assert(std::is_same<std::remove_cv<std::remove_reference<decltype((cx::piecewise_construct))>::type>::type,
                           cx::piecewise_construct_t>::value,
              "piecewise_construct 的底层类型为 piecewise_construct_t");
static_assert(std::is_same<decltype(pw_default), const cx::piecewise_construct_t>::value,
              "piecewise_construct_t 默认构造可常量求值");
static_assert(std::is_same<decltype(pw_flag), const cx::piecewise_construct_t>::value,
              "piecewise_construct_t 显式默认构造可常量求值");
static_assert(&pw_ref == &cx::piecewise_construct,
              "piecewise_construct 单例地址可常量取得");

// 序列常量：在 C++14 常量表达式中可直接使用（与 std 的 size() 访问器对拍）。
typedef cx::make_integer_sequence<int, 3>::type int_enc3;
typedef cx::make_index_sequence<4>::type index_enc4;
typedef cx::index_sequence<index_enc4> index_seq4;
static_assert(cx::seq_at<int_enc3, 0>::value == 0
                  && cx::seq_at<int_enc3, 2>::value == 2,
              "seq_at::value 是常量表达式");
static_assert(index_seq4::size == 4, "integer_sequence::size 是常量表达式");
static_assert(index_seq4::size == std::make_index_sequence<4>::size(),
              "integer_sequence::size 与 std 的 size() 值一致");
static_assert(cx::tuple_size<index_enc4>::value
                  == std::make_index_sequence<4>::size(),
              "序列编码 tuple_size 与 std 序列长度一致");
static_assert(std::is_same<cx::tuple_element<2, index_enc4>::type,
                           cx::integral_constant<cx::size_t, 2> >::value,
              "序列编码 tuple_element 为 integral_constant<T, I>");
static_assert(cx::tuple_element<2, index_enc4>::type::value == 2,
              "序列编码 tuple_element 的值常量表达式可读");

// pair 的 tuple 协议。
static_assert(cx::tuple_size<pair_il>::value == std::tuple_size<std_pair_il>::value,
              "tuple_size<pair> 与 std 一致");
static_assert(std::is_same<cx::tuple_element<0, pair_il>::type,
                           std::tuple_element<0, std_pair_il>::type>::value,
              "tuple_element<0, pair> 与 std 同型");
static_assert(std::is_same<cx::tuple_element<1, pair_il>::type,
                           std::tuple_element<1, std_pair_il>::type>::value,
              "tuple_element<1, pair> 与 std 同型");

// ---- 运行期：非 const 左值 / 引用元素 / 右值载体 / 边界值 ----

TEST(UtilityConstexpr, PairRuntimeAndGets)
{
  pair_il p(10, 20L);
  std_pair_il sp(10, 20L);

  int &first = cx::get<0>(p);
  long &second = cx::get<1>(p);
  EXPECT_EQ(std::get<0>(sp), first);
  EXPECT_EQ(std::get<1>(sp), second);
  EXPECT_EQ(&p.first, &first);
  EXPECT_EQ(&p.second, &second);

  // 非 const 左值 get 可写穿（与 std 的 T& 语义一致）。
  first = 11;
  EXPECT_EQ(std::get<0>(sp) + 1, p.first);
  p.second = 21L;
  EXPECT_EQ(std::get<1>(sp) + 1, cx::get<1>(p));

  long &by_type_second = cx::get<long>(p);
  EXPECT_EQ(&p.second, &by_type_second);
  int &by_type_first = cx::get<int>(p);
  EXPECT_EQ(&p.first, &by_type_first);

  const pair_il &cp = p;
  const int &cfirst = cx::get<0>(cp);
  const long &csecond = cx::get<long>(cp);
  EXPECT_EQ(&p.first, &cfirst);
  EXPECT_EQ(&p.second, &csecond);
  EXPECT_EQ(11, cfirst);
  EXPECT_EQ(21L, csecond);

  pair_il copy(p);
  pair_il assigned;
  assigned = p;
  EXPECT_EQ(cfirst, copy.first);
  EXPECT_EQ(csecond, assigned.second);
  cx::pair<long, long> wide(p);
  std_pair_il sp_now(p.first, p.second);
  std::pair<long, long> std_wide(sp_now);
  EXPECT_EQ(std_wide.first, wide.first);
  EXPECT_EQ(std_wide.second, wide.second);

  pair_il mk = cx::make_pair(5, 6L);
  std_pair_il std_mk = std::make_pair(5, 6L);
  EXPECT_EQ(std::get<0>(std_mk), mk.first);
  EXPECT_EQ(std::get<1>(std_mk), mk.second);

  // 比较与 swap 运行期对拍（swap 在 C++14 不是 constexpr，仅运行期语义）。
  pair_il a(1, 2L);
  pair_il b(3, 4L);
  pair_il sa(1, 2L);
  pair_il sb(3, 4L);
  std::swap(sa, sb);
  cx::swap(a, b);
  EXPECT_EQ(sa.first, a.first);
  EXPECT_EQ(sa.second, a.second);
  EXPECT_EQ(sb.first, b.first);
  EXPECT_EQ(sb.second, b.second);
  EXPECT_EQ((sa < sb), (a < b));
  EXPECT_EQ((sa == sb), (a == b));
}

TEST(UtilityConstexpr, RvalueCarrierRuntime)
{
  pair_il p(11, 12L);

  auto tag_first = cx::get<0>(cx::move(p));
  EXPECT_EQ(11, tag_first.get());
  auto tag_second = cx::get<long>(cx::move(p));
  EXPECT_EQ(12L, tag_second.get());

  pair_il tag_moved(cx::move(p));
  EXPECT_EQ(11, tag_moved.first);
  EXPECT_EQ(12L, tag_moved.second);

  // 引用元素右值 get：返回原 referent 引用（引用折叠），可写穿。
  int x = 7;
  long y = 8L;
  cx::pair<int &, long &> r(x, y);
  int &rx = cx::get<0>(cx::move(r));
  long &ry = cx::get<1>(cx::move(r));
  EXPECT_EQ(&x, &rx);
  EXPECT_EQ(&y, &ry);
  rx = 70;
  ry = 80L;
  EXPECT_EQ(70, x);
  EXPECT_EQ(80L, y);
}

TEST(UtilityConstexpr, PiecewiseAndSequenceRuntime)
{
  const cx::piecewise_construct_t &ref = cx::piecewise_construct;
  EXPECT_EQ(&cx::piecewise_construct, &ref);
  EXPECT_TRUE(std::is_empty<cx::piecewise_construct_t>::value);
  cx::piecewise_construct_t copy(ref);
  (void)copy;

  typedef cx::make_index_sequence<4>::type enc;
  typedef cx::index_sequence<enc> seq;
  EXPECT_EQ(4u, seq::size);
  EXPECT_EQ(std::make_index_sequence<4>::size(), seq::size);
  EXPECT_EQ(static_cast<std::size_t>(0), (cx::seq_at<enc, 0>::value));
  EXPECT_EQ(static_cast<std::size_t>(3), (cx::seq_at<enc, 3>::value));
  EXPECT_EQ(4u, (cx::tuple_size<enc>::value));
  EXPECT_EQ(std::make_index_sequence<4>::size(),
            (cx::tuple_size<cx::make_index_sequence<4>::type>::value));
}

TEST(UtilityConstexpr, BoundaryExtremeValues)
{
  const int imin = std::numeric_limits<int>::min();
  const int imax = std::numeric_limits<int>::max();
  const long lmin = std::numeric_limits<long>::min();
  const long lmax = std::numeric_limits<long>::max();

  pair_il ext_lo(imin, lmax);
  pair_il ext_hi(imax, lmin);
  pair_il ext_eq(imin, lmax);
  pair_il zero;
  std_pair_il std_lo(imin, lmax);
  std_pair_il std_hi(imax, lmin);
  std_pair_il std_eq(imin, lmax);
  std_pair_il std_zero;

  EXPECT_EQ(std::get<0>(std_lo), cx::get<0>(ext_lo));
  EXPECT_EQ(std::get<1>(std_lo), cx::get<1>(ext_lo));
  EXPECT_EQ(std::get<0>(std_zero), cx::get<0>(zero));
  EXPECT_EQ(std::get<1>(std_zero), cx::get<1>(zero));

  EXPECT_EQ((std_lo == std_eq), (ext_lo == ext_eq));
  EXPECT_EQ((std_lo != std_hi), (ext_lo != ext_hi));
  EXPECT_EQ((std_lo < std_hi), (ext_lo < ext_hi));
  EXPECT_EQ((std_hi > std_lo), (ext_hi > ext_lo));
  EXPECT_EQ((std_lo <= std_eq), (ext_lo <= ext_eq));
  EXPECT_EQ((std_hi >= std_lo), (ext_hi >= ext_lo));
  EXPECT_EQ((std_zero < std_lo), (zero < ext_lo));
  EXPECT_EQ((std_zero > std_hi), (zero > ext_hi));
}

} // namespace
