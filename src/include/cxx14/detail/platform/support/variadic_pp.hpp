#ifndef _CXX14_VARIADIC_PP_HPP
#define _CXX14_VARIADIC_PP_HPP 1

// ===========================================================================
// cxx14/detail/platform/support/variadic_pp.hpp —— 可变参数模块的预处理计数分派扩展
//
// 定位
//   为「按实参个数自动分派」的调用点（如 CXX14_TYPELIST(a, b, c)）以及
//   smart_ptr 里 5~8 元新增档的宏生成，提供固定的元数表：
//     - CXX14_PP_NARG：数出实参个数（哨兵表上限 16）
//     - CXX14_DETAIL_PP_CAT / CXX14_DETAIL_PP_DISPATCH：按计数拼出编号宏并调用
//     - CXX14_DETAIL_PP_TYPENAME_n / CXX14_DETAIL_PP_CONST_PARAMS_n / CXX14_DETAIL_PP_ARG_NAMES_n /
//       CXX14_DETAIL_PP_COMMA_IF_n：n 元形参名/类型/实参名/逗号表（0~8）
//     - CXX14_TYPELIST(...)：1~8 元类型表统一入口（0 元不提供）
//
// 为什么单独成文件（与 ext_shim_variadic.hpp 同源的手法）
//   -std=c++98 -pedantic 会对**变参宏定义**本身告警（-Wvariadic-macros：
//   "anonymous variadic macros were introduced in C99"）。GCC 4.6+ / Clang
//   可用 #pragma GCC diagnostic push/ignored 就地屏蔽，但 GCC 4.4（CentOS 6
//   自带）不支持 #pragma GCC diagnostic；GCC 与 Clang 都支持
//   #pragma GCC system_header —— 它把「本文件剩余内容」当系统头处理，系统头
//   里的告警默认不报。本文件刻意不含任何 #include，所以该标记不会外溢。
//
// 使用约定
//   1) 严格标准路径仍是不依赖扩展的固定元数宏 CXX14_TYPELIST_1..8（见
//      variadic.hpp）；CXX14_TYPELIST(...) 只是便利层，仅 g++/clang++ 可用。
//   2) 本头要被 <cxx14/variadic/variadic.hpp> 在末尾（定义完 CXX14_TYPELIST_1..8 之后）
//      引入；smart_ptr 的 shared_ptr*.hpp 只借其中的 n 元表做宏生成，不展开
//      CXX14_TYPELIST(...)，因此先包含本头再包含 variadic.hpp 也合法
//      （宏只在展开点求值）。
//   3) 不提供 CXX14_TYPELIST_0 / CXX14_TYPELIST()：C++98 无法把「零实参」与
//      「一个空实参」区分开（GNU 预处理器把空调用当成 1 个空实参，计数值为 1，
//      最终在 C++ 语言层报错）；空类型表请直接写 cxx14::null_type。
//   4) 9~16 元由 CXX14_TYPELIST_9..16 显式报错（诊断含 CXX14_TYPELIST_ARITY）；
//      计数哨兵表上限 16，>16 个实参不保证诊断文本。
//   5) B 边界（对齐 docs/cxx14兼容说明.md §5.4）：**公开变参 API 的元数上限
//      统一 0~8**。本头把计数放到 16 只为让 9~16 元落到显式错误宏、给出稳定
//      诊断，不是把接口上限扩到 16；n 元形参/实参表（TYPENAME/CONST_PARAMS/
//      ARG_NAMES/COMMA_IF）也只在 0~8 档定义，供 smart_ptr 的宏生成使用。
//      变参宏本身依赖 C99/GNU 扩展：严格标准路径是固定元数宏
//      CXX14_TYPELIST_1..8（见 variadic.hpp），本头只是便利层。
// ===========================================================================

#include <cxx14/detail/platform/compiler/compiler.hpp>

/* BUG-TT-011b：GCC 4.4/4.5 的 _Pragma("GCC system_header") **不生效**（实测
 * GCC 4.4.7 对本文件的匿名变参宏定义仍报 -Wvariadic-macros），且 4.4 不支持
 * #pragma GCC diagnostic push/ignored。只有文件内直接写的
 * #pragma GCC system_header 才能把本文件剩余内容当系统头，故按版本手写。
 * GCC 4.6+/Clang/MSVC 继续走 CXX14_SYSTEM_HEADER。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
# pragma GCC system_header
#else
CXX14_SYSTEM_HEADER
#endif

/* ------------------------------------------------------------------------ */
/* 计数分派：CXX14_PP_NARG(__VA_ARGS__) -> 实参个数（1~16）                  */
/* 哨兵表必须比具名形参表多一个值，且具名形参表末位留给 n（见参考 pp.hpp 的   */
/* 同类注释：哨兵不够长时多出的实参会被当成计数本身返回）。计数上限取 16：    */
/* 1~8 元映射到真实类型表宏 CXX14_TYPELIST_1..8；9~16 元映射到显式错误宏    */
/* （诊断含 CXX14_TYPELIST_ARITY），不会静默接受超上限实参。                 */
/* ------------------------------------------------------------------------ */
/* MSVC 传统预处理器（未开 /Zc:preprocessor）的已知缺陷：把 __VA_ARGS__ 作为
   实参传给另一个宏时不会按逗号拆分，导致哨兵计数恒为 1。用恒等宏包住整个
   NARG_ 调用可强制其先按正常规则展开（GCC/Clang 结果相同，无副作用）。
   MSVC 19.51 用 /Zc:preprocessor 时两者一致；本项目不要求该开关。 */
#define CXX14_DETAIL_PP_EXPAND(_x) _x
#define CXX14_PP_NARG(...)                                                     \
	CXX14_DETAIL_PP_EXPAND(                                                \
		CXX14_PP_NARG_(__VA_ARGS__, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, \
				6, 5, 4, 3, 2, 1, 0))
#define CXX14_PP_NARG_(a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, \
					   a14, a15, a16, n, ...)                              \
	n

#define CXX14_DETAIL_PP_CAT(a, b) CXX14_DETAIL_PP_CAT_(a, b)
#define CXX14_DETAIL_PP_CAT_(a, b) a##b
#define CXX14_DETAIL_PP_DISPATCH(prefix, n) CXX14_DETAIL_PP_CAT(prefix, n)

/* ------------------------------------------------------------------------ */
/* n 元表（0~8）：供 smart_ptr 的生成宏按 CXX14_DETAIL_PP_TYPENAME_##n 等取用。      */
/* 形参统一叫 _A1.._A8 / __a1..__a8，与 GCC 源码里手写固定元数档的命名一致，  */
/* 生成的代码 reading 起来与 0~4 元逐字档同形。                              */
/* ------------------------------------------------------------------------ */
#define CXX14_DETAIL_PP_TYPENAME_0
#define CXX14_DETAIL_PP_TYPENAME_1 typename _A1
#define CXX14_DETAIL_PP_TYPENAME_2 typename _A1, typename _A2
#define CXX14_DETAIL_PP_TYPENAME_3 typename _A1, typename _A2, typename _A3
#define CXX14_DETAIL_PP_TYPENAME_4 typename _A1, typename _A2, typename _A3, typename _A4
#define CXX14_DETAIL_PP_TYPENAME_5                                                    \
	typename _A1, typename _A2, typename _A3, typename _A4, typename _A5
#define CXX14_DETAIL_PP_TYPENAME_6                                                    \
	typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6
#define CXX14_DETAIL_PP_TYPENAME_7                                                    \
	typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7
#define CXX14_DETAIL_PP_TYPENAME_8                                                    \
	typename _A1, typename _A2, typename _A3, typename _A4, typename _A5,      \
		typename _A6, typename _A7, typename _A8

#define CXX14_DETAIL_PP_CONST_PARAMS_0
#define CXX14_DETAIL_PP_CONST_PARAMS_1 const _A1& __a1
#define CXX14_DETAIL_PP_CONST_PARAMS_2 const _A1& __a1, const _A2& __a2
#define CXX14_DETAIL_PP_CONST_PARAMS_3                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3
#define CXX14_DETAIL_PP_CONST_PARAMS_4                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4
#define CXX14_DETAIL_PP_CONST_PARAMS_5                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4,        \
		const _A5& __a5
#define CXX14_DETAIL_PP_CONST_PARAMS_6                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4,        \
		const _A5& __a5, const _A6& __a6
#define CXX14_DETAIL_PP_CONST_PARAMS_7                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4,        \
		const _A5& __a5, const _A6& __a6, const _A7& __a7
#define CXX14_DETAIL_PP_CONST_PARAMS_8                                                \
	const _A1& __a1, const _A2& __a2, const _A3& __a3, const _A4& __a4,        \
		const _A5& __a5, const _A6& __a6, const _A7& __a7, const _A8& __a8

#define CXX14_DETAIL_PP_ARG_NAMES_0
#define CXX14_DETAIL_PP_ARG_NAMES_1 __a1
#define CXX14_DETAIL_PP_ARG_NAMES_2 __a1, __a2
#define CXX14_DETAIL_PP_ARG_NAMES_3 __a1, __a2, __a3
#define CXX14_DETAIL_PP_ARG_NAMES_4 __a1, __a2, __a3, __a4
#define CXX14_DETAIL_PP_ARG_NAMES_5 __a1, __a2, __a3, __a4, __a5
#define CXX14_DETAIL_PP_ARG_NAMES_6 __a1, __a2, __a3, __a4, __a5, __a6
#define CXX14_DETAIL_PP_ARG_NAMES_7 __a1, __a2, __a3, __a4, __a5, __a6, __a7
#define CXX14_DETAIL_PP_ARG_NAMES_8 __a1, __a2, __a3, __a4, __a5, __a6, __a7, __a8

#define CXX14_DETAIL_PP_COMMA_IF_0
#define CXX14_DETAIL_PP_COMMA_IF_1 ,
#define CXX14_DETAIL_PP_COMMA_IF_2 ,
#define CXX14_DETAIL_PP_COMMA_IF_3 ,
#define CXX14_DETAIL_PP_COMMA_IF_4 ,
#define CXX14_DETAIL_PP_COMMA_IF_5 ,
#define CXX14_DETAIL_PP_COMMA_IF_6 ,
#define CXX14_DETAIL_PP_COMMA_IF_7 ,
#define CXX14_DETAIL_PP_COMMA_IF_8 ,

/* ------------------------------------------------------------------------ */
/* 9~16 元：统一入口的显式错误档                                             */
/*                                                                          */
/* 计数表能数到 16，但类型表只支持 8 元。若让 9 元用例落到“未定义的              */
/* CXX14_TYPELIST_9”上，各编译器的语言层报错差异很大（GCC 报 “expected        */
/* initializer before”，Clang 报 “expected function body”，负向测试只能        */
/* 靠弱正则误命中）。这里把 9..16 都定义成同一个“会报错的占位类型”，让         */
/* 诊断信息稳定包含 CXX14_TYPELIST_ARITY（GCC/Clang/GCC 4.4 均可匹配），       */
/* 便于负向测试精确锁定“超出 8 元上限”这个原因。                              */
/*                                                                          */
/* 不定义 CXX14_TYPELIST_0：空表请写 cxx14::null_type（负例                */
/* neg_typelist_zero_macro.cpp 固化“CXX14_TYPELIST_0 不存在”）。              */
/* ------------------------------------------------------------------------ */
#define CXX14_TYPELIST_9(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_10(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_11(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_12(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_13(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_14(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_15(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8
#define CXX14_TYPELIST_16(...) CXX14_TYPELIST_ARITY_ERROR__ONLY_1_TO_8

/* ------------------------------------------------------------------------ */
/* 统一入口：CXX14_TYPELIST(a, b, c) == CXX14_TYPELIST_3(a, b, c)            */
/* 1~8 元；0 元不提供（空表写 cxx14::null_type）；9~16 元命中上面的显式       */
/* 错误宏并报出 CXX14_TYPELIST_ARITY；>16 个实参超出计数哨兵表上限，计数      */
/* 结果无意义（同样编译失败，但不承诺诊断文本）。                            */
/* ------------------------------------------------------------------------ */
/* 同上的 MSVC 传统预处理器适配：__VA_ARGS__ 直接作为 CXX14_TYPELIST_n 的实参
   时也不会拆分，故整个「按计数分派 + 调用」表达式外面再加恒等宏强制展开。 */
#define CXX14_TYPELIST(...)                                                    \
	CXX14_DETAIL_PP_EXPAND(                                                \
		CXX14_DETAIL_PP_DISPATCH(CXX14_TYPELIST_,                       \
					 CXX14_PP_NARG(__VA_ARGS__))(__VA_ARGS__))

#endif // _CXX14_VARIADIC_PP_HPP
