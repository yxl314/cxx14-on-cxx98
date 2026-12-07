#ifndef CXX14_TESTS_TT_FALLBACK_CONTRACT_MATRIX_HPP
#define CXX14_TESTS_TT_FALLBACK_CONTRACT_MATRIX_HPP 1

/* ===========================================================================
 * type_traits · 无现代内建后端（fallback）编译期契约断言矩阵（task-132）
 *
 * 目的：现代 GCC/Clang 默认后端走 `__is_convertible`/`__is_constructible`
 * 内建精确路径，模板近似路径（N1/N2 修复的表达式 SFINAE、拷贝构造探针、
 * 同型源分派、目标形态分派）在默认配置下是**预处理器未编译/未实例化**代码，
 * 运行时 EXPECT 与默认矩阵都杀不死这些位点的变异。本 TU 先包含系统头（保
 * `__has_builtin` 可用），再 `#undef __has_builtin` 后包含库头，模拟
 * 「无 __has_builtin 的 GCC 5–9 档」配置（CXX14_TT_CLASSIC 仍启用、
 * CXX14_TT_CONSTRUCTIBLE/CONVERTIBLE 不启用、表达式 SFINAE 启用），
 * 让近似路径真实编译并固化为编译期断言。
 *
 * 说明：这是测试侧的后端能力矩阵模拟（库头文档把 CXX14_TT_* 定义为
 * 编译器能力宏、明确允许测试按能力分档），不修改库实现。
 * 期望值：本机模拟配置 + C++14 std:: 参考程序核对；可移植性由能力宏守卫：
 *   - 精确近似断言仅在 CXX14_TT_CONSTRUCT_EXPR_SFINAE（GCC 5.x 档）成立；
 *   - 保守近似档（GCC 4.4.7 / 老 Clang）不启用这些断言，避免跨机假红。
 * =========================================================================== */

#include "static_contract_matrix.hpp" /* 共享类型 + A 类默认矩阵 */

namespace tt_fallback_matrix
{

/* 转换运算符返回私有拷贝基类的左值引用：无内建时构造/转换近似会判真
 * （文档化 B 类假阳性边界，见 type_traits.hpp is_convertible 注释）。 */
struct conv_to_priv_base_lref2
{
	operator tt_static_matrix::priv_base &() const;
};
/* 转换运算符返回抽象类左值引用：复用 static_contract_matrix.hpp 的
 * conv_to_abstract_lref（同一 using 作用域内不得重复定义，否则未限定名二义）。 */

/* A-R4-TRAITS-001 回归：私有继承 + 歧义继承（两条公有路径）派生类。
   无 __is_convertible 内建的 C++98 探针在“派生→基类的引用/指针/类值”
   转换上会触发访问/歧义硬错误，修复后按假阳性优先判定（见下方断言）。 */
struct priv_base2
{
	int m;
};
struct priv_derived2 : private priv_base2
{
};
struct amb_left2 : priv_base2
{
};
struct amb_right2 : priv_base2
{
};
struct amb_derived2 : amb_left2, amb_right2
{
};

} // namespace tt_fallback_matrix

using namespace tt_fallback_matrix;

#if defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE)
/* 表达式 SFINAE 精确档（GCC 5.x）：私有拷贝构造 = 假；同型源走拷贝探测。 */
CXX14_STATIC_ASSERT(
	(!cxx14::is_copy_constructible<tt_static_matrix::no_copy>::value),
	tt_fb_ctor_1);
CXX14_STATIC_ASSERT(
	(!cxx14::is_copy_constructible<tt_static_matrix::base_priv_copy>::value),
	tt_fb_ctor_2);
CXX14_STATIC_ASSERT(
	(cxx14::is_copy_constructible<tt_static_matrix::copyable>::value),
	tt_fb_ctor_3);
/* 同型/派生源分派（变异 021/033 会把 same_source 判错，退化成引用探针）。 */
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<tt_static_matrix::derived_priv_copy,
	                        tt_static_matrix::base_priv_copy>::value),
	tt_fb_conv_1);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<tt_static_matrix::no_copy &,
	                        tt_static_matrix::no_copy>::value),
	tt_fb_conv_2);
/* 跨类型源分派（变异 022 把 is_class<From> 的 && 翻成 ||，会误走拷贝探测）：
 * int -> 只有转换构造函数、私有拷贝构造的类：无内建近似判真（B 类假阳性
 * 边界，与 std 不同，登记于 docs/oracle 已知差异）。 */
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<int, tt_static_matrix::from_int_priv_copy>::value),
	tt_fb_conv_3);
/* 不相关类经转换运算符到私有拷贝左值引用：近似判真（B 类假阳性边界）；
 * 变异 023 会把 is_base_of 的 && 翻成 || 误走拷贝探测。 */
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<conv_to_priv_base_lref2,
	                       tt_static_matrix::priv_base>::value),
	tt_fb_conv_4);
#endif /* CXX14_TT_CONSTRUCT_EXPR_SFINAE */

#if !defined(CXX14_TT_IS_CONVERTIBLE)
/* 无 __is_convertible 内建：目标形态分派必须挡住抽象类按值目标
 * （变异 032 把 is_array&&is_abstract 组合翻错后，会退回按值探针）。 */
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<conv_to_abstract_lref,
	                        tt_static_matrix::abstract>::value),
	tt_fb_conv_5);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<int, tt_static_matrix::abstract>::value),
	tt_fb_conv_6);
/* 无内建时非类目标仍走尺寸探针：基础正反例（与默认矩阵等价）。 */
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<int, long>::value), tt_fb_conv_7);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<void *, int *>::value), tt_fb_conv_8);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<tt_static_matrix::derived,
	                        tt_static_matrix::derived &>::value),
	tt_fb_conv_9);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_static_matrix::conv_to_base_lref,
	                       tt_static_matrix::base &>::value),
	tt_fb_conv_10);
#endif /* !CXX14_TT_IS_CONVERTIBLE */

#if !defined(CXX14_TT_IS_CONVERTIBLE) && defined(CXX14_TT_CLASSIC)
/* A-R4-TRAITS-001 回归（无 __is_convertible 内建 + 有经典集内建档）：
   私有/歧义基类到基类的**引用/指针/类值**转换在修复前是硬编译错误
   （C++98 的访问/歧义检查不参与 SFINAE）；修复后按契约 §2.2/§7 #10
   「假阳性优先、绝不硬错误」判定为真。非风险形态（值→非 const 左值引用、
   指针→类值等）保持精确假，公有/虚基控制组判真。 */
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_fallback_matrix::priv_derived2,
	                        const tt_fallback_matrix::priv_base2 &>::value),
	tt_fb_conv_access_1);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_fallback_matrix::priv_derived2 &,
	                        tt_fallback_matrix::priv_base2 &>::value),
	tt_fb_conv_access_2);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_fallback_matrix::priv_derived2 *,
	                        const tt_fallback_matrix::priv_base2 *>::value),
	tt_fb_conv_access_3);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_fallback_matrix::priv_derived2,
	                        tt_fallback_matrix::priv_base2>::value),
	tt_fb_conv_access_4);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_fallback_matrix::amb_derived2,
	                        const tt_fallback_matrix::priv_base2 &>::value),
	tt_fb_conv_access_5);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_fallback_matrix::amb_derived2 *,
	                        tt_fallback_matrix::priv_base2 *>::value),
	tt_fb_conv_access_6);
CXX14_STATIC_ASSERT(
	(cxx14::is_constructible<tt_fallback_matrix::priv_base2,
	                         tt_fallback_matrix::priv_derived2>::value),
	tt_fb_ctor_access_1);
/* 非风险形态保持精确假（防止“保守判真”扩大化）。 */
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<tt_fallback_matrix::priv_derived2,
	                         tt_fallback_matrix::priv_base2 &>::value),
	tt_fb_conv_access_7);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<tt_fallback_matrix::priv_derived2 *,
	                         tt_fallback_matrix::priv_base2>::value),
	tt_fb_conv_access_8);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<tt_fallback_matrix::priv_derived2 *,
	                         tt_fallback_matrix::priv_base2 *&>::value),
	tt_fb_conv_access_9);
/* 公有/虚基控制组：合法转换必须判真（否则库内 SFINAE 大面积失效）。 */
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_static_matrix::derived,
	                        const tt_static_matrix::base &>::value),
	tt_fb_conv_access_10);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_static_matrix::derived *,
	                        const tt_static_matrix::base *>::value),
	tt_fb_conv_access_11);
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<tt_static_matrix::derived,
	                        tt_static_matrix::base>::value),
	tt_fb_conv_access_12);
#endif /* !CXX14_TT_IS_CONVERTIBLE && CXX14_TT_CLASSIC */

#endif /* CXX14_TESTS_TT_FALLBACK_CONTRACT_MATRIX_HPP */
