/* ===========================================================================
 * type_traits · is_convertible/is_constructible 访问检查矩阵（A-R4-TRAITS-001）
 *
 * 缺陷背景（第四轮 A 类，P2）：
 *   `is_convertible<私有/保护/歧义派生类, 指向基类的引用/指针>` 在 cxx14 下
 *   是**硬编译错误**（`type_traits.hpp` 的 C++98 尺寸探针 `char test(To)` +
 *   `declval<From>()` 触发不可访问/歧义基类），std 结果为 0（可判定）。
 *   根因：`is_convertible_builtin_select` 只对“类值目标”走 `__is_convertible`
 *   内建，类引用/指针目标落入旧表达式探针；而 C++98 的访问/歧义检查不参与
 *   SFINAE（GCC 4.4–12 实测硬错误）。
 *
 * 修复契约（docs/test-contract/type_traits.md §2.2/§7 #10）：
 *   「访问检查不参与 SFINAE 的形态改为假阳性优先，**绝对不硬错误**」。
 *   - 有 `__is_convertible` 内建（GCC 13+/Clang 的 `__is_convertible`、
 *     MSVC 的 `__is_convertible_to`，宏 CXX14_TT_IS_CONVERTIBLE）→ **所有**
 *     目标形态走内建：访问检查参与判定，语义与 std::is_convertible 逐值一致；
 *   - 无内建（GCC 4.4–12、老 Clang）→ 访问风险形态（私有/保护/歧义基类到
 *     基类引用/指针、类值目标）**不实例化**转换探针，直接假阳性优先判真
 *     （std 判 0 的形态判 1），保证不再硬错误；非风险形态保持原探针精度。
 *
 * 本 TU 的断言按**能力宏分档**（库头把 CXX14_TT_* 定义为编译器能力宏，
 * 测试允许按能力分档，见 detail/platform/compiler/type_traits_probe.hpp）：
 *   - `CXX14_TT_IS_CONVERTIBLE` / `CXX14_TT_CONSTRUCTIBLE`：内建精确档，
 *     期望 = C++14 std 值（本机 g++15.2/clang++22 与 `-std=c++14` 对拍）；
 *   - `CXX14_TT_CLASSIC`（无内建的保守近似档）：期望 = 假阳性优先近似值
 *     （本机 g++4.4.7/5.4/9.5 `-std=c++98` 实测，三端逐值一致）；
 *   - 两者皆无的未知编译器：不做断言（残余边界：无 `__is_base_of` 内建时
 *     无法做访问无关的基类关系预判；文档登记）。
 *
 * 覆盖矩阵（4 种继承形态 × 目标形态 × {is_convertible, is_constructible}）：
 *   继承：私有 / 保护 / 歧义（双路径）/ 虚基（对照） + 公有派生控制组；
 *   目标：类值、`const T&`、`T&`、`volatile T&`、`const volatile T&`、
 *         `T*`、`const T*`、`volatile T*`、`T* const&`、`T*&`；
 *   源：值 / 左值引用 / 指针（含 const 指针）。
 * =========================================================================== */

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

/* ─────────────── 引用目标：私有/保护/歧义基类（A-R4-TRAITS-001 核心）───────
 *
 * 修复前这些形态在 GCC 15 / Clang 22 / GCC 4.4 三端全部**硬编译错误**
 * （探针内 `declval<From>()` 绑定 `const base&` 触发访问/歧义检查）。
 * 修复后：内建档精确判 0（=std），无内建档假阳性优先判 1（绝不硬错误）。 */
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

/* ─────────────── 类值目标：私有/保护/歧义基类 ──────────────────────────────
 *
 * 类值目标在旧实现里经“同型/派生源分派”走拷贝构造探针；无内建时该分派的
 * 基类关系判定用库内 is_base_of 探针 → 私有/歧义基类同样硬错误（g++ 4.4/
 * 5.4/9.5 实测）。修复后：内建档精确 0；无内建档拷贝构造可访问即假阳性判 1。 */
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

/* ─────────────── 指针目标：私有/保护/歧义基类 ───────────────────────────────
 *
 * `priv_derived* -> base*` 的派生到基类指针转换同样受访问/歧义检查约束：
 * 修复前 GCC 15/4.4 硬错误；修复后内建档 0，无内建档假阳性 1。 */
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
	/* 目标形态分派（BUG-TT-008 回归）：函数/数组目标一律判假。 */
	EXPECT_FALSE(TT_CONV(pub_derived *, base[3]));
}

/* ─────────────── is_constructible 同矩阵（访问检查同样不参与 SFINAE）────────
 *
 * 无内建档的 is_constructible 走 constructible1_approx（目标类值 → 拷贝构造
 * 探针；目标引用 → is_convertible）。修复前 `is_constructible<base, priv_derived>`
 * 在 GCC 4.4/5.4/9.5 上同样硬错误；修复后假阳性优先、不再硬错误。 */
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

/* ─────────────── trait 形状契约：integral_constant 派生（::type/::value_type）──
 *
 * `is_convertible` 曾因直接继承 value 载体而丢失 `::type`（unary_test.cpp
 * 抓到过）；内建/回退两条分派路径都必须保持 integral_constant 的公开形状。 */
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
