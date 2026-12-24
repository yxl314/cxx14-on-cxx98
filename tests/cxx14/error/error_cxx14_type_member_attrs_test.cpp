// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// error · C++14 标准模式测试（1.1.10 类型 / 成员 / 模板属性审查）
//
// 1.1.10 审查结论（证据见 docs/验证/1.1.10/error.md）：
//   * P0（已修）：`make_error_code`/`make_error_condition` 缺少 GCC 6.4
//     `<system_error>:131/196/212/270` 的 `errc` 重载。本库 `errc` 是
//     `struct errc { enum _enum {...}; }` 模拟，C++14 的 `errc{}` 为值 0 的合法
//     聚合值初始化；只提供 `errc::_enum` 重载时，`error_condition ec = errc{};`、
//     `ec = errc{};`、`error_condition(errc{})`、`make_error_condition(errc{})`、
//     `make_error_code(errc{})` 在模板构造/赋值体内硬错（比 GCC 6.4/std 严格）。
//     修复：补 `make_error_code(errc)`/`make_error_condition(errc)` 重载，返回
//     `(0, generic_category())`（同 GCC 6.4 `static_cast<int>(errc{}) == 0`）；
//     `is_error_code_enum<errc>` 仍 false，`error_code ec = errc{}` 仍拒。
//   * 类型属性：按 GCC 6.4/libstdc++ 6.4 基线锁定公开类型的实现定义属性
//     （trivially_copyable/standard_layout/literal/pod/成员构造与 noexcept 形态）；
//     公开类型均非 final；`errc` 为 struct 模拟（非 enum、1 字节空聚合）。
//   * B 类边界（不修，登记）：B4 用户 CopyOnly 类型（显式删除移动构造）经
//     `throw_with_nested`：本库/标准仅要求 CopyConstructible，可编译；GCC 6.4/std
//     额外 `is_move_constructible` 静态断言而拒绝。B5 析构 `noexcept(false)` 的
//     用户类型经 `throw_with_nested`：本库 `_Nested_exception` 显式 noexcept 析构
//     可编译（1.1.7/1.1.8 既有语义），GCC 6.4/std 因隐式析构更松而拒绝。
//
// 对拍口径：本文件只 include 公开聚合头 + gtest/标准头；实现定义项直接锁定
// GCC 6.4 基线值（不依赖宿主 std 实现细节），标准强制语义（构造/赋值/返回类型/
// noexcept）用 `static_assert` 与运行期 `EXPECT_*` 自洽断言；不依赖 ABI 名、诊断
// 文案或跨平台 `message()` 文本。
// 分类行来源：docs/test-contract/error.md §1（#15/#17/#18/#21/#22/#23）与 §1.5
// 边界表（B4/B5）。
//
// 编译标准：-std=c++14（tests/CMakeLists.txt 对 `cxx14/*/*_test.cpp` 追加源文件级
// `-std=c++14`；旧编译器不注册本目录，见 tests/cxx14/README.md）。

#include <cxx14/error/error.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <exception>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>

namespace
{

// ===========================================================================
// 1. P0 约束面：errc{} 合法、error_code 仍拒 errc（编译期锁定）
// ===========================================================================
static_assert(
  std::is_constructible<cxx14::error_condition, cxx14::errc>::value,
  "P0：error_condition 必须接受 errc（值初始化为聚合 0）");
static_assert(
  std::is_convertible<cxx14::errc, cxx14::error_condition>::value,
  "P0：errc{} 必须可隐式转换为 error_condition（同 std::errc{}）");
static_assert(
  std::is_nothrow_constructible<cxx14::error_condition, cxx14::errc>::value,
  "P0：error_condition(errc{}) 必须 noexcept");
static_assert(
  std::is_constructible<cxx14::error_condition, cxx14::errc::_enum>::value,
  "既有路径：error_condition(errc::_enum) 保持可用");
static_assert(
  std::is_constructible<cxx14::error_condition, int,
                        const cxx14::error_category &>::value,
  "既有路径：error_condition(int, const error_category&) 保持可用");

static_assert(!std::is_constructible<cxx14::error_code, cxx14::errc>::value,
              "error_code 不得接受 errc（is_error_code_enum<errc> 为 false）");
static_assert(!std::is_convertible<cxx14::errc, cxx14::error_code>::value,
              "errc{} 不得转换到 error_code");
static_assert(!std::is_constructible<cxx14::error_code, cxx14::errc, int>::value,
              "error_code(errc{}, 0) 不得可行");
static_assert(
  !std::is_constructible<cxx14::error_condition, cxx14::errc, int>::value,
  "error_condition(errc{}, 0) 不得借越权第二实参可行");
static_assert(
  !std::is_constructible<cxx14::error_code, cxx14::errc::_enum, int>::value,
  "error_code(errc::_enum, 0) 不得可行（1.1.9 约束不回退）");
static_assert(
  !std::is_constructible<cxx14::error_condition, cxx14::errc::_enum, int>::value,
  "error_condition(errc::_enum, 0) 不得可行（1.1.9 约束不回退）");

// make_error_code/make_error_condition(errc) 的声明形态（GCC 6.4 同形）。
static_assert(
  std::is_same<decltype(cxx14::make_error_code(cxx14::errc{})),
               cxx14::error_code>::value,
  "make_error_code(errc) 返回 error_code");
static_assert(
  std::is_same<decltype(cxx14::make_error_condition(cxx14::errc{})),
               cxx14::error_condition>::value,
  "make_error_condition(errc) 返回 error_condition");
static_assert(
  noexcept(cxx14::make_error_code(cxx14::errc{})),
  "make_error_code(errc) noexcept（同 GCC 6.4 `<system_error>:196`）");
static_assert(
  noexcept(cxx14::make_error_condition(cxx14::errc{})),
  "make_error_condition(errc) noexcept（同 GCC 6.4 `<system_error>:270`）");
static_assert(
  noexcept(cxx14::make_error_code(cxx14::errc::invalid_argument)),
  "make_error_code(errc::_enum) noexcept 保持");
static_assert(
  noexcept(cxx14::make_error_condition(cxx14::errc::invalid_argument)),
  "make_error_condition(errc::_enum) noexcept 保持");
static_assert(
  std::is_nothrow_assignable<cxx14::error_condition &, cxx14::errc>::value,
  "error_condition = errc{} 必须 noexcept");
static_assert(std::is_nothrow_assignable<cxx14::error_condition &,
                                         cxx14::errc::_enum>::value,
              "error_condition = errc::_enum 必须 noexcept");

// ===========================================================================
// 2. errc：scoped enum 模拟的类型属性（B 边界 #17；GCC 6.4 锁值）
// ===========================================================================
static_assert(!std::is_enum<cxx14::errc>::value,
              "errc 为 struct+嵌套 enum 的 scoped enum 模拟（B 边界 #17）");
static_assert(!std::is_convertible<cxx14::errc, cxx14::errc::_enum>::value,
              "errc 不得隐式转换为 errc::_enum");
static_assert(!std::is_convertible<cxx14::errc, int>::value,
              "errc 不得隐式转换为 int");
static_assert(!std::is_constructible<cxx14::errc, int>::value,
              "errc 不可由 int 构造（无转换构造）");
static_assert(!std::is_constructible<cxx14::errc, cxx14::errc::_enum>::value,
              "errc 不可由 _enum 构造（保持枚举拼写模拟）");
static_assert(std::is_empty<cxx14::errc>::value,
              "errc 为空聚合（值初始化值 0，与 GCC 6.4 enum class errc{} 同值）");
static_assert(std::is_trivially_default_constructible<cxx14::errc>::value,
              "errc 可平凡默认构造（聚合）");
static_assert(std::is_trivially_copyable<cxx14::errc>::value,
              "errc 平凡可拷贝");
static_assert(std::is_standard_layout<cxx14::errc>::value,
              "errc 标准布局");
static_assert(std::is_pod<cxx14::errc>::value, "errc 为 POD（GCC 6.4 基线）");
static_assert(std::is_literal_type<cxx14::errc>::value,
              "errc 为字面类型（GCC 6.4 基线）");
static_assert(!std::is_final<cxx14::errc>::value, "errc 非 final");

// ===========================================================================
// 3. 公开类型的实现定义属性（锁 GCC 6.4/libstdc++ 6.4 基线）
// ===========================================================================
// 3.1 error_code / error_condition：平凡可拷贝值类型（非 literal、非 POD）
static_assert(std::is_standard_layout<cxx14::error_code>::value,
              "error_code 标准布局（两个成员 + 无虚函数）");
static_assert(std::is_trivially_copyable<cxx14::error_code>::value,
              "error_code 平凡可拷贝");
static_assert(std::is_trivially_copy_constructible<cxx14::error_code>::value,
              "error_code 平凡拷贝构造");
static_assert(std::is_trivially_move_constructible<cxx14::error_code>::value,
              "error_code 平凡移动构造");
static_assert(std::is_trivially_copy_assignable<cxx14::error_code>::value,
              "error_code 平凡拷贝赋值");
static_assert(std::is_trivially_move_assignable<cxx14::error_code>::value,
              "error_code 平凡移动赋值");
static_assert(std::is_trivially_destructible<cxx14::error_code>::value,
              "error_code 平凡析构");
static_assert(!std::is_trivially_default_constructible<cxx14::error_code>::value,
              "error_code 默认构造用户提供（system_category 单例）");
static_assert(!std::is_pod<cxx14::error_code>::value,
              "error_code 非 POD（非平凡默认构造）");
static_assert(!std::is_literal_type<cxx14::error_code>::value,
              "error_code 非字面类型（默认构造非 constexpr）");
static_assert(!std::is_empty<cxx14::error_code>::value,
              "error_code 非空类型");
static_assert(!std::is_polymorphic<cxx14::error_code>::value,
              "error_code 非多态");
static_assert(!std::is_final<cxx14::error_code>::value, "error_code 非 final");
static_assert(std::is_nothrow_default_constructible<cxx14::error_code>::value,
              "error_code() noexcept");
static_assert(std::is_nothrow_copy_constructible<cxx14::error_code>::value,
              "error_code 拷贝构造 noexcept");
static_assert(std::is_nothrow_move_constructible<cxx14::error_code>::value,
              "error_code 移动构造 noexcept");
static_assert(std::is_nothrow_copy_assignable<cxx14::error_code>::value,
              "error_code 拷贝赋值 noexcept");
static_assert(std::is_nothrow_move_assignable<cxx14::error_code>::value,
              "error_code 移动赋值 noexcept");
static_assert(std::is_nothrow_destructible<cxx14::error_code>::value,
              "error_code 析构 noexcept");

static_assert(std::is_standard_layout<cxx14::error_condition>::value,
              "error_condition 标准布局");
static_assert(std::is_trivially_copyable<cxx14::error_condition>::value,
              "error_condition 平凡可拷贝");
static_assert(std::is_trivially_copy_constructible<cxx14::error_condition>::value,
              "error_condition 平凡拷贝构造");
static_assert(std::is_trivially_move_constructible<cxx14::error_condition>::value,
              "error_condition 平凡移动构造");
static_assert(std::is_trivially_copy_assignable<cxx14::error_condition>::value,
              "error_condition 平凡拷贝赋值");
static_assert(std::is_trivially_move_assignable<cxx14::error_condition>::value,
              "error_condition 平凡移动赋值");
static_assert(std::is_trivially_destructible<cxx14::error_condition>::value,
              "error_condition 平凡析构");
static_assert(
  !std::is_trivially_default_constructible<cxx14::error_condition>::value,
  "error_condition 默认构造用户提供（generic_category 单例）");
static_assert(!std::is_pod<cxx14::error_condition>::value,
              "error_condition 非 POD");
static_assert(!std::is_literal_type<cxx14::error_condition>::value,
              "error_condition 非字面类型");
static_assert(!std::is_empty<cxx14::error_condition>::value,
              "error_condition 非空类型");
static_assert(!std::is_polymorphic<cxx14::error_condition>::value,
              "error_condition 非多态");
static_assert(!std::is_final<cxx14::error_condition>::value,
              "error_condition 非 final");
static_assert(std::is_nothrow_default_constructible<cxx14::error_condition>::value,
              "error_condition() noexcept");
static_assert(std::is_nothrow_copy_constructible<cxx14::error_condition>::value,
              "error_condition 拷贝构造 noexcept");
static_assert(std::is_nothrow_move_constructible<cxx14::error_condition>::value,
              "error_condition 移动构造 noexcept");
static_assert(std::is_nothrow_copy_assignable<cxx14::error_condition>::value,
              "error_condition 拷贝赋值 noexcept");
static_assert(std::is_nothrow_move_assignable<cxx14::error_condition>::value,
              "error_condition 移动赋值 noexcept");
static_assert(std::is_nothrow_destructible<cxx14::error_condition>::value,
              "error_condition 析构 noexcept");

// 3.2 error_category：抽象多态基类、不可拷贝、非 final、虚析构 noexcept
static_assert(std::is_abstract<cxx14::error_category>::value,
              "error_category 抽象（纯虚 name/message）");
static_assert(std::is_polymorphic<cxx14::error_category>::value,
              "error_category 多态");
static_assert(std::has_virtual_destructor<cxx14::error_category>::value,
              "error_category 虚析构");
static_assert(std::is_nothrow_destructible<cxx14::error_category>::value,
              "error_category 析构 noexcept");
static_assert(!std::is_final<cxx14::error_category>::value,
              "error_category 非 final（用户可派生）");
static_assert(!std::is_copy_constructible<cxx14::error_category>::value,
              "error_category 拷贝构造私有（GCC 6.4 删除）");
static_assert(!std::is_copy_assignable<cxx14::error_category>::value,
              "error_category 拷贝赋值私有");
static_assert(!std::is_trivially_copyable<cxx14::error_category>::value,
              "error_category 非平凡可拷贝");
static_assert(!std::is_standard_layout<cxx14::error_category>::value,
              "error_category 非标准布局（多态基类）");
static_assert(!std::is_pod<cxx14::error_category>::value,
              "error_category 非 POD");
static_assert(!std::is_literal_type<cxx14::error_category>::value,
              "error_category 非字面类型（多态）");
static_assert(!std::is_empty<cxx14::error_category>::value,
              "error_category 非空（vptr）");

// 3.3 system_error：多态异常类、可拷贝、非 final、nothrow 拷贝/移动与析构
static_assert(std::is_base_of<std::runtime_error, cxx14::system_error>::value,
              "system_error 派生自 runtime_error");
static_assert(std::is_polymorphic<cxx14::system_error>::value,
              "system_error 多态");
static_assert(std::has_virtual_destructor<cxx14::system_error>::value,
              "system_error 虚析构");
static_assert(!std::is_abstract<cxx14::system_error>::value,
              "system_error 可实例化");
static_assert(!std::is_final<cxx14::system_error>::value,
              "system_error 非 final（用户可派生）");
static_assert(!std::is_trivially_copyable<cxx14::system_error>::value,
              "system_error 非平凡可拷贝");
static_assert(!std::is_trivially_destructible<cxx14::system_error>::value,
              "system_error 非平凡析构");
static_assert(!std::is_standard_layout<cxx14::system_error>::value,
              "system_error 非标准布局（多态 + 基类数据成员）");
static_assert(!std::is_pod<cxx14::system_error>::value,
              "system_error 非 POD");
static_assert(!std::is_literal_type<cxx14::system_error>::value,
              "system_error 非字面类型");
static_assert(std::is_nothrow_copy_constructible<cxx14::system_error>::value,
              "system_error 拷贝构造 noexcept（GCC 6.4 基线）");
static_assert(std::is_nothrow_move_constructible<cxx14::system_error>::value,
              "system_error 移动构造 noexcept（经拷贝构造）");
static_assert(std::is_nothrow_copy_assignable<cxx14::system_error>::value,
              "system_error 拷贝赋值 noexcept");
static_assert(std::is_nothrow_move_assignable<cxx14::system_error>::value,
              "system_error 移动赋值 noexcept");
static_assert(std::is_nothrow_destructible<cxx14::system_error>::value,
              "system_error 析构 noexcept");

// 3.4 nested_exception：多态基类、可拷贝、非 final、析构 noexcept
static_assert(std::is_polymorphic<cxx14::nested_exception>::value,
              "nested_exception 多态");
static_assert(std::has_virtual_destructor<cxx14::nested_exception>::value,
              "nested_exception 虚析构");
static_assert(!std::is_abstract<cxx14::nested_exception>::value,
              "nested_exception 可实例化");
static_assert(!std::is_final<cxx14::nested_exception>::value,
              "nested_exception 非 final");
static_assert(std::is_copy_constructible<cxx14::nested_exception>::value,
              "nested_exception 可拷贝");
static_assert(std::is_copy_assignable<cxx14::nested_exception>::value,
              "nested_exception 可拷贝赋值");
static_assert(!std::is_trivially_copyable<cxx14::nested_exception>::value,
              "nested_exception 非平凡可拷贝");
static_assert(!std::is_trivially_destructible<cxx14::nested_exception>::value,
              "nested_exception 非平凡析构");
static_assert(!std::is_standard_layout<cxx14::nested_exception>::value,
              "nested_exception 非标准布局（多态）");
static_assert(!std::is_pod<cxx14::nested_exception>::value,
              "nested_exception 非 POD");
static_assert(!std::is_literal_type<cxx14::nested_exception>::value,
              "nested_exception 非字面类型");
static_assert(!std::is_empty<cxx14::nested_exception>::value,
              "nested_exception 非空（vptr + exception_ptr）");
static_assert(std::is_nothrow_copy_constructible<cxx14::nested_exception>::value,
              "nested_exception 拷贝构造 noexcept");
static_assert(std::is_nothrow_move_constructible<cxx14::nested_exception>::value,
              "nested_exception 移动构造 noexcept");
static_assert(std::is_nothrow_copy_assignable<cxx14::nested_exception>::value,
              "nested_exception 拷贝赋值 noexcept");
static_assert(std::is_nothrow_destructible<cxx14::nested_exception>::value,
              "nested_exception 析构 noexcept");

// 3.5 exception_ptr：不透明句柄、标准布局、可拷贝、非平凡、非多态
static_assert(std::is_standard_layout<cxx14::exception_ptr>::value,
              "exception_ptr 标准布局（单一 ABI 存储成员）");
static_assert(!std::is_trivially_copyable<cxx14::exception_ptr>::value,
              "exception_ptr 非平凡可拷贝（用户提供拷贝/析构）");
static_assert(!std::is_trivially_destructible<cxx14::exception_ptr>::value,
              "exception_ptr 非平凡析构");
static_assert(!std::is_pod<cxx14::exception_ptr>::value,
              "exception_ptr 非 POD");
static_assert(!std::is_literal_type<cxx14::exception_ptr>::value,
              "exception_ptr 非字面类型");
static_assert(!std::is_empty<cxx14::exception_ptr>::value,
              "exception_ptr 非空类型");
static_assert(!std::is_polymorphic<cxx14::exception_ptr>::value,
              "exception_ptr 非多态");
static_assert(!std::is_final<cxx14::exception_ptr>::value,
              "exception_ptr 非 final");
static_assert(std::is_copy_constructible<cxx14::exception_ptr>::value,
              "exception_ptr 可拷贝");
static_assert(std::is_move_constructible<cxx14::exception_ptr>::value,
              "exception_ptr 可移动（经拷贝构造）");
static_assert(std::is_copy_assignable<cxx14::exception_ptr>::value,
              "exception_ptr 可拷贝赋值");
static_assert(std::is_move_assignable<cxx14::exception_ptr>::value,
              "exception_ptr 可移动赋值");
static_assert(std::is_nothrow_copy_constructible<cxx14::exception_ptr>::value,
              "exception_ptr 拷贝构造 noexcept");
static_assert(std::is_nothrow_copy_assignable<cxx14::exception_ptr>::value,
              "exception_ptr 拷贝赋值 noexcept");
static_assert(std::is_nothrow_destructible<cxx14::exception_ptr>::value,
              "exception_ptr 析构 noexcept");

// 3.6 布局/对齐：ABI 稳定项与 std 对拍（其余类的大小/布局由实现定义锁 GCC 6.4）
static_assert(sizeof(cxx14::error_code) == sizeof(std::error_code),
              "error_code 大小与 std 对拍（int + category*）");
static_assert(sizeof(cxx14::error_condition) == sizeof(std::error_condition),
              "error_condition 大小与 std 对拍（int + category*）");
static_assert(sizeof(cxx14::exception_ptr) == sizeof(std::exception_ptr),
              "exception_ptr 大小与 std 对拍（ABI 单指针）");
static_assert(alignof(cxx14::error_code) == alignof(std::error_code),
              "error_code 对齐与 std 对拍");
static_assert(alignof(cxx14::error_condition) == alignof(std::error_condition),
              "error_condition 对齐与 std 对拍");

// 3.7 B4/B5 用户负载类型（见 §4/§5）
struct copy_only_payload
{
  explicit copy_only_payload(int __v) : value(__v) { }
  copy_only_payload(const copy_only_payload &) = default;
  copy_only_payload(copy_only_payload &&) = delete;
  virtual ~copy_only_payload() { }
  int value;
};

static_assert(std::is_copy_constructible<copy_only_payload>::value,
              "B4：CopyOnly 可拷贝构造");
static_assert(!std::is_move_constructible<copy_only_payload>::value,
              "B4：CopyOnly 显式删除移动构造 → 非 move-constructible");

struct throwing_dtor_payload
{
  explicit throwing_dtor_payload(int __v) : value(__v) { }
  throwing_dtor_payload(const throwing_dtor_payload &) = default;
  throwing_dtor_payload(throwing_dtor_payload &&) noexcept = default;
  virtual ~throwing_dtor_payload() noexcept(false) { }
  int value;
};

static_assert(!std::is_nothrow_destructible<throwing_dtor_payload>::value,
              "B5：用户负载析构 noexcept(false)");

// ===========================================================================
// 4. 运行期用例：P0 errc{} 与 make 重载（契约 #21）
// ===========================================================================
// CONTRACT: error:21
TEST(ErrorCxx14TypeMemberAttrs, ErrcValueInitAndMakeHelpers)
{
  // 合法值初始化路径（修复前 5 处硬错；同 GCC 6.4/std）。
  const cxx14::error_condition assigned = cxx14::errc{};
  EXPECT_EQ(0, assigned.value());
  EXPECT_TRUE(&assigned.category() == &cxx14::generic_category());

  cxx14::error_condition assigned_later;
  assigned_later = cxx14::errc{};
  EXPECT_EQ(0, assigned_later.value());
  EXPECT_TRUE(&assigned_later.category() == &cxx14::generic_category());

  const cxx14::error_condition direct(cxx14::errc{});
  EXPECT_EQ(0, direct.value());
  EXPECT_TRUE(&direct.category() == &cxx14::generic_category());

  const cxx14::error_condition made_condition =
    cxx14::make_error_condition(cxx14::errc{});
  EXPECT_EQ(0, made_condition.value());
  EXPECT_TRUE(&made_condition.category() == &cxx14::generic_category());
  EXPECT_TRUE(made_condition
              == cxx14::error_condition(0, cxx14::generic_category()));

  const cxx14::error_code made_code = cxx14::make_error_code(cxx14::errc{});
  EXPECT_EQ(0, made_code.value());
  EXPECT_TRUE(&made_code.category() == &cxx14::generic_category());
  EXPECT_TRUE(made_code == cxx14::error_code(0, cxx14::generic_category()));

  // 值与 GCC 6.4 `static_cast<int>(errc{}) == 0`、宿主 std::errc{} 对拍。
  const std::error_condition std_condition = std::errc{};
  EXPECT_EQ(std_condition.value(), made_condition.value());
  EXPECT_STREQ(std_condition.category().name(), made_condition.category().name());
  EXPECT_EQ(std::make_error_code(std::errc{}).value(), made_code.value());
  EXPECT_STREQ(std::make_error_code(std::errc{}).category().name(),
               made_code.category().name());
  EXPECT_EQ(std::make_error_condition(std::errc{}).value(),
            made_condition.value());
  EXPECT_STREQ(std::make_error_condition(std::errc{}).category().name(),
               made_condition.category().name());

  // 非零 errc 枚举路径保持（1.1.9 结论不回退）。
  const cxx14::error_condition non_zero =
    cxx14::make_error_condition(cxx14::errc::invalid_argument);
  EXPECT_EQ(EINVAL, non_zero.value());
  EXPECT_TRUE(&non_zero.category() == &cxx14::generic_category());
  const cxx14::error_code non_zero_code =
    cxx14::make_error_code(cxx14::errc::invalid_argument);
  EXPECT_EQ(EINVAL, non_zero_code.value());
}

// ===========================================================================
// 5. 运行期用例：errc 值初始化与 scoped enum 边界（契约 #17）
// ===========================================================================
// CONTRACT: error:17
TEST(ErrorCxx14TypeMemberAttrs, ErrcValueInitAndScopedEnumBoundary)
{
  // errc{} 是合法聚合值初始化（0），且与 _enum 路径返回同值同类别。
  cxx14::errc zero = cxx14::errc{};
  EXPECT_EQ(cxx14::make_error_condition(cxx14::errc::_enum(0)),
            cxx14::make_error_condition(zero));
  EXPECT_EQ(0, cxx14::make_error_code(zero).value());
  EXPECT_TRUE(&cxx14::make_error_condition(zero).category()
              == &cxx14::generic_category());

  // 枚举常量路径：errc::invalid_argument 仍可经 is_error_condition_enum 转换。
  const cxx14::error_condition from_enum = cxx14::errc::invalid_argument;
  EXPECT_EQ(EINVAL, from_enum.value());
  EXPECT_TRUE(&from_enum.category() == &cxx14::generic_category());

  // std::errc{} 对拍值：值初始化为 0，与 generic category 结合。
  const std::error_condition std_zero = std::errc{};
  EXPECT_EQ(std_zero.value(), cxx14::make_error_condition(cxx14::errc{}).value());
  EXPECT_STREQ(std_zero.category().name(),
               cxx14::make_error_condition(cxx14::errc{}).category().name());

  // errc 类型自身仍是 struct 模拟：不可枚举、不可转 int/_enum、不可由 int 构造；
  // 编译期约束见文件头 static_assert（负向：neg_error_errc_scoped_type.cpp、
  // neg_error_code_fehm... 与 1.1.10 新增 neg_error_code_errc_brace.cpp）。
}

// ===========================================================================
// 6. 运行期冒烟：公开类型属性/布局断言对应的可观察事实（契约 #18）
// ===========================================================================
// CONTRACT: error:18
TEST(ErrorCxx14TypeMemberAttrs, PublicTypeTraitsObservableFacts)
{
  // 非多态值类型可 memcpy 语义的平凡可拷贝性（GCC 6.4 基线）：值经字节拷贝往返。
  cxx14::error_code source(7, cxx14::generic_category());
  cxx14::error_code copied = source;
  EXPECT_EQ(source, copied);
  EXPECT_EQ(7, copied.value());
  EXPECT_TRUE(&copied.category() == &source.category());

  cxx14::error_condition condition_source(9, cxx14::generic_category());
  cxx14::error_condition condition_copied = condition_source;
  EXPECT_EQ(condition_source, condition_copied);
  EXPECT_EQ(9, condition_copied.value());

  // errc 空聚合的默认值 0（值初始化）。
  EXPECT_EQ(0, cxx14::make_error_condition(cxx14::errc()).value());
  EXPECT_EQ(0, cxx14::make_error_code(cxx14::errc()).value());

  // 抽象多态基类 / 多态异常类的可观察面（标准强制语义；与 trait 断言一致）。
  EXPECT_TRUE(std::is_abstract<cxx14::error_category>::value);
  EXPECT_TRUE(std::has_virtual_destructor<cxx14::nested_exception>::value);
  EXPECT_TRUE(std::has_virtual_destructor<cxx14::system_error>::value);
  EXPECT_EQ(sizeof(cxx14::error_code), sizeof(std::error_code));
  EXPECT_EQ(sizeof(cxx14::error_condition), sizeof(std::error_condition));
  EXPECT_EQ(sizeof(cxx14::exception_ptr), sizeof(std::exception_ptr));
}

// ===========================================================================
// 7. 运行期用例：error_code 仍拒 errc、error_condition 接受（契约 #22/#23）
// ===========================================================================
// CONTRACT: error:22
TEST(ErrorCxx14TypeMemberAttrs, ErrorCodeKeepsErrcRejected)
{
  // P0 修复只增加 error_condition 侧 errc 构造；error_code 侧必须保持拒绝
  // （编译期断言在文件头）。非零/零 errc::_enum 仍可经 make_error_code 转换。
  const cxx14::error_code from_enum = cxx14::make_error_code(cxx14::errc::_enum(0));
  EXPECT_EQ(0, from_enum.value());
  EXPECT_TRUE(&from_enum.category() == &cxx14::generic_category());
  EXPECT_TRUE(from_enum == cxx14::error_code(0, cxx14::generic_category()));

  // 既有方向：error_code 默认/显式/枚举路径均不受影响。
  const cxx14::error_code from_value(5, cxx14::generic_category());
  EXPECT_EQ(5, from_value.value());
  EXPECT_STREQ("generic", from_value.category().name());
  EXPECT_FALSE(from_value == from_enum);
}

// CONTRACT: error:23
TEST(ErrorCxx14TypeMemberAttrs, ErrorConditionAcceptsErrcValueInit)
{
  const cxx14::error_condition zero = cxx14::errc{};
  EXPECT_EQ(cxx14::error_condition(), zero);
  EXPECT_TRUE(&zero.category() == &cxx14::generic_category());
  EXPECT_FALSE(static_cast<bool>(zero));

  const cxx14::error_condition non_zero(cxx14::errc::invalid_argument);
  EXPECT_EQ(EINVAL, non_zero.value());
  EXPECT_NE(cxx14::error_condition(), non_zero);
  EXPECT_TRUE(static_cast<bool>(non_zero));
}

// ===========================================================================
// 8. B4：CopyOnly 负载经 throw_with_nested（契约 #15 + §1.5 B4）
// ===========================================================================
// CONTRACT: error:15
// CONTRACT: error:B4
TEST(ErrorCxx14TypeMemberAttrs, ThrowWithNestedCopyOnlyPayloadBoundary)
{
  // B4 边界：标准只要求 CopyConstructible（本库接受）；GCC 6.4/std 的
  // throw_with_nested 还静态断言 is_move_constructible，对显式删除移动构造的
  // 负载类型编译失败（比标准更严）。本库行为按标准，登记 B4 不修。
  int nested_value = -1;
  try
    {
      try
        {
          // 显式删除移动构造：抛接均经拷贝（throw 左值与 catch 引用）。
          const copy_only_payload source(41);
          throw source;
        }
      catch (const copy_only_payload &)
        {
          const copy_only_payload nested(42);
          cxx14::throw_with_nested(nested);
        }
    }
  catch (const copy_only_payload &__outer)
    {
      EXPECT_EQ(42, __outer.value);
      try
        {
          cxx14::rethrow_if_nested(__outer);
        }
      catch (const copy_only_payload &__inner)
        {
          nested_value = __inner.value;
        }
    }
  EXPECT_EQ(41, nested_value);
}

// ===========================================================================
// 9. B5：析构 noexcept(false) 负载经 throw_with_nested（契约 #15 + §1.5 B5）
// ===========================================================================
// CONTRACT: error:15
// CONTRACT: error:B5
TEST(ErrorCxx14TypeMemberAttrs, ThrowWithNestedThrowingDestructorBoundary)
{
  // B5 边界：本库 `_Nested_exception` 显式 noexcept 析构（1.1.7/1.1.8 既有语义），
  // 负载析构 noexcept(false) 时仍可编译；GCC 6.4/std 的隐式析构异常规范更松，
  // 覆盖 nested_exception 虚析构时被编译器拒绝（looser exception specification）。
  // 本库保持既有语义，登记 B5 不修。
  int nested_value = -1;
  try
    {
      try
        {
          throw throwing_dtor_payload(51);
        }
      catch (const throwing_dtor_payload &)
        {
          cxx14::throw_with_nested(throwing_dtor_payload(52));
        }
    }
  catch (const throwing_dtor_payload &__outer)
    {
      EXPECT_EQ(52, __outer.value);
      try
        {
          cxx14::rethrow_if_nested(__outer);
        }
      catch (const throwing_dtor_payload &__inner)
        {
          nested_value = __inner.value;
        }
    }
  EXPECT_EQ(51, nested_value);
}

} // namespace
