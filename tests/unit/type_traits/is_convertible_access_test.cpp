/* type_traits is_convertible/is_constructible 访问检查矩阵：4 种继承形态
 * （私有/保护/歧义/虚基）× 目标形态 × 两个 trait。契约：访问检查不参与
 * SFINAE 的形态假阳性优先、绝对不硬错误；有内建走精确档，无内建档为近似档。 */

#include <gtest/gtest.h>

#include <cxx14/type_traits/type_traits.hpp>

namespace
{

struct base
{
	int m;
};

struct pub_derived : base
{
};

struct priv_derived : private base
{
};

struct prot_derived : protected base
{
};

struct left : base
{
};

struct right : base
{
};

/* 歧义基类：两条公有路径都可达 base，转换二义（std 判 0）。 */
struct ambiguous : left, right
{
};

/* 虚基派生：公有虚继承，转换合法（std 判 1，控制组）。 */
struct virt_derived : virtual public base
{
};

} // namespace

#define TT_CONV(FromType, ToType) \
	(cxx14::is_convertible<FromType, ToType>::value)
#define TT_CTOR(ToType, FromType) \
	(cxx14::is_constructible<ToType, FromType>::value)

/* ── 引用目标：私有/保护/歧义基类（内建档精确 0 = std；无内建档假阳性优先 1，绝不硬错误） ── */
TEST(TypeTraitsConvertibleAccess, ReferenceTargetsWithInaccessibleBase)
{
#if defined(CXX14_TT_IS_CONVERTIBLE)
	/* 内建精确档（访问检查参与判定，与 std C++14 逐值一致）。 */
	EXPECT_FALSE(TT_CONV(priv_derived, const base &));
	EXPECT_FALSE(TT_CONV(priv_derived &, const base &));
	EXPECT_FALSE(TT_CONV(priv_derived &, base &));
	EXPECT_FALSE(TT_CONV(priv_derived &, volatile base &));
	EXPECT_FALSE(TT_CONV(priv_derived &, const volatile base &));
	EXPECT_FALSE(TT_CONV(prot_derived, const base &));
	EXPECT_FALSE(TT_CONV(prot_derived &, const base &));
	EXPECT_FALSE(TT_CONV(ambiguous, const base &));
	EXPECT_FALSE(TT_CONV(ambiguous &, const base &));
	EXPECT_FALSE(TT_CONV(ambiguous &, base &));
#elif defined(CXX14_TT_CLASSIC)
	/* 无内建档：访问/歧义检查不参与 SFINAE，无法同时精确判定“不可访问”；
	   按契约 §2.2/§7 #10 假阳性优先（std 判 0 的形态判 1），
	   **绝对不硬错误**。 */
	EXPECT_TRUE(TT_CONV(priv_derived, const base &));
	EXPECT_TRUE(TT_CONV(priv_derived &, const base &));
	EXPECT_TRUE(TT_CONV(priv_derived &, base &));
	EXPECT_TRUE(TT_CONV(priv_derived &, volatile base &));
	EXPECT_TRUE(TT_CONV(priv_derived &, const volatile base &));
	EXPECT_TRUE(TT_CONV(prot_derived, const base &));
	EXPECT_TRUE(TT_CONV(prot_derived &, const base &));
	EXPECT_TRUE(TT_CONV(ambiguous, const base &));
	EXPECT_TRUE(TT_CONV(ambiguous &, const base &));
	EXPECT_TRUE(TT_CONV(ambiguous &, base &));
#endif
}

/* ── 类值目标：私有/保护/歧义基类（内建档精确 0；无内建档拷贝构造可访问即假阳性 1） ── */
TEST(TypeTraitsConvertibleAccess, ValueTargetsWithInaccessibleBase)
{
#if defined(CXX14_TT_IS_CONVERTIBLE)
	EXPECT_FALSE(TT_CONV(priv_derived, base));
	EXPECT_FALSE(TT_CONV(priv_derived, const base));
	EXPECT_FALSE(TT_CONV(priv_derived &, base));
	EXPECT_FALSE(TT_CONV(prot_derived, base));
	EXPECT_FALSE(TT_CONV(ambiguous, base));
#elif defined(CXX14_TT_CLASSIC)
	EXPECT_TRUE(TT_CONV(priv_derived, base));
	EXPECT_TRUE(TT_CONV(priv_derived, const base));
	EXPECT_TRUE(TT_CONV(priv_derived &, base));
	EXPECT_TRUE(TT_CONV(prot_derived, base));
	EXPECT_TRUE(TT_CONV(ambiguous, base));
#endif
}

/* ── 指针目标：私有/保护/歧义基类（内建档判 0 = std；无内建档假阳性 1） ── */
TEST(TypeTraitsConvertibleAccess, PointerTargetsWithInaccessibleBase)
{
#if defined(CXX14_TT_IS_CONVERTIBLE)
	EXPECT_FALSE(TT_CONV(priv_derived *, base *));
	EXPECT_FALSE(TT_CONV(priv_derived *, const base *));
	EXPECT_FALSE(TT_CONV(priv_derived *, volatile base *));
	EXPECT_FALSE(TT_CONV(priv_derived *, base *const &));
	EXPECT_FALSE(TT_CONV(const priv_derived *, const base *));
	EXPECT_FALSE(TT_CONV(ambiguous *, base *));
	EXPECT_FALSE(TT_CONV(ambiguous *, const base *));
	EXPECT_FALSE(TT_CONV(prot_derived *, base *));
	EXPECT_FALSE(TT_CONV(prot_derived *, base *const &));
#elif defined(CXX14_TT_CLASSIC)
	EXPECT_TRUE(TT_CONV(priv_derived *, base *));
	EXPECT_TRUE(TT_CONV(priv_derived *, const base *));
	EXPECT_TRUE(TT_CONV(priv_derived *, volatile base *));
	EXPECT_TRUE(TT_CONV(priv_derived *, base *const &));
	EXPECT_TRUE(TT_CONV(const priv_derived *, const base *));
	EXPECT_TRUE(TT_CONV(ambiguous *, base *));
	EXPECT_TRUE(TT_CONV(ambiguous *, const base *));
	EXPECT_TRUE(TT_CONV(prot_derived *, base *));
	EXPECT_TRUE(TT_CONV(prot_derived *, base *const &));
#endif
}

/* ─────────────── 非风险形态：两档都保持原精度（不出现假阳性扩散）───────────
 *
 * 风险预分类只覆盖“派生→基类”的引用/指针/类值路径；以下形态与访问检查
 * 无关，两档必须同值（也防止未来把“保守判真”扩大化）。 */
TEST(TypeTraitsConvertibleAccess, UnrelatedShapesKeepPrecision)
{
	/* 类值源 -> 非 const 左值引用：prvalue 不能绑定（右值源探针，两档 0）。 */
	EXPECT_FALSE(TT_CONV(priv_derived, base &));
	EXPECT_FALSE(TT_CONV(priv_derived, volatile base &));
	EXPECT_FALSE(TT_CONV(priv_derived, const volatile base &));
	EXPECT_FALSE(TT_CONV(ambiguous, base &));
	/* 类值源 -> 指针：无转换（两档 0）。 */
	EXPECT_FALSE(TT_CONV(priv_derived, base *));
	EXPECT_FALSE(TT_CONV(ambiguous, base *));
	EXPECT_FALSE(TT_CONV(pub_derived, base *));
	/* 指针源 -> 类值 / 类引用：无转换（两档 0）。 */
	EXPECT_FALSE(TT_CONV(priv_derived *, base));
	EXPECT_FALSE(TT_CONV(priv_derived *, base &));
	EXPECT_FALSE(TT_CONV(priv_derived *, const base &));
	/* 指针源 -> 非 const 指针引用：prvalue 不能绑定（两档 0）。 */
	EXPECT_FALSE(TT_CONV(priv_derived *, base *&));
	/* 基础转换 / void 指针（与访问无关，两档同 std）。 */
	EXPECT_TRUE(TT_CONV(int, long));
	EXPECT_TRUE(TT_CONV(int, double));
	EXPECT_TRUE(TT_CONV(int *, void *));
	EXPECT_TRUE(TT_CONV(int *, const int *));
	EXPECT_FALSE(TT_CONV(void *, int *));
	EXPECT_FALSE(TT_CONV(int, int *));
}

/* ─────────────── 公有/虚基控制组：两档都必须判真（转换合法）───────────────
 *
 * 若风险预分类误用“保守判假”，这些合法转换会被禁掉（库内 pair/容器/
 * unique_ptr 的隐式转换 SFINAE 大面积失效），是必须钉死的回归面。 */
TEST(TypeTraitsConvertibleAccess, PublicAndVirtualBaseControlValues)
{
	EXPECT_TRUE(TT_CONV(pub_derived, base));
	EXPECT_TRUE(TT_CONV(pub_derived, const base &));
	EXPECT_TRUE(TT_CONV(pub_derived &, base &));
	EXPECT_TRUE(TT_CONV(pub_derived &, const base &));
	EXPECT_TRUE(TT_CONV(pub_derived *, base *));
	EXPECT_TRUE(TT_CONV(pub_derived *, const base *));
	EXPECT_TRUE(TT_CONV(virt_derived, base));
	EXPECT_TRUE(TT_CONV(virt_derived, const base &));
	EXPECT_TRUE(TT_CONV(virt_derived &, base &));
	EXPECT_TRUE(TT_CONV(virt_derived *, base *));
	EXPECT_TRUE(TT_CONV(virt_derived *, const base *));
	/* 目标形态分派：函数/数组目标一律判假。 */
	EXPECT_FALSE(TT_CONV(pub_derived *, base[3]));
}

/* ── is_constructible 同矩阵（访问检查同样不参与 SFINAE） ── */
TEST(TypeTraitsConvertibleAccess, IsConstructibleMatrix)
{
#if defined(CXX14_TT_CONSTRUCTIBLE)
	/* 内建精确档（与 std C++14 逐值一致）。 */
	EXPECT_FALSE(TT_CTOR(base, priv_derived));
	EXPECT_FALSE(TT_CTOR(base, priv_derived &));
	EXPECT_FALSE(TT_CTOR(const base &, priv_derived));
	EXPECT_FALSE(TT_CTOR(base &, priv_derived));
	EXPECT_FALSE(TT_CTOR(base *, priv_derived));
	EXPECT_FALSE(TT_CTOR(const base *, priv_derived *));
	EXPECT_FALSE(TT_CTOR(base, ambiguous));
	EXPECT_FALSE(TT_CTOR(const base &, ambiguous));
	EXPECT_FALSE(TT_CTOR(base *, ambiguous *));
	EXPECT_FALSE(TT_CTOR(base, prot_derived));
	EXPECT_FALSE(TT_CTOR(base *, prot_derived *));
	EXPECT_TRUE(TT_CTOR(base, pub_derived));
	EXPECT_TRUE(TT_CTOR(const base &, pub_derived));
	EXPECT_TRUE(TT_CTOR(base *, pub_derived *));
	EXPECT_TRUE(TT_CTOR(base, virt_derived));
	EXPECT_TRUE(TT_CTOR(base *, virt_derived *));
#elif defined(CXX14_TT_CLASSIC)
	/* 无内建档：类值/引用目标走拷贝构造探针或 is_convertible 近似，
	   私有/保护/歧义基类 → 假阳性优先 1；与访问无关的形态保持精确 0。 */
	EXPECT_TRUE(TT_CTOR(base, priv_derived));
	EXPECT_TRUE(TT_CTOR(base, priv_derived &));
	EXPECT_TRUE(TT_CTOR(const base &, priv_derived));
	EXPECT_FALSE(TT_CTOR(base &, priv_derived));
	EXPECT_FALSE(TT_CTOR(base *, priv_derived));
	EXPECT_TRUE(TT_CTOR(const base *, priv_derived *));
	EXPECT_TRUE(TT_CTOR(base, ambiguous));
	EXPECT_TRUE(TT_CTOR(const base &, ambiguous));
	EXPECT_TRUE(TT_CTOR(base *, ambiguous *));
	EXPECT_TRUE(TT_CTOR(base, prot_derived));
	EXPECT_TRUE(TT_CTOR(base *, prot_derived *));
	EXPECT_TRUE(TT_CTOR(base, pub_derived));
	EXPECT_TRUE(TT_CTOR(const base &, pub_derived));
	EXPECT_TRUE(TT_CTOR(base *, pub_derived *));
	EXPECT_TRUE(TT_CTOR(base, virt_derived));
	EXPECT_TRUE(TT_CTOR(base *, virt_derived *));
#endif
}

/* ── trait 形状契约：integral_constant 派生（::type/::value_type 必须保留） ── */
TEST(TypeTraitsConvertibleAccess, TraitShapeIsIntegralConstant)
{
	EXPECT_TRUE((cxx14::is_same<
	             cxx14::is_convertible<priv_derived, const base &>::type,
	             cxx14::integral_constant<
	                 bool,
	                 cxx14::is_convertible<priv_derived, const base &>::value> >::value));
	EXPECT_TRUE((cxx14::is_same<
	             cxx14::is_convertible<priv_derived, const base &>::value_type,
	             bool>::value));
	EXPECT_TRUE((cxx14::is_convertible<pub_derived, base>::type::value));
}
