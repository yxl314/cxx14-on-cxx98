/* ===========================================================================
 * type_traits 契约测试 · 类型变换（C++14 [meta.trans.*]）
 *
 * 覆盖：remove_const/volatile/cv、add_const/volatile/cv、remove_reference、
 *       add_lvalue_reference、add_rvalue_reference（B：C++98 无右值引用）、
 *       remove_pointer、add_pointer、make_signed/make_unsigned（含 char、
 *       16/32 位 wchar_t、枚举等边界）、remove_extent/remove_all_extents、
 *       decay、conditional、enable_if、common_type（B：1~8 元）、
 *       underlying_type（B：依赖 __underlying_type）。
 *
 * 黑盒：只 include 公开聚合头。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

/* task-132：编译期契约断言矩阵（变异杀伤率修复；黑盒，只依赖公开头）。 */
#include "static_contract_matrix.hpp"

namespace
{

struct tf_empty { };
struct tf_pod { int a; double b; };
struct tf_poly { virtual ~tf_poly() { } };
struct tf_abstract { virtual void f() = 0; };
struct tf_incomplete;
typedef void tf_fn0();
typedef int tf_fn1(int);
typedef int tf_fn9(int, int, int, int, int, int, int, int, int);
typedef void (*tf_fnptr0)();
typedef int (*tf_fnptr9)(int, int, int, int, int, int, int, int, int);
enum tf_enum { tf_pe_a, tf_pe_b };
enum tf_neg_enum { tf_ne_a = -3, tf_ne_b = 5 };
enum tf_big_enum { tf_be_a = 0x7fffffff };

} // namespace

/* ---------------------------------------------------------------------------
 * remove_const / remove_volatile / remove_cv（[meta.trans.cv]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, RemoveCv)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<const int>::type, int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<int>::type, int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_volatile<volatile int>::type, int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const volatile int>::type, int>::value));
	/* 引用不受顶层 cv 影响：remove_cv 对 T& 无效果。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const int &>::type,
		const int &>::value));
	/* 指针：只有顶层 cv 被剥掉。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const int *>::type,
		const int *>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<int *const>::type,
		int *>::value));
	/* 数组：元素 cv 是数组类型的一部分（remove_cv 移除顶层 cv）。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const int[3]>::type,
		int[3]>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_cv<const void>::type,
		void>::value));
}

/* ---------------------------------------------------------------------------
 * add_const / add_volatile / add_cv（[meta.trans.cv]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, AddCv)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::add_const<int>::type, const int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_volatile<int>::type,
		volatile int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_cv<int>::type,
		const volatile int>::value));
	/* 引用：add_cv 对 T& 无效果（[meta.trans.cv]）。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::add_const<int &>::type, int &>::value));
	/* 函数类型：无效果。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::add_const<tf_fn0>::type,
		tf_fn0>::value));
	/* void：可加 cv。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::add_const<void>::type,
		const void>::value));
}

/* ---------------------------------------------------------------------------
 * remove_reference / add_lvalue_reference / add_rvalue_reference
 * （[meta.trans.ref]；add_rvalue_reference 为 B 类：C++98 无右值引用）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, References)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int &>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<const int &>::type,
		const int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_reference<int>::type,
		int>::value));

	EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<int>::type,
		int &>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<int &>::type,
		int &>::value));
	/* 不可引用类型：void / 函数 -> 原类型（[meta.trans.ref]/2）。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<void>::type,
		void>::value));
	/* 函数类型是可引用类型：add_lvalue_reference<fn> = fn&。
	 * 9 元函数（>8 元的可拼写形态）用于锁定「签名匹配不只做到 8 元」的回归
	 * （历史逃逸点：>8 元可变参函数的 abom 返回；C++98 无法拼写 abom 形态，
	 * 见契约 §8 #3，此处以 9 元普通函数覆盖可拼写部分）。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<tf_fn0>::type,
		tf_fn0 &>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_lvalue_reference<tf_fn9>::type,
		tf_fn9 &>::value));

	/* 双模式：C++98 无右值引用 → add_rvalue_reference 与 add_lvalue_reference
	 * 同值（契约登记的已知方言差异，见 oracle KnownDialectDifferences）；
	 * C++11+ 消费方言按标准返回 T&&（A8 修复后的精确语义）。 */
#if CXX14_LANG_VERSION >= 201103L
	EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int>::type,
		int &&>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int &>::type,
		int &>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int &&>::type,
		int &&>::value));
#else
	EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int>::type,
		int &>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<int &>::type,
		int &>::value));
#endif
	EXPECT_TRUE((cxx14::is_same<cxx14::add_rvalue_reference<void>::type,
		void>::value));
}

/* ---------------------------------------------------------------------------
 * remove_pointer / add_pointer（[meta.trans.ptr]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, Pointers)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<int *>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<int **>::type,
		int *>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<const int *>::type,
		const int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<int>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<tf_fnptr0>::type,
		tf_fn0>::value));
	/* 9 元函数指针的 add/remove_pointer 往返（>8 元签名匹配回归）。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_pointer<tf_fn9 *>::type,
		tf_fn9>::value));

	EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<int>::type,
		int *>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<int &>::type,
		int *>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<const int &>::type,
		const int *>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<void>::type,
		void *>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<tf_fnptr0>::type,
		tf_fnptr0 *>::value));
	/* 数组：add_pointer<int[3]> -> int(*)[3]（[meta.trans.ptr]）。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::add_pointer<int[3]>::type,
		int (*)[3]>::value));
}

/* ---------------------------------------------------------------------------
 * make_signed / make_unsigned（[meta.trans.sign]）
 * 边界：char / signed char / unsigned char；16/32 位 wchar_t；枚举。
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, MakeSignedUnsignedIntegerTypes)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<char>::type,
		signed char>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<signed char>::type,
		signed char>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<unsigned char>::type,
		signed char>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<short>::type,
		short>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<unsigned short>::type,
		short>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<int>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<unsigned int>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<long>::type,
		long>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<unsigned long>::type,
		long>::value));

	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<char>::type,
		unsigned char>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<signed char>::type,
		unsigned char>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<unsigned char>::type,
		unsigned char>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<short>::type,
		unsigned short>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<int>::type,
		unsigned int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<unsigned int>::type,
		unsigned int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<long>::type,
		unsigned long>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<unsigned long>::type,
		unsigned long>::value));
}

/* wchar_t：GCC/MinGW 的 wchar_t 可为 16 位；make_* 结果必须同宽且符号正确
 * （连字符平台不得把 16 位 wchar_t 变换成 32 位整型）。 */
TEST(TypeTraitsTransform, MakeSignedUnsignedWchar)
{
	typedef cxx14::make_signed<wchar_t>::type swchar;
	typedef cxx14::make_unsigned<wchar_t>::type uwchar;
	EXPECT_TRUE((cxx14::is_signed<swchar>::value));
	EXPECT_TRUE((cxx14::is_unsigned<uwchar>::value));
	EXPECT_TRUE((int)sizeof(swchar) == (int)sizeof(wchar_t));
	EXPECT_TRUE((int)sizeof(uwchar) == (int)sizeof(wchar_t));
	/* 与标准 make_signed 的符号/宽度要求一致：signed -> 同宽有符号整型。 */
	EXPECT_TRUE((cxx14::is_integral<swchar>::value));
	EXPECT_TRUE((cxx14::is_integral<uwchar>::value));
}

/* 枚举：make_signed/make_unsigned 的有符号/无符号对应型 = 底层整型的对应型。
 * B 类：依赖 __underlying_type（老编译器不提供 underlying_type::type）。 */
TEST(TypeTraitsTransform, MakeSignedUnsignedEnums)
{
#if defined(CXX14_TT_UNDERLYING_TYPE)
	typedef cxx14::underlying_type<tf_enum>::type enum_under;
	typedef cxx14::underlying_type<tf_neg_enum>::type neg_under;
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<tf_enum>::type,
		cxx14::make_signed<enum_under>::type>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<tf_enum>::type,
		cxx14::make_unsigned<enum_under>::type>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<tf_neg_enum>::type,
		cxx14::make_signed<neg_under>::type>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<tf_neg_enum>::type,
		cxx14::make_unsigned<neg_under>::type>::value));
	/* 结果必须是有符号/无符号整型（不是枚举本身）。 */
	EXPECT_TRUE((cxx14::is_integral<cxx14::make_signed<tf_enum>::type>::value));
	EXPECT_TRUE((cxx14::is_integral<cxx14::make_unsigned<tf_enum>::type>::value));
#else
	/* 无 __underlying_type 的老编译器：make_*<enum> 是文档化 B 类边界
	 * （诚实拒绝；见契约文档边界表），负向用例覆盖拒绝行为。 */
	EXPECT_TRUE((cxx14::is_enum<tf_enum>::value));
#endif
}

/* ---------------------------------------------------------------------------
 * remove_extent / remove_all_extents（[meta.trans.arr]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, RemoveExtent)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_extent<int[3]>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_extent<int[3][4]>::type,
		int[4]>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_extent<int>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_all_extents<int[3][4]>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_all_extents<int[3]>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_all_extents<int>::type,
		int>::value));
}

/* ---------------------------------------------------------------------------
 * decay（[meta.trans.other]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, Decay)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3]>::type,
		int *>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<int (&)[3]>::type,
		int *>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<tf_fn9>::type,
		tf_fnptr9>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<const int>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<const int &>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<int>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<tf_poly>::type,
		tf_poly>::value));
}

/* ---------------------------------------------------------------------------
 * conditional / enable_if（[meta.trans.other]/[meta.trans.cv]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, ConditionalAndEnableIf)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::conditional<true, int, long>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::conditional<false, int, long>::type,
		long>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::enable_if<true, int>::type,
		int>::value));
	/* enable_if<true> 默认 T=void。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::enable_if<true>::type,
		void>::value));
	/* enable_if<false> 无 type —— 负向用例固化（negative/type_traits/）。 */
}

/* ---------------------------------------------------------------------------
 * common_type（B 类：1~8 元定长；无公共类型/9 元为硬错误，负向用例固化）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, CommonType)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<int>::type, int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<int, long>::type,
		long>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<int, unsigned int>::type,
		unsigned int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<const int, int>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<const int &, int>::type,
		int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<int, long, char>::type,
		long>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::common_type<int, long, double>::type,
		double>::value));
	EXPECT_TRUE((cxx14::is_same<
		cxx14::common_type<int, long, char, short, unsigned int,
			float, double, long double>::type, long double>::value));
}

/* ---------------------------------------------------------------------------
 * underlying_type（B 类：依赖 __underlying_type；要求 type 为枚举底层整型）
 * "非 int 底层枚举"边界：tf_big_enum 的值上界为 INT_MAX，GCC/Clang 取
 * unsigned int 作为底层类型（非 int）；MSVC 可能取 int —— 两者都合法，断言按
 * 「必须是能表示全部枚举值的整型 + make_* 与底层型往返一致」的不变式。
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsTransform, UnderlyingType)
{
#if defined(CXX14_TT_UNDERLYING_TYPE)
	typedef cxx14::underlying_type<tf_enum>::type under_plain;
	typedef cxx14::underlying_type<tf_neg_enum>::type under_neg;
	typedef cxx14::underlying_type<tf_big_enum>::type under_big;

	EXPECT_TRUE((cxx14::is_integral<under_plain>::value));
	EXPECT_TRUE((cxx14::is_integral<under_neg>::value));
	EXPECT_TRUE((cxx14::is_integral<under_big>::value));

	/* 底层类型宽度不得小于枚举值所需（负枚举 -> 有符号；大值 -> 至少 int 宽）。 */
	EXPECT_TRUE((int)sizeof(under_neg) >= (int)sizeof(int));
	EXPECT_TRUE((int)sizeof(under_big) >= (int)sizeof(int));
	/* 非 int 底层边界：tf_big_enum 的底层可以是 unsigned int（GCC/Clang 实测）
	 * 或 int（其它 ABI），但不得是更窄的 short/char 或浮点/指针。 */
	EXPECT_TRUE((cxx14::is_same<under_big, int>::value)
		|| (cxx14::is_same<under_big, unsigned int>::value)
		|| (cxx14::is_same<under_big, long>::value)
		|| (cxx14::is_same<under_big, unsigned long>::value));
	/* make_signed/make_unsigned 必须以底层整型为输入做对应变换。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::make_signed<tf_enum>::type,
		cxx14::make_signed<under_plain>::type>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::make_unsigned<tf_neg_enum>::type,
		cxx14::make_unsigned<under_neg>::type>::value));
#else
	/* 无 __underlying_type：诚实不提供 type（B 类边界，见契约与负向用例）。 */
	EXPECT_TRUE((cxx14::is_enum<tf_enum>::value));
#endif
}
