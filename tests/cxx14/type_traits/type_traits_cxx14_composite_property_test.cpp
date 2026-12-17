// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// type_traits · C++14 标准模式测试（标准版本分支）：判定类 trait 与 std 精确对拍。
//
// 对拍口径：同一组类型实参下 cxx14::<trait><Args>::value == std::<trait><Args>::value。
// 只覆盖**在 C++14 标准模式下当前已精确**的判定；标准版本分支改造（A1：T&& 形态、
// A2：char16_t/char32_t、A3：nothrow destructible、A4：move 族）合并后由本目录
// 追加全量对拍用例，清单见 tests/cxx14/README.md「待补对拍」。
//
// 编译标准：-std=c++14（由 tests/CMakeLists.txt 源文件级 COMPILE_FLAGS 覆盖构建
// 矩阵的全局 -std=c++98）；旧编译器不注册本目录，见 README。

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#include <type_traits>

// 判定对拍宏：值不一致即编译失败。
#define CXX14_STD14_CHECK_VALUE(TRAIT, ...)                              \
  static_assert(                                                         \
      ::cxx14::TRAIT<__VA_ARGS__>::value                                 \
          == ::std::TRAIT<__VA_ARGS__>::value,                           \
      #TRAIT " 与 std 在 C++14 标准模式下不一致")

/* 能力分档断言：CAP=0 时不与 std 对拍（该档按契约登记为近似/假阳性优先，
   例如无内建/无表达式 SFINAE 的旧 clang 上 is_constructible 族；单点仍由
   std14 精确档在 CAP=1 时强对拍）。 */
#define CXX14_STD14_CHECK_VALUE_IF(CAP, TRAIT, ...)                      \
  static_assert(                                                         \
      !(CAP)                                                             \
          || (::cxx14::TRAIT<__VA_ARGS__>::value                         \
              == ::std::TRAIT<__VA_ARGS__>::value),                      \
      #TRAIT " 在本档登记的精确路径下与 std 不一致")

namespace
{

struct std14_base
{
};

struct std14_derived : std14_base
{
};

struct std14_empty
{
};

struct std14_poly
{
  virtual ~std14_poly() {}
};

class std14_abstract
{
public:
  virtual void run() = 0;

protected:
  ~std14_abstract() {}
};

enum std14_color
{
  std14_red
};

union std14_union
{
  int i;
  float f;
};

struct std14_convertible_to_int
{
  std14_convertible_to_int(int) {}
};

struct std14_no_copy
{
  std14_no_copy() {}

private:
  std14_no_copy(const std14_no_copy&);
};

// ── is_same / is_void / is_pointer / is_array（契约 A1 之外的当前精确项） ──
CXX14_STD14_CHECK_VALUE(is_same, int, int);
CXX14_STD14_CHECK_VALUE(is_same, int, long);
CXX14_STD14_CHECK_VALUE(is_same, std14_base, std14_derived);
CXX14_STD14_CHECK_VALUE(is_void, void);
CXX14_STD14_CHECK_VALUE(is_void, int);
CXX14_STD14_CHECK_VALUE(is_void, void*);
CXX14_STD14_CHECK_VALUE(is_pointer, int*);
CXX14_STD14_CHECK_VALUE(is_pointer, int);
CXX14_STD14_CHECK_VALUE(is_pointer, const int* const);
CXX14_STD14_CHECK_VALUE(is_array, int[3]);
CXX14_STD14_CHECK_VALUE(is_array, int[]);
CXX14_STD14_CHECK_VALUE(is_array, int*);

// ── 基本类别（算术/基础/标量/对象/复合） ──
CXX14_STD14_CHECK_VALUE(is_arithmetic, int);
CXX14_STD14_CHECK_VALUE(is_arithmetic, double);
CXX14_STD14_CHECK_VALUE(is_arithmetic, void*);
CXX14_STD14_CHECK_VALUE(is_integral, int);
CXX14_STD14_CHECK_VALUE(is_integral, unsigned long);
CXX14_STD14_CHECK_VALUE(is_integral, float);
CXX14_STD14_CHECK_VALUE(is_floating_point, float);
CXX14_STD14_CHECK_VALUE(is_floating_point, int);
CXX14_STD14_CHECK_VALUE(is_fundamental, int);
CXX14_STD14_CHECK_VALUE(is_fundamental, void);
CXX14_STD14_CHECK_VALUE(is_fundamental, std14_base);
CXX14_STD14_CHECK_VALUE(is_scalar, int);
CXX14_STD14_CHECK_VALUE(is_scalar, int*);
CXX14_STD14_CHECK_VALUE(is_scalar, std14_base);
CXX14_STD14_CHECK_VALUE(is_object, int);
CXX14_STD14_CHECK_VALUE(is_object, void);
CXX14_STD14_CHECK_VALUE(is_object, int());
CXX14_STD14_CHECK_VALUE(is_compound, int);
CXX14_STD14_CHECK_VALUE(is_compound, std14_base);

// ── cv 与引用类别（不含右值引用实参：A1 待补） ──
CXX14_STD14_CHECK_VALUE(is_const, const int);
CXX14_STD14_CHECK_VALUE(is_const, int);
CXX14_STD14_CHECK_VALUE(is_volatile, volatile int);
CXX14_STD14_CHECK_VALUE(is_reference, int&);
CXX14_STD14_CHECK_VALUE(is_reference, int);
CXX14_STD14_CHECK_VALUE(is_lvalue_reference, int&);
CXX14_STD14_CHECK_VALUE(is_lvalue_reference, int);
CXX14_STD14_CHECK_VALUE(is_rvalue_reference, int);
CXX14_STD14_CHECK_VALUE(is_rvalue_reference, int&);

// ── 函数/成员指针 ──
CXX14_STD14_CHECK_VALUE(is_function, int());
CXX14_STD14_CHECK_VALUE(is_function, int);
CXX14_STD14_CHECK_VALUE(is_member_pointer, int std14_base::*);
CXX14_STD14_CHECK_VALUE(is_member_pointer, int (std14_base::*)());
CXX14_STD14_CHECK_VALUE(is_member_pointer, int*);
CXX14_STD14_CHECK_VALUE(is_member_object_pointer, int std14_base::*);
CXX14_STD14_CHECK_VALUE(is_member_object_pointer, int (std14_base::*)());
CXX14_STD14_CHECK_VALUE(is_member_function_pointer, int (std14_base::*)());
CXX14_STD14_CHECK_VALUE(is_member_function_pointer, int std14_base::*);

// ── 类/联合/枚举/多态/空类 ──
CXX14_STD14_CHECK_VALUE(is_class, std14_base);
CXX14_STD14_CHECK_VALUE(is_class, int);
CXX14_STD14_CHECK_VALUE(is_union, std14_union);
CXX14_STD14_CHECK_VALUE(is_union, std14_base);
CXX14_STD14_CHECK_VALUE(is_enum, std14_color);
CXX14_STD14_CHECK_VALUE(is_enum, int);
CXX14_STD14_CHECK_VALUE(is_abstract, std14_abstract);
CXX14_STD14_CHECK_VALUE(is_abstract, std14_base);
CXX14_STD14_CHECK_VALUE(is_polymorphic, std14_poly);
CXX14_STD14_CHECK_VALUE(is_polymorphic, std14_base);
CXX14_STD14_CHECK_VALUE(is_empty, std14_empty);
CXX14_STD14_CHECK_VALUE(is_empty, std14_base);

// ── 继承/转换/构造/析构 ──
CXX14_STD14_CHECK_VALUE(is_base_of, std14_base, std14_derived);
CXX14_STD14_CHECK_VALUE(is_base_of, std14_derived, std14_base);
CXX14_STD14_CHECK_VALUE(is_base_of, std14_base, std14_base);
CXX14_STD14_CHECK_VALUE(is_convertible, std14_derived*, std14_base*);
CXX14_STD14_CHECK_VALUE(is_convertible, std14_base*, std14_derived*);
CXX14_STD14_CHECK_VALUE(is_convertible, int, double);
CXX14_STD14_CHECK_VALUE(is_default_constructible, std14_empty);
CXX14_STD14_CHECK_VALUE(is_copy_constructible, std14_empty);
// 不可拷贝类型：旧 clang（无内建/无表达式 SFINAE）上 is_copy_constructible
// 与契约 §7 #3/#10 一致为“假阳性优先”，故按 A4 能力档分档；现代档强对拍。
CXX14_STD14_CHECK_VALUE_IF(CXX14_TEST_TT_A4_MOVE_EXACT, is_copy_constructible,
                           std14_no_copy);
CXX14_STD14_CHECK_VALUE(is_destructible, std14_empty);
CXX14_STD14_CHECK_VALUE(is_destructible, int);
CXX14_STD14_CHECK_VALUE(is_constructible, std14_convertible_to_int, int);

} // namespace

TEST(TypeTraitsCxx14Property, SameVoidPointerArrayMatchStd)
{
  EXPECT_TRUE((cxx14::is_same<int, int>::value));
  EXPECT_FALSE((cxx14::is_same<int, long>::value));
  EXPECT_TRUE(cxx14::is_void<void>::value);
  EXPECT_FALSE(cxx14::is_void<void*>::value);
  EXPECT_TRUE(cxx14::is_pointer<int*>::value);
  EXPECT_FALSE(cxx14::is_pointer<int>::value);
  EXPECT_TRUE(cxx14::is_array<int[3]>::value);
  EXPECT_FALSE(cxx14::is_array<int*>::value);
}

TEST(TypeTraitsCxx14Property, CategoryTraitsMatchStd)
{
  EXPECT_TRUE(cxx14::is_arithmetic<int>::value);
  EXPECT_FALSE(cxx14::is_arithmetic<void*>::value);
  EXPECT_TRUE(cxx14::is_integral<unsigned long>::value);
  EXPECT_FALSE(cxx14::is_integral<float>::value);
  EXPECT_TRUE(cxx14::is_floating_point<double>::value);
  EXPECT_TRUE(cxx14::is_fundamental<void>::value);
  EXPECT_TRUE(cxx14::is_scalar<int*>::value);
  EXPECT_FALSE(cxx14::is_scalar<std14_base>::value);
  EXPECT_FALSE(cxx14::is_object<void>::value);
  EXPECT_TRUE(cxx14::is_compound<std14_base>::value);
}

TEST(TypeTraitsCxx14Property, ClassRelationTraitsMatchStd)
{
  EXPECT_TRUE((cxx14::is_base_of<std14_base, std14_derived>::value));
  EXPECT_FALSE((cxx14::is_base_of<std14_derived, std14_base>::value));
  EXPECT_TRUE((cxx14::is_convertible<std14_derived*, std14_base*>::value));
  EXPECT_FALSE((cxx14::is_convertible<std14_base*, std14_derived*>::value));
  EXPECT_TRUE((cxx14::is_class<std14_base>::value));
  EXPECT_TRUE((cxx14::is_union<std14_union>::value));
  EXPECT_TRUE((cxx14::is_enum<std14_color>::value));
  EXPECT_TRUE((cxx14::is_abstract<std14_abstract>::value));
  EXPECT_TRUE((cxx14::is_polymorphic<std14_poly>::value));
  EXPECT_TRUE((cxx14::is_empty<std14_empty>::value));
}
