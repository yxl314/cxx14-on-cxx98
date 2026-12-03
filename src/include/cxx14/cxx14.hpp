#ifndef _CXX14_CXX14_HPP
#define _CXX14_CXX14_HPP 1

// F8 防护：detail/ext_shim.hpp 必须与 detail/ext_shim_end.hpp 成对使用。
// 若用户直接把 ext_shim.hpp 当独立头包含，宏 nullptr→0 / final 会处于激活状态，
// 后续公开头会以「expected unqualified-id」等难懂错误失败；这里给出明确诊断。
#if defined(CXX14_EXT_SHIM_ACTIVE)
# error "cxx14: 检测到 <cxx14/detail/platform/support/ext_shim.hpp> 未与 <cxx14/detail/platform/support/ext_shim_end.hpp> 成对使用；请只包含公开头或伞头 <cxx14/cxx14.hpp>（detail/ 为内部实现，不承诺兼容）。"
#endif

// ===========================================================================
// cxx14/cxx14.hpp —— 伞头（唯一推荐的包含入口）
//
// 本库按模块组织（两级公开面）：
//
//   伞头                     <cxx14/cxx14.hpp>            <- 使用者包含这个
//     └─ 模块聚合头（6 个）
//        <cxx14/type_traits/type_traits.hpp>   类型萃取（B 类优先编译器内建、无内建回退近似，见头注释）
//        <cxx14/move/move.hpp>                 移动语义（tag / rvalue / move）
//        <cxx14/variadic/variadic.hpp>         可变参数模拟（typelist + construct）
//        <cxx14/atomic/atomic.hpp>             原子与锁（GCC/Clang 内建 + 锁退化）
//        <cxx14/smart_ptr/smart_ptr.hpp>       智能指针（GCC 6.4 源码改造）
//        <cxx14/container/container.hpp>       容器（支撑层已建，六个容器后续追加）
//        └─ 细头（模块内部，例：<cxx14/variadic/typelist.hpp>）
//           <cxx14/detail/*.hpp>（库内部实现：libstdc++ 兼容层/兼容垫片）
//
// 纪律：消费者只包含伞头或某个**模块聚合头**；不要直接包含细头（如
// typelist.hpp）或 detail/ 下的实现细节——它们不承诺兼容。该纪律由
// src/tools/check_layout.py 机器校验（ctest 里的 layout_guard 用例）。
// ===========================================================================

// 宏纪律（F7）：
//   跨头使用的内部实现宏统一收敛到 CXX14_DETAIL_ 前缀（CXX14_DETAIL_PP_* /
//   CXX14_DETAIL_DIAG_* 等），它们属于实现细节、不承诺兼容；仅在本头内展开的
//   宏已在该头末尾 #undef。CXX14_HAS_* / CXX14_ATOMIC_* / ATOMIC_* /
//   CXX14_TYPELIST* / CXX14_STATIC_ASSERT* 是文档化的公开能力宏。
#include <cxx14/version.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>
#include <cxx14/functional/functional.hpp>
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/chrono/chrono.hpp>
#include <cxx14/concurrency/concurrency.hpp>
// 容器聚合头放在 smart_ptr 之前：容器支撑层提供 cxx14::hash 主模板定义，
// smart_ptr 的 unique_ptr.hpp 只声明主模板并定义 hash<T*> 偏特化，先定义主
// 模板、后声明偏特化是 C++98 合法顺序（见 docs/cxx14差分-02-STL.md §6）。
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/memory/memory.hpp>
#include <cxx14/algorithm/algorithm.hpp>

#endif // _CXX14_CXX14_HPP
