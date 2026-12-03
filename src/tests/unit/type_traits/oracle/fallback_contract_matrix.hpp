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

#endif /* CXX14_TESTS_TT_FALLBACK_CONTRACT_MATRIX_HPP */
