/* ===========================================================================
 * type_traits · 第五轮 A 类缺陷回归（A-R5-TT-001/002/003）
 *
 * 背景（第五轮bug审查.md §3）：
 *   - A-R5-TT-001（P1，硬编译错误）：is_base_of 对私有/保护/歧义基类硬编译
 *     错误；[meta.rel] 要求这些形态返回 true（访问无关）。
 *   - A-R5-TT-002（P3，假阳性）：is_trivially_constructible<int, 含转换运算符
 *     的类> 返回 1，std C++14 为 0（用户定义转换不是平凡操作）。
 *   - A-R5-TT-003（P2，硬编译错误，GCC 5.x `-std=c++98`）：is_trivially_
 *     default_constructible<含引用成员的类> 硬编译错误（实例化隐式默认构造），
 *     std C++14 为 0。
 *
 * 黑盒铁律：只 include 公开聚合头 <cxx14/type_traits/type_traits.hpp>，
 * 不引用 detail 头；期望值全部来自 std C++14 标准语义（编译期常量）。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

namespace
{

/* ── A-R5-TT-001 用类型：各种基类可达性形态 ── */
struct r5_base { int b; };
struct r5_pub : r5_base {};
struct r5_priv : private r5_base {};
struct r5_prot : protected r5_base {};
struct r5_left : r5_base {};
struct r5_right : r5_base {};
struct r5_amb : r5_left, r5_right {};
struct r5_vbase : virtual r5_base {};
struct r5_deep_priv : r5_priv {};
struct r5_unrelated { int x; };
struct r5_poly { virtual void f(); };
struct r5_derived_poly : r5_poly {};
struct r5_abstract { virtual void f() = 0; };
struct r5_derived_abstract : r5_abstract { void f(); };

/* ── A-R5-TT-002 用类型：带用户定义转换运算符的类 ── */
struct r5_conv_to_int { operator int() const; };
struct r5_conv_to_ref { operator int &() const; };

/* ── A-R5-TT-003 用类型（GCC 5.x -std=c++98 旧实现硬错误的形态） ── */
struct r5_ref_member { int &r; };
struct r5_const_member { const int c; };
struct r5_no_default { r5_no_default(int); };
struct r5_derived_no_default : r5_no_default {};

} // namespace

/* ═══════════════════════════════════════════════════════════════════════════
 * A-R5-TT-001：is_base_of 必须访问无关（私有/保护/歧义/虚基均判真，不硬错误）
 * ═══════════════════════════════════════════════════════════════════════════ */
TEST(TypeTraitsRound5, IsBaseOfIsAccessAgnostic)
{
	/* 公有/私有/保护/歧义/虚基：std C++14 一律 true。 */
	EXPECT_TRUE((cxx14::is_base_of<r5_base, r5_pub>::value));
	EXPECT_TRUE((cxx14::is_base_of<r5_base, r5_priv>::value));
	EXPECT_TRUE((cxx14::is_base_of<r5_base, r5_prot>::value));
	EXPECT_TRUE((cxx14::is_base_of<r5_base, r5_amb>::value));
	EXPECT_TRUE((cxx14::is_base_of<r5_base, r5_vbase>::value));
	/* 经私有基的间接继承同样判真。 */
	EXPECT_TRUE((cxx14::is_base_of<r5_base, r5_deep_priv>::value));
	/* 同型（含 cv 差异）判真；cv 限定忽略。 */
	EXPECT_TRUE((cxx14::is_base_of<r5_base, r5_base>::value));
	EXPECT_TRUE((cxx14::is_base_of<const r5_base, volatile r5_base>::value));
	EXPECT_TRUE((cxx14::is_base_of<const r5_base, const r5_priv>::value));
	/* 反向/无关/非类/指针/void 保持假（不因放宽访问而扩散假阳性）。 */
	EXPECT_FALSE((cxx14::is_base_of<r5_pub, r5_base>::value));
	EXPECT_FALSE((cxx14::is_base_of<r5_unrelated, r5_pub>::value));
	EXPECT_FALSE((cxx14::is_base_of<int, int>::value));
	EXPECT_FALSE((cxx14::is_base_of<r5_base, int>::value));
	EXPECT_FALSE((cxx14::is_base_of<int, r5_base>::value));
	EXPECT_FALSE((cxx14::is_base_of<r5_base, r5_pub *>::value));
	EXPECT_FALSE((cxx14::is_base_of<r5_base, void>::value));
	/* 多态/抽象类：虚继承关系不因抽象性改变。 */
	EXPECT_TRUE((cxx14::is_base_of<r5_poly, r5_derived_poly>::value));
	EXPECT_TRUE((cxx14::is_base_of<r5_abstract, r5_derived_abstract>::value));
	EXPECT_FALSE((cxx14::is_base_of<r5_abstract, r5_derived_poly>::value));
}

/* ═══════════════════════════════════════════════════════════════════════════
 * A-R5-TT-002：非类目标的 1 元平凡构造必须排除「用户定义转换」源
 * ═══════════════════════════════════════════════════════════════════════════ */
TEST(TypeTraitsRound5, TriviallyConstructibleRejectsUserDefinedConversion)
{
	/* 类源 → 标量目标：必须经 operator int()/operator int&()，std 判假。 */
	EXPECT_FALSE((cxx14::is_trivially_constructible<int, r5_conv_to_int>::value));
	EXPECT_FALSE((cxx14::is_trivially_constructible<int, r5_conv_to_int &>::value));
	EXPECT_FALSE(
	    (cxx14::is_trivially_constructible<int, const r5_conv_to_int &>::value));
	EXPECT_FALSE(
	    (cxx14::is_trivially_constructible<int &, r5_conv_to_ref>::value));

	/* 标准转换/引用绑定/派生到基类指针转换仍是平凡构造（控制组）。 */
	EXPECT_TRUE((cxx14::is_trivially_constructible<int, int>::value));
	EXPECT_TRUE(
	    (cxx14::is_trivially_constructible<int, const int &>::value));
	EXPECT_TRUE((cxx14::is_trivially_constructible<int, double>::value));
	EXPECT_TRUE((cxx14::is_trivially_constructible<void *, int *>::value));
	EXPECT_TRUE((cxx14::is_trivially_constructible<void *, r5_pub *>::value));
	/* 类目标路径不受本修复影响（拷贝构造仍平凡）。 */
	EXPECT_TRUE((cxx14::is_trivially_constructible<r5_pub, const r5_pub &>::value));
#if defined(CXX14_TT_CONSTRUCTIBLE)
	/* 无匹配构造（void 实参）判假；无内建档的近似口径不承诺该格。 */
	EXPECT_FALSE((cxx14::is_trivially_constructible<int, void>::value));
#endif
}

/* ═══════════════════════════════════════════════════════════════════════════
 * A-R5-TT-003：含引用成员的类不再硬编译错误，且与 std C++14 同值（0）
 *
 * 旧实现在 GCC 5.x/6.x/9.x 的 `-std=c++98` 档调用 0 元
 * __is_trivially_constructible(Rm) 会实例化 Rm 的隐式默认构造（C++98 语义
 * 非法：未初始化引用成员）→ 硬编译错误。本 TU 能编译并通过即回归证据；
 * 值断言按能力宏分档（GCC 4.4–4.9 经典集近似档为已知假阳性，登记 B 类）。
 * ═══════════════════════════════════════════════════════════════════════════ */
TEST(TypeTraitsRound5, TriviallyDefaultConstructibleRefMemberNoHardError)
{
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE)
	EXPECT_FALSE(
	    (cxx14::is_trivially_default_constructible<r5_ref_member>::value));
	EXPECT_FALSE(
	    (cxx14::is_trivially_default_constructible<r5_derived_no_default>::value));
#endif
#if defined(CXX14_TT_TRIVIALLY_CONSTRUCTIBLE_0ARG_UNSAFE)
	/* const 非类成员形态：GCC 5–9 的 C++98 档内建旧值 1（且部分档位硬错误），
	   本修复的安全分派为 0（std C++14 真值）。GCC 10+/Clang 的 C++98 档内建
	   仍返回 1（C++98 值初始化口径），属**既有** B 类近似偏差（非本缺陷引入，
	   不经危险路径，登记于 trait 注释）。 */
	EXPECT_FALSE(
	    (cxx14::is_trivially_default_constructible<r5_const_member>::value));
#endif
	/* 控制组：平凡默认构造的类型仍判真。 */
	EXPECT_TRUE((cxx14::is_trivially_default_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_trivially_default_constructible<r5_base>::value));
	EXPECT_TRUE((cxx14::is_trivially_default_constructible<r5_pub>::value));
	EXPECT_FALSE((cxx14::is_trivially_default_constructible<r5_abstract>::value));
}
