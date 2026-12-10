// type_traits 单元测试 · 对齐设施（B31–B33）
//
// 契约行：B31 aligned_storage、B32 aligned_union、B33 alignment_of。
//
// B 类边界：实现依赖编译器设施（__alignof__ + aligned 属性），对齐桶只到
// 1/2/4/8/16/32/64/128/256；超出桶/非法实参由负向用例固化（tests/negative/）。
// 本测试只断言标准语义承诺：存储块尺寸 >= Len、地址满足请求对齐、
// aligned_union 的 size/alignment 是各类型最大值。默认对齐桶不写死具体值。

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

#include "unit/type_traits/support_type_traits_fixtures.hpp"

namespace
{

// 以整数观察对象地址（C++98 无 alignof/addressof 标准设施）。
::std::size_t address_of(const void* pointer)
{
  return reinterpret_cast< ::std::size_t>(pointer);
}

} // namespace

// CONTRACT: type_traits:B31
TEST(TypeTraitsAligned, AlignedStorageSatisfiesSizeAndAlignment)
{
  typedef cxx14::aligned_storage<8, 8>::type storage_8_8;
  typedef cxx14::aligned_storage<3, 2>::type storage_3_2;
  typedef cxx14::aligned_storage<16, 16>::type storage_16_16;
  typedef cxx14::aligned_storage<4>::type storage_4_default;

  ttfix::static_check<(sizeof(storage_8_8) >= 8)>();
  ttfix::static_check<(sizeof(storage_3_2) >= 3)>();
  ttfix::static_check<(sizeof(storage_16_16) >= 16)>();
  ttfix::static_check<(sizeof(storage_4_default) >= 4)>();

  storage_8_8 eight;
  storage_3_2 three;
  storage_16_16 sixteen;

  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(&eight) % 8));
  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(&three) % 2));
  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(&sixteen) % 16));
  EXPECT_TRUE(sizeof(storage_8_8) >= 8);
  EXPECT_TRUE(sizeof(storage_3_2) >= 3);
}

// CONTRACT: type_traits:B32
TEST(TypeTraitsAligned, AlignedUnionSizeAndAlignment)
{
  typedef cxx14::aligned_union<0, int>::type union_int;
  typedef cxx14::aligned_union<0, char, double>::type union_double;
  typedef cxx14::aligned_union<16, char>::type union_at_least_16;
  typedef cxx14::aligned_union<0, char, short, int, long, float, double,
                               void*, int*>::type union_eight;

  // 1~8 元定长形态都必须可实例化，且尺寸不小于任一成员/请求的 Len。
  ttfix::static_check<(sizeof(union_int) >= sizeof(int))>();
  ttfix::static_check<(sizeof(union_double) >= sizeof(double))>();
  ttfix::static_check<(sizeof(union_at_least_16) >= 16)>();
  ttfix::static_check<(sizeof(union_eight) >= sizeof(double))>();
  ttfix::static_check<(cxx14::aligned_union<0, int>::size_value
                       >= sizeof(int))>();
  ttfix::static_check<(cxx14::aligned_union<0, char, double>::alignment_value
                       >= cxx14::alignment_of<double>::value)>();
  ttfix::static_check<(cxx14::aligned_union<16, char>::size_value >= 16)>();

  union_double value;
  const ::std::size_t align = cxx14::aligned_union<0, char, double>::
      alignment_value;
  EXPECT_EQ(0UL, static_cast<unsigned long>(address_of(&value) % align));
  EXPECT_TRUE(sizeof(union_int) >= sizeof(int));
  EXPECT_TRUE(sizeof(union_eight) >= sizeof(double));
  EXPECT_TRUE(sizeof(union_at_least_16) >= 16);
}

// CONTRACT: type_traits:B33
TEST(TypeTraitsAligned, AlignmentOf)
{
  ttfix::static_check<cxx14::alignment_of<char>::value == 1>();
  ttfix::static_check<
      (cxx14::alignment_of<int>::value >= 1)>();
  ttfix::static_check<
      (cxx14::alignment_of<int>::value
       == cxx14::alignment_of<const int>::value)>();
  ttfix::static_check<
      (sizeof(int) % cxx14::alignment_of<int>::value == 0)>();
  ttfix::static_check<
      cxx14::is_same<cxx14::alignment_of<int>::value_type,
                     ::std::size_t>::value>();

  int integer = 0;
  // MSVC x86 的栈只保证 4 字节对齐：局部 double 的地址会随运行抖动在
  // 0/4 (mod 8)（基线 1bf46e7 同一二进制逐次运行即复现，属 MSVC x86 栈 ABI
  // 边界，不是 alignment_of 失效）。改用静态存储期 double 观察地址：对齐
  // 承诺的主体是「对象按类型对齐要求分配」，静态对象由编译器/链接器按类型
  // 对齐分配（跨平台稳定）；断言强度不变（地址 % alignment_of<double> == 0）。
  static double real = 0.0;
  EXPECT_EQ(0UL, static_cast<unsigned long>(
                     address_of(&integer) % cxx14::alignment_of<int>::value));
  EXPECT_EQ(0UL, static_cast<unsigned long>(
                     address_of(&real) % cxx14::alignment_of<double>::value));
  EXPECT_EQ(1UL, static_cast<unsigned long>(
                     cxx14::alignment_of<char>::value));
  // 完整对象类型的 sizeof 必为对齐值的整数倍（标准布局约束）。
  EXPECT_EQ(0UL, static_cast<unsigned long>(
                     sizeof(double) % cxx14::alignment_of<double>::value));
  EXPECT_LE(static_cast<unsigned long>(cxx14::alignment_of<long double>::value),
            static_cast<unsigned long>(sizeof(long double)));
}
