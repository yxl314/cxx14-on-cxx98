
// ===========================================================================
// cxx14/detail/platform/support/cxx98_vocab.hpp —— GCC 词汇兼容宏（C++98 标准库中立）
//
// 背景（深度扫描发现）：GCC 6.4 的容器/指针源码里保留了 libstdc++ 的
// **词汇宏**：
//   * 异常宏：__try / __catch / __throw_exception_again（libstdc++ 在
//     <bits/exception_defines.h> 里定义，C++98 下映射到 try/catch/throw）；
//   * 概念检查宏：__glibcxx_class_requires / __glibcxx_class_requires2 /
//     __glibcxx_function_requires（release 构建下为空；定义在 libstdc++ 的
//     <bits/c++config.h> / <bits/stl_concept_checks.h>）；
//   * 调试断言：__glibcxx_assert / _GLIBCXX_DEBUG_PEDASSERT。
// 本库是「C++98 标准库中立」的：宿主若用 libc++ / MSVC STL / 自研标准库，
// 这些由 libstdc++ 提供的宏并不存在 → 源码编译失败（libc++ 21 C++03 实测）。
// 故由本头**自备**同一语义的兼容定义：
//   * 宿主已定义（典型：libstdc++）→ `#ifndef` 不覆盖，行为与宿主一致；
//   * 宿主未定义 → 提供与 libstdc++ release 构建等价的空宏/异常映射。
//
// 摆放要求：本头必须在**标准库头之后**被包含（先让宿主配置宏就位，避免
// 我们定义后宿主再定义导致 -Wbuiltin-macro-redefined / 重定义告警）；因此
// 本头自身先 `#include <cstddef>` 拉入宿主配置，随后只用 `#ifndef` 补齐。
//
// B 类边界（对齐 docs/cxx14兼容说明.md §7 / §12；B = 部分可模拟，边界显式）
//   * 本头是**内部词汇兼容层**，不属于 C++11/14 公共接口面：它只把 GCC 源码
//     里使用的 libstdc++ 词汇宏（__try/__catch/__glibcxx_* 断言与概念检查）
//     映射成 C++98 等价物，不提供 constexpr/noexcept/初始化列表等任何 C++11
//     语法设施，也不冒充标准库类型（红线 §12.7）。
//   * 宿主已定义同名宏时不覆盖（行为与宿主一致）；未定义时按 libstdc++
//     release 构建语义补空宏/异常映射 —— 这是“宿主词汇对齐”，不是语义模拟。
//   * __glibcxx_* 前缀名是 GCC 源码词汇，只供移植代码逐字保留 token；
//     不要在本库公共头/用户代码里新引它们。
//
// 变参宏定义会触发 `-std=c++98 -pedantic` 的 -Wvariadic-macros；本头标
// `#pragma GCC system_header`（GCC/Clang 均支持；GCC 4.4 也支持），把告警
// 限制在本文件内（与 detail/ext_shim_variadic.hpp 同一手法）。
// ===========================================================================
//
// 故意**没有 include guard**（BUG-CXX14-003 修复，task-127）：本头是「词汇宏
// 窗口负载头」——公开模块聚合头窗口（cxx98_vocab_begin/end.hpp）内每次都需要
// 按窗口重放 `#ifndef` 补齐逻辑（同一手法见 ext_shim_end.hpp / debug_pedassert.hpp）。
// 每次重放都只补宿主未定义的宏，不会覆盖宿主定义；窗口结束后由 begin/end 配对
// 恢复（GNU 宿主由 libstdc++ 自身永久提供这些宏，窗口不启用、行为不变）。

#include <cstddef>

#include <cxx14/detail/platform/compiler/compiler.hpp>

/* BUG-TT-011b：GCC 4.4/4.5 的 _Pragma("GCC system_header") 不生效（实测
 * GCC 4.4.7 对本文件的匿名变参宏定义仍报 -Wvariadic-macros），且 4.4 不支持
 * diagnostic push/ignored；只有文件内直接写的 #pragma GCC system_header 才
 * 能把本文件剩余内容当系统头。GCC 4.6+/Clang/MSVC 继续走 CXX14_SYSTEM_HEADER。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
# pragma GCC system_header
#else
CXX14_SYSTEM_HEADER
#endif

// ---------------------------------------------------------------------------
// 1. 异常词汇宏（GCC: <bits/exception_defines.h>）
//    -fno-exceptions 时与 libstdc++ 一致：__try 退化为 if(true)，catch 分支
//    编译期丢弃（__throw_exception_again 为空）。当前库整体仍要求异常支持
//    （文档化边界），但保留该退化形态与 GCC 原文一致。
//    异常开启探测：GCC/Clang 定义 __EXCEPTIONS；MSVC 在 /EH 下定义 _CPPUNWIND
//    （无 __EXCEPTIONS），两者都要认，否则 MSVC 上重置/重抛路径会被错误丢弃。
// ---------------------------------------------------------------------------
#ifndef __try
# if CXX14_COMPILER_HAS_EXCEPTIONS
#  define __try try
#  define __catch(X) catch (X)
#  define __throw_exception_again throw
# else
#  define __try if (true)
#  define __catch(X) if (false)
#  define __throw_exception_again
# endif
#endif
#ifndef __catch
# define __catch(X) catch (X)
#endif
#ifndef __throw_exception_again
# define __throw_exception_again throw
#endif

// ---------------------------------------------------------------------------
// 2. 概念检查宏（GCC: <bits/c++config.h> / <bits/stl_concept_checks.h>；
//    release 构建下全部展开为空）
// ---------------------------------------------------------------------------
#ifndef __glibcxx_assert
# define __glibcxx_assert(COND) ((void)0)
#endif
#ifndef __glibcxx_class_requires
# define __glibcxx_class_requires(_a, _b)
#endif
#ifndef __glibcxx_class_requires2
# define __glibcxx_class_requires2(_a, _b, _c)
#endif
#ifndef __glibcxx_class_requires3
# define __glibcxx_class_requires3(_a, _b, _c, _d)
#endif
#ifndef __glibcxx_class_requires4
# define __glibcxx_class_requires4(_a, _b, _c, _d, _e)
#endif
#ifndef __glibcxx_function_requires
# define __glibcxx_function_requires(...)
#endif
#ifndef __glibcxx_requires_nonempty
# define __glibcxx_requires_nonempty()
#endif
#ifndef __glibcxx_requires_valid_range
# define __glibcxx_requires_valid_range(...)
#endif
#ifndef __glibcxx_requires_can_increment
# define __glibcxx_requires_can_increment(...)
#endif
#ifndef __glibcxx_requires_can_decrement
# define __glibcxx_requires_can_decrement(...)
#endif
#ifndef __glibcxx_requires_can_increment_range
# define __glibcxx_requires_can_increment_range(...)
#endif
#ifndef __glibcxx_requires_can_decrement_range
# define __glibcxx_requires_can_decrement_range(...)
#endif
#ifndef __glibcxx_requires_irreflexive
# define __glibcxx_requires_irreflexive(...)
#endif
#ifndef __glibcxx_requires_irreflexive_pred
# define __glibcxx_requires_irreflexive_pred(...)
#endif
#ifndef __glibcxx_requires_subscript
# define __glibcxx_requires_subscript(...)
#endif
#ifndef __glibcxx_requires_bool
# define __glibcxx_requires_bool(...)
#endif
#ifndef __glibcxx_requires_convertible
# define __glibcxx_requires_convertible(...)
#endif
#ifndef __glibcxx_requires_null
# define __glibcxx_requires_null(...)
#endif
#ifndef __glibcxx_requires_non_null
# define __glibcxx_requires_non_null(...)
#endif
#ifndef __glibcxx_requires_allocator
# define __glibcxx_requires_allocator(...)
#endif
#ifndef __glibcxx_requires_predicate
# define __glibcxx_requires_predicate(...)
#endif
#ifndef __glibcxx_requires_ordering
# define __glibcxx_requires_ordering(...)
#endif
#ifndef __glibcxx_requires_ordering_pred
# define __glibcxx_requires_ordering_pred(...)
#endif
#ifndef __glibcxx_requires_can_advance
# define __glibcxx_requires_can_advance(...)
#endif
#ifndef __glibcxx_requires_sequence
# define __glibcxx_requires_sequence(...)
#endif
