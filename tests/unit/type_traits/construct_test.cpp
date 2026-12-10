// type_traits 单元测试 · 构造族（[meta.unary.prop] B01–B12）
//
// 契约行：B01 is_constructible、B02 is_trivially_constructible、
// B03 is_nothrow_constructible、B04 is_default_constructible、
// B05 is_trivially_default_constructible、B06 is_nothrow_default_constructible、
// B07 is_copy_constructible、B08 is_trivially_copy_constructible、
// B09 is_nothrow_copy_constructible、B10 is_move_constructible、
// B11 is_trivially_move_constructible、B12 is_nothrow_move_constructible。
//
// B 类边界（契约 §2.2）：无内建老编译器对「多实参类构造」保守假阴性、
// 私有/删除形态假阳性；测试只断言跨编译器稳定的值，并用「同一实现族的
// 两个接口必须一致」的关系覆盖近似档（不硬编码内建可达性）。
// C++98 单一语义：move_constructible 与 copy_constructible 同值（B10/B12）。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

// CONTRACT: type_traits:B01
TEST(TypeTraitsConstruct, IsConstructible)
{
  ttfix::static_check<cxx14::is_constructible<int>::value>();
  ttfix::static_check<cxx14::is_constructible<int, int>::value>();
  ttfix::static_check<cxx14::is_constructible<int, double>::value>();
  ttfix::static_check<cxx14::is_constructible<ttfix::Empty>::value>();
  ttfix::static_check<cxx14::is_constructible<ttfix::WithIntCtor, int>::value>();
  ttfix::static_check<cxx14::is_constructible<ttfix::ExplicitIntCtor, int>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, void*>::value>();
  ttfix::static_check<!cxx14::is_constructible<ttfix::NoDefaultCtor>::value>();
  // 2~8 元定长特化：整型没有多实参构造（保守方向：假）。
  ttfix::static_check<!cxx14::is_constructible<int, int, int>::value>();
  ttfix::static_check<!cxx14::is_constructible<int, int, int, int>::value>();
  ttfix::static_check<
      !cxx14::is_constructible<int, int, int, int, int>::value>();
  ttfix::static_check<
      !cxx14::is_constructible<int, int, int, int, int, int>::value>();
  ttfix::static_check<
      !cxx14::is_constructible<int, int, int, int, int, int, int>::value>();
  ttfix::static_check<
      !cxx14::is_constructible<int, int, int, int, int, int, int, int>::value>();
  ttfix::static_check<
      !cxx14::is_constructible<ttfix::WithIntCtor, int, int>::value>();

  EXPECT_TRUE(cxx14::is_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
  EXPECT_TRUE((cxx14::is_constructible<int, double>::value));
  EXPECT_TRUE((cxx14::is_constructible<ttfix::WithIntCtor, int>::value));
  EXPECT_FALSE((cxx14::is_constructible<int, void*>::value));
  EXPECT_FALSE(cxx14::is_constructible<ttfix::NoDefaultCtor>::value);
  EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
}

// CONTRACT: type_traits:B02
TEST(TypeTraitsConstruct, IsTriviallyConstructible)
{
  ttfix::static_check<cxx14::is_trivially_constructible<int>::value>();
  // 1 元拷贝形态（const T&）在有无内建的所有档位下都被识别（契约 B02 边界）。
  ttfix::static_check<
      cxx14::is_trivially_constructible<int, const int&>::value>();
  ttfix::static_check<cxx14::is_trivially_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_constructible<ttfix::WithDefaultCtor>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_constructible<ttfix::UserCopyCtor>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_constructible<int, int, int>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_constructible<int, int, int, int, int, int, int,
                                        int>::value>();

  EXPECT_TRUE(cxx14::is_trivially_constructible<int>::value);
  EXPECT_TRUE(
      (cxx14::is_trivially_constructible<int, const int&>::value));
  EXPECT_TRUE(cxx14::is_trivially_constructible<ttfix::Empty>::value);
  EXPECT_FALSE(cxx14::is_trivially_constructible<ttfix::WithDefaultCtor>::value);
  EXPECT_FALSE((cxx14::is_trivially_constructible<int, int, int>::value));
}

// CONTRACT: type_traits:B03
TEST(TypeTraitsConstruct, IsNothrowConstructible)
{
  ttfix::static_check<cxx14::is_nothrow_constructible<int>::value>();
  // 1 元拷贝形态在所有档位下由经典 __has_nothrow_* 覆盖（契约 B03 边界）。
  ttfix::static_check<
      cxx14::is_nothrow_constructible<int, const int&>::value>();
  ttfix::static_check<cxx14::is_nothrow_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_constructible<ttfix::WithDefaultCtor>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_constructible<ttfix::NoDefaultCtor>::value>();
  ttfix::static_check<!cxx14::is_nothrow_constructible<int, void*>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_constructible<int, int, int>::value>();

  EXPECT_TRUE(cxx14::is_nothrow_constructible<int>::value);
  EXPECT_TRUE((cxx14::is_nothrow_constructible<int, const int&>::value));
  EXPECT_TRUE(cxx14::is_nothrow_constructible<ttfix::Empty>::value);
  EXPECT_FALSE((cxx14::is_nothrow_constructible<int, void*>::value));
  EXPECT_FALSE(
      cxx14::is_nothrow_constructible<ttfix::WithDefaultCtor>::value);
}

// CONTRACT: type_traits:B04
TEST(TypeTraitsConstruct, IsDefaultConstructible)
{
  ttfix::static_check<cxx14::is_default_constructible<int>::value>();
  ttfix::static_check<cxx14::is_default_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      cxx14::is_default_constructible<ttfix::WithDefaultCtor>::value>();
  ttfix::static_check<
      !cxx14::is_default_constructible<ttfix::NoDefaultCtor>::value>();
  ttfix::static_check<!cxx14::is_default_constructible<int&>::value>();

  EXPECT_TRUE(cxx14::is_default_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<ttfix::Empty>::value);
  EXPECT_TRUE(cxx14::is_default_constructible<ttfix::WithDefaultCtor>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<ttfix::NoDefaultCtor>::value);
  EXPECT_FALSE(cxx14::is_default_constructible<int&>::value);
}

// CONTRACT: type_traits:B05
TEST(TypeTraitsConstruct, IsTriviallyDefaultConstructible)
{
  ttfix::static_check<cxx14::is_trivially_default_constructible<int>::value>();
  ttfix::static_check<
      cxx14::is_trivially_default_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_default_constructible<
          ttfix::WithDefaultCtor>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_default_constructible<
          ttfix::NoDefaultCtor>::value>();

  EXPECT_TRUE(cxx14::is_trivially_default_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_default_constructible<ttfix::Empty>::value);
  EXPECT_FALSE(
      cxx14::is_trivially_default_constructible<ttfix::WithDefaultCtor>::value);
}

// CONTRACT: type_traits:B06
TEST(TypeTraitsConstruct, IsNothrowDefaultConstructible)
{
  ttfix::static_check<cxx14::is_nothrow_default_constructible<int>::value>();
  ttfix::static_check<
      cxx14::is_nothrow_default_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_default_constructible<
          ttfix::WithDefaultCtor>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_default_constructible<
          ttfix::NoDefaultCtor>::value>();

  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_default_constructible<ttfix::Empty>::value);
  EXPECT_FALSE(
      cxx14::is_nothrow_default_constructible<ttfix::WithDefaultCtor>::value);
}

// CONTRACT: type_traits:B07
TEST(TypeTraitsConstruct, IsCopyConstructible)
{
  ttfix::static_check<cxx14::is_copy_constructible<int>::value>();
  ttfix::static_check<cxx14::is_copy_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      cxx14::is_copy_constructible<ttfix::UserCopyCtor>::value>();
  ttfix::static_check<!cxx14::is_copy_constructible<void>::value>();

  // std 定义：is_copy_constructible<T> == is_constructible<T, const T&>。
  // 同一实现族的两个接口必须同值（覆盖 §2.2 #2 的近似档，不锁死档位）。
  ttfix::static_check<
      cxx14::is_copy_constructible<int>::value
      == cxx14::is_constructible<int, const int&>::value>();
  ttfix::static_check<
      cxx14::is_copy_constructible<ttfix::UserCopyCtor>::value
      == cxx14::is_constructible<ttfix::UserCopyCtor,
                                 const ttfix::UserCopyCtor&>::value>();

  EXPECT_TRUE(cxx14::is_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_copy_constructible<ttfix::Empty>::value);
  EXPECT_TRUE(cxx14::is_copy_constructible<ttfix::UserCopyCtor>::value);
  EXPECT_FALSE(cxx14::is_copy_constructible<void>::value);
  EXPECT_EQ(cxx14::is_copy_constructible<int>::value,
            (cxx14::is_constructible<int, const int&>::value));
}

// CONTRACT: type_traits:B08
TEST(TypeTraitsConstruct, IsTriviallyCopyConstructible)
{
  ttfix::static_check<cxx14::is_trivially_copy_constructible<int>::value>();
  ttfix::static_check<
      cxx14::is_trivially_copy_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_copy_constructible<
          ttfix::UserCopyCtor>::value>();

  EXPECT_TRUE(cxx14::is_trivially_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_trivially_copy_constructible<ttfix::Empty>::value);
  EXPECT_FALSE(
      cxx14::is_trivially_copy_constructible<ttfix::UserCopyCtor>::value);
}

// CONTRACT: type_traits:B09
TEST(TypeTraitsConstruct, IsNothrowCopyConstructible)
{
  ttfix::static_check<cxx14::is_nothrow_copy_constructible<int>::value>();
  ttfix::static_check<
      cxx14::is_nothrow_copy_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      !cxx14::is_nothrow_copy_constructible<ttfix::UserCopyCtor>::value>();
  ttfix::static_check<!cxx14::is_nothrow_copy_constructible<void>::value>();

  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_nothrow_copy_constructible<ttfix::Empty>::value);
  EXPECT_FALSE(
      cxx14::is_nothrow_copy_constructible<ttfix::UserCopyCtor>::value);
}

// CONTRACT: type_traits:B10
// CONTRACT: type_traits:B12
TEST(TypeTraitsConstruct, MoveConstructibleFollowsCopyBoundary)
{
  // C++98 单一语义：无移动构造，「移动即拷贝」（契约 B10/B12 边界）。
  ttfix::static_check<
      cxx14::is_move_constructible<int>::value
      == cxx14::is_copy_constructible<int>::value>();
  ttfix::static_check<
      cxx14::is_move_constructible<ttfix::Empty>::value
      == cxx14::is_copy_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      cxx14::is_move_constructible<ttfix::UserCopyCtor>::value
      == cxx14::is_copy_constructible<ttfix::UserCopyCtor>::value>();
  ttfix::static_check<
      cxx14::is_nothrow_move_constructible<int>::value
      == cxx14::is_nothrow_copy_constructible<int>::value>();
  ttfix::static_check<
      cxx14::is_nothrow_move_constructible<ttfix::UserCopyCtor>::value
      == cxx14::is_nothrow_copy_constructible<ttfix::UserCopyCtor>::value>();

  EXPECT_TRUE(cxx14::is_move_constructible<int>::value);
  EXPECT_TRUE(cxx14::is_move_constructible<ttfix::UserCopyCtor>::value);
  EXPECT_EQ(cxx14::is_move_constructible<ttfix::Empty>::value,
            cxx14::is_copy_constructible<ttfix::Empty>::value);
  EXPECT_TRUE(cxx14::is_nothrow_move_constructible<int>::value);
  EXPECT_FALSE(
      cxx14::is_nothrow_move_constructible<ttfix::UserCopyCtor>::value);
}

// CONTRACT: type_traits:B11
TEST(TypeTraitsConstruct, TriviallyMoveConstructibleFollowsTrivialCopy)
{
  ttfix::static_check<
      cxx14::is_trivially_move_constructible<int>::value>();
  ttfix::static_check<
      !cxx14::is_trivially_move_constructible<ttfix::UserCopyCtor>::value>();
  ttfix::static_check<
      cxx14::is_trivially_move_constructible<ttfix::Empty>::value
      == cxx14::is_trivially_copy_constructible<ttfix::Empty>::value>();
  ttfix::static_check<
      cxx14::is_trivially_move_constructible<ttfix::UserCopyCtor>::value
      == cxx14::is_trivially_copy_constructible<
          ttfix::UserCopyCtor>::value>();

  EXPECT_TRUE(cxx14::is_trivially_move_constructible<int>::value);
  EXPECT_FALSE(
      cxx14::is_trivially_move_constructible<ttfix::UserCopyCtor>::value);
  EXPECT_EQ(cxx14::is_trivially_move_constructible<ttfix::Empty>::value,
            cxx14::is_trivially_copy_constructible<ttfix::Empty>::value);
}
