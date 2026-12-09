/* ===========================================================================
 * type_traits 契约测试 · 构造/赋值/析构/trivial/nothrow 属性族（B 类）
 *
 * 标准依据：C++14 [meta.unary.prop]（is_constructible/is_assignable/
 * is_destructible/is_trivial、is_trivially_ 族、is_nothrow_ 族、has_virtual_destructor。
 *
 * B 类语义边界（契约登记）：
 *   * C++98 无 deleted/表达式 SFINAE：is_copy_assignable 对含 const/引用成员的
 *     类返回 true（BUG-TT-003 已知方言差异，oracle 双向登记）；
 *   * GCC 无 __is_destructible 族内建时析构族为保守近似（非平凡公共析构类
 *     假阴性；Clang 精确）—— 按 CXX14_TT_DESTRUCTIBLE 能力分档断言；
 *   * GCC 无 __is_nothrow_destructible 时 nothrow 析构保守 false；
 *   * C++98 语言模式下隐式成员的异常规格判定与 C++14 不同（假阴性方向）。
 *
 * 黑盒：只 include 公开聚合头。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>
#if defined(__cplusplus) && __cplusplus >= 201103L
#include <memory>
#include <type_traits>
#endif

namespace
{

struct ct_empty { };
struct ct_one_char { char c; };
struct ct_pod { int a; double b; };
struct ct_nonpod { ct_nonpod() { } int a; };
struct ct_noncopy
{
	ct_noncopy() { }
 private:
	ct_noncopy(const ct_noncopy &);
	ct_noncopy &operator=(const ct_noncopy &);
};
struct ct_private_default
{
 private:
	ct_private_default();
};
struct ct_private_dtor
{
 private:
	~ct_private_dtor();
 public:
	ct_private_dtor() { }
};
struct ct_throw_dtor
{
	~ct_throw_dtor() throw() { }
};
struct ct_poly { virtual ~ct_poly() { } };
struct ct_abstract { virtual void f() = 0; };
struct ct_vdtor { virtual ~ct_vdtor() throw() { } };
struct ct_user_ctor { ct_user_ctor(int) { } };
struct ct_const_member { const int c; ct_const_member() : c(0) { } };
struct ct_ref_member { int &r; ct_ref_member(int &x) : r(x) { } };
typedef void ct_fn0();

} // namespace

/* ---------------------------------------------------------------------------
 * is_default_constructible（[meta.unary.prop]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, IsDefaultConstructible)
{
	EXPECT_TRUE((cxx14::is_default_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<ct_empty>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<ct_pod>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<ct_user_ctor>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<ct_private_default>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<ct_abstract>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<void>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<int &>::value));
}

/* ---------------------------------------------------------------------------
 * is_copy_constructible / is_move_constructible
 * C++98 无移动：*_move_* 与对应 *_copy_* 同值（契约 [语言边界]）。
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, IsCopyMoveConstructible)
{
	EXPECT_TRUE((cxx14::is_copy_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<ct_pod>::value));
	EXPECT_FALSE((cxx14::is_copy_constructible<ct_abstract>::value));

	EXPECT_TRUE((cxx14::is_move_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<int>::value)
		== (cxx14::is_copy_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<ct_abstract>::value)
		== (cxx14::is_copy_constructible<ct_abstract>::value));
#if defined(CXX14_TT_CONSTRUCTIBLE)
	/* 精确分支（有 __is_constructible 内建）：可判定私有拷贝构造 = 不可拷贝。
	 * 无内建的老编译器（GCC 4.4/5.4）上 C++98 访问检查不参与 SFINAE，
	 * is_constructible<私有拷贝类> 是文档化硬错误边界，故不实例化。 */
	EXPECT_FALSE((cxx14::is_copy_constructible<ct_noncopy>::value));
	EXPECT_FALSE((cxx14::is_move_constructible<ct_noncopy>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<ct_noncopy>::value)
		== (cxx14::is_copy_constructible<ct_noncopy>::value));
#endif
}

/* ---------------------------------------------------------------------------
 * is_constructible（B：0~8 元；无内建编译器保守近似）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, IsConstructible)
{
	EXPECT_TRUE((cxx14::is_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_constructible<int, int>::value));
	EXPECT_FALSE((cxx14::is_constructible<int, int, int>::value));
	/* static_cast<bool>：探针值类型为匿名 enum，旧 gtest1.8 不能隐式转换（task-161）。 */
	EXPECT_TRUE(static_cast<bool>(
	    (cxx14::is_constructible<ct_user_ctor, int>::value)));
	EXPECT_FALSE((cxx14::is_constructible<ct_user_ctor>::value));
	EXPECT_TRUE((cxx14::is_constructible<ct_pod>::value));
	EXPECT_FALSE((cxx14::is_constructible<ct_abstract>::value));
#if defined(CXX14_TT_CONSTRUCTIBLE)
	EXPECT_FALSE((cxx14::is_constructible<ct_noncopy, ct_noncopy>::value));
#endif
}

/* ---------------------------------------------------------------------------
 * is_assignable / is_copy_assignable / is_move_assignable
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, IsAssignable)
{
	EXPECT_TRUE((cxx14::is_assignable<int &, int>::value));
	EXPECT_FALSE((cxx14::is_assignable<int, int>::value));
	EXPECT_FALSE((cxx14::is_assignable<const int &, int>::value));

	EXPECT_TRUE((cxx14::is_copy_assignable<int>::value));
	EXPECT_FALSE((cxx14::is_copy_assignable<const int>::value));
#if defined(CXX14_TT_ASSIGNABLE)
	EXPECT_FALSE((cxx14::is_copy_assignable<ct_noncopy>::value));
#endif
	/* B 类已知方言差异（BUG-TT-003，契约 §2.1 #2/#3）：C++14 隐式赋值 deleted
	 * → std false；GCC/Clang 的 C++98 语言模式合法 → cxx14 近似 true。
	 * MSVC 编译器始终启用 C++11 语义（CXX14_COMPILER_MSVC），可精确判定
	 * deleted → 与 std 同值 false。两种结果都是登记在案的合法方言差异，
	 * 不判缺陷；此处按平台锁定，并额外锁定 copy_assignable 与 is_assignable
	 * 两接口结果一致（防近似路径漂移）。 */
#if CXX14_COMPILER_MSVC
	EXPECT_FALSE((cxx14::is_copy_assignable<ct_const_member>::value));
	EXPECT_FALSE((cxx14::is_copy_assignable<ct_ref_member>::value));
#else
	EXPECT_TRUE(static_cast<bool>(
	    (cxx14::is_copy_assignable<ct_const_member>::value)));
	EXPECT_TRUE(static_cast<bool>(
	    (cxx14::is_copy_assignable<ct_ref_member>::value)));
#endif
	EXPECT_TRUE((cxx14::is_copy_assignable<ct_const_member>::value)
		== (cxx14::is_assignable<ct_const_member &,
			const ct_const_member &>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<ct_ref_member>::value)
		== (cxx14::is_assignable<ct_ref_member &,
			const ct_ref_member &>::value));

	EXPECT_TRUE((cxx14::is_move_assignable<int>::value)
		== (cxx14::is_copy_assignable<int>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<ct_const_member>::value)
		== (cxx14::is_copy_assignable<ct_const_member>::value));
}

/* ---------------------------------------------------------------------------
 * is_destructible（B：GCC 无 __is_destructible 时保守近似；数组按元素递归）
 * BUG-TT-004 回归：数组的元素析构语义。
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, IsDestructible)
{
	EXPECT_TRUE((cxx14::is_destructible<int>::value));
	EXPECT_TRUE((cxx14::is_destructible<ct_pod>::value));
	EXPECT_TRUE((cxx14::is_destructible<int &>::value));
	EXPECT_FALSE((cxx14::is_destructible<void>::value));
	EXPECT_FALSE((cxx14::is_destructible<ct_fn0>::value));
	EXPECT_FALSE((cxx14::is_destructible<ct_private_dtor>::value));
	/* 数组按元素递归：元素不可析构 -> 数组不可析构；未知界数组不完整 -> 假。 */
	EXPECT_FALSE((cxx14::is_destructible<ct_private_dtor[3]>::value));
	EXPECT_FALSE((cxx14::is_destructible<int[]>::value));
	EXPECT_TRUE((cxx14::is_destructible<ct_one_char[3]>::value));
	EXPECT_TRUE((cxx14::is_destructible<int[2][3]>::value));
#if defined(CXX14_TT_DESTRUCTIBLE)
	/* Clang：__is_destructible 精确。 */
	EXPECT_TRUE((cxx14::is_destructible<ct_throw_dtor>::value));
	EXPECT_TRUE((cxx14::is_destructible<ct_poly>::value));
#elif defined(CXX14_TT_CLASSIC)
	/* GCC：保守近似，非平凡公共析构类假阴性（文档化 B 类边界）。 */
	EXPECT_FALSE((cxx14::is_destructible<ct_throw_dtor>::value));
	EXPECT_FALSE((cxx14::is_destructible<ct_poly>::value));
#endif
}

/* ---------------------------------------------------------------------------
 * is_trivial / is_trivially_copyable / is_standard_layout（B）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, TrivialAndStandardLayout)
{
	EXPECT_TRUE((cxx14::is_trivial<int>::value));
	EXPECT_TRUE((cxx14::is_trivial<ct_pod>::value));
	EXPECT_FALSE((cxx14::is_trivial<ct_nonpod>::value));
	EXPECT_FALSE((cxx14::is_trivial<ct_user_ctor>::value));
	EXPECT_FALSE((cxx14::is_trivial<ct_poly>::value));

	EXPECT_TRUE((cxx14::is_trivially_copyable<int>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<ct_pod>::value));
	EXPECT_FALSE((cxx14::is_trivially_copyable<ct_noncopy>::value));
	EXPECT_FALSE((cxx14::is_trivially_copyable<ct_poly>::value));

	EXPECT_TRUE((cxx14::is_standard_layout<ct_pod>::value));
	EXPECT_FALSE((cxx14::is_standard_layout<ct_poly>::value));
}

/* ---------------------------------------------------------------------------
 * trivially 族（B：内建可用则精确；C++98 语言模式按异常规格/平凡性近似）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, TriviallyConstructibleAssignableDestructible)
{
	EXPECT_TRUE((cxx14::is_trivially_default_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_trivially_default_constructible<ct_pod>::value));
	EXPECT_FALSE((cxx14::is_trivially_default_constructible<ct_user_ctor>::value));
	EXPECT_TRUE((cxx14::is_trivially_copy_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_constructible<int>::value)
		== (cxx14::is_trivially_copy_constructible<int>::value));
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	EXPECT_FALSE((cxx14::is_trivially_copy_constructible<ct_noncopy>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_constructible<ct_noncopy>::value)
		== (cxx14::is_trivially_copy_constructible<ct_noncopy>::value));
#endif

	/* B 类假阴性边界：无 __is_trivially_constructible/__is_trivially_assignable
	 * 内建的老编译器（GCC 4.4/5.4）对泛化形态保守判 false（文档化方向是
	 * 假阴性）；按能力宏分档断言。 */
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	EXPECT_TRUE((cxx14::is_trivially_constructible<int, int>::value));
#endif
#if defined(CXX14_TT_TRIVIALLY_ASSIGNABLE)
	EXPECT_TRUE((cxx14::is_trivially_assignable<int &, int>::value));
#endif
	EXPECT_TRUE((cxx14::is_trivially_copy_assignable<int>::value));
	EXPECT_TRUE((cxx14::is_trivially_move_assignable<int>::value)
		== (cxx14::is_trivially_copy_assignable<int>::value));

	EXPECT_TRUE((cxx14::is_trivially_destructible<int>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<ct_pod>::value));
	EXPECT_FALSE((cxx14::is_trivially_destructible<ct_throw_dtor>::value));
	EXPECT_TRUE((cxx14::is_trivially_destructible<int[3]>::value));
}

/* ---------------------------------------------------------------------------
 * nothrow 族（B：内建分档；C++98 语言模式可能假阴性）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, NothrowFamily)
{
	EXPECT_TRUE((cxx14::is_nothrow_default_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_nothrow_copy_constructible<int>::value));
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<ct_noncopy>::value));
#endif
	EXPECT_TRUE((cxx14::is_nothrow_move_constructible<int>::value)
		== (cxx14::is_nothrow_copy_constructible<int>::value));
	/* B 类假阴性边界：无 __is_nothrow_constructible/__is_nothrow_assignable 内建
	 * 的老编译器对新形态保守判 false（文档化）；按能力宏分档断言。 */
#if defined(CXX14_TT_NOTHROW_CONSTRUCTIBLE)
	EXPECT_TRUE((cxx14::is_nothrow_constructible<int, int>::value));
#endif
#if defined(CXX14_TT_NOTHROW_ASSIGNABLE)
	EXPECT_TRUE((cxx14::is_nothrow_assignable<int &, int>::value));
#endif
	EXPECT_TRUE((cxx14::is_nothrow_copy_assignable<int>::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_assignable<int>::value)
		== (cxx14::is_nothrow_copy_assignable<int>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<int>::value));
#if defined(__cplusplus) && __cplusplus >= 201103L
	/* C++11+ 回归：move-only 宿主类型（std::unique_ptr）的移动 noexcept 不能被
	 * 「移动即拷贝」误判为 false（cpp-sort/range-v3 移植中实测的 A 类缺陷）。 */
	EXPECT_TRUE((cxx14::is_nothrow_move_constructible<std::unique_ptr<int> >::value));
	EXPECT_TRUE((cxx14::is_nothrow_move_assignable<std::unique_ptr<int> >::value));
	EXPECT_FALSE((cxx14::is_nothrow_copy_constructible<std::unique_ptr<int> >::value));
	/* A7：declval 必须 noexcept（range-v3 的 noexcept 传播链依赖）。 */
	EXPECT_TRUE(noexcept(cxx14::declval<int &>()));
	EXPECT_TRUE(noexcept(cxx14::declval<int>()));
	/* A8：右值引用形态 trait 与 std 对齐（C++11+ 守卫）。 */
	EXPECT_TRUE((cxx14::is_reference<int &&>::value));
	EXPECT_FALSE((cxx14::is_lvalue_reference<int &&>::value));
	EXPECT_TRUE((cxx14::is_rvalue_reference<int &&>::value));
	EXPECT_FALSE((cxx14::is_function<int &&>::value));
	EXPECT_TRUE((std::is_same<cxx14::remove_reference<int &&>::type, int>::value));
	EXPECT_TRUE((std::is_same<cxx14::decay<int &&>::type, int>::value));
	EXPECT_TRUE((std::is_same<cxx14::add_rvalue_reference<int>::type, int &&>::value));
	EXPECT_TRUE((std::is_same<cxx14::add_rvalue_reference<int &>::type, int &>::value));
	EXPECT_TRUE((std::is_same<cxx14::add_pointer<int &&>::type, int *>::value));
	/* A9：非平凡但 noexcept 析构不能误判 false。 */
	struct ct_noex_dtor { ~ct_noex_dtor() {} };
	EXPECT_TRUE((cxx14::is_destructible<ct_noex_dtor>::value));
	EXPECT_TRUE((cxx14::is_nothrow_destructible<ct_noex_dtor>::value));
#endif
#if defined(CXX14_TT_NOTHROW_DESTRUCTIBLE)
	/* Clang：__is_nothrow_destructible 精确（dtor 有 throw() 规格 -> true）。 */
	EXPECT_TRUE((cxx14::is_nothrow_destructible<ct_throw_dtor>::value));
#elif defined(CXX14_TT_CLASSIC)
	/* GCC：无 __is_nothrow_destructible，保守 false（文档化 B 类边界）。 */
	EXPECT_FALSE((cxx14::is_nothrow_destructible<ct_throw_dtor>::value));
#endif
}

/* ---------------------------------------------------------------------------
 * has_virtual_destructor（[meta.unary.prop]）
 * ------------------------------------------------------------------------- */
TEST(TypeTraitsConstruct, HasVirtualDestructor)
{
	EXPECT_TRUE((cxx14::has_virtual_destructor<ct_vdtor>::value));
	EXPECT_TRUE((cxx14::has_virtual_destructor<ct_poly>::value));
	EXPECT_FALSE((cxx14::has_virtual_destructor<ct_empty>::value));
	EXPECT_FALSE((cxx14::has_virtual_destructor<ct_abstract>::value));
	EXPECT_FALSE((cxx14::has_virtual_destructor<int>::value));
}

/* B 类 trait 的 ::type 身份同样必须为 integral_constant<bool, value>。 */
TEST(TypeTraitsConstruct, TypeIdentityIsIntegralConstant)
{
	EXPECT_TRUE((cxx14::is_same<cxx14::is_default_constructible<int>::type,
		cxx14::integral_constant<bool,
			cxx14::is_default_constructible<int>::value> >::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::is_destructible<int>::type,
		cxx14::integral_constant<bool,
			cxx14::is_destructible<int>::value> >::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::is_trivial<int>::type,
		cxx14::integral_constant<bool, cxx14::is_trivial<int>::value> >::value));
	EXPECT_TRUE((cxx14::is_same<
		cxx14::is_nothrow_copy_constructible<int>::type,
		cxx14::integral_constant<bool,
			cxx14::is_nothrow_copy_constructible<int>::value> >::value));
	EXPECT_TRUE((cxx14::is_same<
		cxx14::has_virtual_destructor<ct_vdtor>::type,
		cxx14::integral_constant<bool,
			cxx14::has_virtual_destructor<ct_vdtor>::value> >::value));
}
