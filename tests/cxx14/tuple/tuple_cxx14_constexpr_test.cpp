// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// tuple · C++14 标准模式测试（1.1.6 constexpr / auto / 返回类型审计）
//
// 1.1.6 审计结论（证据见 docs/验证/1.1.6/tuple.md）：
//   * constexpr：按 C++14 [tuple]（N4140 §20.4）与 GCC 6.4 <tuple> 站点补齐
//     公开 API 标注——_Head_base / _Tuple_impl / tuple 的 constexpr 构造、
//     下标 get / 类型 get / __get_helper、make_tuple / tie / forward_as_tuple、
//     tuple_cat、__tuple_compare 及六个比较算子、piecewise_construct_t 构造与
//     对象；ignore 及其 const 赋值算子按 LWG 2773（C++14 DR）补标 constexpr；
//     swap / 赋值不标（C++14 无 constexpr 依据，GCC 6.4 亦无）。
//   * auto / 返回类型：头文件无 auto / decltype(auto) / 尾置返回类型（仅注释 1
//     处）；返回类型全部显式声明。tuple_cat 的显式返回类型 `tuple<...>` 与
//     GCC 6.4 的 `constexpr auto -> typename __tuple_cat_result<...>::__type`
//     逐组合等价（C++98 无 auto，属载体写法而非语义偏离）；比较算子经
//     enable_if 返回 bool；make_tuple 结果元素按 __decay_and_strip 推导。
//   * C++11 档：CXX14_DETAIL_CONSTEXPR 按平台头设计在 C++11 展开为空，
//     C++11 常量表达式语义不在 1.1.6 承诺内（登记 B 类边界，见报告 §3）。
//   * 右值 get 经 tag 载体返回 T&（std 为 T&&）、get<T>(tag) 不提供：均为
//     既有 C++98 载体 B 边界，本 TU 不锁定。
//
// 对拍口径：
//   * 编译期：cxx14 constexpr 对象以 static_assert 证明可用于常量求值（构造 /
//     get / 比较 / tuple_cat / tie / forward_as_tuple 写穿），并与 std 的
//     tuple_size / tuple_element / 返回类型逐项对拍；字面类型判定与 std 对拍。
//   * 运行期：常量对象的值与同值 std::tuple 逐元素对拍；用 decltype(auto) 在
//     调用侧接收 get 结果并写穿，验证 C++14 返回类型推导与引用类别。
//
// 分类行来源：docs/test-contract/tuple.md §1（A/B 行，见各 TEST 上方标记）。
// 编译标准：-std=c++14；只经公开聚合头。

#include <cxx14/tuple/tuple.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>

namespace
{

// 标准档自检：本 TU 必须以 C++14 标准模式编译（tests/cxx14/README.md）。
namespace cxx14_std_mode_selfcheck
{
// 纯语言设施自检：decltype(auto) 保留引用类别为 C++14 新增，不依赖配置宏；
// 旧标准模式编译即失败。
constexpr decltype(auto) selfcheck_ref(int &value)
{
  return (value);
}
constexpr bool selfcheck()
{
  int local = 0;
  return &selfcheck_ref(local) == &local;
}
static_assert(selfcheck(), "必须以 C++14 标准模式编译（decltype(auto) 保留引用类别）");
} // namespace cxx14_std_mode_selfcheck

namespace cx = cxx14;

// ---- 元素类型（EBO / 非字面元素） ----
struct empty_a
{
};
struct empty_b
{
};
// EBO 下 tuple 公开继承 _Tuple_impl、私有继承各 _Head_base、空元素再公开继承
// 元素类型，成员 operator== 会经多个基类同时命中而歧义（1.1.6 报告 B 边界）；
// 空元素改用自由 operator==（ADL 命中），语义同 std。
constexpr bool operator==(const empty_a &, const empty_a &) { return true; }
constexpr bool operator==(const empty_b &, const empty_b &) { return true; }
struct non_literal_elem
{
  non_literal_elem() { }
};

// ---- 运行期可变对象与全局左值（供 tie / forward_as_tuple / get 返回类型对拍） ----
int g_mut_i = 0;
long g_mut_l = 0L;
cx::tuple<int, long> g_mut_tuple(0, 0L);

// ================= 编译期矩阵：常量求值 + 返回类型 + std 对拍 =================

// ---- 常量对象：默认构造（元数 0/2/8） ----
constexpr cx::tuple<> k_empty;
constexpr cx::tuple<int, long> k_default2;
constexpr cx::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
    k_default8;

// ---- 常量对象：逐元素构造（元数 1..8） ----
constexpr cx::tuple<int> k_e1(1);
constexpr cx::tuple<int, long> k_e2(1, 2L);
constexpr cx::tuple<int, long, char> k_e3(1, 2L, '3');
constexpr cx::tuple<int, long, char, short> k_e4(1, 2L, '3', short(4));
constexpr cx::tuple<int, long, char, short, unsigned> k_e5(1, 2L, '3', short(4), 5u);
constexpr cx::tuple<int, long, char, short, unsigned, unsigned long> k_e6(
    1, 2L, '3', short(4), 5u, 6ul);
constexpr cx::tuple<int, long, char, short, unsigned, unsigned long, signed char> k_e7(
    1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7));
constexpr cx::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
    k_e8(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7), true);

// ---- 常量对象：空元素 EBO 与嵌套 ----
constexpr cx::tuple<empty_a, int, empty_b> k_ebo(empty_a(), 7, empty_b());
constexpr cx::tuple<cx::tuple<int, char>, long> k_nested(
    cx::tuple<int, char>(8, 'z'), 9L);

// ---- 常量对象：make_tuple 0..8 与 const 左值实参 decay ----
constexpr int k_ci = 5;
constexpr cx::tuple<> k_mt0 = cx::make_tuple();
constexpr cx::tuple<int> k_mt1 = cx::make_tuple(1);
constexpr cx::tuple<int, long> k_mt2 = cx::make_tuple(1, 2L);
constexpr cx::tuple<int, long, char> k_mt3 = cx::make_tuple(1, 2L, '3');
constexpr cx::tuple<int, long, char, short> k_mt4 = cx::make_tuple(1, 2L, '3', short(4));
constexpr cx::tuple<int, long, char, short, unsigned> k_mt5 =
    cx::make_tuple(1, 2L, '3', short(4), 5u);
constexpr cx::tuple<int, long, char, short, unsigned, unsigned long> k_mt6 =
    cx::make_tuple(1, 2L, '3', short(4), 5u, 6ul);
constexpr cx::tuple<int, long, char, short, unsigned, unsigned long, signed char> k_mt7 =
    cx::make_tuple(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7));
constexpr cx::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
    k_mt8 = cx::make_tuple(1, 2L, '3', short(4), 5u, 6ul,
                           static_cast<signed char>(7), true);
constexpr cx::tuple<int> k_mt_const = cx::make_tuple(k_ci);

// ---- 常量对象：转换构造 / 拷贝构造 / pair 互操作 ----
constexpr cx::tuple<int, long> k_src(9, 10L);
constexpr cx::tuple<long, long> k_conv(k_src);
constexpr cx::tuple<int, long> k_copy_init = k_e2;
constexpr cx::pair<int, long> k_pair(11, 12L);
constexpr cx::pair<int, long> k_pair2 = cx::make_pair(13, 14L);
constexpr cx::tuple<int, long> k_from_pair(k_pair);
constexpr cx::tuple<long, long> k_from_pair_conv(k_pair2);

// ---- 常量对象：piecewise_construct（GCC 6.4 为 constexpr 对象） ----
constexpr cx::piecewise_construct_t k_piecewise = cx::piecewise_construct;

// ---- 常量对象：tie / forward_as_tuple 0 元与 1..8 元常量求值 ----
constexpr cx::tuple<> k_tie0 = cx::tie();
constexpr cx::tuple<> k_fat0 = cx::forward_as_tuple();

constexpr bool tie_check()
{
  int a = 1;
  long b = 2L;
  char c = '3';
  short d = 4;
  unsigned e = 5u;
  unsigned long f = 6ul;
  signed char g = static_cast<signed char>(7);
  bool h = true;
  cx::tuple<int &, long &, char &, short &, unsigned &, unsigned long &, signed char &,
            bool &>
      t = cx::tie(a, b, c, d, e, f, g, h);
  return cx::get<0>(t) == 1 && cx::get<1>(t) == 2L && cx::get<2>(t) == '3'
         && cx::get<3>(t) == short(4) && cx::get<4>(t) == 5u && cx::get<5>(t) == 6ul
         && cx::get<6>(t) == static_cast<signed char>(7) && cx::get<7>(t) == true;
}
static_assert(tie_check(), "tie 0..8 元必须可用于常量表达式");

constexpr bool fat_check()
{
  int a = 1;
  long b = 2L;
  cx::tuple<int &, long &> t = cx::forward_as_tuple(a, b);
  return cx::get<0>(t) == 1 && cx::get<1>(t) == 2L;
}
static_assert(fat_check(), "forward_as_tuple 0..8 元必须可用于常量表达式");

// ---- 常量对象：tuple_cat（0/单源/空源/8 元）与引用元素写穿 ----
constexpr cx::tuple<int, long> k_cat_a(1, 2L);
constexpr cx::tuple<char, short> k_cat_b('3', short(4));
constexpr cx::tuple<int, long, char, short> k_cat_ab = cx::tuple_cat(k_cat_a, k_cat_b);
constexpr cx::tuple<int, long> k_cat_single = cx::tuple_cat(k_cat_a);
constexpr cx::tuple<int, long> k_cat_with_empty = cx::tuple_cat(k_cat_a, cx::tuple<>());
constexpr cx::tuple<int, long> k_cat_empty_left = cx::tuple_cat(cx::tuple<>(), k_cat_a);
constexpr cx::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
    k_cat8 = cx::tuple_cat(k_mt4, cx::make_tuple(5u, 6ul, static_cast<signed char>(7), true));

constexpr bool cat_ref_check()
{
  int a = 3;
  long b = 4L;
  cx::tuple<int &, long &> r = cx::tuple_cat(cx::tie(a), cx::forward_as_tuple(b));
  cx::get<0>(r) = 30;
  cx::get<1>(r) = 40L;
  return a == 30 && b == 40L;
}
static_assert(cat_ref_check(), "tuple_cat 对引用元素必须在常量表达式内保持引用身份");

// ---- 常量对象：比较六件套 ----
constexpr cx::tuple<int, long> k_cmp_lo(1, 2L);
constexpr cx::tuple<int, long> k_cmp_mid(1, 9L);
constexpr cx::tuple<int, long> k_cmp_hi(2, 0L);

// ---- 编译期断言：默认构造与零初始化 ----
static_assert(k_empty == cx::tuple<>(), "tuple<> 默认构造必须是常量表达式");
static_assert(k_default2 == cx::make_tuple(0, 0L), "tuple<int,long> 默认构造零初始化");
static_assert(cx::get<0>(k_default8) == 0 && cx::get<7>(k_default8) == false,
              "8 元默认构造零初始化");
static_assert(k_mt0 == k_empty, "make_tuple() 必须可用于常量表达式");

// ---- 编译期断言：逐元素构造与 get<I>（1..8 元） ----
static_assert(k_e1 == k_mt1, "1 元逐元素构造 / get");
static_assert(k_e2 == k_mt2, "2 元逐元素构造 / get");
static_assert(k_e3 == k_mt3, "3 元逐元素构造 / get");
static_assert(k_e4 == k_mt4, "4 元逐元素构造 / get");
static_assert(k_e5 == k_mt5, "5 元逐元素构造 / get");
static_assert(k_e6 == k_mt6, "6 元逐元素构造 / get");
static_assert(k_e7 == k_mt7, "7 元逐元素构造 / get");
static_assert(k_e8 == k_mt8, "8 元逐元素构造 / get");
static_assert(cx::get<0>(k_e8) == 1 && cx::get<1>(k_e8) == 2L && cx::get<2>(k_e8) == '3'
                  && cx::get<3>(k_e8) == short(4) && cx::get<4>(k_e8) == 5u
                  && cx::get<5>(k_e8) == 6ul && cx::get<6>(k_e8) == static_cast<signed char>(7)
                  && cx::get<7>(k_e8) == true,
              "8 元 get<I> 逐元素取值");
static_assert(k_ebo == cx::make_tuple(empty_a(), 7, empty_b()), "空元素 EBO 构造与比较");
static_assert(cx::get<1>(k_ebo) == 7, "空元素 EBO get<1>");
static_assert(cx::get<0>(cx::get<0>(k_nested)) == 8 && cx::get<1>(cx::get<0>(k_nested)) == 'z'
                  && cx::get<1>(k_nested) == 9L,
              "嵌套 tuple 常量构造 / get");
static_assert(k_nested == cx::tuple<cx::tuple<int, char>, long>(cx::tuple<int, char>(8, 'z'), 9L),
              "嵌套 tuple 常量比较");
static_assert(k_mt_const == cx::make_tuple(5), "make_tuple 对 const 左值实参 decay 为值元素");
static_assert(cx::get<0>(k_mt_const) == 5, "make_tuple 对 const 左值实参取值为 5");

// ---- 编译期断言：转换构造 / 拷贝构造 / pair 互操作 ----
static_assert(k_src == cx::make_tuple(9, 10L), "转换构造源常量对象");
static_assert(k_conv == cx::make_tuple(9L, 10L), "逐元素转换构造常量求值");
static_assert(k_copy_init == k_e2, "拷贝初始化常量求值");
static_assert(k_from_pair == cx::make_tuple(11, 12L), "pair -> tuple 常量求值");
static_assert(k_from_pair_conv == cx::make_tuple(13L, 14L),
              "pair -> tuple 转换构造常量求值");

// ---- 编译期断言：tie / forward_as_tuple ----
static_assert(k_tie0 == k_empty && k_fat0 == k_empty, "tie()/forward_as_tuple() 0 元常量求值");
static_assert(std::is_same<decltype(cx::tie(g_mut_i, g_mut_l)), cx::tuple<int &, long &> >::value,
              "tie 左值实参返回 tuple<T&...>");
static_assert(
    std::is_same<decltype(cx::forward_as_tuple(g_mut_i, g_mut_l)), cx::tuple<int &, long &> >::value,
    "forward_as_tuple 左值实参返回 tuple<T&...>");
static_assert(
    std::is_same<cx::tuple_element<0, decltype(cx::tie(g_mut_i, g_mut_l))>::type,
                 std::tuple_element<0, decltype(std::tie(g_mut_i, g_mut_l))>::type>::value,
    "tie 元素类型与 std 对拍");
static_assert(
    std::is_same<cx::tuple_element<1, decltype(cx::forward_as_tuple(g_mut_i, g_mut_l))>::type,
                 std::tuple_element<1, decltype(std::forward_as_tuple(g_mut_i, g_mut_l))>::type>::value,
    "forward_as_tuple 元素类型与 std 对拍");
static_assert(cx::tuple_size<decltype(cx::tie())>::value
                  == std::tuple_size<decltype(std::tie())>::value,
              "tie() 元数与 std 对拍");
static_assert(cx::tuple_size<decltype(cx::forward_as_tuple())>::value
                  == std::tuple_size<decltype(std::forward_as_tuple())>::value,
              "forward_as_tuple() 元数与 std 对拍");

// ---- 编译期断言：tuple_cat ----
static_assert(k_cat_a == k_e2, "tuple_cat 源常量对象");
static_assert(cx::get<0>(k_cat_b) == '3' && cx::get<1>(k_cat_b) == short(4),
              "tuple_cat 第二源常量对象");
static_assert(k_cat_ab == cx::make_tuple(1, 2L, '3', short(4)), "tuple_cat 双源常量求值");
static_assert(k_cat_single == k_e2, "tuple_cat 单源常量求值");
static_assert(k_cat_with_empty == k_e2, "tuple_cat(源, 空) 常量求值");
static_assert(k_cat_empty_left == k_e2, "tuple_cat(空, 源) 常量求值");
static_assert(k_cat8 == k_e8, "tuple_cat 4+4=8 元常量求值");

// ---- 编译期断言：比较六件套与短路语义 ----
static_assert(k_cmp_lo == k_cmp_lo, "== 相等");
static_assert(!(k_cmp_lo != k_cmp_lo), "!= 相等取反");
static_assert(k_cmp_lo != k_cmp_mid, "!= 末元素不同");
static_assert(!(k_cmp_lo == k_cmp_mid), "== 末元素不同取反");
static_assert(k_cmp_lo < k_cmp_mid, "< 首元素相等时比末元素");
static_assert(k_cmp_mid < k_cmp_hi, "< 首元素决定序");
static_assert(!(k_cmp_lo < k_cmp_lo), "< 自反取反");
static_assert(k_cmp_hi > k_cmp_lo, "> 反向");
static_assert(k_cmp_lo <= k_cmp_lo && k_cmp_lo <= k_cmp_mid, "<= 自反与序");
static_assert(k_cmp_hi >= k_cmp_hi && k_cmp_hi >= k_cmp_mid, ">= 自反与序");
static_assert(!(k_cmp_lo > k_cmp_mid), "> 反向取反");
static_assert(!(k_cmp_lo >= k_cmp_mid), ">= 反向取反");
static_assert(k_e8 == k_mt8, "8 元 == 常量求值");
static_assert(k_nested < cx::tuple<cx::tuple<int, char>, long>(cx::tuple<int, char>(9, 'a'), 0L),
              "嵌套 tuple < 常量求值");
static_assert(cx::tuple<>() == cx::tuple<>(), "空 tuple == 常量求值");
static_assert(!(cx::tuple<>() != cx::tuple<>()), "空 tuple != 常量求值");
static_assert(!(cx::tuple<>() < cx::tuple<>()) && !(cx::tuple<>() > cx::tuple<>()),
              "空 tuple < / > 常量求值");
static_assert(cx::tuple<>() <= cx::tuple<>() && cx::tuple<>() >= cx::tuple<>(),
              "空 tuple <= / >= 常量求值");

// ---- 编译期断言：返回类型与 std 对拍（get / 比较 / make_tuple / tuple_cat） ----
static_assert(std::is_same<decltype(cx::get<0>(k_e2)), const int &>::value,
              "get<0>(const tuple&) 返回 const T&");
static_assert(std::is_same<decltype(cx::get<0>(std::declval<const cx::tuple<int, long> &>())),
                           decltype(std::get<0>(std::declval<const std::tuple<int, long> &>()))>::value,
              "get<0>(const tuple&) 返回类型与 std 对拍");
static_assert(std::is_same<decltype(cx::get<0>(g_mut_tuple)),
                           decltype(std::get<0>(std::declval<std::tuple<int, long> &>()))>::value,
              "get<0>(tuple&) 返回 int& 与 std 对拍");
static_assert(std::is_same<decltype(cx::get<long>(k_e2)), const long &>::value,
              "get<T>(const tuple&) 返回 const T&");
static_assert(
    std::is_same<decltype(cx::get<int>(g_mut_tuple)),
                 decltype(std::get<int>(std::declval<std::tuple<int, long> &>()))>::value,
    "get<T>(tuple&) 返回类型与 std 对拍");
static_assert(std::is_same<decltype(cx::get<int>(k_ebo)), const int &>::value,
              "get<T>(const tuple&) 越过空元素返回 const T&");
static_assert(std::is_same<decltype(k_e2 == k_e2),
                           decltype(std::declval<const std::tuple<int, long> &>()
                                    == std::declval<const std::tuple<int, long> &>())>::value,
              "operator== 返回类型与 std 对拍");
static_assert(std::is_same<decltype(k_e2 < k_e2),
                           decltype(std::declval<const std::tuple<int, long> &>()
                                    < std::declval<const std::tuple<int, long> &>())>::value,
              "operator< 返回类型与 std 对拍");
static_assert(std::is_same<decltype(cx::get<0>(cx::make_tuple(1, 2L))), const int &>::value,
              "make_tuple 临时对象上的 get<0> 返回 const int&（右值载体 B 边界，见报告 §3）");
static_assert(std::is_same<decltype(cx::get<0>(std::declval<cx::tuple<int, long> &>())),
                           decltype(std::get<0>(std::declval<std::tuple<int, long> &>()))>::value,
              "make_tuple 结果对象 get<0> 返回 int& 与 std 对拍");
static_assert(std::is_same<cx::tuple_element<0, decltype(cx::make_tuple(1, 2L, '3'))>::type,
                           std::tuple_element<0, decltype(std::make_tuple(1, 2L, '3'))>::type>::value,
              "make_tuple 结果元素 0 类型与 std 对拍");
static_assert(std::is_same<cx::tuple_element<1, decltype(cx::make_tuple(1, 2L, '3'))>::type,
                           std::tuple_element<1, decltype(std::make_tuple(1, 2L, '3'))>::type>::value,
              "make_tuple 结果元素 1 类型与 std 对拍");
static_assert(std::is_same<cx::tuple_element<2, decltype(cx::make_tuple(1, 2L, '3'))>::type,
                           std::tuple_element<2, decltype(std::make_tuple(1, 2L, '3'))>::type>::value,
              "make_tuple 结果元素 2 类型与 std 对拍");
static_assert(cx::tuple_size<decltype(cx::make_tuple(1, 2L, '3'))>::value
                  == std::tuple_size<decltype(std::make_tuple(1, 2L, '3'))>::value,
              "make_tuple 结果元数与 std 对拍");
static_assert(
    std::is_same<cx::tuple_element<0, decltype(cx::make_tuple(k_ci))>::type,
                 std::tuple_element<0, decltype(std::make_tuple(k_ci))>::type>::value,
    "make_tuple 对 const 左值实参 decay 类型与 std 对拍");
static_assert(cx::tuple_size<decltype(cx::tuple_cat(std::declval<const cx::tuple<int, long> &>(),
                                                    std::declval<const cx::tuple<char> &>()))>::value
                  == std::tuple_size<decltype(std::tuple_cat(
                         std::declval<const std::tuple<int, long> &>(),
                         std::declval<const std::tuple<char> &>()))>::value,
              "tuple_cat 结果元数与 std 对拍");
static_assert(
    std::is_same<
        cx::tuple_element<0, decltype(cx::tuple_cat(std::declval<const cx::tuple<int, long> &>(),
                                                    std::declval<const cx::tuple<char> &>()))>::type,
        std::tuple_element<0, decltype(std::tuple_cat(
                               std::declval<const std::tuple<int, long> &>(),
                               std::declval<const std::tuple<char> &>()))>::type>::value,
    "tuple_cat 结果元素 0 类型与 std 对拍");
static_assert(cx::tuple_size<decltype(cx::tuple_cat(std::declval<const cx::tuple<> &>()))>::value
                  == std::tuple_size<decltype(std::tuple_cat(
                         std::declval<const std::tuple<> &>()))>::value,
              "tuple_cat 空源结果元数与 std 对拍");
static_assert(cx::tuple_size<decltype(cx::tuple_cat(std::declval<const cx::tuple<long> &>()))>::value
                  == std::tuple_size<decltype(std::tuple_cat(
                         std::declval<const std::tuple<long> &>()))>::value,
              "tuple_cat 单源结果元数与 std 对拍");

// ---- 编译期断言：字面类型 / piecewise / 空元素 EBO ----
static_assert(std::is_literal_type<cx::tuple<> >::value
                  == std::is_literal_type<std::tuple<> >::value,
              "tuple<> 字面类型判定与 std 对拍");
static_assert(std::is_literal_type<cx::tuple<> >::value, "tuple<> 必须是字面类型");
static_assert(std::is_literal_type<cx::tuple<int, long> >::value
                  == std::is_literal_type<std::tuple<int, long> >::value,
              "tuple<int,long> 字面类型判定与 std 对拍");
static_assert(std::is_literal_type<cx::tuple<int, long> >::value,
              "tuple<int,long> 必须是字面类型");
static_assert(std::is_literal_type<cx::tuple<empty_a, int, empty_b> >::value
                  == std::is_literal_type<std::tuple<empty_a, int, empty_b> >::value,
              "空元素 tuple 字面类型判定与 std 对拍");
static_assert(std::is_literal_type<cx::tuple<non_literal_elem> >::value
                  == std::is_literal_type<std::tuple<non_literal_elem> >::value,
              "含非字面元素 tuple 字面类型判定与 std 对拍");
static_assert(!std::is_literal_type<cx::tuple<non_literal_elem> >::value,
              "含非字面元素 tuple 不得为字面类型");
static_assert(std::is_empty<cx::piecewise_construct_t>::value
                  == std::is_empty<std::piecewise_construct_t>::value,
              "piecewise_construct_t 空类型判定与 std 对拍");
static_assert(std::is_literal_type<cx::piecewise_construct_t>::value
                  == std::is_literal_type<std::piecewise_construct_t>::value,
              "piecewise_construct_t 字面类型判定与 std 对拍");
static_assert(std::is_literal_type<cx::piecewise_construct_t>::value,
              "piecewise_construct_t 必须是字面类型");
static_assert(std::is_same<decltype(cx::piecewise_construct),
                           const cx::piecewise_construct_t>::value,
              "piecewise_construct 对象类型为 const piecewise_construct_t");
static_assert(std::is_same<decltype(std::piecewise_construct),
                           const std::piecewise_construct_t>::value,
              "std::piecewise_construct 对象类型对照");

// ---- 编译期断言：ignore（LWG 2773：constexpr 对象与 const 赋值算子） ----
static_assert(std::is_literal_type<std::remove_const<decltype(cx::ignore)>::type>::value
                  == std::is_literal_type<std::remove_const<decltype(std::ignore)>::type>::value,
              "ignore 对象类型字面判定与 std 对拍");
static_assert(std::is_literal_type<std::remove_const<decltype(cx::ignore)>::type>::value,
              "ignore 对象类型必须是字面类型");
static_assert(std::is_same<decltype(cx::ignore),
                           const std::remove_const<decltype(cx::ignore)>::type>::value,
              "ignore 为 const 对象");
constexpr bool cx_ignore_assign_constexpr()
{
  return (cx::ignore = 1, true);
}
static_assert(cx_ignore_assign_constexpr(),
              "ignore 赋值可用于常量表达式（LWG 2773 / GCC 6.4 未实现该 DR）");
constexpr auto k_ignore_copy = cx::ignore;
static_assert(std::is_same<decltype(k_ignore_copy),
                           const std::remove_const<decltype(cx::ignore)>::type>::value,
              "ignore 可常量拷贝初始化");

// ================= 运行期对拍 =================

TEST(TupleCxx14Constexpr, LiteralAndEmptyTupleMatchStd)
{
  // CONTRACT: tuple:1 —— tuple<> 空元 tuple
  // CONTRACT: tuple:22 —— 布局 / EBO（空元素常量求值）
  EXPECT_TRUE(k_empty == cx::tuple<>());
  EXPECT_TRUE(std::tuple<>() == std::tuple<>());
  EXPECT_EQ(cx::get<1>(k_ebo), std::get<1>(std::make_tuple(empty_a(), 7, empty_b())));
  const std::tuple<int, long> std_default2;
  EXPECT_EQ(cx::get<0>(k_default2), std::get<0>(std_default2));
  EXPECT_EQ(cx::get<1>(k_default2), std::get<1>(std_default2));
  EXPECT_EQ(cx::get<bool>(k_default8), false);
  EXPECT_EQ(cx::get<int>(k_default8), 0);
  EXPECT_EQ(sizeof(k_piecewise), sizeof(std::piecewise_construct));
}

TEST(TupleCxx14Constexpr, ConstructionAndGetMatchStd)
{
  // CONTRACT: tuple:2 —— tuple 默认构造
  // CONTRACT: tuple:3 —— tuple 逐元素构造
  // CONTRACT: tuple:10 —— get<I>
  // CONTRACT: tuple:11 —— get<T>
  // CONTRACT: tuple:23 —— 引用元素
  const std::tuple<int> std1 = std::make_tuple(1);
  EXPECT_EQ(cx::get<0>(k_e1), std::get<0>(std1));
  const std::tuple<int, long> std2 = std::make_tuple(1, 2L);
  EXPECT_EQ(cx::get<0>(k_e2), std::get<0>(std2));
  EXPECT_EQ(cx::get<1>(k_e2), std::get<1>(std2));
  EXPECT_EQ(cx::get<int>(k_e2), std::get<int>(std2));
  const std::tuple<int, long, char> std3 = std::make_tuple(1, 2L, '3');
  EXPECT_EQ(cx::get<0>(k_e3), std::get<0>(std3));
  EXPECT_EQ(cx::get<1>(k_e3), std::get<1>(std3));
  EXPECT_EQ(cx::get<2>(k_e3), std::get<2>(std3));
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool> std8 =
      std::make_tuple(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7), true);
  EXPECT_EQ(cx::get<0>(k_e8), std::get<0>(std8));
  EXPECT_EQ(cx::get<1>(k_e8), std::get<1>(std8));
  EXPECT_EQ(cx::get<2>(k_e8), std::get<2>(std8));
  EXPECT_EQ(cx::get<3>(k_e8), std::get<3>(std8));
  EXPECT_EQ(cx::get<4>(k_e8), std::get<4>(std8));
  EXPECT_EQ(cx::get<5>(k_e8), std::get<5>(std8));
  EXPECT_EQ(cx::get<6>(k_e8), std::get<6>(std8));
  EXPECT_EQ(cx::get<7>(k_e8), std::get<7>(std8));

  // 嵌套与 EBO 常量对象运行期取值
  EXPECT_EQ(cx::get<0>(cx::get<0>(k_nested)), 8);
  EXPECT_EQ(cx::get<1>(cx::get<0>(k_nested)), 'z');
  EXPECT_EQ(cx::get<1>(k_nested), 9L);
  EXPECT_EQ(cx::get<1>(k_ebo), 7);

  // 可变全局左值 tuple：get 返回可写引用（同时实际取用，避免仅 decltype 使用告警）
  EXPECT_EQ(cx::get<0>(g_mut_tuple), 0);
  EXPECT_EQ(cx::get<1>(g_mut_tuple), 0L);

  // decltype(auto) 在调用侧接收 get 结果：引用类别与写穿对拍
  cx::tuple<int, long> mutable_cxx14(0, 0L);
  std::tuple<int, long> mutable_std(0, 0L);
  decltype(auto) cxx14_ref = cx::get<0>(mutable_cxx14);
  decltype(auto) std_ref = std::get<0>(mutable_std);
  cxx14_ref = 33;
  std_ref = 33;
  EXPECT_EQ(cx::get<0>(mutable_cxx14), std::get<0>(mutable_std));
  EXPECT_EQ(cx::get<0>(mutable_cxx14), 33);
  EXPECT_EQ(mutable_cxx14 == cx::make_tuple(33, 0L), mutable_std == std::make_tuple(33, 0L));

  // 引用元素常量对象运行期身份：tuple<int&> 与 std 写穿同一 referent
  cx::tuple<int &> ref_cxx14(g_mut_i);
  std::tuple<int &> ref_std(g_mut_i);
  g_mut_i = 41;
  EXPECT_EQ(cx::get<0>(ref_cxx14), std::get<0>(ref_std));
  cx::get<0>(ref_cxx14) = 42;
  EXPECT_EQ(g_mut_i, 42);
  EXPECT_EQ(std::get<0>(ref_std), 42);
}

TEST(TupleCxx14Constexpr, MakeTieForwardAsTupleMatchStd)
{
  // CONTRACT: tuple:14 —— make_tuple
  // CONTRACT: tuple:15 —— tie
  // CONTRACT: tuple:16 —— ignore 占位（LWG 2773 常量语义）
  // CONTRACT: tuple:17 —— forward_as_tuple
  const std::tuple<int> std1 = std::make_tuple(1);
  EXPECT_EQ(cx::get<0>(k_mt1), std::get<0>(std1));
  const std::tuple<int, long> std2 = std::make_tuple(1, 2L);
  EXPECT_EQ(cx::get<0>(k_mt2), std::get<0>(std2));
  EXPECT_EQ(cx::get<1>(k_mt2), std::get<1>(std2));
  const std::tuple<int, long, char> std3 = std::make_tuple(1, 2L, '3');
  EXPECT_EQ(cx::get<0>(k_mt3), std::get<0>(std3));
  EXPECT_EQ(cx::get<1>(k_mt3), std::get<1>(std3));
  EXPECT_EQ(cx::get<2>(k_mt3), std::get<2>(std3));
  const std::tuple<int, long, char, short> std4 = std::make_tuple(1, 2L, '3', short(4));
  EXPECT_EQ(cx::get<0>(k_mt4), std::get<0>(std4));
  EXPECT_EQ(cx::get<1>(k_mt4), std::get<1>(std4));
  EXPECT_EQ(cx::get<2>(k_mt4), std::get<2>(std4));
  EXPECT_EQ(cx::get<3>(k_mt4), std::get<3>(std4));
  const std::tuple<int, long, char, short, unsigned> std5 =
      std::make_tuple(1, 2L, '3', short(4), 5u);
  EXPECT_EQ(cx::get<0>(k_mt5), std::get<0>(std5));
  EXPECT_EQ(cx::get<1>(k_mt5), std::get<1>(std5));
  EXPECT_EQ(cx::get<2>(k_mt5), std::get<2>(std5));
  EXPECT_EQ(cx::get<3>(k_mt5), std::get<3>(std5));
  EXPECT_EQ(cx::get<4>(k_mt5), std::get<4>(std5));
  const std::tuple<int, long, char, short, unsigned, unsigned long> std6 =
      std::make_tuple(1, 2L, '3', short(4), 5u, 6ul);
  EXPECT_EQ(cx::get<0>(k_mt6), std::get<0>(std6));
  EXPECT_EQ(cx::get<1>(k_mt6), std::get<1>(std6));
  EXPECT_EQ(cx::get<2>(k_mt6), std::get<2>(std6));
  EXPECT_EQ(cx::get<3>(k_mt6), std::get<3>(std6));
  EXPECT_EQ(cx::get<4>(k_mt6), std::get<4>(std6));
  EXPECT_EQ(cx::get<5>(k_mt6), std::get<5>(std6));
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char> std7 =
      std::make_tuple(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7));
  EXPECT_EQ(cx::get<0>(k_mt7), std::get<0>(std7));
  EXPECT_EQ(cx::get<1>(k_mt7), std::get<1>(std7));
  EXPECT_EQ(cx::get<2>(k_mt7), std::get<2>(std7));
  EXPECT_EQ(cx::get<3>(k_mt7), std::get<3>(std7));
  EXPECT_EQ(cx::get<4>(k_mt7), std::get<4>(std7));
  EXPECT_EQ(cx::get<5>(k_mt7), std::get<5>(std7));
  EXPECT_EQ(cx::get<6>(k_mt7), std::get<6>(std7));
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool> std8 =
      std::make_tuple(1, 2L, '3', short(4), 5u, 6ul, static_cast<signed char>(7), true);
  EXPECT_EQ(cx::get<0>(k_mt8), std::get<0>(std8));
  EXPECT_EQ(cx::get<1>(k_mt8), std::get<1>(std8));
  EXPECT_EQ(cx::get<2>(k_mt8), std::get<2>(std8));
  EXPECT_EQ(cx::get<3>(k_mt8), std::get<3>(std8));
  EXPECT_EQ(cx::get<4>(k_mt8), std::get<4>(std8));
  EXPECT_EQ(cx::get<5>(k_mt8), std::get<5>(std8));
  EXPECT_EQ(cx::get<6>(k_mt8), std::get<6>(std8));
  EXPECT_EQ(cx::get<7>(k_mt8), std::get<7>(std8));
  EXPECT_EQ(cx::get<0>(k_mt_const), std::get<0>(std::make_tuple(k_ci)));

  // make_tuple 对左值实参按值 decay（与 std 一致，不绑定原对象）
  int lv = 7;
  cx::tuple<int> mt_lv = cx::make_tuple(lv);
  std::tuple<int> std_mt_lv = std::make_tuple(lv);
  lv = 8;
  EXPECT_EQ(cx::get<0>(mt_lv), std::get<0>(std_mt_lv));
  EXPECT_EQ(cx::get<0>(mt_lv), 7);
  EXPECT_TRUE(k_mt0 == cx::tuple<>());

  // tie：绑定左值、写穿、赋值 (tuple<int&,long&> = tuple<int,long>)
  int a = 1;
  long b = 2L;
  cx::tuple<int &, long &> t = cx::tie(a, b);
  std::tuple<int &, long &> st = std::tie(a, b);
  EXPECT_EQ(cx::get<0>(t), std::get<0>(st));
  EXPECT_EQ(cx::get<1>(t), std::get<1>(st));
  a = 30;
  EXPECT_EQ(cx::get<0>(t), 30);
  EXPECT_EQ(std::get<0>(st), 30);
  cx::tie(a, b) = cx::make_tuple(40, 50L);
  std::tie(a, b) = std::make_tuple(40, 50L);
  EXPECT_EQ(a, 40);
  EXPECT_EQ(b, 50L);
  EXPECT_TRUE(k_tie0 == k_empty);

  // ignore：常量对象占位写穿；赋值算子保持既有非 noexcept 契约（未随 DR 改动）
  int ig_keep = 0;
  cx::tie(cx::ignore, ig_keep) = cx::make_tuple(11, 12);
  EXPECT_EQ(ig_keep, 12);
  EXPECT_FALSE(noexcept(cx::ignore = 1));

  // forward_as_tuple：左值引用转发、写穿
  g_mut_i = 1;
  g_mut_l = 2L;
  cx::tuple<int &, long &> ft = cx::forward_as_tuple(g_mut_i, g_mut_l);
  std::tuple<int &, long &> sft = std::forward_as_tuple(g_mut_i, g_mut_l);
  EXPECT_EQ(cx::get<0>(ft), std::get<0>(sft));
  EXPECT_EQ(cx::get<1>(ft), std::get<1>(sft));
  cx::get<0>(ft) = 60;
  EXPECT_EQ(g_mut_i, 60);
  EXPECT_EQ(std::get<0>(sft), 60);
  EXPECT_TRUE(k_fat0 == k_empty);
}

TEST(TupleCxx14Constexpr, TupleCatAndCompareMatchStd)
{
  // CONTRACT: tuple:18 —— tuple_cat
  // CONTRACT: tuple:21 —— 比较六件套（短路与字典序）
  const std::tuple<int, long, char, short> std_ab =
      std::tuple_cat(std::make_tuple(1, 2L), std::make_tuple('3', short(4)));
  EXPECT_EQ(cx::get<0>(k_cat_ab), std::get<0>(std_ab));
  EXPECT_EQ(cx::get<1>(k_cat_ab), std::get<1>(std_ab));
  EXPECT_EQ(cx::get<2>(k_cat_ab), std::get<2>(std_ab));
  EXPECT_EQ(cx::get<3>(k_cat_ab), std::get<3>(std_ab));
  EXPECT_TRUE(k_cat_single == cx::make_tuple(1, 2L));
  EXPECT_TRUE(k_cat_with_empty == cx::make_tuple(1, 2L));
  EXPECT_TRUE(k_cat_empty_left == cx::make_tuple(1, 2L));

  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool> std_cat8 =
      std::tuple_cat(std::make_tuple(1, 2L, '3', short(4)),
                     std::make_tuple(5u, 6ul, static_cast<signed char>(7), true));
  EXPECT_EQ(cx::get<0>(k_cat8), std::get<0>(std_cat8));
  EXPECT_EQ(cx::get<1>(k_cat8), std::get<1>(std_cat8));
  EXPECT_EQ(cx::get<2>(k_cat8), std::get<2>(std_cat8));
  EXPECT_EQ(cx::get<3>(k_cat8), std::get<3>(std_cat8));
  EXPECT_EQ(cx::get<4>(k_cat8), std::get<4>(std_cat8));
  EXPECT_EQ(cx::get<5>(k_cat8), std::get<5>(std_cat8));
  EXPECT_EQ(cx::get<6>(k_cat8), std::get<6>(std_cat8));
  EXPECT_EQ(cx::get<7>(k_cat8), std::get<7>(std_cat8));

  // tuple_cat 对引用元素保持写穿（运行期）
  int ca = 1;
  long cb = 2L;
  cx::tuple<int &, long &> ccref = cx::tuple_cat(cx::tie(ca), cx::forward_as_tuple(cb));
  std::tuple<int &, long &> scref = std::tuple_cat(std::tie(ca), std::forward_as_tuple(cb));
  cx::get<0>(ccref) = 70;
  EXPECT_EQ(ca, 70);
  EXPECT_EQ(std::get<0>(scref), 70);
  std::get<1>(scref) = 80L;
  EXPECT_EQ(cb, 80L);
  EXPECT_EQ(cx::get<1>(ccref), 80L);

  // 比较六件套：同一组值下与 std 逐项对拍（含首元素不同、末元素不同、相等）
  const cx::tuple<int, long> c_lo(1, 2L);
  const cx::tuple<int, long> c_mid(1, 9L);
  const cx::tuple<int, long> c_hi(2, 0L);
  const std::tuple<int, long> s_lo = std::make_tuple(1, 2L);
  const std::tuple<int, long> s_mid = std::make_tuple(1, 9L);
  const std::tuple<int, long> s_hi = std::make_tuple(2, 0L);
  EXPECT_EQ(c_lo == c_lo, s_lo == s_lo);
  EXPECT_EQ(c_lo != c_lo, s_lo != s_lo);
  EXPECT_EQ(c_lo < c_lo, s_lo < s_lo);
  EXPECT_EQ(c_lo <= c_lo, s_lo <= s_lo);
  EXPECT_EQ(c_lo > c_lo, s_lo > s_lo);
  EXPECT_EQ(c_lo >= c_lo, s_lo >= s_lo);
  EXPECT_EQ(c_lo == c_mid, s_lo == s_mid);
  EXPECT_EQ(c_lo != c_mid, s_lo != s_mid);
  EXPECT_EQ(c_lo < c_mid, s_lo < s_mid);
  EXPECT_EQ(c_lo <= c_mid, s_lo <= s_mid);
  EXPECT_EQ(c_lo > c_mid, s_lo > s_mid);
  EXPECT_EQ(c_lo >= c_mid, s_lo >= s_mid);
  EXPECT_EQ(c_mid < c_hi, s_mid < s_hi);
  EXPECT_EQ(c_mid > c_hi, s_mid > s_hi);
  EXPECT_EQ(c_hi == c_lo, s_hi == s_lo);
  EXPECT_EQ(c_hi != c_lo, s_hi != s_lo);
  EXPECT_EQ(c_hi < c_lo, s_hi < s_lo);
  EXPECT_EQ(c_hi <= c_lo, s_hi <= s_lo);
  EXPECT_EQ(c_hi > c_lo, s_hi > s_lo);
  EXPECT_EQ(c_hi >= c_lo, s_hi >= s_lo);
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
      std8_a = std::make_tuple(1, 2L, '3', short(4), 5u, 6ul,
                               static_cast<signed char>(7), true);
  const std::tuple<int, long, char, short, unsigned, unsigned long, signed char, bool>
      std8_b = std::make_tuple(1, 2L, '3', short(4), 5u, 6ul,
                               static_cast<signed char>(7), true);
  EXPECT_EQ(k_e8 == k_mt8, std8_a == std8_b);
  EXPECT_EQ(k_e8 != k_mt8, std8_a != std8_b);
  EXPECT_EQ(k_e8 < k_mt8, std8_a < std8_b);
  EXPECT_EQ(cx::tuple<>() == cx::tuple<>(), std::tuple<>() == std::tuple<>());
  EXPECT_EQ(cx::tuple<>() < cx::tuple<>(), std::tuple<>() < std::tuple<>());
  EXPECT_EQ(k_nested < cx::make_tuple(cx::make_tuple(9, 'a'), 0L),
            std::make_tuple(std::make_tuple(8, 'z'), 9L)
                < std::make_tuple(std::make_tuple(9, 'a'), 0L));
}

TEST(TupleCxx14Constexpr, ConversionPairAndPiecewiseMatchStd)
{
  // CONTRACT: tuple:6 —— 逐元素转换构造
  // CONTRACT: tuple:9 —— pair 互操作构造
  // CONTRACT: tuple:28 —— piecewise_construct_t 类型可见且为常量
  const std::tuple<int, long> std_src = std::make_tuple(9, 10L);
  const std::tuple<long, long> std_conv = std::make_tuple(9L, 10L);
  EXPECT_EQ(cx::get<0>(k_conv), std::get<0>(std_conv));
  EXPECT_EQ(cx::get<1>(k_conv), std::get<1>(std_conv));
  EXPECT_EQ(cx::get<0>(k_src), std::get<0>(std_src));
  EXPECT_EQ(cx::get<1>(k_src), std::get<1>(std_src));

  const std::tuple<int, long> std_from_pair = std::make_tuple(11, 12L);
  EXPECT_EQ(cx::get<0>(k_from_pair), std::get<0>(std_from_pair));
  EXPECT_EQ(cx::get<1>(k_from_pair), std::get<1>(std_from_pair));
  const std::tuple<long, long> std_from_mp = std::make_tuple(13L, 14L);
  EXPECT_EQ(cx::get<0>(k_from_pair_conv), std::get<0>(std_from_mp));
  EXPECT_EQ(cx::get<1>(k_from_pair_conv), std::get<1>(std_from_mp));

  // 运行期 pair -> tuple（含 make_pair 结果）与 std 对拍
  cx::pair<int, long> cxx14_pair(21, 22L);
  cx::tuple<int, long> cxx14_from_pair(cxx14_pair);
  const std::tuple<int, long> std_from_pair_rt = std::make_tuple(21, 22L);
  EXPECT_EQ(cx::get<0>(cxx14_from_pair), std::get<0>(std_from_pair_rt));
  EXPECT_EQ(cx::get<1>(cxx14_from_pair), std::get<1>(std_from_pair_rt));
  cx::tuple<int, long> cxx14_from_mp(cx::make_pair(23, 24L));
  const std::tuple<int, long> std_from_mp_rt = std::make_tuple(23, 24L);
  EXPECT_EQ(cx::get<0>(cxx14_from_mp), std::get<0>(std_from_mp_rt));
  EXPECT_EQ(cx::get<1>(cxx14_from_mp), std::get<1>(std_from_mp_rt));
  EXPECT_EQ(sizeof(k_piecewise), sizeof(std::piecewise_construct_t));
  EXPECT_EQ(sizeof(cx::piecewise_construct), sizeof(std::piecewise_construct));
}

} // namespace
