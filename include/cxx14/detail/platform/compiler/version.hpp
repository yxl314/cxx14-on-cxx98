#ifndef CXX14_DETAIL_PLATFORM_COMPILER_VERSION_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_VERSION_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/version.hpp —— 编译器族/版本号（P4a）
//
// 平台层差异优化方案 P4a：把「编译器版本判断」从 detail/compiler/compiler.hpp
// 收进 detail/platform/compiler/（方案 §迁移步骤 5：__attribute__、
// __has_builtin、版本判断收进 platform/compiler）。
//
// 边界：
//   * 编译器**族**（MSVC / Clang / GNU / 其它）由 detail/platform/detect.hpp
//     统一探测并给出归一化宏 CXX14_COMPILER_MSVC / _CLANG / _GNU / _OTHER；
//     本文件不重复定义这些宏，只在其上补充「派生量」（KNOWN / VERSION）。
//   * 版本号必须读书写器的原始版本宏（_MSC_VER / __clang_major__ /
//     __GNUC__），这是 compiler 轴后端被允许的原始宏/内建范围（方案 §规则：
//     compiler/ 等轴后端可含系统头、属性、内建；原始编译器事实在 detect 与
//     该轴后端内收口，业务头/select/ 不出现）。
//
// CXX14_COMPILER_VERSION 取值口径（与 P1 前的 detail/compiler/compiler.hpp
// **完全一致**，保持兼容）：
//   MSVC  → _MSC_VER（如 1951）
//   Clang → __clang_major__ * 1000 + __clang_minor__（如 21001）
//   GNU   → __GNUC__ * 1000 + __GNUC_MINOR__（如 15002）
//   其它  → 0
// 顺序有意：MSVC 优先（clang-cl 同时定义 _MSC_VER/__clang__，按 MSVC 工具链
// 对待，取 _MSC_VER），与旧头逐字一致。
//
// 兼容性说明：旧 detail/compiler/compiler.hpp 对 clang-cl 同时定义
// CXX14_COMPILER_MSVC=1 与 CXX14_COMPILER_CLANG=1；P1 的 detect.hpp 采用
// 「唯一编译器 ID」分类（clang-cl → MSVC=1、CLANG=0），P4a 沿用 detect 口径。
// 全库没有调用点读取 CXX14_COMPILER_CLANG（P4a 已扫描确认），故无行为差异；
// 若未来需要「Clang 方言」判断，用 CXX14_HAS_BUILTIN/CXX14_COMPILER_ID 而非
// 品牌宏。
// ===========================================================================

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

/* 宿主 C++ 语言标准版本宏已按「纯 C++98 单标准」政策**删除**：
 * 本库只提供 C++98 语义实现，C++11/14 编译器只作为「C++98 编译器」使用，
 * 不存在消费方言分支，故不再需要语言版本归一化宏（原 CXX14_LANG_VERSION）。
 * 库头/门禁禁止出现基于 __cplusplus / _MSVC_LANG / CXX14_LANG_VERSION 的
 * 预处理分支（tools/platform_guard.py R6），编译器差异只保留平台层宏。 */

#endif // CXX14_DETAIL_PLATFORM_COMPILER_VERSION_HPP
