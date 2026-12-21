// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// typeindex · C++14 标准模式测试（1.1.6 constexpr / auto / 返回类型审计）
//
// 1.1.6 审计结论（证据见 docs/验证/1.1.6/typeindex.md）：
//   * constexpr：头文件无任何 constexpr 标注，且 C++14 [type.index] /
//     [type.index.hash] 与 GCC 6.4、libstdc++/libc++ 现行实现均未提供；
//     type_index 为非字面类型（成员 const std::type_info*，构造与 name()/
//     before() 均非常量求值），强行标注反而违反 [dcl.constexpr]。故不新增
//     constexpr，无 P0。
//   * auto / 返回类型：无 auto / decltype(auto) / 尾置返回类型；全部返回类型
//     显式声明且与 C++14 标准及 GCC 6.4 一致：构造→type_index、六比较→bool、
//     hash_code()→std::size_t、name()→const char*、hash::operator()→
//     std::size_t；无引用/void/代理返回、无顶层 const；成员 const 限定正确。
//   * hash 函子 typedefs：result_type=std::size_t、argument_type=type_index。
//
// 本 TU 锁定上述结论：
//   * 编译期：非字面类型/平凡性与 std 对拍；各返回类型精确且与 std 对拍；
//     hash typedefs 精确；成员函数指针可绑定并调用（声明层面直接探针）。
//   * 运行期：以 auto / decltype(auto) 在调用侧接收各结果（C++14 推导），
//     与 std 的值语义逐项对拍；const 对象/const 引用可调用全部 const 成员。
//
// 对拍口径：同一表达式/同一实参下与 std 逐值对拍；不比较 hash 数值（契约 B2），
// 不比较跨标准库的 hash::operator() 形参精确签名（libstdc++ 取 const&、libc++
// 取值；GCC 6.4 与契约 A12 取 const&，本 TU 只锁定 cxx14 自身签名）。
// 分类行来源：docs/test-contract/typeindex.md §1（A1、A4–A12）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 源文件级 COMPILE_FLAGS）；旧编译器
// 不注册本目录（tests/cxx14/README.md）。只经公开聚合头。

#include <cxx14/typeindex/typeindex.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <type_traits>
#include <typeindex>
#include <typeinfo>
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

typedef ::cxx14::type_index cxx14_ti;
typedef ::std::type_index std_ti;
typedef ::cxx14::hash< ::cxx14::type_index> cxx14_ti_hash;
typedef ::std::hash< ::std::type_index> std_ti_hash;

// ---- 编译期矩阵：非字面类型与平凡性（与 std 对拍，佐证 constexpr 无标准依据） ----
static_assert(::std::is_literal_type<cxx14_ti>::value
                  == ::std::is_literal_type<std_ti>::value,
              "type_index 的字面类型判定必须与 std 一致");
static_assert(!::std::is_literal_type<cxx14_ti>::value,
              "type_index 非字面类型：标准未要求 constexpr，也不应标注 constexpr");
static_assert(::std::is_trivially_copyable<cxx14_ti>::value
                  == ::std::is_trivially_copyable<std_ti>::value,
              "type_index 的平凡可拷贝性必须与 std 一致");
static_assert(::std::is_trivially_destructible<cxx14_ti>::value
                  == ::std::is_trivially_destructible<std_ti>::value,
              "type_index 的平凡可析构性必须与 std 一致");

// ---- 编译期矩阵：构造返回类型与隐式转换性（A1） ----
static_assert(::std::is_convertible<const ::std::type_info &, cxx14_ti>::value
                  == ::std::is_convertible<const ::std::type_info &, std_ti>::value,
              "type_index(const type_info&) 的隐式转换性必须与 std 一致（标准无 explicit）");
static_assert(::std::is_constructible<cxx14_ti, const ::std::type_info &>::value,
              "type_index 必须可由 const type_info& 构造");
static_assert(
    ::std::is_same<decltype(cxx14_ti(::std::declval<const ::std::type_info &>())),
                   cxx14_ti>::value,
    "type_index(const type_info&) 的返回类型必须为 type_index");
static_assert(
    ::std::is_same<decltype(std_ti(::std::declval<const ::std::type_info &>())),
                   std_ti>::value,
    "std::type_index(const type_info&) 的返回类型必须为 std::type_index");

// ---- 编译期矩阵：六比较返回类型精确且与 std 对拍（A4–A9） ----
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            == ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator== 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            == ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            == ::std::declval<const std_ti &>())>::value,
    "operator== 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            != ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator!= 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            != ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            != ::std::declval<const std_ti &>())>::value,
    "operator!= 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            < ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator< 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            < ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            < ::std::declval<const std_ti &>())>::value,
    "operator< 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            <= ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator<= 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            <= ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            <= ::std::declval<const std_ti &>())>::value,
    "operator<= 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            > ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator> 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            > ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            > ::std::declval<const std_ti &>())>::value,
    "operator> 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            >= ::std::declval<const cxx14_ti &>()),
                   bool>::value,
    "operator>= 返回类型必须为 bool");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>()
                            >= ::std::declval<const cxx14_ti &>()),
                   decltype(::std::declval<const std_ti &>()
                            >= ::std::declval<const std_ti &>())>::value,
    "operator>= 返回类型必须与 std 一致");

// ---- 编译期矩阵：name() / hash_code() 返回类型精确且与 std 对拍（A10/A11） ----
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>().name()),
                   const char *>::value,
    "name() 返回类型必须为 const char*（按值、无顶层 const）");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>().name()),
                   decltype(::std::declval<const std_ti &>().name())>::value,
    "name() 返回类型必须与 std 一致");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>().hash_code()),
                   ::std::size_t>::value,
    "hash_code() 返回类型必须为 std::size_t（按值）");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti &>().hash_code()),
                   decltype(::std::declval<const std_ti &>().hash_code())>::value,
    "hash_code() 返回类型必须与 std 一致");

// ---- 编译期矩阵：hash<type_index> typedefs 与 operator() 返回类型（A12） ----
static_assert(::std::is_same<cxx14_ti_hash::result_type, ::std::size_t>::value,
              "hash<type_index>::result_type 必须为 std::size_t");
static_assert(::std::is_same<cxx14_ti_hash::argument_type, cxx14_ti>::value,
              "hash<type_index>::argument_type 必须为 type_index");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti_hash &>()(
                       ::std::declval<const cxx14_ti &>())),
                   ::std::size_t>::value,
    "hash<type_index>::operator() 返回类型必须为 std::size_t");
static_assert(
    ::std::is_same<decltype(::std::declval<const cxx14_ti_hash &>()(
                       ::std::declval<const cxx14_ti &>())),
                   decltype(::std::declval<const std_ti_hash &>()(
                       ::std::declval<const std_ti &>()))>::value,
    "hash<type_index>::operator() 返回类型必须与 std 一致");

} // namespace

// 运行期对拍：构造与六比较在调用侧经 auto / decltype(auto) 推导为纯 bool，
// 值与 std 逐项一致（A1/A4–A9）。
// CONTRACT: typeindex:A1
// CONTRACT: typeindex:A4
// CONTRACT: typeindex:A5
// CONTRACT: typeindex:A6
// CONTRACT: typeindex:A7
// CONTRACT: typeindex:A8
// CONTRACT: typeindex:A9
TEST(TypeIndexCxx14ReturnType, ComparisonsDeduceBoolAndMatchStd)
{
  const ::std::type_info &int_info = typeid(int);
  const ::std::type_info &long_info = typeid(long);
  const cxx14_ti a(int_info);
  const cxx14_ti b(int_info);
  const cxx14_ti c(long_info);
  const cxx14_ti from_typeid(typeid(int));
  const std_ti sa(int_info);
  const std_ti sb(int_info);
  const std_ti sc(long_info);

  // 调用侧类型推导必须得到纯 bool 值（若成员返回引用、代理或顶层 const，
  // 这些 static_assert 即失败）。
  auto eq = (a == b);
  decltype(auto) ne = (a != c);
  auto lt = (a < c);
  auto le = (a <= b);
  auto gt = (a > c);
  auto ge = (a >= b);
  static_assert(::std::is_same<decltype(eq), bool>::value,
                "operator== 的 auto 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(ne), bool>::value,
                "operator!= 的 decltype(auto) 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(lt), bool>::value,
                "operator< 的 auto 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(le), bool>::value,
                "operator<= 的 auto 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(gt), bool>::value,
                "operator> 的 auto 推导结果必须为 bool");
  static_assert(::std::is_same<decltype(ge), bool>::value,
                "operator>= 的 auto 推导结果必须为 bool");

  EXPECT_EQ(eq, (sa == sb));
  EXPECT_EQ(ne, (sa != sc));
  EXPECT_EQ(lt, (sa < sc));
  EXPECT_EQ(le, (sa <= sb));
  EXPECT_EQ(gt, (sa > sc));
  EXPECT_EQ(ge, (sa >= sb));

  // 相等/序公理与宿主导向（顺序方向随宿主，只对拍不硬编码）。
  EXPECT_TRUE(eq);
  EXPECT_TRUE(ne);
  EXPECT_FALSE(a != b);
  EXPECT_TRUE(a == from_typeid);
  EXPECT_TRUE(from_typeid == a);
  EXPECT_EQ(a == c, sa == sc);
  EXPECT_EQ(a != b, sa != sb);
  EXPECT_EQ(a < c, sa < sc);
  EXPECT_EQ(c < a, sc < sa);
  EXPECT_EQ(a <= c, sa <= sc);
  EXPECT_EQ(a > c, sa > sc);
  EXPECT_EQ(c > a, sc > sa);
  EXPECT_EQ(a >= c, sa >= sc);
  EXPECT_EQ((a < c), !(c < a));
  EXPECT_EQ((a > c), (c < a));
  EXPECT_EQ((a <= b), !(b < a));
  EXPECT_EQ((a >= b), !(a < b));
}

// 运行期对拍：name() / hash_code() 在调用侧经 decltype(auto) / auto 推导为
// 标准返回类型；名称与宿主一致、哈希关系不变量与 std 一致（A10/A11）。
// CONTRACT: typeindex:A10
// CONTRACT: typeindex:A11
TEST(TypeIndexCxx14ReturnType, NameAndHashCodeDeduceValueTypesAndMatchStd)
{
  const ::std::type_info &int_info = typeid(int);
  const cxx14_ti a(int_info);
  const cxx14_ti b(int_info);
  const cxx14_ti c(typeid(double));
  const std_ti sa(int_info);
  const cxx14_ti_hash h;

  decltype(auto) nm = a.name();
  auto hc = a.hash_code();
  static_assert(::std::is_same<decltype(nm), const char *>::value,
                "name() 的 decltype(auto) 推导结果必须为 const char*");
  static_assert(::std::is_same<decltype(hc), ::std::size_t>::value,
                "hash_code() 的 auto 推导结果必须为 std::size_t");

  // name()：非空、稳定、与宿主 typeid(...).name() 及 std::type_index 一致。
  EXPECT_TRUE(nm != 0);
  EXPECT_STREQ(nm, int_info.name());
  EXPECT_STREQ(nm, sa.name());
  EXPECT_STREQ(nm, b.name());
  EXPECT_EQ(nm, a.name());

  // hash_code()：同值同值、与 hash 函子一致；不比较 cxx14 与 std 的数值（B2）。
  EXPECT_EQ(hc, a.hash_code());
  EXPECT_EQ(hc, b.hash_code());
  EXPECT_EQ(hc, h(a));
  EXPECT_EQ(h(a), h(b));
  EXPECT_EQ(c.hash_code(), h(c));
  EXPECT_EQ(a.hash_code() == b.hash_code(), sa == sa);
}

// 运行期对拍：const 成员函数指针按精确返回类型/const 限定绑定并调用；
// hash<type_index> 可经 const 对象调用且返回 size_t（A12）。
// CONTRACT: typeindex:A12
TEST(TypeIndexCxx14ReturnType, ConstMembersAndHashFunctorBindByExactReturnTypes)
{
  // C++14 函数类型不含 noexcept：下列成员函数指针直接锁定 const 限定与
  // 返回类型（若返回类型漂移或漏 const，绑定处即编译失败）。
  bool (cxx14_ti::*eq)(const cxx14_ti &) const = &cxx14_ti::operator==;
  bool (cxx14_ti::*ne)(const cxx14_ti &) const = &cxx14_ti::operator!=;
  bool (cxx14_ti::*lt)(const cxx14_ti &) const = &cxx14_ti::operator<;
  bool (cxx14_ti::*le)(const cxx14_ti &) const = &cxx14_ti::operator<=;
  bool (cxx14_ti::*gt)(const cxx14_ti &) const = &cxx14_ti::operator>;
  bool (cxx14_ti::*ge)(const cxx14_ti &) const = &cxx14_ti::operator>=;
  ::std::size_t (cxx14_ti::*hc)() const = &cxx14_ti::hash_code;
  const char *(cxx14_ti::*nm)() const = &cxx14_ti::name;
  ::std::size_t (cxx14_ti_hash::*fn)(const cxx14_ti &) const =
      &cxx14_ti_hash::operator();

  const cxx14_ti a(typeid(int));
  const cxx14_ti b(typeid(int));
  const cxx14_ti c(typeid(double));
  const cxx14_ti_hash h;

  EXPECT_TRUE((a.*eq)(b));
  EXPECT_FALSE((a.*ne)(b));
  EXPECT_TRUE((a.*lt)(c) || (c.*lt)(a));
  EXPECT_EQ((a.*lt)(c), !(c.*lt)(a));
  EXPECT_EQ((a.*gt)(c), (c.*lt)(a));
  EXPECT_EQ((a.*le)(b), !((b.*lt)(a)));
  EXPECT_EQ((a.*ge)(b), !((a.*lt)(b)));
  EXPECT_EQ((a.*hc)(), (b.*hc)());
  EXPECT_EQ((a.*hc)(), (h.*fn)(a));
  EXPECT_STREQ((a.*nm)(), a.name());

  // A12：typedefs 与 const 调用；hash 结果与 hash_code() 一致（不比较 std 数值）。
  const cxx14_ti_hash::argument_type &arg = a;
  const cxx14_ti_hash::result_type r = h(arg);
  decltype(auto) hr = h(a);
  static_assert(::std::is_same<decltype(hr), ::std::size_t>::value,
                "hash<type_index>::operator() 的 decltype(auto) 推导结果必须为 std::size_t");
  EXPECT_EQ(r, a.hash_code());
  EXPECT_EQ(hr, a.hash_code());
  EXPECT_EQ(h(c), c.hash_code());
}
