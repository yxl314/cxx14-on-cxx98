#ifndef CXX14_TESTS_TT_NO_HAS_BUILTIN_HPP
#define CXX14_TESTS_TT_NO_HAS_BUILTIN_HPP 1

/* ===========================================================================
 * 测试侧后端配置辅助：模拟「无 __has_builtin 精确探测」的旧编译器档位（task-132/
 * task-148）。
 *
 * 用法：先预热宿主标准头/gtest，再 #include 本头，随后 include 库头 → 平台层
 * 的 `#if defined(__has_builtin)` 分支不再命中，落到经典集 + 模板近似路径。
 *
 * 为什么放进单独的头：`#undef __has_builtin` 在 GCC 15 / Clang 17 上会触发
 * 「undefining builtin macro」告警（GCC 该告警不挂在任何 -W 选项上，pragma
 * diagnostic ignored 无法抑制）。本头用 `#pragma GCC/clang system_header`
 * 声明自身为系统头，使这一行按系统头告警策略静默 —— 测试 TU 侧零告警，
 * 且不改变任何宏语义（include 之后 __has_builtin 仍处于未定义状态）。
 *
 * 注意：本头只做宏状态操作，不 include 任何库头；包含顺序仍由调用方控制。
 * =========================================================================== */

#if defined(__clang__)
# pragma clang system_header
#elif defined(__GNUC__)
# pragma GCC system_header
#endif

#undef __has_builtin

#endif /* CXX14_TESTS_TT_NO_HAS_BUILTIN_HPP */
