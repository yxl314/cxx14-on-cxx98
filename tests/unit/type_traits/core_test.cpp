/* ===========================================================================
 * type_traits 契约测试 · 编译期常量与辅助设施（C++14 [meta.help]/[meta.unary.prop]）
 *
 * 覆盖：integral_constant / true_type / false_type / declval / rank / extent /
 *       alignment_of / aligned_storage / aligned_union，以及 A 类判定 trait 的
 *       `::type` 身份要求（必须是 integral_constant）。
 *
 * 断言写法约定：表达式统一加括号后与常量比较（避免 gtest 宏实参逗号问题）。
 * 黑盒：只 include 公开聚合头。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

struct core_pod
{
	int a;
	double b;
};

struct core_poly
{
	virtual ~core_poly() { }
};

} // namespace

/* ---------------------------------------------------------------------------
 * integral_constant：value/value_type/type/转换运算符（[meta.help]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsCore, IntegralConstantValueAndTypes)
{
	EXPECT_TRUE((cxx14::integral_constant<int, 3>::value) == 3);
	EXPECT_TRUE((cxx14::integral_constant<bool, true>::value) == 1);
	EXPECT_TRUE((cxx14::integral_constant<bool, false>::value) == 0);
	EXPECT_TRUE((cxx14::true_type::value) == 1);
	EXPECT_TRUE((cxx14::false_type::value) == 0);

	/* value_type 与 type：标准要求 value_type 为 T，type 为自身。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::integral_constant<int, 3>::value_type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::true_type::value_type, bool>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::integral_constant<int, 3>::type,
		cxx14::integral_constant<int, 3> >::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::true_type::type,
		cxx14::integral_constant<bool, true> >::value));

	/* 标准 integral_constant 可隐式转换到 value_type（[meta.help]/3）。 */
	EXPECT_TRUE(((int)cxx14::true_type()) == 1);
	EXPECT_TRUE(((int)cxx14::false_type()) == 0);
	EXPECT_TRUE(((bool)cxx14::true_type()) == true);
	EXPECT_TRUE(((bool)cxx14::false_type()) == false);

	/* C++14 起 integral_constant 可调用：operator() 返回 value（[meta.help]）。 */
	EXPECT_TRUE(((int)cxx14::integral_constant<int, 5>()()) == 5);
	EXPECT_TRUE(((int)cxx14::true_type()()) == 1);
	EXPECT_TRUE(((int)cxx14::false_type()()) == 0);
}

/* BUG-type_traits-014 回归：value 是 static const 成员，取地址强迫类外定义
 * 存在（-O0 链接可发现 ODR 缺失；多 TU 由集成用例另行覆盖）。 */
TEST(TypeTraitsCore, IntegralConstantValueHasOutOfClassDefinition)
{
	const int *int_value = &cxx14::integral_constant<int, 7>::value;
	const bool *bool_value = &cxx14::true_type::value;
	ASSERT_TRUE(int_value != 0);
	ASSERT_TRUE(bool_value != 0);
	EXPECT_EQ(*int_value, 7);
	EXPECT_EQ(((int)*bool_value), 1);
}

/* ---------------------------------------------------------------------------
 * declval：只能在未求值上下文使用；C++98 下提供左值引用形态（文档化边界）。
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsCore, DeclvalUsableInUnevaluatedContext)
{
	EXPECT_TRUE(((int)sizeof(cxx14::declval<int>())) == (int)sizeof(int));
	EXPECT_TRUE(((int)sizeof(cxx14::declval<const int>())) == (int)sizeof(int));
	EXPECT_TRUE(((int)sizeof(cxx14::declval<int[3]>())) == (int)sizeof(int[3]));
	EXPECT_TRUE(((int)sizeof(cxx14::declval<int &>())) == (int)sizeof(int));
	EXPECT_TRUE(((int)sizeof(cxx14::declval<core_pod>())) == (int)sizeof(core_pod));
}

/* ---------------------------------------------------------------------------
 * rank / extent（[meta.unary.prop]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsCore, RankAndExtent)
{
	EXPECT_TRUE((cxx14::rank<int>::value) == 0);
	EXPECT_TRUE((cxx14::rank<int[3]>::value) == 1);
	EXPECT_TRUE((cxx14::rank<int[3][4]>::value) == 2);
	EXPECT_TRUE((cxx14::rank<int[3][4][5]>::value) == 3);
	EXPECT_TRUE((cxx14::rank<int &>::value) == 0);
	EXPECT_TRUE((cxx14::rank<void>::value) == 0);

	EXPECT_TRUE((cxx14::extent<int, 0>::value) == 0);
	EXPECT_TRUE((cxx14::extent<int[3], 0>::value) == 3);
	EXPECT_TRUE((cxx14::extent<int[3][4], 0>::value) == 3);
	EXPECT_TRUE((cxx14::extent<int[3][4], 1>::value) == 4);
	EXPECT_TRUE((cxx14::extent<int[3][4], 2>::value) == 0);
	EXPECT_TRUE((cxx14::extent<int[], 0>::value) == 0);
}

/* ---------------------------------------------------------------------------
 * alignment_of（B 类：__alignof__ 表达，值应等于宿主 alignof）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsCore, AlignmentOf)
{
	/* alignment_of 的口径是 **ABI 布局对齐**（C++11 alignof 语义，实现为
	   detail/platform/compiler/attributes.hpp 的 alignof_abi 探针结构体），
	   不是 i386 上 GNU `__alignof__` 的“首选对齐”（i386 上 __alignof__(double)=8、
	   ABI 布局对齐=4）。故 double 的期望值按平台分档：
	     - i386 SysV（Linux -m32，四机 32 位组 32 组实测）：4；
	     - x86-64 / AArch64 等 64 位宿主与 Windows x86（MSVC/MinGW，MS ABI）：8。 */
#if defined(_WIN32) || !(defined(__i386__) || defined(_M_IX86))
	const std::size_t double_align_expected = 8;
#else
	const std::size_t double_align_expected = 4;
#endif
	EXPECT_TRUE((cxx14::alignment_of<int>::value) == 4);
	EXPECT_TRUE((cxx14::alignment_of<char>::value) == 1);
	EXPECT_TRUE((cxx14::alignment_of<double>::value) == double_align_expected);
	EXPECT_TRUE((cxx14::alignment_of<core_poly>::value) == (int)sizeof(void *));
	/* ::type 身份：alignment_of<T>::type 应为 integral_constant<size_t, N>。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::alignment_of<int>::type,
		cxx14::integral_constant<std::size_t,
			cxx14::alignment_of<int>::value> >::value));
}

/* ---------------------------------------------------------------------------
 * aligned_storage / aligned_union（B 类：对齐桶 1/2/4/8/16/32/64/128/256；
 * 契约：sizeof(type) >= Len 且 alignof(type) == 请求对齐）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsCore, AlignedStorageSatisfiesSizeAndAlignmentContract)
{
	typedef cxx14::aligned_storage<1, 1>::type s1;
	typedef cxx14::aligned_storage<3, 4>::type s3_4;
	typedef cxx14::aligned_storage<5, 8>::type s5_8;
	typedef cxx14::aligned_storage<9, 16>::type s9_16;
	typedef cxx14::aligned_storage<17, 32>::type s17_32;
	typedef cxx14::aligned_storage<33, 64>::type s33_64;
	typedef cxx14::aligned_storage<65, 128>::type s65_128;
	typedef cxx14::aligned_storage<129, 256>::type s129_256;

	EXPECT_TRUE((cxx14::is_object<s1>::value));
	EXPECT_TRUE(((int)sizeof(s1)) >= 1);
	EXPECT_TRUE((cxx14::alignment_of<s1>::value) == 1);
	EXPECT_TRUE(((int)sizeof(s3_4)) >= 3);
	EXPECT_TRUE((cxx14::alignment_of<s3_4>::value) == 4);
	EXPECT_TRUE(((int)sizeof(s5_8)) >= 5);
	EXPECT_TRUE((cxx14::alignment_of<s5_8>::value) == 8);
	EXPECT_TRUE(((int)sizeof(s9_16)) >= 9);
	EXPECT_TRUE((cxx14::alignment_of<s9_16>::value) == 16);
	EXPECT_TRUE(((int)sizeof(s17_32)) >= 17);
	EXPECT_TRUE((cxx14::alignment_of<s17_32>::value) == 32);
	EXPECT_TRUE(((int)sizeof(s33_64)) >= 33);
	EXPECT_TRUE((cxx14::alignment_of<s33_64>::value) == 64);
	EXPECT_TRUE(((int)sizeof(s65_128)) >= 65);
	EXPECT_TRUE((cxx14::alignment_of<s65_128>::value) == 128);
	EXPECT_TRUE(((int)sizeof(s129_256)) >= 129);
	EXPECT_TRUE((cxx14::alignment_of<s129_256>::value) == 256);
}

TEST(TypeTraitsCore, AlignedUnionSizeAndAlignmentContract)
{
	typedef cxx14::aligned_union<1, int, double>::type u1;
	typedef cxx14::aligned_union<5, int, double>::type u5;
	typedef cxx14::aligned_union<9, char, core_pod>::type u9;
	typedef cxx14::aligned_union<1, int, char, short, long, float, double,
		long double>::type u8ary;

	EXPECT_TRUE((cxx14::alignment_of<u1>::value)
		== (int)cxx14::alignment_of<double>::value);
	EXPECT_TRUE(((int)sizeof(u1)) >= (int)sizeof(double));
	EXPECT_TRUE(((int)sizeof(u5)) >= 5);
	EXPECT_TRUE((cxx14::alignment_of<u9>::value)
		== (int)cxx14::alignment_of<core_pod>::value);
	EXPECT_TRUE(((int)sizeof(u9)) >= 9);
	EXPECT_TRUE(((int)sizeof(u8ary)) >= (int)sizeof(long double));
	EXPECT_TRUE((cxx14::aligned_union<1, int, double>::alignment_value)
		== (int)cxx14::alignment_of<double>::value);
}
