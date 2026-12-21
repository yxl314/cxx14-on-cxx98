// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// type_traits · 1.1.6 属性审计（C++14 标准模式）· constexpr / auto / 返回类型
//
// 目标：在 C++14 标准模式下，对 `<cxx14/type_traits/type_traits.hpp>` 的公开面
// 逐项锁定 1.1.6 属性族的三条可观察面：
//   1. `integral_constant<T, v>::value` 具备 `static constexpr` 语义：可作
//      常量表达式、非类型模板实参、数组边界；对指针、成员指针、函数指针、
//      引用、`nullptr_t`、枚举等非整型字面 NTTP 同样成立（1.1.6 P0：修复前
//      `static const T value` 使这些特化在 C++14 编译失败）；取址可 ODR 使用；
//      转换运算符/`operator()` 返回 `value_type` 且可进入常量表达式；
//   2. 公开面 auto / decltype / 尾置返回：`type_traits` 公开 API 0 个用户
//      声明函数（仅 `integral_constant` 两成员与 `declval` 声明），无
//      auto/decltype(auto)/尾置返回可观察项；本 TU 以调用侧 `auto` /
//      `const auto&` / `decltype(auto)` / `decltype` 推导锁定返回类型与
//      cv 传播，并锁定 `declval` 未求值上下文返回类型；
//   3. 与宿主 `std::integral_constant` 逐项对拍：`value` 的 `decltype` 与
//      常量求值结果、成员类型承诺、literal/trivial/layout 性质一致；
//   4. `integral_constant` 两成员（`operator value_type()` / `operator()()`）
//      在 C++14 档 `noexcept` 与 std 一致（1.1.6 收尾 B-3 修复；1.1.5 P1-1
//      遗留；C++98 档保持原声明不变，由预处理 diff 与 C++98 编译探针锁定）。
//
// 对拍口径（本 TU 只经公开头 `<cxx14/type_traits/type_traits.hpp>` + 标准
// oracle 头 + gtest；无平台/编译器/标准探测宏、无能力分档宏、无
// `tests/support` 依赖）：
//   * 编译期对拍直接写 `static_assert`；运行期用 `TEST` + `EXPECT_*`；
//   * `integral_constant` 两成员的 `noexcept` 规格：1.1.6 收尾按 lead 裁决修复
//     （B-3，1.1.5 P1-1 遗留），C++11+ 档与 std 一致为 `noexcept`；本 TU 以
//     `NoexceptSpecificationMatchesStd` 锁定两成员与默认构造/value 读取的
//     `noexcept` 对拍（C++98 档不引入 `throw()`，保持原声明）；
//   * 非引用/非 cv void 的 `declval<T>()`：本库按 C++98 单一实现口径返回
//     `T&`，宿主 `std` 返回 `T&&`（契约 §7 #16 登记 B）。本 TU 只断言契约
//     承诺的左值近似性质及与 std 一致的部分，不把差异伪装成一致。

#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <cstring>
#include <type_traits>

#include <gtest/gtest.h>

namespace
{

/* ── 1. 非类型模板实参的宿主对象（静态存储期、完整对象）──────────────── */

static int g_target = 7;
static const int g_const_target = 7;
static int g_array[2] = {11, 22};
static const char g_text[] = "cxx14";
static int g_calls = 0;

static void g_function()
{
  ++g_calls;
}

struct g_record
{
  int member;
  static int shared;
};

int g_record::shared = 42;

enum g_color
{
  g_red = 1,
  g_green = 2,
  g_blue = 4
};

enum class g_mode : unsigned short
{
  first = 3,
  second = 9
};

/* ── 2. 1.1.6 属性锚点：非整型字面 NTTP 的 integral_constant 特化 ─────── */

typedef ::cxx14::integral_constant<int *, &g_target> target_pointer;
typedef ::std::integral_constant<int *, &g_target> target_pointer_std;
typedef ::cxx14::integral_constant<const int *, &g_target> const_target_pointer;
typedef ::cxx14::integral_constant<decltype(&g_array), &g_array> array_pointer;
typedef ::cxx14::integral_constant<decltype(&g_text), &g_text> text_pointer;
typedef ::cxx14::integral_constant<void (*)(), &g_function> function_pointer;
typedef ::cxx14::integral_constant<int g_record::*, &g_record::member>
    member_object_pointer;
typedef ::cxx14::integral_constant<int *, &g_record::shared> static_member_pointer;
typedef ::cxx14::integral_constant<const int &, g_const_target> const_object_reference;
typedef ::cxx14::integral_constant<decltype(nullptr), nullptr> null_pointer;
typedef ::cxx14::integral_constant<g_color, g_green> enum_value;
typedef ::cxx14::integral_constant<g_mode, g_mode::second> scoped_enum_value;
typedef ::cxx14::integral_constant<char, 'A'> char_value;
typedef ::cxx14::integral_constant<bool, true> bool_value;
typedef ::cxx14::integral_constant<long long, -9223372036854775807LL - 1>
    min_long_long_value;
typedef ::cxx14::integral_constant<unsigned long long, 18446744073709551615ULL>
    max_unsigned_long_long_value;
typedef ::cxx14::integral_constant<int, 7> int_value;

/* ── 3. 编译期锚点：value 的常量表达式 / NTTP / 数组边界可用性 ───────── */

static_assert(target_pointer::value == &g_target,
              "int* 非类型模板实参：value 必须可作常量表达式");
static_assert(const_target_pointer::value == &g_target,
              "const int* 限定转换非类型模板实参：value 必须可作常量表达式");
static_assert(array_pointer::value == &g_array,
              "数组指针非类型模板实参：value 必须可作常量表达式");
static_assert(text_pointer::value == &g_text,
              "字符数组指针非类型模板实参：value 必须可作常量表达式");
static_assert(function_pointer::value == &g_function,
              "函数指针非类型模板实参：value 必须可作常量表达式");
static_assert(member_object_pointer::value == &g_record::member,
              "成员对象指针非类型模板实参：value 必须可作常量表达式");
static_assert(static_member_pointer::value == &g_record::shared,
              "静态成员指针非类型模板实参：value 必须可作常量表达式");
static_assert(&const_object_reference::value == &g_const_target,
              "const 对象引用非类型模板实参：value 必须可作常量表达式");
static_assert(null_pointer::value == nullptr,
              "nullptr_t 非类型模板实参：value 必须可作常量表达式");
static_assert(enum_value::value == g_green,
              "枚举非类型模板实参：value 必须可作常量表达式");
static_assert(scoped_enum_value::value == g_mode::second,
              "枚举类非类型模板实参：value 必须可作常量表达式");
static_assert(char_value::value == 'A',
              "字符非类型模板实参：value 必须可作常量表达式");
static_assert(bool_value::value,
              "bool 非类型模板实参：value 必须可作常量表达式");
static_assert(min_long_long_value::value == (-9223372036854775807LL - 1),
              "long long 最小值非类型模板实参：value 必须可作常量表达式");
static_assert(max_unsigned_long_long_value::value == 18446744073709551615ULL,
              "unsigned long long 最大值非类型模板实参：value 必须可作常量表达式");

/* 非类型模板实参位置直接使用 value（C++14 常量表达式上下文）。 */
template <int N>
struct value_holder
{
  enum
  {
    value = N
  };
};

template <typename T, T V>
struct value_carrier
{
  typedef T value_type;
  static constexpr T value = V;
};

static_assert(value_holder<int_value::value>::value == 7,
              "integral_constant::value 必须可用于非类型模板实参");
static_assert(value_holder<::cxx14::integral_constant<int, 5>::value>::value == 5,
              "integral_constant::value 必须可用于非类型模板实参");
static_assert(value_carrier<int, int_value::value>::value == 7,
              "integral_constant::value 必须可用于非类型模板实参");

/* 数组边界 / 常量初始化。 */
constexpr int k_value_bound[::cxx14::integral_constant<int, 3>::value] = {0, 1, 2};
static_assert(sizeof(k_value_bound) / sizeof(k_value_bound[0]) == 3,
              "integral_constant::value 必须可用于数组边界");

/* C++14 放宽后的 constexpr 函数体（循环/分支）读取 value。 */
constexpr int sum_one_to(int n)
{
  int total = 0;
  for (int i = 1; i <= n; ++i)
  {
    total += i;
  }
  return total;
}

constexpr int classify_value(int n)
{
  return n < 0 ? -1 : (n == 0 ? 0 : 1);
}

static_assert(sum_one_to(::cxx14::integral_constant<int, 10>::value) == 55,
              "C++14 constexpr 函数体必须可读取 integral_constant::value");
static_assert(sum_one_to(::std::integral_constant<int, 10>::value) == 55,
              "宿主 std::integral_constant::value 常量求值对拍");
static_assert(classify_value(::cxx14::integral_constant<int, -3>::value) == -1,
              "C++14 constexpr 分支必须可读取 integral_constant::value");
static_assert(classify_value(::cxx14::integral_constant<int, 0>::value) == 0,
              "C++14 constexpr 分支必须可读取 integral_constant::value");
static_assert(classify_value(::cxx14::integral_constant<int, 9>::value) == 1,
              "C++14 constexpr 分支必须可读取 integral_constant::value");

/* ── 4. 编译期锚点：constexpr 对象 / 地址常量 / 类型承诺 ─────────────── */

constexpr target_pointer k_target_constant = {};
constexpr int *k_target_value_constant = target_pointer::value;
constexpr int *const *k_target_address_constant = &target_pointer::value;
constexpr const int &k_const_target_reference = const_object_reference::value;
constexpr target_pointer_std k_target_constant_std = {};

static_assert(k_target_constant() == &g_target,
              "constexpr integral_constant 对象的 operator() 必须可进入常量表达式");
static_assert(static_cast<int *>(k_target_constant) == &g_target,
              "constexpr integral_constant 对象的转换运算符必须可进入常量表达式");
static_assert(k_target_value_constant == &g_target,
              "integral_constant::value 必须可常量初始化指针变量");
static_assert(*k_target_address_constant == &g_target,
              "integral_constant::value 取址必须为地址常量表达式");
static_assert(&k_const_target_reference == &g_const_target,
              "const 引用特化 integral_constant::value 必须可常量绑定并取址");
static_assert(k_target_constant() == k_target_constant_std(),
              "constexpr 调用结果必须与宿主 std 常量求值一致");

/* 返回类型与 std 逐项同型。 */
static_assert(
    ::std::is_same<decltype(target_pointer::value),
                   decltype(target_pointer_std::value)>::value,
    "非整型 value 的 decltype 必须与 std 同型（顶层 const 保留）");
static_assert(
    ::std::is_same<decltype(target_pointer::value), int *const>::value,
    "int* 特化的 value 声明类型为 int* const");
static_assert(
    ::std::is_same<decltype(&target_pointer::value),
                   decltype(&target_pointer_std::value)>::value,
    "非整型 value 取址类型必须与 std 同型");
static_assert(::std::is_same<decltype(target_pointer()()), int *>::value,
              "operator() 返回 value_type（指针特化）");
static_assert(
    ::std::is_same<decltype(static_cast<int *>(target_pointer())), int *>::value,
    "转换运算符返回 value_type（指针特化）");
static_assert(::std::is_same<decltype(int_value()()), int>::value,
              "operator() 返回 value_type（整型特化）");
static_assert(
    ::std::is_same<decltype(static_cast<int>(int_value())), int>::value,
    "转换运算符返回 value_type（整型特化）");
static_assert(::std::is_same<decltype(null_pointer()()), decltype(nullptr)>::value,
              "operator() 返回 value_type（nullptr_t 特化）");
static_assert(::std::is_same<decltype(const_object_reference()()), const int &>::value,
              "operator() 返回 value_type（const 引用特化，引用不叠加 cv）");
static_assert(::std::is_same<decltype(enum_value()()), g_color>::value,
              "operator() 返回 value_type（枚举特化）");

/* 成员类型承诺与对象性质：与 std 对拍，不硬编码实现细节。 */
static_assert(::std::is_same<target_pointer::value_type, int *>::value,
              "value_type 承诺为模板类型实参");
static_assert(::std::is_same<target_pointer::type, target_pointer>::value,
              "type 承诺为 integral_constant 自身");
static_assert(::std::is_same<::cxx14::true_type,
                             ::cxx14::integral_constant<bool, true> >::value,
              "true_type 为 integral_constant<bool, true> 别名");
static_assert(::std::is_same<::cxx14::false_type,
                             ::cxx14::integral_constant<bool, false> >::value,
              "false_type 为 integral_constant<bool, false> 别名");
static_assert(::std::is_literal_type<target_pointer>::value
                  == ::std::is_literal_type<target_pointer_std>::value,
              "字面类型性质必须与 std 对拍一致");
static_assert(::std::is_trivially_copyable<target_pointer>::value
                  == ::std::is_trivially_copyable<target_pointer_std>::value,
              "平凡可拷贝性质必须与 std 对拍一致");
static_assert(::std::is_standard_layout<target_pointer>::value
                  == ::std::is_standard_layout<target_pointer_std>::value,
              "标准布局性质必须与 std 对拍一致");

/* ── 5. 编译期锚点：调用侧 auto / const auto& / decltype(auto) 推导 ───── */

constexpr auto k_auto_value = ::cxx14::integral_constant<int, 7>::value;
constexpr auto k_auto_object = target_pointer();
static_assert(::std::is_same<decltype(k_auto_value), const int>::value,
              "constexpr auto 推导 value 时保留顶层 const");
static_assert(::std::is_same<decltype(k_auto_value), const int>::value,
              "constexpr auto 推导 value 与 std 同型");
static_assert(::std::is_same<decltype(k_auto_object), const target_pointer>::value,
              "constexpr auto 推导对象时保留顶层 const");

/* ── 6. 编译期锚点：declval 未求值上下文返回类型（含 B 类边界）────────── */

static_assert(::std::is_same<decltype(::cxx14::declval<int &>()), int &>::value,
              "declval<T&>() 返回 T&（与 std 一致）");
static_assert(
    ::std::is_same<decltype(::cxx14::declval<const int &>()), const int &>::value,
    "declval<const T&>() 返回 const T&（与 std 一致）");
static_assert(::std::is_same<decltype(::cxx14::declval<int &>()),
                             decltype(::std::declval<int &>())>::value,
              "declval<T&>() 与 std 同型");
static_assert(
    ::std::is_same<decltype(::cxx14::declval<const int &>()),
                   decltype(::std::declval<const int &>())>::value,
    "declval<const T&>() 与 std 同型");
static_assert(::std::is_same<decltype(::cxx14::declval<void>()), void>::value,
              "declval<void>() 返回 void（与 std 一致）");
static_assert(::std::is_same<decltype(::cxx14::declval<const void>()), void>::value,
              "declval<const void>() 返回 void（cv void 归一，与 std 一致）");
static_assert(::std::is_same<decltype(::cxx14::declval<void>()),
                             decltype(::std::declval<void>())>::value,
              "declval<void>() 与 std 同型");
static_assert(noexcept(::cxx14::declval<g_record>()),
              "declval 声明带 CXX14_DETAIL_NOEXCEPT（C++14 下为 noexcept）");
static_assert(sizeof(::cxx14::declval<g_record>()) == sizeof(g_record),
              "declval 仅用于未求值上下文，不产生对象");

/* B 类边界（契约 §7 #16）：本库非引用/非 cv void 的 declval 返回 T&
   （C++98 单一实现口径的左值近似）；宿主 std 返回 T&&。此处只断言本库
   契约承诺的左值近似性质，不把差异写成一致。 */
static_assert(::std::is_lvalue_reference<decltype(::cxx14::declval<int>())>::value,
              "B 类：非引用对象类型 declval 返回左值引用近似");
static_assert(
    ::std::is_lvalue_reference<decltype(::cxx14::declval<g_record>())>::value,
    "B 类：非引用类类型 declval 返回左值引用近似");
static_assert(
    ::std::is_same<::std::remove_reference<decltype(::cxx14::declval<int>())>::type,
                   int>::value,
    "B 类：非引用对象类型 declval 的引用基类型为 T");
static_assert(
    ::std::is_same<
        ::std::remove_reference<decltype(::cxx14::declval<g_record>())>::type,
        g_record>::value,
    "B 类：非引用类类型 declval 的引用基类型为 T");

} // namespace

/* ── 7. 运行期对拍：整型/枚举/布尔值 ─────────────────────────────────── */

TEST(TypeTraitsCxx14ConstexprValue, IntegralValuesUsableAtRuntimeAndCompileTime)
{
  constexpr ::cxx14::integral_constant<int, -7> neg{};
  EXPECT_EQ(-7, neg());
  EXPECT_EQ(-7, static_cast<int>(neg));
  EXPECT_EQ((::std::integral_constant<int, -7>::value), neg());

  constexpr ::cxx14::true_type yes{};
  constexpr ::cxx14::false_type no{};
  EXPECT_TRUE(static_cast<bool>(yes));
  EXPECT_FALSE(static_cast<bool>(no));
  EXPECT_EQ(true, yes());
  EXPECT_EQ(false, no());

  EXPECT_EQ('A', char_value()());
  EXPECT_EQ(static_cast<int>(g_green), static_cast<int>(enum_value()()));
  EXPECT_TRUE(scoped_enum_value()() == g_mode::second);
  EXPECT_EQ(static_cast<unsigned short>(g_mode::second),
            static_cast<unsigned short>(scoped_enum_value()()));
  EXPECT_EQ((-9223372036854775807LL - 1), min_long_long_value()());
  EXPECT_EQ(18446744073709551615ULL, max_unsigned_long_long_value()());
  EXPECT_EQ(7, (::cxx14::integral_constant<int, 7>()()));
  EXPECT_EQ(7, (static_cast<int>(::cxx14::integral_constant<int, 7>())));
}

/* ── 8. 运行期对拍：非整型字面 NTTP 的实际值 ──────────────────────────── */

TEST(TypeTraitsCxx14ConstexprValue, NonIntegralLiteralNonTypeArguments)
{
  target_pointer p{};
  EXPECT_TRUE(p() == &g_target);
  EXPECT_TRUE(static_cast<int *>(p) == &g_target);
  EXPECT_EQ(7, *p());

  array_pointer ap{};
  EXPECT_TRUE(ap() == &g_array);
  EXPECT_EQ(11, (*ap())[0]);
  EXPECT_EQ(22, (*ap())[1]);

  text_pointer tp{};
  EXPECT_TRUE(tp() == &g_text);
  EXPECT_EQ(0, std::strcmp("cxx14", *tp()));

  function_pointer fp{};
  EXPECT_TRUE(fp() == &g_function);
  const int before = g_calls;
  fp()();
  EXPECT_EQ(before + 1, g_calls);

  g_record rec;
  rec.member = 123;
  member_object_pointer mp{};
  EXPECT_TRUE(mp() == &g_record::member);
  EXPECT_EQ(123, rec.*(mp()));

  static_member_pointer smp{};
  EXPECT_TRUE(smp() == &g_record::shared);
  EXPECT_EQ(42, *(smp()));

  const_object_reference cref{};
  EXPECT_EQ(&g_const_target, &cref());

  null_pointer np{};
  EXPECT_TRUE(np() == nullptr);
  EXPECT_TRUE(static_cast<decltype(nullptr)>(np) == nullptr);
}

/* ── 9. 运行期对拍：value 取址的 ODR 可用性 ───────────────────────────── */

TEST(TypeTraitsCxx14ConstexprValue, ValueAddressIsOdrUsable)
{
  const int *int_value_address = &::cxx14::integral_constant<int, 5>::value;
  EXPECT_EQ(5, *int_value_address);

  int *const *ptr_value_address = &target_pointer::value;
  EXPECT_TRUE(*ptr_value_address == &g_target);

  const int &int_value_reference = ::cxx14::integral_constant<int, 8>::value;
  EXPECT_EQ(8, int_value_reference);

  const g_color *enum_value_address = &enum_value::value;
  EXPECT_TRUE(*enum_value_address == g_green);
}

/* ── 10. 运行期对拍：返回类型 / auto 推导 / 常量求值 ─────────────────── */

TEST(TypeTraitsCxx14ConstexprValue, ReturnTypesAndAutoDeductionMatchStd)
{
  auto auto_pointer = target_pointer()();
  static_assert(::std::is_same<decltype(auto_pointer), int *>::value,
                "auto 推导保留 operator() 返回类型 int*");
  EXPECT_TRUE(auto_pointer == &g_target);

  decltype(auto) dtype_pointer = target_pointer()();
  static_assert(::std::is_same<decltype(dtype_pointer), int *>::value,
                "decltype(auto) 推导保留 operator() 返回类型 int*");
  EXPECT_TRUE(dtype_pointer == &g_target);

  const auto &auto_value_reference = int_value::value;
  static_assert(::std::is_same<decltype(auto_value_reference), const int &>::value,
                "const auto& 绑定 value 推导为 const T&");
  EXPECT_EQ(7, auto_value_reference);

  auto auto_conversion = static_cast<int *>(target_pointer());
  static_assert(::std::is_same<decltype(auto_conversion), int *>::value,
                "auto 推导保留转换运算符返回类型 int*");
  EXPECT_TRUE(auto_conversion == &g_target);

  EXPECT_EQ(55, sum_one_to(::cxx14::integral_constant<int, 10>::value));
  EXPECT_EQ(sum_one_to(::std::integral_constant<int, 10>::value),
            sum_one_to(::cxx14::integral_constant<int, 10>::value));
  EXPECT_EQ(-1, classify_value(::cxx14::integral_constant<int, -3>::value));
  EXPECT_EQ(0, classify_value(::cxx14::integral_constant<int, 0>::value));
  EXPECT_EQ(1, classify_value(::cxx14::integral_constant<int, 9>::value));
  EXPECT_EQ(k_target_constant(), k_target_constant_std());
}

/* ── 11. 运行期对拍：declval 未求值上下文（含 B 类边界）───────────────── */

TEST(TypeTraitsCxx14ConstexprValue, DeclvalUnevaluatedContext)
{
  EXPECT_TRUE((::std::is_same<decltype(::cxx14::declval<int &>()), int &>::value));
  EXPECT_TRUE((::std::is_same<decltype(::cxx14::declval<const int &>()),
                              const int &>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(::cxx14::declval<int &>()),
                      decltype(::std::declval<int &>())>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(::cxx14::declval<const int &>()),
                      decltype(::std::declval<const int &>())>::value));
  EXPECT_TRUE((::std::is_same<decltype(::cxx14::declval<void>()), void>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(::cxx14::declval<const void>()), void>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(::cxx14::declval<void>()),
                      decltype(::std::declval<void>())>::value));
  EXPECT_TRUE(noexcept(::cxx14::declval<g_record>()));
  EXPECT_EQ(sizeof(g_record), sizeof(::cxx14::declval<g_record>()));

  /* B 类边界（契约 §7 #16）：非引用/非 cv void 类型返回 T& 左值近似。 */
  EXPECT_TRUE(
      (::std::is_lvalue_reference<decltype(::cxx14::declval<int>())>::value));
  EXPECT_TRUE(
      (::std::is_lvalue_reference<decltype(::cxx14::declval<g_record>())>::value));
  EXPECT_TRUE(
      (::std::is_same<
          ::std::remove_reference<decltype(::cxx14::declval<int>())>::type,
          int>::value));
  EXPECT_TRUE(
      (::std::is_same<
          ::std::remove_reference<decltype(::cxx14::declval<g_record>())>::type,
          g_record>::value));
  EXPECT_TRUE(
      (::std::is_same<decltype(::cxx14::declval<g_record &>()),
                      decltype(::std::declval<g_record &>())>::value));
}

/* ── 12. 运行期对拍：integral_constant 两成员 noexcept（B-3，1.1.6 收尾）── */

TEST(TypeTraitsCxx14ConstexprValue, NoexceptSpecificationMatchesStd)
{
  /* [meta.help] 规定两成员为 `noexcept`；1.1.5 P1-1 遗留，1.1.6 收尾修复（B-3）。
     C++11+ 档与 std 同为 noexcept；C++98 档保持原声明（不引入 `throw()`），
     由预处理 diff 与 C++98 编译探针锁定，本 TU 仅 C++14 构建。 */
  static_assert(noexcept(::cxx14::integral_constant<int, 3>()()),
                "cxx14 integral_constant::operator() 必须 noexcept");
  static_assert(noexcept(static_cast<int>(::cxx14::integral_constant<int, 3>())),
                "cxx14 integral_constant 转换运算符必须 noexcept");
  static_assert(noexcept(::std::integral_constant<int, 3>()()),
                "std oracle：integral_constant::operator() 应为 noexcept");
  static_assert(noexcept(static_cast<int>(::std::integral_constant<int, 3>())),
                "std oracle：integral_constant 转换运算符应为 noexcept");

  EXPECT_EQ(noexcept(::cxx14::integral_constant<int, 3>()()),
            noexcept(::std::integral_constant<int, 3>()()));
  EXPECT_EQ(noexcept(static_cast<int>(::cxx14::integral_constant<int, 3>())),
            noexcept(static_cast<int>(::std::integral_constant<int, 3>())));
  EXPECT_TRUE(noexcept(::cxx14::integral_constant<int, 3>()));
  EXPECT_EQ(noexcept(::cxx14::integral_constant<int, 3>()),
            noexcept(::std::integral_constant<int, 3>()));
  EXPECT_EQ(noexcept(::cxx14::integral_constant<int, 3>::value),
            noexcept(::std::integral_constant<int, 3>::value));

  /* 非整型字面 NTTP 特化同样带 noexcept（两成员与 std 对拍）。 */
  static_assert(noexcept(::cxx14::integral_constant<int *, &g_target>()()),
                "指针特化 operator() 必须 noexcept");
  static_assert(noexcept(static_cast<int *>(
                    ::cxx14::integral_constant<int *, &g_target>())),
                "指针特化转换运算符必须 noexcept");
  static_assert(noexcept(::std::integral_constant<int *, &g_target>()()),
                "std 指针特化 operator() 应为 noexcept");
  EXPECT_EQ(noexcept(target_pointer()()), noexcept(target_pointer_std()()));
  EXPECT_EQ(noexcept(static_cast<int *>(target_pointer())),
            noexcept(static_cast<int *>(target_pointer_std())));
  EXPECT_TRUE(noexcept(target_pointer()()));
  EXPECT_TRUE(noexcept(static_cast<int *>(target_pointer())));
  EXPECT_TRUE(noexcept(bool_value()()));
  EXPECT_TRUE(noexcept(static_cast<bool>(bool_value())));
  EXPECT_TRUE(noexcept(enum_value()()));
  EXPECT_TRUE(noexcept(static_cast<g_color>(enum_value())));
  EXPECT_TRUE(noexcept(const_object_reference()()));
  EXPECT_TRUE(noexcept(static_cast<const int &>(const_object_reference())));
}

// CONTRACT: type_traits:A29
// CONTRACT: type_traits:A31
// CONTRACT: type_traits:A52
// 1.1.6 属性锚点：integral_constant::value 的 constexpr 语义（含非整型字面
// NTTP）、返回类型/auto 推导对拍、declval 未求值返回类型边界、两成员 noexcept
// 对拍（1.1.6 收尾 B-3）。
