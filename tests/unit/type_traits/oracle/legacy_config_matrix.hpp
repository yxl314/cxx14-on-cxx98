#ifndef CXX14_TESTS_TT_LEGACY_CONFIG_MATRIX_HPP
#define CXX14_TESTS_TT_LEGACY_CONFIG_MATRIX_HPP 1

/* ===========================================================================
 * type_traits · 「无现代内建、无表达式 SFINAE」档（GCC 4.4–4.9 类）编译期矩阵
 * （task-132）
 *
 * 该档位是 copy_construct_probe 的**乐观判真**分支（type_traits.hpp 的
 * `#else : true_type`），默认现代后端完全不会实例化它 → 变异 020 等位点
 * 在默认配置下是等价变异。本矩阵在 classic_config_test.cpp 的模拟配置下
 * 把文档化的 B 类近似固化为断言：
 *   - 无表达式 SFINAE 时私有拷贝构造乐观判真（错误方向=假阳性，docs 已登记）；
 *   - copyable/标量拷贝构造判真；
 *   - void/函数等不可引用类型的 copy 族判假（若 is_referenceable 被改错，
 *     这里会在编译期爆炸——正是变异 040 的捕杀点）。
 * 可移植性：仅当 CONSTRUCTIBLE 与 CONSTRUCT_EXPR_SFINAE 都未定义时启用。
 * =========================================================================== */

#if !defined(CXX14_TT_CONSTRUCTIBLE) && !defined(CXX14_TT_CONSTRUCT_EXPR_SFINAE)
/* 乐观判真分支（文档化 B 类假阳性边界：C++98 无法判定私有拷贝构造访问性）。 */
CXX14_STATIC_ASSERT(
	(cxx14::is_copy_constructible<tt_static_matrix::no_copy>::value),
	tt_legacy_ctor_1);
CXX14_STATIC_ASSERT(
	(cxx14::is_copy_constructible<tt_static_matrix::base_priv_copy>::value),
	tt_legacy_ctor_2);
CXX14_STATIC_ASSERT(
	(cxx14::is_copy_constructible<tt_static_matrix::copyable>::value),
	tt_legacy_ctor_3);
CXX14_STATIC_ASSERT(
	(cxx14::is_copy_constructible<int>::value), tt_legacy_ctor_4);
/* 不可引用类型：copy 族必须判假（内部 is_referenceable 守卫；变异 040 会把
 * void 送进 `const void&` 的引用构造 → 本 TU 编译失败 = 变异被杀）。 */
CXX14_STATIC_ASSERT(
	(!cxx14::is_copy_constructible<void>::value), tt_legacy_ctor_5);
CXX14_STATIC_ASSERT(
	(!cxx14::is_copy_constructible<tt_static_matrix::fn0>::value),
	tt_legacy_ctor_6);
CXX14_STATIC_ASSERT(
	(!cxx14::is_copy_assignable<void>::value), tt_legacy_ctor_7);
/* 无内建 is_convertible 近似路径的正反例（与默认矩阵等价的基础语义）。 */
CXX14_STATIC_ASSERT(
	(cxx14::is_convertible<int, long>::value), tt_legacy_conv_1);
CXX14_STATIC_ASSERT(
	(!cxx14::is_convertible<void *, int *>::value), tt_legacy_conv_2);
#endif /* 无 CONSTRUCTIBLE 且无表达式 SFINAE */

#endif /* CXX14_TESTS_TT_LEGACY_CONFIG_MATRIX_HPP */
