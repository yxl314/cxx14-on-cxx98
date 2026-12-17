// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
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

/* ---------------------------------------------------------------------------
 * 版本阈值能力宏（唯一 owner；公共头禁止直写版本比较）
 *
 * 命名：CXX14_COMPILER_<FAMILY>_(BEFORE_<VERSION>|AT_LEAST_<VERSION>)；
 * <FAMILY> 只可能匹配到对应编译器族（在别的族上恒 0），<VERSION> 是
 * CXX14_COMPILER_VERSION 口径的千位阈值。公共头按这些能力宏选择「已知编译器
 * 缺陷/语法差异」的定点适配，不再出现 CXX14_COMPILER_VERSION / 编译器族判断。
 * 新增阈值一律在此登记并注释触发原因。
 * ------------------------------------------------------------------------- */

/* GCC < 4.5：container/priority_queue.hpp 的 system_header 定点屏蔽（见该头注释）。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4005
# define CXX14_COMPILER_GNU_BEFORE_4005 1
#else
# define CXX14_COMPILER_GNU_BEFORE_4005 0
#endif

/* GCC < 4.6：多模块 -Wstrict-aliasing 误报需要定点 system_header（GCC 4.6+ 修复）。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
# define CXX14_COMPILER_GNU_BEFORE_4006 1
#else
# define CXX14_COMPILER_GNU_BEFORE_4006 0
#endif

/* GCC < 4.7：C++98 扩展类型的 -Wlong-long/-pedantic 抑制档（compiler/types.hpp、
 * platform/support/pre47_compat.hpp 的定点适配）。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4007
# define CXX14_COMPILER_GNU_BEFORE_4007 1
#else
# define CXX14_COMPILER_GNU_BEFORE_4007 0
#endif

/* GCC >= 4.6：支持 #pragma GCC diagnostic push/pop（compiler/diagnostics.hpp、
 * compiler/types.hpp 的诊断窗口档）。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 4006
# define CXX14_COMPILER_GNU_AT_LEAST_4006 1
#else
# define CXX14_COMPILER_GNU_AT_LEAST_4006 0
#endif

/* GCC < 5.0：成员指针精确探针不可用（g++ 4.4.7 硬错/老 GCC 语义偏差），
 * functional 的调用探针退化为门控-only 保守档。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 5000
# define CXX14_COMPILER_GNU_BEFORE_5000 1
#else
# define CXX14_COMPILER_GNU_BEFORE_5000 0
#endif

/* GCC >= 12.0：__atomic_* 的 -Wmaybe-uninitialized 行为差异（atomic 后端定点适配）。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 12000
# define CXX14_COMPILER_GNU_AT_LEAST_12000 1
#else
# define CXX14_COMPILER_GNU_AT_LEAST_12000 0
#endif

/* GCC >= 14：-Wmismatched-new-delete 对「类级 operator delete 但无类级
 * operator new」的类型在 new 表达式处报分配/释放不匹配（move/rvalue 的
 * 堆搬移实例化点）。该类型缺陷的**诊断归属是用户的 new/delete 定义点**，
 * 库头只是模板实例化点，故在库头定点抑制（GCC 11 引入该告警，14 起在
 * -O0 也触发；14 以下保守不抑制）。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 14000
# define CXX14_COMPILER_GNU_AT_LEAST_14000 1
#else
# define CXX14_COMPILER_GNU_AT_LEAST_14000 0
#endif

/* 宿主语言标准版本宏按「纯 C++98 单标准」政策不提供：C++11/14 编译器只作为
 * 「C++98 编译器」使用；库头/门禁禁止基于 __cplusplus / _MSVC_LANG 的预处理分支，
 * 编译器差异只保留平台层宏。 */

#endif // CXX14_DETAIL_PLATFORM_COMPILER_VERSION_HPP
