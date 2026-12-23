// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// cxx14 error 模块 1.1.9 声明与链接（2-TU ODR）C++14 测试：主翻译单元。
//
// 与 error_cxx14_link_odr_test_tu2.cpp 由 tests/CMakeLists.txt 的
// `<stem>_test_*.cpp` 自动链接成同一可执行文件（不改 CMake）。只包含公开
// 聚合头 <cxx14/error/error.hpp>、标准头与 gtest；不引用 detail/、不写
// 平台/编译器/标准宏。
//
// 两张证据面：
//  * 1.1.9 B1：默认实参约束（P0）——C++14 下 `error_condition(errc, 0)`、
//    `error_condition(errc, {})`、`error_code(user_errc, 0)` 必须与
//    GCC 6.4/std 一样不可构造；合法单参、隐式转换、默认实参保持可行。
//  * 1.1.9 B2/B3：裸指针类别序关系 + C++98 声明/链接载体跨 TU 唯一性；
//    C++14 宿主 std 作为标准可观察语义补充对拍。

#include <gtest/gtest.h>

#include <cxx14/error/error.hpp>

#include <cerrno>
#include <cstddef>
#include <exception>
#include <new>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <typeinfo>
#include <utility>

namespace cxx14_test_user_enum
{

enum class probe_errc
{
  fail = 35
};

inline cxx14::error_code
make_error_code(probe_errc __e) noexcept
{ return cxx14::error_code(static_cast<int>(__e), cxx14::generic_category()); }

} // namespace cxx14_test_user_enum

namespace cxx14
{

template <>
struct is_error_code_enum<cxx14_test_user_enum::probe_errc>
  : public true_type
{ };

} // namespace cxx14

// ---------------------------------------------------------------------------
// 辅助 TU 的声明（与 error_cxx14_link_odr_test_tu2.cpp 严格一致）。
// ---------------------------------------------------------------------------
namespace cxx14_test_error_cxx14_link
{

const cxx14::error_category *tu2_generic_category();
const cxx14::error_category *tu2_system_category();

typedef const char *(cxx14::error_category::*category_name_fn)() const;
typedef ::std::string (cxx14::error_category::*category_message_fn)(int) const;

category_name_fn tu2_category_name_fn();
category_message_fn tu2_category_message_fn();

typedef int (cxx14::error_code::*error_code_value_fn)() const;
typedef const cxx14::error_category &
  (cxx14::error_code::*error_code_category_fn)() const;

error_code_value_fn tu2_error_code_value_fn();
error_code_category_fn tu2_error_code_category_fn();

bool tu2_errc_code_trait();
bool tu2_errc_condition_trait();
bool tu2_errc_struct_condition_trait();
const bool *tu2_errc_code_trait_addr();
const bool *tu2_errc_condition_trait_addr();

cxx14::error_code tu2_default_error_code();
cxx14::error_condition tu2_default_error_condition();
cxx14::error_code tu2_make_error_code(cxx14::errc::_enum __e);
cxx14::error_condition tu2_make_error_condition(cxx14::errc::_enum __e);
cxx14::error_condition tu2_condition_from_errc(cxx14::errc::_enum __e);
cxx14::system_error tu2_system_error_from_int(int __v);

bool tu2_user_enum_trait();
cxx14::error_code tu2_user_enum_code();
cxx14::error_code tu2_user_enum_make_code();

cxx14::exception_ptr tu2_make_exception_ptr(int __v);
void tu2_rethrow_exception_ptr(cxx14::exception_ptr __p);
void tu2_swap_exception_ptr(cxx14::exception_ptr &__a,
			    cxx14::exception_ptr &__b);
bool tu2_exception_ptr_equal(const cxx14::exception_ptr &__a,
			     const cxx14::exception_ptr &__b);
bool tu2_exception_ptr_has_value(const cxx14::exception_ptr &__a);

int tu2_nested_flow();
void tu2_throw_runtime_error(const char *__what);

} // namespace cxx14_test_error_cxx14_link

// ---------------------------------------------------------------------------
// 1.1.9 B1：默认实参约束（P0 修复）与标准对拍静态矩阵。
//
// GCC 6.4 把枚举模板构造约束写在模板默认实参上，C++98 载体不得用指针默认值
// 0 放开越权二参调用；改为类类型默认实参后，C++14 的 is_constructible 必须与
// std::error_code/error_condition 观察一致。
// CONTRACT: error:B1
// ---------------------------------------------------------------------------
static_assert(!cxx14::is_error_code_enum<cxx14::errc::_enum>::value,
	      "errc 不是 error_code 枚举（B 类；同 GCC 6.4）");
static_assert(cxx14::is_error_condition_enum<cxx14::errc::_enum>::value,
	      "errc::_enum 是 error_condition 枚举");
static_assert(cxx14::is_error_condition_enum<cxx14::errc>::value,
	      "errc struct 双特化（1.1.8 B 类边界，保持）");
static_assert(!std::is_error_code_enum<std::errc>::value,
	      "std 参照：std::errc 不是 error_code 枚举");
static_assert(std::is_error_condition_enum<std::errc>::value,
	      "std 参照：std::errc 是 error_condition 枚举");

// 合法单参构造/隐式转换。
static_assert(std::is_constructible<cxx14::error_condition,
				    cxx14::errc::_enum>::value,
	      "error_condition(errc) 合法");
static_assert(std::is_constructible<std::error_condition,
				    std::errc>::value,
	      "std 参照：error_condition(errc) 合法");
static_assert(std::is_convertible<cxx14::errc::_enum,
				  cxx14::error_condition>::value,
	      "errc -> error_condition 隐式转换（非 explicit 模板构造）");
static_assert(std::is_convertible<std::errc,
				  std::error_condition>::value,
	      "std 参照：errc -> error_condition 隐式转换");
static_assert(!std::is_constructible<cxx14::error_code,
				     cxx14::errc::_enum>::value,
	      "errc 不可构造 error_code");
static_assert(!std::is_constructible<std::error_code, std::errc>::value,
	      "std 参照：errc 不可构造 error_code");
static_assert(!std::is_convertible<cxx14::errc::_enum,
				   cxx14::error_code>::value,
	      "errc 不可隐式转 error_code");
static_assert(!std::is_convertible<std::errc, std::error_code>::value,
	      "std 参照：errc 不可隐式转 error_code");

// P0 核心：越权二参 (errc, 0/nullptr/int/void*/double) 必须不可构造。
static_assert(!std::is_constructible<cxx14::error_condition,
				     cxx14::errc::_enum, int>::value,
	      "P0：error_condition(errc, 0) 必须被拒绝");
static_assert(!std::is_constructible<std::error_condition,
				     std::errc, int>::value,
	      "std 参照：error_condition(errc, 0) 被拒绝");
static_assert(!std::is_constructible<cxx14::error_condition,
				     cxx14::errc::_enum, std::nullptr_t>::value,
	      "P0：error_condition(errc, nullptr) 必须被拒绝");
static_assert(!std::is_constructible<std::error_condition,
				     std::errc, std::nullptr_t>::value,
	      "std 参照：error_condition(errc, nullptr) 被拒绝");
static_assert(!std::is_constructible<cxx14::error_condition,
				     cxx14::errc::_enum, void *>::value,
	      "P0：error_condition(errc, ptr) 必须被拒绝");
static_assert(!std::is_constructible<std::error_condition,
				     std::errc, void *>::value,
	      "std 参照：error_condition(errc, ptr) 被拒绝");
static_assert(!std::is_constructible<cxx14::error_condition,
				     cxx14::errc::_enum, double>::value,
	      "P0：error_condition(errc, 0.0) 必须被拒绝");
static_assert(!std::is_constructible<std::error_condition,
				     std::errc, double>::value,
	      "std 参照：error_condition(errc, 0.0) 被拒绝");
static_assert(!std::is_constructible<cxx14::error_condition,
				     cxx14::errc::_enum, bool>::value,
	      "P0：error_condition(errc, false) 必须被拒绝");
static_assert(!std::is_constructible<std::error_condition,
				     std::errc, bool>::value,
	      "std 参照：error_condition(errc, false) 被拒绝");
static_assert(!std::is_constructible<cxx14::error_code,
				     cxx14::errc::_enum, int>::value,
	      "error_code(errc, 0) 必须被拒绝");
static_assert(!std::is_constructible<std::error_code,
				     std::errc, int>::value,
	      "std 参照：error_code(errc, 0) 被拒绝");

// 用户枚举特化 is_error_code_enum：单参合法，越权二参同样拒绝。
static_assert(cxx14::is_error_code_enum<
		cxx14_test_user_enum::probe_errc>::value,
	      "用户枚举特化 is_error_code_enum 生效");
static_assert(std::is_constructible<cxx14::error_code,
				    cxx14_test_user_enum::probe_errc>::value,
	      "error_code(user_errc) 合法（ADL make_error_code）");
static_assert(std::is_convertible<cxx14_test_user_enum::probe_errc,
				  cxx14::error_code>::value,
	      "user_errc -> error_code 隐式转换");
static_assert(!std::is_constructible<cxx14::error_code,
				     cxx14_test_user_enum::probe_errc,
				     int>::value,
	      "P0：error_code(user_errc, 0) 必须被拒绝");
static_assert(!std::is_constructible<cxx14::error_code,
				     cxx14_test_user_enum::probe_errc,
				     std::nullptr_t>::value,
	      "P0：error_code(user_errc, nullptr) 必须被拒绝");
static_assert(!std::is_constructible<cxx14::error_code,
				     cxx14_test_user_enum::probe_errc,
				     void *>::value,
	      "P0：error_code(user_errc, ptr) 必须被拒绝");
static_assert(!std::is_constructible<cxx14::error_code,
				     cxx14_test_user_enum::probe_errc,
				     double>::value,
	      "P0：error_code(user_errc, 0.0) 必须被拒绝");

// 合法多参构造与默认实参面。
static_assert(std::is_constructible<cxx14::error_code, int,
				    cxx14::error_category>::value,
	      "error_code(int, category) 合法");
static_assert(std::is_constructible<std::error_code, int,
				    std::error_category>::value,
	      "std 参照：error_code(int, category) 合法");
static_assert(std::is_constructible<cxx14::error_condition, int,
				    cxx14::error_category>::value,
	      "error_condition(int, category) 合法");
static_assert(std::is_constructible<std::error_condition, int,
				    std::error_category>::value,
	      "std 参照：error_condition(int, category) 合法");
static_assert(std::is_default_constructible<cxx14::error_code>::value,
	      "error_code 默认构造合法");
static_assert(std::is_default_constructible<std::error_code>::value,
	      "std 参照：error_code 默认构造合法");
static_assert(std::is_default_constructible<cxx14::error_condition>::value,
	      "error_condition 默认构造合法");
static_assert(std::is_default_constructible<std::error_condition>::value,
	      "std 参照：error_condition 默认构造合法");
static_assert(std::is_nothrow_default_constructible<
		cxx14::error_code>::value ==
	      std::is_nothrow_default_constructible<std::error_code>::value,
	      "error_code 默认构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_default_constructible<
		cxx14::error_condition>::value ==
	      std::is_nothrow_default_constructible<
		std::error_condition>::value,
	      "error_condition 默认构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_copy_constructible<
		cxx14::error_code>::value ==
	      std::is_nothrow_copy_constructible<std::error_code>::value,
	      "error_code 拷贝构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_copy_constructible<
		cxx14::error_condition>::value ==
	      std::is_nothrow_copy_constructible<
		std::error_condition>::value,
	      "error_condition 拷贝构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_move_constructible<
		cxx14::error_code>::value ==
	      std::is_nothrow_move_constructible<std::error_code>::value,
	      "error_code 移动构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_move_constructible<
		cxx14::error_condition>::value ==
	      std::is_nothrow_move_constructible<
		std::error_condition>::value,
	      "error_condition 移动构造 noexcept 与 std 一致");
static_assert(noexcept(cxx14::error_code()) == noexcept(std::error_code()),
	      "error_code 默认构造 noexcept 表达式与 std 一致");
static_assert(noexcept(cxx14::error_condition()) ==
	      noexcept(std::error_condition()),
	      "error_condition 默认构造 noexcept 表达式与 std 一致");
static_assert(noexcept(cxx14::make_error_code(cxx14::errc::invalid_argument))
	      == noexcept(std::make_error_code(std::errc::invalid_argument)),
	      "make_error_code noexcept 与 std 一致");
static_assert(noexcept(cxx14::make_error_condition(
			 cxx14::errc::invalid_argument))
	      == noexcept(std::make_error_condition(
			    std::errc::invalid_argument)),
	      "make_error_condition noexcept 与 std 一致");
static_assert(noexcept(cxx14::generic_category()) ==
	      noexcept(std::generic_category()),
	      "generic_category noexcept 与 std 一致");
static_assert(noexcept(cxx14::system_category()) ==
	      noexcept(std::system_category()),
	      "system_category noexcept 与 std 一致");

// system_error 继承/构造面（error_code 与 error_condition 之间无隐式构造，
// 经 default_error_condition()/make_error_* 转换，与 GCC 6.4/std 一致）。
static_assert(std::is_base_of<std::runtime_error,
			      cxx14::system_error>::value,
	      "system_error 继承宿主 runtime_error");
static_assert(std::is_base_of<std::exception, cxx14::system_error>::value,
	      "system_error 间接继承宿主 exception");
static_assert(std::is_default_constructible<cxx14::system_error>::value,
	      "system_error 默认实参 error_code() 使默认构造合法");
/* AppleClang + libc++ 的 std::system_error 无默认构造（仅锁 GCC 6.4 基准）；
   此处只断言 cxx14::system_error 默认构造合法，不与宿主 std 对拍。 */
static_assert(std::is_convertible<cxx14::error_code,
				  cxx14::system_error>::value,
	      "error_code -> system_error 隐式转换（非 explicit 默认实参构造）");
static_assert(std::is_convertible<std::error_code,
				  std::system_error>::value,
	      "std 参照：error_code -> system_error 隐式转换");
static_assert(std::is_constructible<cxx14::system_error,
				    cxx14::error_code,
				    const ::std::string &>::value,
	      "system_error(error_code, string) 合法");
static_assert(std::is_constructible<std::system_error,
				    std::error_code,
				    const ::std::string &>::value,
	      "std 参照：system_error(error_code, string) 合法");
static_assert(std::is_constructible<cxx14::system_error, int,
				    cxx14::error_category,
				    const char *>::value,
	      "system_error(int, category, const char*) 合法");
static_assert(std::is_constructible<std::system_error, int,
				    const std::error_category &,
				    const char *>::value,
	      "std 参照：system_error(int, category, const char*) 合法");
static_assert(!std::is_constructible<cxx14::system_error,
				     cxx14::errc::_enum>::value,
	      "system_error 不接受裸 errc（须 error_code/error_condition）");
static_assert(!std::is_constructible<std::system_error, std::errc>::value,
	      "std 参照：system_error 不接受裸 errc");
static_assert(std::is_nothrow_destructible<cxx14::system_error>::value ==
	      std::is_nothrow_destructible<std::system_error>::value,
	      "system_error 析构 noexcept 与 std 一致");
static_assert(std::is_polymorphic<cxx14::system_error>::value,
	      "system_error 多态（虚析构）");

// 类别与 exception_ptr/nested_exception 公开面。
static_assert(std::is_abstract<cxx14::error_category>::value,
	      "error_category 抽象（name/message 纯虚）");
static_assert(std::is_polymorphic<cxx14::error_category>::value,
	      "error_category 多态");
static_assert(!std::is_copy_constructible<cxx14::error_category>::value,
	      "error_category 拷贝构造私有（不可拷贝）");
static_assert(!std::is_copy_assignable<cxx14::error_category>::value,
	      "error_category 拷贝赋值私有（不可赋值）");
static_assert(std::is_default_constructible<cxx14::exception_ptr>::value,
	      "exception_ptr 默认构造合法");
static_assert(std::is_nothrow_default_constructible<
		cxx14::exception_ptr>::value ==
	      std::is_nothrow_default_constructible<
		std::exception_ptr>::value,
	      "exception_ptr 默认构造 noexcept 与 std 一致");
static_assert(std::is_copy_constructible<cxx14::exception_ptr>::value,
	      "exception_ptr 可拷贝构造");
static_assert(std::is_copy_assignable<cxx14::exception_ptr>::value,
	      "exception_ptr 可拷贝赋值");
static_assert(std::is_nothrow_copy_constructible<
		cxx14::exception_ptr>::value ==
	      std::is_nothrow_copy_constructible<
		std::exception_ptr>::value,
	      "exception_ptr 拷贝构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_move_constructible<
		cxx14::exception_ptr>::value ==
	      std::is_nothrow_move_constructible<
		std::exception_ptr>::value,
	      "exception_ptr 移动构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_destructible<cxx14::exception_ptr>::value ==
	      std::is_nothrow_destructible<std::exception_ptr>::value,
	      "exception_ptr 析构 noexcept 与 std 一致");
static_assert(std::is_constructible<cxx14::exception_ptr,
				    std::nullptr_t>::value,
	      "exception_ptr(nullptr) 合法");
static_assert(std::is_constructible<std::exception_ptr,
				    std::nullptr_t>::value,
	      "std 参照：exception_ptr(nullptr) 合法");
static_assert(!std::is_constructible<cxx14::exception_ptr, int>::value,
	      "exception_ptr 不接受任意 int（仅 nullptr/空指针常量）");
static_assert(!std::is_constructible<std::exception_ptr, int>::value,
	      "std 参照：exception_ptr 不接受任意 int");
static_assert(std::is_polymorphic<cxx14::nested_exception>::value,
	      "nested_exception 多态（虚析构）");
static_assert(std::is_nothrow_default_constructible<
		cxx14::nested_exception>::value ==
	      std::is_nothrow_default_constructible<
		std::nested_exception>::value,
	      "nested_exception 默认构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_copy_constructible<
		cxx14::nested_exception>::value ==
	      std::is_nothrow_copy_constructible<
		std::nested_exception>::value,
	      "nested_exception 拷贝构造 noexcept 与 std 一致");
static_assert(std::is_nothrow_destructible<cxx14::nested_exception>::value ==
	      std::is_nothrow_destructible<std::nested_exception>::value,
	      "nested_exception 析构 noexcept 与 std 一致");
static_assert(std::is_same<cxx14::exception, std::exception>::value,
	      "using ::std::exception 同一实体");
static_assert(std::is_same<cxx14::runtime_error, std::runtime_error>::value,
	      "using ::std::runtime_error 同一实体");
static_assert(std::is_same<cxx14::type_info, std::type_info>::value,
	      "using ::std::type_info 同一实体");

namespace
{

::std::string
as_string(const char *__p)
{ return __p != 0 ? ::std::string(__p) : ::std::string("<null>"); }

} // namespace

// 1.1.9 B3：C++98 载体在 C++14 下仍保持跨 TU 唯一实体：类别单例、inline
// 函数/成员函数指针、integral_constant 静态成员地址、用户枚举 trait 特化。
// CONTRACT: error:B3
TEST(ErrorCxx14LinkOdr, InlineFunctionsAndSingletonsAreOneEntityAcrossTUs)
{
  using namespace cxx14_test_error_cxx14_link;

  EXPECT_EQ(&cxx14::generic_category(), tu2_generic_category());
  EXPECT_EQ(&cxx14::system_category(), tu2_system_category());
  EXPECT_NE(&cxx14::generic_category(), &cxx14::system_category());

  EXPECT_TRUE(tu2_category_name_fn() == &cxx14::error_category::name);
  EXPECT_TRUE(tu2_category_message_fn() == &cxx14::error_category::message);
  EXPECT_TRUE(tu2_error_code_value_fn() == &cxx14::error_code::value);
  EXPECT_TRUE(tu2_error_code_category_fn() == &cxx14::error_code::category);

  EXPECT_FALSE(tu2_errc_code_trait());
  EXPECT_TRUE(tu2_errc_condition_trait());
  EXPECT_TRUE(tu2_errc_struct_condition_trait());
  EXPECT_FALSE(cxx14::is_error_code_enum<cxx14::errc>::value);
  EXPECT_FALSE(cxx14::is_error_code_enum<cxx14::errc::_enum>::value);
  EXPECT_TRUE(cxx14::is_error_condition_enum<cxx14::errc>::value);
  EXPECT_TRUE(cxx14::is_error_condition_enum<cxx14::errc::_enum>::value);

  EXPECT_EQ(&cxx14::is_error_code_enum<cxx14::errc::_enum>::value,
	    tu2_errc_code_trait_addr());
  EXPECT_EQ(&cxx14::is_error_condition_enum<cxx14::errc::_enum>::value,
	    tu2_errc_condition_trait_addr());
  EXPECT_EQ(&cxx14::is_error_condition_enum<cxx14::errc>::value,
	    tu2_errc_condition_trait_addr());

  EXPECT_TRUE(tu2_user_enum_trait());
  EXPECT_TRUE(cxx14::is_error_code_enum<
		cxx14_test_user_enum::probe_errc>::value);
  EXPECT_EQ(35, tu2_user_enum_code().value());
  EXPECT_EQ(35, tu2_user_enum_make_code().value());
  EXPECT_EQ(&cxx14::generic_category(),
	    &tu2_user_enum_code().category());
  EXPECT_TRUE(tu2_user_enum_code() == tu2_user_enum_make_code());
}

// 1.1.9 B2：operator< 为裸指针类别序（同类别 value 序、跨类别 &category
// 指针序）；与 std::error_code/error_condition 的 <、message、ostream、
// system_error::what 对拍（标准可观察语义补充；实现定义项锁 GCC 6.4/宿主
// libstdc++）。
// CONTRACT: error:B2
TEST(ErrorCxx14LinkOdr, DefaultArgumentsAndMakeHelpersFollowGcc64)
{
  using namespace cxx14_test_error_cxx14_link;

  const cxx14::error_code def_code = tu2_default_error_code();
  EXPECT_EQ(0, def_code.value());
  EXPECT_EQ(&cxx14::system_category(), &def_code.category());
  EXPECT_EQ(std::error_code().value(), def_code.value());
  EXPECT_EQ(::std::string(std::error_code().category().name()),
	    ::std::string(def_code.category().name()));

  const cxx14::error_condition def_cond = tu2_default_error_condition();
  EXPECT_EQ(0, def_cond.value());
  EXPECT_EQ(&cxx14::generic_category(), &def_cond.category());
  EXPECT_EQ(std::error_condition().value(), def_cond.value());
  EXPECT_EQ(::std::string(std::error_condition().category().name()),
	    ::std::string(def_cond.category().name()));

  EXPECT_EQ(&cxx14::system_category(), &cxx14::error_code().category());
  EXPECT_EQ(&cxx14::generic_category(), &cxx14::error_condition().category());

  // errc 值/make 辅助与 std 对拍。
  EXPECT_EQ(static_cast<int>(std::errc::invalid_argument),
	    static_cast<int>(cxx14::errc::invalid_argument));
  const cxx14::error_code code_a = tu2_make_error_code(cxx14::errc::invalid_argument);
  const std::error_code std_code_a = std::make_error_code(std::errc::invalid_argument);
  EXPECT_EQ(std_code_a.value(), code_a.value());
  EXPECT_EQ(::std::string(std_code_a.category().name()),
	    ::std::string(code_a.category().name()));
  EXPECT_EQ(&cxx14::generic_category(), &code_a.category());
  EXPECT_TRUE(code_a == cxx14::error_code(code_a.value(),
					  cxx14::generic_category()));

  const cxx14::error_condition cond_a =
    tu2_make_error_condition(cxx14::errc::invalid_argument);
  const std::error_condition std_cond_a =
    std::make_error_condition(std::errc::invalid_argument);
  EXPECT_EQ(std_cond_a.value(), cond_a.value());
  EXPECT_EQ(::std::string(std_cond_a.category().name()),
	    ::std::string(cond_a.category().name()));
  EXPECT_EQ(&cxx14::generic_category(), &cond_a.category());

  const cxx14::error_condition cond_b =
    tu2_condition_from_errc(cxx14::errc::invalid_argument);
  EXPECT_TRUE(cond_a == cond_b);
  EXPECT_EQ(&cond_a.category(), &cond_b.category());

  // message() 文本：cxx14 走 ::std::strerror（GCC 6.4/glibc 与 MSVC CRT 均为
  // "Invalid argument"）；MSVC 宿主 std::error_category 自带表为小写
  // "invalid argument"，故不对拍宿主文本，固定 GCC 6.4 口径。
  EXPECT_EQ(::std::string("Invalid argument"),
	    cxx14::error_code(EINVAL, cxx14::generic_category()).message());
  EXPECT_EQ(::std::string("Invalid argument"),
	    cxx14::error_condition(EINVAL, cxx14::generic_category()).message());

  // system_error 默认实参/默认 what 与 std 对拍。
  const cxx14::system_error se_default;
  EXPECT_EQ(0, se_default.code().value());
  EXPECT_EQ(&cxx14::system_category(), &se_default.code().category());
  /* 宿主 libc++ 的 std::system_error 无默认构造（AppleClang 实机）；默认构造
     语义仅锁 GCC 6.4 基准：error_code() → 0 / system_category / what() 为
     error_code().message()（GCC 6.4 system_error:339-340 以 __ec.message()
     构造 runtime_error；不依赖宿主 std::system_error 或字面 strerror 文本）。 */
  EXPECT_EQ(se_default.code().message(), ::std::string(se_default.what()));

  const cxx14::system_error se_int = tu2_system_error_from_int(22);
  EXPECT_EQ(22, se_int.code().value());
  EXPECT_EQ(&cxx14::generic_category(), &se_int.code().category());
  EXPECT_EQ(::std::string("Invalid argument"),
	    ::std::string(se_int.what()));

  const cxx14::error_code ec22(22, cxx14::generic_category());
  const cxx14::system_error se_what(ec22, "ctx");
  EXPECT_EQ(22, se_what.code().value());
  EXPECT_EQ(&cxx14::generic_category(), &se_what.code().category());
  EXPECT_EQ(::std::string("ctx: Invalid argument"),
	    ::std::string(se_what.what()));
  EXPECT_EQ(::std::string("ctx: ") + ec22.message(),
	    ::std::string(se_what.what()));

  // operator<：同类别按 value；跨类别按 &category 指针序——与 std 同关系。
  const cxx14::error_category &a = cxx14::generic_category();
  const cxx14::error_category &b = cxx14::system_category();
  const cxx14::error_code lo(1, a);
  const cxx14::error_code hi(2, a);
  EXPECT_TRUE(lo < hi);
  EXPECT_FALSE(hi < lo);
  EXPECT_FALSE(lo < lo);
  EXPECT_TRUE(std::error_code(1, std::generic_category())
	      < std::error_code(2, std::generic_category()));
  EXPECT_EQ(&a < &b, cxx14::error_code(9, a) < cxx14::error_code(1, b));
  EXPECT_EQ(&b < &a, cxx14::error_code(9, b) < cxx14::error_code(1, a));
  EXPECT_EQ(&std::generic_category() < &std::system_category(),
	    std::error_code(9, std::generic_category())
	      < std::error_code(1, std::system_category()));
  EXPECT_TRUE(lo == cxx14::error_code(1, a));
  EXPECT_TRUE(lo != hi);
  EXPECT_FALSE(lo == hi);

  const cxx14::error_condition clo(1, a);
  const cxx14::error_condition chi(2, a);
  EXPECT_TRUE(clo < chi);
  EXPECT_FALSE(chi < clo);
  EXPECT_EQ(&a < &b,
	    cxx14::error_condition(9, a) < cxx14::error_condition(1, b));
  EXPECT_TRUE(std::error_condition(1, std::generic_category())
	      < std::error_condition(2, std::generic_category()));
  EXPECT_TRUE(clo == cxx14::error_condition(1, a));
  EXPECT_TRUE(clo != chi);

  // operator<< 文本对拍（name:value）。
  ::std::ostringstream ours_code;
  ::std::ostringstream std_code;
  ours_code << cxx14::error_code(22, cxx14::generic_category());
  std_code << std::error_code(22, std::generic_category());
  EXPECT_EQ(std_code.str(), ours_code.str());


  // 用户枚举特化：单参模板构造取 ADL make_error_code，值 35、generic 类别。
  const cxx14::error_code user_code = tu2_user_enum_code();
  EXPECT_EQ(35, user_code.value());
  EXPECT_EQ(&cxx14::generic_category(), &user_code.category());
  EXPECT_TRUE(user_code == tu2_user_enum_make_code());
  EXPECT_EQ(cxx14::error_code(35, cxx14::generic_category()), user_code);
}

// 1.1.9 B3/B1：exception_ptr 跨 TU 生命周期/比较/swap/重抛；C++14 nullptr
// 比较与 static_cast<bool>；与 std::exception_ptr 的可观察行为对拍。
// CONTRACT: error:B3
TEST(ErrorCxx14LinkOdr, ExceptionPtrLinkAndComparisonsAcrossTUs)
{
  using namespace cxx14_test_error_cxx14_link;

  const cxx14::exception_ptr empty;
  EXPECT_TRUE(!empty);
  EXPECT_FALSE(tu2_exception_ptr_has_value(empty));
  EXPECT_TRUE(empty == cxx14::exception_ptr());
  EXPECT_TRUE(empty == 0);
  EXPECT_TRUE(0 == empty);
  EXPECT_TRUE(empty == nullptr);
  EXPECT_TRUE(nullptr == empty);
  EXPECT_FALSE(empty != nullptr);
  EXPECT_FALSE(static_cast<bool>(empty));

  const std::exception_ptr std_empty;
  EXPECT_FALSE(static_cast<bool>(std_empty));
  EXPECT_TRUE(std_empty == nullptr);
  const std::exception_ptr std_p =
    std::make_exception_ptr(std::runtime_error("std-ptr"));
  EXPECT_TRUE(static_cast<bool>(std_p));
  EXPECT_TRUE(std_p != nullptr);

  cxx14::exception_ptr p = tu2_make_exception_ptr(22);
  EXPECT_TRUE(static_cast<bool>(p));
  EXPECT_FALSE(!p);
  EXPECT_TRUE(tu2_exception_ptr_has_value(p));
  EXPECT_TRUE(tu2_exception_ptr_equal(p, p));
  EXPECT_FALSE(tu2_exception_ptr_equal(p, empty));
  EXPECT_FALSE(p == cxx14::exception_ptr());
  EXPECT_TRUE(p != cxx14::exception_ptr());
  EXPECT_TRUE(p != 0);
  EXPECT_TRUE(0 != p);
  EXPECT_FALSE(p == 0);
  EXPECT_TRUE(p != nullptr);
  EXPECT_FALSE(p == nullptr);

  const cxx14::exception_ptr copy(p);
  EXPECT_TRUE(p == copy);
  EXPECT_TRUE(tu2_exception_ptr_equal(p, copy));

  try
    {
      tu2_rethrow_exception_ptr(p);
      FAIL() << "expected cxx14::system_error";
    }
  catch (const cxx14::system_error &__e)
    { EXPECT_EQ(22, __e.code().value()); }
  catch (...)
    { FAIL() << "wrong exception type from tu2 rethrow"; }

  bool caught_copy = false;
  try
    {
      cxx14::rethrow_exception(copy);
    }
  catch (const ::std::runtime_error &__e)
    {
      caught_copy = true;
      EXPECT_TRUE(::std::string(__e.what()).find("tu2-ptr")
		  != ::std::string::npos);
    }
  catch (...)
    { ADD_FAILURE() << "expected std::runtime_error"; }
  EXPECT_TRUE(caught_copy);

  cxx14::exception_ptr q = cxx14::make_exception_ptr(
    cxx14::system_error(33, cxx14::generic_category(), "q"));
  tu2_swap_exception_ptr(p, q);
  bool caught_33 = false;
  try
    {
      cxx14::rethrow_exception(p);
    }
  catch (const cxx14::system_error &__e)
    { caught_33 = true; EXPECT_EQ(33, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected 33 after swap"; }
  EXPECT_TRUE(caught_33);
  bool caught_22 = false;
  try
    {
      cxx14::rethrow_exception(q);
    }
  catch (const cxx14::system_error &__e)
    { caught_22 = true; EXPECT_EQ(22, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected 22 after swap"; }
  EXPECT_TRUE(caught_22);

  cxx14::exception_ptr r = cxx14::make_exception_ptr(
    cxx14::system_error(44, cxx14::generic_category(), "r"));
  r.swap(q);
  bool caught_44 = false;
  try
    {
      cxx14::rethrow_exception(q);
    }
  catch (const cxx14::system_error &__e)
    { caught_44 = true; EXPECT_EQ(44, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected 44 after member swap"; }
  EXPECT_TRUE(caught_44);

  // current_exception() 在 catch 内捕获；跨 TU 比较/重抛身份保持。
  try
    {
      throw cxx14::system_error(55, cxx14::generic_category(), "cur");
    }
  catch (...)
    {
      cxx14::exception_ptr cur = cxx14::current_exception();
      EXPECT_TRUE(tu2_exception_ptr_has_value(cur));
      EXPECT_FALSE(cur == p);
      EXPECT_TRUE(tu2_exception_ptr_equal(cur, cur));
      bool caught_55 = false;
      try
	{
	  cxx14::rethrow_exception(cur);
	}
      catch (const cxx14::system_error &__e)
	{ caught_55 = true; EXPECT_EQ(55, __e.code().value()); }
      catch (...)
	{ ADD_FAILURE() << "expected 55"; }
      EXPECT_TRUE(caught_55);
    }

  cxx14::exception_ptr assigned;
  assigned = q;
  EXPECT_TRUE(assigned == q);
  assigned = empty;
  EXPECT_TRUE(!assigned);
  cxx14::exception_ptr from_null = nullptr;
  EXPECT_TRUE(!from_null);
  EXPECT_TRUE(from_null == nullptr);
}

// 1.1.9 B3：嵌套异常跨 TU 重抛；在 catch 内 throw_with_nested 捕获当前
// 处理中的异常（7）；外层 9 经 rethrow_if_nested 重抛内层。与 std 同流程
// 对拍；普通多态异常上 rethrow_if_nested 为 no-op。
// CONTRACT: error:B3
TEST(ErrorCxx14LinkOdr, NestedExceptionRethrowAcrossTUs)
{
  using namespace cxx14_test_error_cxx14_link;

  EXPECT_EQ(97, tu2_nested_flow());

  // std::throw_with_nested/std::rethrow_if_nested 同流程返回 97（行为对拍）。
  int std_flow = -2;
  try
    {
      try
	{
	  throw std::system_error(7, std::generic_category(), "inner");
	}
      catch (...)
	{
	  std::throw_with_nested(
	    std::system_error(9, std::generic_category(), "outer"));
	}
    }
  catch (const std::system_error &__outer)
    {
      try
	{
	  std::rethrow_if_nested(__outer);
	  std_flow = -1;
	}
      catch (const std::system_error &__inner)
	{
	  std_flow = static_cast<int>(__outer.code().value() * 10
				      + __inner.code().value());
	}
    }
  EXPECT_EQ(std_flow, tu2_nested_flow());
  EXPECT_EQ(97, std_flow);

  cxx14::exception_ptr nested;
  try
    {
      try
	{
	  throw cxx14::system_error(5, cxx14::generic_category(), "in");
	}
      catch (...)
	{
	  cxx14::throw_with_nested(
	    cxx14::system_error(6, cxx14::generic_category(), "out"));
	}
    }
  catch (const cxx14::nested_exception &__ne)
    { nested = __ne.nested_ptr(); }
  EXPECT_TRUE(static_cast<bool>(nested));
  bool caught_inner = false;
  try
    {
      cxx14::rethrow_exception(nested);
    }
  catch (const cxx14::system_error &__e)
    { caught_inner = true; EXPECT_EQ(5, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected inner 5"; }
  EXPECT_TRUE(caught_inner);

  // nested_exception() 默认构造在 catch 内捕获当前正处理的异常。
  cxx14::exception_ptr cur;
  try
    {
      throw cxx14::system_error(8, cxx14::generic_category(), "cur");
    }
  catch (...)
    {
      cxx14::nested_exception __ne2;
      cur = __ne2.nested_ptr();
    }
  EXPECT_TRUE(static_cast<bool>(cur));
  bool caught_current = false;
  try
    {
      cxx14::rethrow_exception(cur);
    }
  catch (const cxx14::system_error &__e)
    { caught_current = true; EXPECT_EQ(8, __e.code().value()); }
  catch (...)
    { ADD_FAILURE() << "expected current 8"; }
  EXPECT_TRUE(caught_current);

  // 普通（非嵌套）多态异常上 rethrow_if_nested 是空操作：不抛、不终止。
  try
    {
      throw cxx14::system_error(12, cxx14::generic_category(), "plain");
    }
  catch (const cxx14::system_error &__plain)
    { cxx14::rethrow_if_nested(__plain); }

  std::exception_ptr std_nested;
  try
    {
      try
	{
	  throw std::runtime_error("std-in");
	}
      catch (...)
	{
	  std::throw_with_nested(std::runtime_error("std-out"));
	}
    }
  catch (const std::nested_exception &__ne)
    { std_nested = __ne.nested_ptr(); }
  EXPECT_TRUE(static_cast<bool>(std_nested));
}

// 1.1.9 B3：using 别名与宿主同实体（类型/函数/对象地址）、异常层级跨 TU；
// 与 std 的 nothrow 观察对拍。
// CONTRACT: error:B3
TEST(ErrorCxx14LinkOdr, UsingAliasesShareStdEntitiesAndHierarchy)
{
  using namespace cxx14_test_error_cxx14_link;

  EXPECT_TRUE(&cxx14::terminate == &::std::terminate);
  EXPECT_TRUE(&cxx14::set_terminate == &::std::set_terminate);
  EXPECT_TRUE(&cxx14::set_new_handler == &::std::set_new_handler);
  EXPECT_EQ(&cxx14::nothrow, &::std::nothrow);

  try
    {
      tu2_throw_runtime_error("tu2 boom");
      FAIL() << "expected std::runtime_error";
    }
  catch (const ::std::runtime_error &__e)
    { EXPECT_EQ(::std::string("tu2 boom"), as_string(__e.what())); }

  try
    {
      tu2_throw_runtime_error("tu2 boom 2");
      FAIL() << "expected std::exception";
    }
  catch (const ::std::exception &__e)
    { EXPECT_EQ(::std::string("tu2 boom 2"), as_string(__e.what())); }

  // system_error 经宿主 runtime_error/exception 继承面被标准基类捕获。
  try
    {
      throw cxx14::system_error(2, cxx14::generic_category(), "sys");
    }
  catch (const ::std::runtime_error &__e)
    { EXPECT_EQ(0u, ::std::string(__e.what()).find("sys")); }
  try
    {
      throw cxx14::system_error(3, cxx14::generic_category(), "sys2");
    }
  catch (const ::std::exception &__e)
    { EXPECT_EQ(0u, ::std::string(__e.what()).find("sys2")); }

  // bad_exception/bad_alloc 等由宿主异常基类接住（类型同一）。
  try
    {
      throw cxx14::bad_alloc();
    }
  catch (const ::std::exception &__e)
    { EXPECT_FALSE(::std::string(__e.what()).empty()); }

  try
    {
      throw cxx14::out_of_range("oor");
    }
  catch (const ::std::logic_error &__e)
    { EXPECT_EQ(::std::string("oor"), as_string(__e.what())); }

  try
    {
      const cxx14::type_info &__ti = typeid(cxx14::runtime_error);
      const std::type_info &__std_ti = typeid(std::runtime_error);
      EXPECT_TRUE(::std::string(__ti.name()) == ::std::string(__std_ti.name()));
      EXPECT_TRUE(__ti == __std_ti);
    }
  catch (...)
    { FAIL() << "type_info alias cross-TU comparison threw"; }
}
