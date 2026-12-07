#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_COMPILER_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_COMPILER_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/compiler.hpp —— 编译器设施统一封装（P4a 总入口）
//
// 目的
//   本库主体是「C++14 语义、C++98 语法」的移植：源码大量直接使用 GCC/Clang
//   扩展（__attribute__ / __builtin_* / __typeof__ / __alignof__ / __extension__
//   / #pragma GCC ...）。MSVC 19.51（VS2022，x64/x86，/std:c++14）没有这些
//   拼写，但每项都有等价设施。P4a 起这些差异全部收进 detail/platform/compiler/
//   编译器轴，业务头只使用归一化宏（见方案 §规则与 §迁移步骤 5）。
//
// 轴内分工（本文件只是总伞头，具体实现分文件）：
//   version.hpp     编译器族补全（KNOWN）与版本号（VERSION）
//   traits.hpp      能力宏（HAS_ALIGNOF / HAS_ALIGNAS / HAS_BUILTIN_IS_CLASS /
//                   HAS_RTTI）
//   attributes.hpp  声明/类型属性与语法扩展（ALIGNAS / ALIGNOF / NORETURN /
//                   FORCE_INLINE / NOINLINE / PURE / CONST / ATTRIBUTE_* /
//                   EXTENSION / TYPEOF / PRAGMA / SYSTEM_HEADER）
//   builtins.hpp    __has_builtin（HAS_BUILTIN）与 __builtin_* 等价物
//                   （LIKELY/UNLIKELY/EXPECT/ASSUME/UNREACHABLE/ABORT/MEMSET/
//                   CEIL/CONSTANT_P/CLZ/CLZL/CTZL/POPCOUNTL）
//   编译器**族**（MSVC/Clang/GNU/其它）由 detail/platform/detect.hpp 统一探测，
//   输出 CXX14_COMPILER_MSVC / _CLANG / _GNU / _OTHER（本轴只消费，不重复
//   定义原始族宏）。
//
// 使用约定
//   1) 本头是 detail 内部设施，不承诺 ABI/接口兼容；只允许库头包含。
//   2) 使用前后**不要**再手写 __attribute__/__declspec/__builtin_*；改用这里的
//      宏，这样新增编译器后端只改平台层 compiler 轴。
//   3) 宏名统一 CXX14_ 前缀；个别带 CXX14_DETAIL_ 前缀的只在编译期折叠用。
//   4) 本头不定义任何 C++ 类型/函数接口（MSVC 分支的 C 库头与其辅助函数只为
//      给宏提供等价实现），对 C++98 调用方无侵入。
//   5) 不覆盖/不清理宿主宏；MSVC 分支需要 <cstring>/<cmath>/<cstdlib> 提供
//      memset/ceil/abort，故在这些后端上多拉三个 C 标准头（GNU 分支零额外
//      依赖，保持 C++98 老环境干净）。
//   6) 旧 include 路径 <cxx14/detail/compiler/compiler.hpp> 的兼容转发已在 P6b
//      删除；业务头直接包含本平台层路径。
//
// 兼容性（P1 → P4a 迁移口径）
//   * 全部宏名/展开值/放置位置与 P1 前逐字一致（P4a 已用 -dM 全宏对比验证）；
//   * 旧头对 clang-cl 同时给 MSVC=1/CLANG=1，P1 的 detect.hpp 采「唯一编译器
//     ID」（clang-cl → MSVC=1/CLANG=0），P4a 沿用；全库无 CXX14_COMPILER_CLANG
//     调用点，无行为差异。
// ===========================================================================

#include <cxx14/detail/platform/detect.hpp>
#include <cxx14/detail/platform/compiler/version.hpp>
#include <cxx14/detail/platform/compiler/traits.hpp>
#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/compiler/diagnostics.hpp>
#include <cxx14/detail/platform/compiler/attributes.hpp>
#include <cxx14/detail/platform/compiler/builtins.hpp>

#endif // _CXX14_DETAIL_PLATFORM_COMPILER_COMPILER_HPP
