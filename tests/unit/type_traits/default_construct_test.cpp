/* ===========================================================================
 * type_traits · A-R5-TT-010 回归：is_default_constructible 的 C++98 口径
 *
 * 背景（CXX14 历史比对专项 + lead 复核）：`-std=c++98` 档下
 *   struct A { const int a; };        // C++98 语言拒绝 `A x;`（uninitialized
 *                                     // const member）
 *   cxx14::is_default_constructible<A> 旧实现 = 1（错），std C++14 真值 = 0
 * GCC 的 __is_constructible 内建在 C++98 档按「值初始化」口径判定，偏松；
 * 修复改为「`new X` 默认初始化 + 析构可达」的双探针（GCC 档，平台能力宏
 * CXX14_TT_DEFAULT_CONSTRUCT_PROBE），GCC 10+ 再与内建取交。
 *
 * 黑盒铁律：只 include 公开聚合头 <cxx14/type_traits/type_traits.hpp>。
 * 断言分两段：
 *   1) 探针专属格（仅 GCC 档，能力宏守卫）：目标缺陷形态 + 数组递归；
 *   2) 全部后端稳定格（GCC 4.4.7 / 4.8.5 / 5.4 / 15.2、clang 3.4/3.8/22、
 *      MSVC 的旧近似或内建路径实测同值），作为不回归控制组。
 * 已知 B 边界（不在本文件断言，登记于 trait 注释）：GCC 探针对「基类/成员
 * 不可默认构造」的类会假阳性；GCC 4.4.7 档保留旧近似（const 成员类假阳性）。
 * =========================================================================== */

#include <cxx14/type_traits/type_traits.hpp>

#include <gtest/gtest.h>

namespace
{

/* A-R5-TT-010 目标形态：C++98 默认初始化非法（内建 C++98 档判真） */
struct dc_const_member { const int c; };
struct dc_ref_member { int &r; };

/* 常规类：有/无默认构造、私有构造/析构、抽象类、POD、union、enum */
struct dc_plain { int x; };
struct dc_with_ctor { dc_with_ctor() {} int x; };
struct dc_no_default { dc_no_default(int); };
struct dc_private_ctor
{
private:
	dc_private_ctor();
};
struct dc_private_dtor
{
private:
	~dc_private_dtor();
};
struct dc_abstract
{
	virtual void f() = 0;
};
struct dc_empty {};
struct dc_fnptr_holder { void (*f)(); };
union dc_union { int a; double b; };
enum dc_enum { dc_enum_value };

} // namespace

/* ═══════════════════════════════════════════════════════════════════════════
 * 探针专属格：GCC 档（CXX14_TT_DEFAULT_CONSTRUCT_PROBE）
 * ═══════════════════════════════════════════════════════════════════════════ */
TEST(TypeTraitsDefaultConstruct, ProbeRejectsCxx98IllFormedDefaultInit)
{
#if defined(CXX14_TT_DEFAULT_CONSTRUCT_PROBE)
	/* 目标缺陷形态：const 非类成员 / 引用成员 → std C++14 判假。 */
	EXPECT_FALSE((cxx14::is_default_constructible<dc_const_member>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<dc_ref_member>::value));
	/* 析构可达性探针：私有析构判假。 */
	EXPECT_FALSE((cxx14::is_default_constructible<dc_private_dtor>::value));
	/* 用户提供默认构造的类仍判真（探针不得把常见可构造类判假）。 */
	EXPECT_TRUE((cxx14::is_default_constructible<dc_with_ctor>::value));
	/* 数组按元素递归：定界数组真、元素不可默认构造的数组假。 */
	EXPECT_TRUE((cxx14::is_default_constructible<int[3]>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<int[2][3]>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<dc_plain[2]>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<dc_const_member[2]>::value));
#else
	/* 非 GCC 档（Clang/MSVC 内建、或未知编译器近似）不启用本探针，
	   上述形态的既有近似偏差不在本用例断言范围。 */
#endif
}

/* ═══════════════════════════════════════════════════════════════════════════
 * 跨后端稳定格：所有实测后端与 std C++14 同值（不回归控制组）
 * ═══════════════════════════════════════════════════════════════════════════ */
TEST(TypeTraitsDefaultConstruct, StdCxx14ConsistentGrid)
{
	/* 标量/指针/成员指针/枚举：可默认构造。 */
	EXPECT_TRUE((cxx14::is_default_constructible<int>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<const int>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<volatile int>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<int *>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<void (*)()>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<int dc_plain::*>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<dc_enum>::value));
	/* 类/union 形态。 */
	EXPECT_TRUE((cxx14::is_default_constructible<dc_empty>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<dc_plain>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<dc_fnptr_holder>::value));
	EXPECT_TRUE((cxx14::is_default_constructible<dc_union>::value));
	/* void / 引用 / 不定界数组 / 仅带参构造 / 抽象类 / 私有默认构造：判假。 */
	EXPECT_FALSE((cxx14::is_default_constructible<void>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<int &>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<const int &>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<int[]>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<dc_no_default>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<dc_abstract>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<dc_private_ctor>::value));
}
