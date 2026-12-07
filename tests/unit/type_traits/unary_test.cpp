/* ===========================================================================
 * type_traits 契约测试 · A 类判定语义矩阵（C++14 [meta.unary]/[meta.rel]）
 *
 * 覆盖 30 个 A 类判定 trait 的真/假矩阵（标量/cv/引用/指针/数组/函数/
 * 成员指针/枚举/类/联合/void/不完整类型），并逐 trait 验证 `::type` 身份
 * 必须是 integral_constant<bool, value>（BUG-type_traits-002 回归）。
 *
 * 期望值来源：C++14 std:: 同型序列实测（不是读实现推导）。
 * 黑盒：只 include 公开聚合头。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

/* task-132：编译期契约断言矩阵（变异杀伤率修复；黑盒，只依赖公开头）。 */
#include "static_contract_matrix.hpp"

namespace
{
namespace tt_types
{
struct empty { };
struct one_char { char c; };
struct pod2 { int a; double b; };
struct polymorphic { virtual ~polymorphic() { } };
struct polymorphic2 { virtual void f() { } };
struct abstract { virtual void f() = 0; };
struct abstract_derived : abstract { };
struct has_vdtor { virtual ~has_vdtor() throw() { } };
struct derived_pub : empty { };
struct derived_poly : polymorphic { };
struct throw_dtor { ~throw_dtor() throw() { } };
struct user_ctor { user_ctor(int) { } };
union tt_union { int i; char c; };
enum plain_enum { pe_zero, pe_one };
enum neg_enum { ne_a = -3, ne_b = 5 };
enum big_enum { be_a = 0x7fffffff };
class incomplete;
typedef void fn0();
typedef int fn1(int);
typedef int fn9(int, int, int, int, int, int, int, int, int);
typedef void (*fnptr0)();
typedef int (*fnptr9)(int, int, int, int, int, int, int, int, int);
typedef void (&fnref)();
typedef int (*arrptr3)[3];
typedef int (&arrref3)[3];
typedef int tt_types::empty::*mem_obj;
typedef void (tt_types::polymorphic::*mem_fn)();
typedef int tt_types::empty::*const c_mem_obj;
} // namespace tt_types
} // namespace

#define TT_VALUE(trait, typ) ((int)(cxx14::trait<typ>::value))
#define TT_EXPECT(trait, typ, expected) \
	EXPECT_TRUE((TT_VALUE(trait, typ)) == (expected)) \
		<< #trait "<" #typ "> 期望 " << (expected) << " 实际 " << (int)(cxx14::trait<typ>::value)

#define TT_EXPECT2(trait, type_a, type_b, expected) \
	EXPECT_TRUE(((int)(cxx14::trait<type_a, type_b>::value)) == (expected)) \
		<< #trait "<" #type_a ", " #type_b "> 期望 " << (expected)

/* 每个 A 类判定 trait 的 ::type 必须是 integral_constant<bool, value>。 */
#define TT_EXPECT_IDENTITY(trait, typ) \
	EXPECT_TRUE((cxx14::is_same<cxx14::trait<typ>::type, \
		cxx14::integral_constant<bool, cxx14::trait<typ>::value> >::value)) \
		<< #trait "<" #typ ">::type 不是 integral_constant"

TEST(TypeTraitsUnary, Isvoid)
{
	TT_EXPECT(is_void, void, 1);
	TT_EXPECT(is_void, const void, 1);
	TT_EXPECT(is_void, volatile void, 1);
	TT_EXPECT(is_void, int, 0);
	TT_EXPECT(is_void, int *, 0);
	TT_EXPECT(is_void, tt_types::fnptr0, 0);
}

TEST(TypeTraitsUnary, Isintegral)
{
	TT_EXPECT(is_integral, bool, 1);
	TT_EXPECT(is_integral, char, 1);
	TT_EXPECT(is_integral, signed char, 1);
	TT_EXPECT(is_integral, unsigned char, 1);
	TT_EXPECT(is_integral, wchar_t, 1);
	TT_EXPECT(is_integral, short, 1);
	TT_EXPECT(is_integral, unsigned short, 1);
	TT_EXPECT(is_integral, int, 1);
	TT_EXPECT(is_integral, unsigned int, 1);
	TT_EXPECT(is_integral, long, 1);
	TT_EXPECT(is_integral, unsigned long, 1);
	TT_EXPECT(is_integral, float, 0);
	TT_EXPECT(is_integral, double, 0);
	TT_EXPECT(is_integral, long double, 0);
	TT_EXPECT(is_integral, tt_types::plain_enum, 0);
	TT_EXPECT(is_integral, int *, 0);
	TT_EXPECT(is_integral, int &, 0);
	TT_EXPECT(is_integral, void, 0);
}

TEST(TypeTraitsUnary, Isfloatingpoint)
{
	TT_EXPECT(is_floating_point, float, 1);
	TT_EXPECT(is_floating_point, double, 1);
	TT_EXPECT(is_floating_point, long double, 1);
	TT_EXPECT(is_floating_point, int, 0);
	TT_EXPECT(is_floating_point, bool, 0);
	TT_EXPECT(is_floating_point, void, 0);
}

TEST(TypeTraitsUnary, Isarray)
{
	TT_EXPECT(is_array, int[3], 1);
	TT_EXPECT(is_array, int[], 1);
	TT_EXPECT(is_array, int[3][4], 1);
	TT_EXPECT(is_array, int *, 0);
	TT_EXPECT(is_array, tt_types::arrptr3, 0);
	TT_EXPECT(is_array, tt_types::arrref3, 0);
	TT_EXPECT(is_array, int &, 0);
	TT_EXPECT(is_array, void, 0);
	TT_EXPECT(is_array, tt_types::fn0, 0);
}

TEST(TypeTraitsUnary, Ispointer)
{
	TT_EXPECT(is_pointer, int *, 1);
	TT_EXPECT(is_pointer, const int *, 1);
	TT_EXPECT(is_pointer, int *const, 1);
	TT_EXPECT(is_pointer, void *, 1);
	TT_EXPECT(is_pointer, tt_types::fnptr0, 1);
	TT_EXPECT(is_pointer, tt_types::fnptr9, 1);
	TT_EXPECT(is_pointer, tt_types::arrptr3, 1);
	TT_EXPECT(is_pointer, tt_types::mem_obj, 0);
	TT_EXPECT(is_pointer, tt_types::mem_fn, 0);
	TT_EXPECT(is_pointer, int, 0);
	TT_EXPECT(is_pointer, int &, 0);
	TT_EXPECT(is_pointer, tt_types::fn0, 0);
}

TEST(TypeTraitsUnary, Islvaluereference)
{
	TT_EXPECT(is_lvalue_reference, int &, 1);
	TT_EXPECT(is_lvalue_reference, const int &, 1);
	TT_EXPECT(is_lvalue_reference, int, 0);
	TT_EXPECT(is_lvalue_reference, int *, 0);
	TT_EXPECT(is_lvalue_reference, int[3], 0);
	TT_EXPECT(is_lvalue_reference, tt_types::fnref, 1);
}

TEST(TypeTraitsUnary, Isrvaluereference)
{
	TT_EXPECT(is_rvalue_reference, int, 0);
	TT_EXPECT(is_rvalue_reference, int &, 0);
	TT_EXPECT(is_rvalue_reference, int *, 0);
	TT_EXPECT(is_rvalue_reference, void, 0);
	TT_EXPECT(is_rvalue_reference, tt_types::fn0, 0);
	TT_EXPECT(is_rvalue_reference, const int, 0);
}

TEST(TypeTraitsUnary, Isreference)
{
	TT_EXPECT(is_reference, int &, 1);
	TT_EXPECT(is_reference, const int &, 1);
	TT_EXPECT(is_reference, int, 0);
	TT_EXPECT(is_reference, int *, 0);
	TT_EXPECT(is_reference, int[3], 0);
}

TEST(TypeTraitsUnary, Isenum)
{
	TT_EXPECT(is_enum, tt_types::plain_enum, 1);
	TT_EXPECT(is_enum, tt_types::neg_enum, 1);
	TT_EXPECT(is_enum, tt_types::big_enum, 1);
	TT_EXPECT(is_enum, tt_types::plain_enum *, 0);
	TT_EXPECT(is_enum, int, 0);
	TT_EXPECT(is_enum, const int, 0);
}

TEST(TypeTraitsUnary, Isunion)
{
	TT_EXPECT(is_union, tt_types::tt_union, 1);
	TT_EXPECT(is_union, tt_types::empty, 0);
	TT_EXPECT(is_union, int, 0);
	TT_EXPECT(is_union, int *, 0);
}

TEST(TypeTraitsUnary, Isclass)
{
	TT_EXPECT(is_class, tt_types::empty, 1);
	TT_EXPECT(is_class, tt_types::pod2, 1);
	TT_EXPECT(is_class, tt_types::polymorphic, 1);
	TT_EXPECT(is_class, tt_types::abstract, 1);
	TT_EXPECT(is_class, tt_types::tt_union, 0);
	TT_EXPECT(is_class, int, 0);
	TT_EXPECT(is_class, int *, 0);
	TT_EXPECT(is_class, tt_types::incomplete, 1);
	TT_EXPECT(is_class, tt_types::plain_enum, 0);
}

TEST(TypeTraitsUnary, Isfunction)
{
	TT_EXPECT(is_function, tt_types::fn0, 1);
	TT_EXPECT(is_function, tt_types::fn1, 1);
	TT_EXPECT(is_function, tt_types::fn9, 1);
	TT_EXPECT(is_function, tt_types::fnptr0, 0);
	TT_EXPECT(is_function, tt_types::fnptr9, 0);
	TT_EXPECT(is_function, tt_types::fnref, 0);
	TT_EXPECT(is_function, void, 0);
	TT_EXPECT(is_function, int, 0);
	TT_EXPECT(is_function, tt_types::mem_fn, 0);
	TT_EXPECT(is_function, tt_types::polymorphic, 0);
}

TEST(TypeTraitsUnary, Ismemberpointer)
{
	TT_EXPECT(is_member_pointer, tt_types::mem_obj, 1);
	TT_EXPECT(is_member_pointer, tt_types::mem_fn, 1);
	TT_EXPECT(is_member_pointer, tt_types::c_mem_obj, 1);
	TT_EXPECT(is_member_pointer, int *, 0);
	TT_EXPECT(is_member_pointer, int, 0);
	TT_EXPECT(is_member_pointer, tt_types::fnptr0, 0);
}

TEST(TypeTraitsUnary, Ismemberobjectpointer)
{
	TT_EXPECT(is_member_object_pointer, tt_types::mem_obj, 1);
	TT_EXPECT(is_member_object_pointer, tt_types::c_mem_obj, 1);
	TT_EXPECT(is_member_object_pointer, tt_types::mem_fn, 0);
	TT_EXPECT(is_member_object_pointer, int *, 0);
}

TEST(TypeTraitsUnary, Ismemberfunctionpointer)
{
	TT_EXPECT(is_member_function_pointer, tt_types::mem_fn, 1);
	TT_EXPECT(is_member_function_pointer, tt_types::mem_obj, 0);
	TT_EXPECT(is_member_function_pointer, tt_types::fnptr0, 0);
	TT_EXPECT(is_member_function_pointer, int *, 0);
}

TEST(TypeTraitsUnary, Isfundamental)
{
	TT_EXPECT(is_fundamental, void, 1);
	TT_EXPECT(is_fundamental, const void, 1);
	TT_EXPECT(is_fundamental, int, 1);
	TT_EXPECT(is_fundamental, bool, 1);
	TT_EXPECT(is_fundamental, tt_types::plain_enum, 0);
	TT_EXPECT(is_fundamental, int *, 0);
	TT_EXPECT(is_fundamental, int &, 0);
	TT_EXPECT(is_fundamental, tt_types::fn0, 0);
}

TEST(TypeTraitsUnary, Isarithmetic)
{
	TT_EXPECT(is_arithmetic, bool, 1);
	TT_EXPECT(is_arithmetic, char, 1);
	TT_EXPECT(is_arithmetic, int, 1);
	TT_EXPECT(is_arithmetic, unsigned int, 1);
	TT_EXPECT(is_arithmetic, long, 1);
	TT_EXPECT(is_arithmetic, float, 1);
	TT_EXPECT(is_arithmetic, double, 1);
	TT_EXPECT(is_arithmetic, long double, 1);
	TT_EXPECT(is_arithmetic, tt_types::plain_enum, 0);
	TT_EXPECT(is_arithmetic, int *, 0);
	TT_EXPECT(is_arithmetic, int &, 0);
	TT_EXPECT(is_arithmetic, void, 0);
}

TEST(TypeTraitsUnary, Isscalar)
{
	TT_EXPECT(is_scalar, int, 1);
	TT_EXPECT(is_scalar, bool, 1);
	TT_EXPECT(is_scalar, tt_types::plain_enum, 1);
	TT_EXPECT(is_scalar, int *, 1);
	TT_EXPECT(is_scalar, tt_types::fnptr0, 1);
	TT_EXPECT(is_scalar, tt_types::mem_obj, 1);
	TT_EXPECT(is_scalar, tt_types::mem_fn, 1);
	TT_EXPECT(is_scalar, int[3], 0);
	TT_EXPECT(is_scalar, int &, 0);
	TT_EXPECT(is_scalar, void, 0);
	TT_EXPECT(is_scalar, tt_types::fn0, 0);
}

TEST(TypeTraitsUnary, Isobject)
{
	TT_EXPECT(is_object, int, 1);
	TT_EXPECT(is_object, int *, 1);
	TT_EXPECT(is_object, int &, 0);
	TT_EXPECT(is_object, void, 0);
	TT_EXPECT(is_object, tt_types::fn0, 0);
	TT_EXPECT(is_object, tt_types::fnptr0, 1);
	TT_EXPECT(is_object, int[3], 1);
	TT_EXPECT(is_object, tt_types::mem_obj, 1);
	TT_EXPECT(is_object, tt_types::mem_fn, 1);
	TT_EXPECT(is_object, tt_types::tt_union, 1);
}

TEST(TypeTraitsUnary, Iscompound)
{
	TT_EXPECT(is_compound, void, 0);
	TT_EXPECT(is_compound, int, 0);
	TT_EXPECT(is_compound, tt_types::plain_enum, 1);
	TT_EXPECT(is_compound, int *, 1);
	TT_EXPECT(is_compound, int &, 1);
	TT_EXPECT(is_compound, tt_types::fn0, 1);
	TT_EXPECT(is_compound, int[3], 1);
	TT_EXPECT(is_compound, tt_types::mem_fn, 1);
}

TEST(TypeTraitsUnary, Isconst)
{
	TT_EXPECT(is_const, const int, 1);
	TT_EXPECT(is_const, int, 0);
	TT_EXPECT(is_const, const volatile int, 1);
	TT_EXPECT(is_const, const int *, 0);
	TT_EXPECT(is_const, int *const, 1);
	TT_EXPECT(is_const, int &, 0);
	TT_EXPECT(is_const, const int &, 0);
	TT_EXPECT(is_const, void, 0);
	TT_EXPECT(is_const, int[3], 0);
}

TEST(TypeTraitsUnary, Isvolatile)
{
	TT_EXPECT(is_volatile, volatile int, 1);
	TT_EXPECT(is_volatile, int, 0);
	TT_EXPECT(is_volatile, const volatile int, 1);
	TT_EXPECT(is_volatile, volatile void, 1);
	TT_EXPECT(is_volatile, int &, 0);
	TT_EXPECT(is_volatile, void, 0);
}

TEST(TypeTraitsUnary, Issigned)
{
	TT_EXPECT(is_signed, int, 1);
	TT_EXPECT(is_signed, unsigned int, 0);
	TT_EXPECT(is_signed, short, 1);
	TT_EXPECT(is_signed, unsigned short, 0);
	TT_EXPECT(is_signed, char, (( ((char)-1) < ((char)0) )));
	TT_EXPECT(is_signed, wchar_t, (( ((wchar_t)-1) < ((wchar_t)0) )));
	TT_EXPECT(is_signed, long, 1);
	TT_EXPECT(is_signed, unsigned long, 0);
	TT_EXPECT(is_signed, float, 1);
	TT_EXPECT(is_signed, bool, 0);
	TT_EXPECT(is_signed, tt_types::plain_enum, 0);
	TT_EXPECT(is_signed, tt_types::neg_enum, 0);
	TT_EXPECT(is_signed, int *, 0);
	TT_EXPECT(is_signed, void, 0);
}

TEST(TypeTraitsUnary, Isunsigned)
{
	TT_EXPECT(is_unsigned, unsigned int, 1);
	TT_EXPECT(is_unsigned, int, 0);
	TT_EXPECT(is_unsigned, bool, 1);
	TT_EXPECT(is_unsigned, char, (!(( ((char)-1) < ((char)0) ))));
	TT_EXPECT(is_unsigned, unsigned char, 1);
	TT_EXPECT(is_unsigned, wchar_t, (!(( ((wchar_t)-1) < ((wchar_t)0) ))));
	TT_EXPECT(is_unsigned, unsigned long, 1);
	TT_EXPECT(is_unsigned, long, 0);
	TT_EXPECT(is_unsigned, float, 0);
	TT_EXPECT(is_unsigned, tt_types::plain_enum, 0);
	TT_EXPECT(is_unsigned, tt_types::neg_enum, 0);
	TT_EXPECT(is_unsigned, int *, 0);
}

TEST(TypeTraitsUnary, Isempty)
{
	TT_EXPECT(is_empty, tt_types::empty, 1);
	TT_EXPECT(is_empty, tt_types::one_char, 0);
	TT_EXPECT(is_empty, tt_types::pod2, 0);
	TT_EXPECT(is_empty, tt_types::polymorphic, 0);
	TT_EXPECT(is_empty, tt_types::has_vdtor, 0);
	TT_EXPECT(is_empty, tt_types::derived_pub, 1);
	TT_EXPECT(is_empty, int, 0);
	TT_EXPECT(is_empty, tt_types::abstract, 0);
}

TEST(TypeTraitsUnary, Ispolymorphic)
{
	TT_EXPECT(is_polymorphic, tt_types::polymorphic, 1);
	TT_EXPECT(is_polymorphic, tt_types::polymorphic2, 1);
	TT_EXPECT(is_polymorphic, tt_types::derived_poly, 1);
	TT_EXPECT(is_polymorphic, tt_types::empty, 0);
	TT_EXPECT(is_polymorphic, int, 0);
	TT_EXPECT(is_polymorphic, tt_types::abstract, 1);
}

TEST(TypeTraitsUnary, Isabstract)
{
	TT_EXPECT(is_abstract, tt_types::abstract, 1);
	TT_EXPECT(is_abstract, tt_types::abstract_derived, 1);
	TT_EXPECT(is_abstract, tt_types::polymorphic, 0);
	TT_EXPECT(is_abstract, tt_types::empty, 0);
	TT_EXPECT(is_abstract, int, 0);
	TT_EXPECT(is_abstract, tt_types::has_vdtor, 0);
}

TEST(TypeTraitsUnary, hasvirtualdestructor)
{
	TT_EXPECT(has_virtual_destructor, tt_types::has_vdtor, 1);
	TT_EXPECT(has_virtual_destructor, tt_types::polymorphic, 1);
	TT_EXPECT(has_virtual_destructor, tt_types::empty, 0);
	TT_EXPECT(has_virtual_destructor, int, 0);
	TT_EXPECT(has_virtual_destructor, tt_types::throw_dtor, 0);
}

TEST(TypeTraitsUnary, Issame)
{
	TT_EXPECT2(is_same, int, int, 1);
	TT_EXPECT2(is_same, int, const int, 0);
	TT_EXPECT2(is_same, int, long, 0);
	TT_EXPECT2(is_same, int, unsigned int, 0);
	TT_EXPECT2(is_same, int &, int, 0);
	TT_EXPECT2(is_same, int &, const int &, 0);
	TT_EXPECT2(is_same, int *, const int *, 0);
	TT_EXPECT2(is_same, int *, int *, 1);
	TT_EXPECT2(is_same, int[3], int *, 0);
	TT_EXPECT2(is_same, tt_types::fn0, tt_types::fnptr0, 0);
	TT_EXPECT2(is_same, tt_types::fn9, tt_types::fn9, 1);
	TT_EXPECT2(is_same, tt_types::empty, tt_types::empty, 1);
	TT_EXPECT2(is_same, tt_types::empty, tt_types::pod2, 0);
	TT_EXPECT2(is_same, tt_types::polymorphic, tt_types::derived_poly, 0);
	TT_EXPECT2(is_same, tt_types::tt_union, tt_types::tt_union, 1);
}

TEST(TypeTraitsUnary, Isbaseof)
{
	TT_EXPECT2(is_base_of, tt_types::empty, tt_types::derived_pub, 1);
	TT_EXPECT2(is_base_of, tt_types::derived_pub, tt_types::empty, 0);
	TT_EXPECT2(is_base_of, tt_types::empty, tt_types::empty, 1);
	TT_EXPECT2(is_base_of, tt_types::empty, int, 0);
	TT_EXPECT2(is_base_of, int, tt_types::empty, 0);
	TT_EXPECT2(is_base_of, tt_types::polymorphic, tt_types::derived_poly, 1);
	TT_EXPECT2(is_base_of, tt_types::derived_poly, tt_types::polymorphic, 0);
	TT_EXPECT2(is_base_of, tt_types::polymorphic, tt_types::polymorphic2, 0);
	TT_EXPECT2(is_base_of, tt_types::abstract, tt_types::abstract_derived, 1);
	TT_EXPECT2(is_base_of, tt_types::tt_union, tt_types::tt_union, 0);
	TT_EXPECT2(is_base_of, tt_types::plain_enum, int, 0);
}

TEST(TypeTraitsUnary, Isconvertible)
{
	TT_EXPECT2(is_convertible, int, long, 1);
	TT_EXPECT2(is_convertible, long, int, 1);
	TT_EXPECT2(is_convertible, int, double, 1);
	TT_EXPECT2(is_convertible, double, int, 1);
	TT_EXPECT2(is_convertible, int, bool, 1);
	TT_EXPECT2(is_convertible, int, void, 0);
	TT_EXPECT2(is_convertible, int, int, 1);
	TT_EXPECT2(is_convertible, int *, const int *, 1);
	TT_EXPECT2(is_convertible, const int *, int *, 0);
	TT_EXPECT2(is_convertible, int *, void *, 1);
	TT_EXPECT2(is_convertible, void *, int *, 0);
	TT_EXPECT2(is_convertible, int, int &, 0);
	TT_EXPECT2(is_convertible, int &, int, 1);
	TT_EXPECT2(is_convertible, int, tt_types::abstract, 0);
	TT_EXPECT2(is_convertible, tt_types::abstract, int, 0);
	TT_EXPECT2(is_convertible, tt_types::empty, tt_types::derived_pub, 0);
}

TEST(TypeTraitsUnary, TypeIdentityIsIntegralConstant)
{
	TT_EXPECT_IDENTITY(is_void, void);
	TT_EXPECT_IDENTITY(is_integral, int);
	TT_EXPECT_IDENTITY(is_floating_point, double);
	TT_EXPECT_IDENTITY(is_array, int[3]);
	TT_EXPECT_IDENTITY(is_pointer, int *);
	TT_EXPECT_IDENTITY(is_lvalue_reference, int &);
	TT_EXPECT_IDENTITY(is_rvalue_reference, int);
	TT_EXPECT_IDENTITY(is_reference, int &);
	TT_EXPECT_IDENTITY(is_enum, tt_types::plain_enum);
	TT_EXPECT_IDENTITY(is_union, tt_types::tt_union);
	TT_EXPECT_IDENTITY(is_class, tt_types::empty);
	TT_EXPECT_IDENTITY(is_function, tt_types::fn0);
	TT_EXPECT_IDENTITY(is_member_pointer, tt_types::mem_obj);
	TT_EXPECT_IDENTITY(is_member_object_pointer, tt_types::mem_obj);
	TT_EXPECT_IDENTITY(is_member_function_pointer, tt_types::mem_fn);
	TT_EXPECT_IDENTITY(is_fundamental, void);
	TT_EXPECT_IDENTITY(is_arithmetic, int);
	TT_EXPECT_IDENTITY(is_scalar, int);
	TT_EXPECT_IDENTITY(is_object, int);
	TT_EXPECT_IDENTITY(is_compound, int *);
	TT_EXPECT_IDENTITY(is_const, const int);
	TT_EXPECT_IDENTITY(is_volatile, volatile int);
	TT_EXPECT_IDENTITY(is_signed, int);
	TT_EXPECT_IDENTITY(is_unsigned, unsigned int);
	TT_EXPECT_IDENTITY(is_empty, tt_types::empty);
	TT_EXPECT_IDENTITY(is_polymorphic, tt_types::polymorphic);
	TT_EXPECT_IDENTITY(is_abstract, tt_types::abstract);
	TT_EXPECT_IDENTITY(has_virtual_destructor, tt_types::has_vdtor);
	/* 双类型 trait 的 ::type 身份单独检查。 */
	EXPECT_TRUE((cxx14::is_same<cxx14::is_same<int, int>::type, cxx14::integral_constant<bool, true> >::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::is_base_of<tt_types::empty, tt_types::empty>::type, cxx14::integral_constant<bool, true> >::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::is_convertible<int, long>::type, cxx14::integral_constant<bool, true> >::value));
}
