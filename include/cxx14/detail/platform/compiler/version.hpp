#ifndef CXX14_DETAIL_PLATFORM_COMPILER_VERSION_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_VERSION_HPP 1

// cxx14/detail/platform/compiler/version.hpp —— 编译器族/版本号派生量
//
// 编译器族（MSVC / Clang / GNU / 其它）由 detail/platform/detect.hpp 统一探测并
// 给出 CXX14_COMPILER_* 归一化宏；本文件不重复定义，只补充派生量 KNOWN / VERSION。
// 原始版本宏（_MSC_VER / __clang_major__ / __GNUC__）只允许出现在 detect 与该轴
// 后端内，业务头/select/ 不出现。
//
// CXX14_COMPILER_VERSION 口径：
//   MSVC  → _MSC_VER
//   Clang → __clang_major__ * 1000 + __clang_minor__
//   GNU   → __GNUC__ * 1000 + __GNUC_MINOR__
//   其它  → 0
// 顺序有意：clang-cl 同时定义 _MSC_VER/__clang__，按 MSVC 工具链对待（取 _MSC_VER）。
// 需要「Clang 方言」判断时用 CXX14_HAS_BUILTIN/CXX14_COMPILER_ID，不用品牌宏。

#include <cxx14/detail/platform/detect.hpp>

/* 是否属于本库已适配的三族后端（GNU/Clang/MSVC）。 */
#if CXX14_COMPILER_MSVC || CXX14_COMPILER_CLANG || CXX14_COMPILER_GNU
# define CXX14_COMPILER_KNOWN 1
#else
# define CXX14_COMPILER_KNOWN 0
#endif

/* 编译器版本号（口径见文件头）。 */
#if CXX14_COMPILER_MSVC
# define CXX14_COMPILER_VERSION _MSC_VER
#elif CXX14_COMPILER_CLANG
# define CXX14_COMPILER_VERSION (__clang_major__ * 1000 + __clang_minor__)
#elif CXX14_COMPILER_GNU
# define CXX14_COMPILER_VERSION (__GNUC__ * 1000 + __GNUC_MINOR__)
#else
# define CXX14_COMPILER_VERSION 0
#endif

/* 宿主语言标准版本宏按「纯 C++98 单标准」政策不提供：C++11/14 编译器只作为
 * 「C++98 编译器」使用；库头/门禁禁止基于 __cplusplus / _MSVC_LANG 的预处理分支，
 * 编译器差异只保留平台层宏。 */

#endif // CXX14_DETAIL_PLATFORM_COMPILER_VERSION_HPP
