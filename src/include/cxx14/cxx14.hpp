#ifndef _CXX14_CXX14_HPP
#define _CXX14_CXX14_HPP 1

// ===========================================================================
// cxx14/cxx14.hpp —— 伞头（唯一推荐的包含入口）
//
// 本库按模块组织（两级公开面）：
//
//   伞头                     <cxx14/cxx14.hpp>            <- 使用者包含这个
//     └─ 模块聚合头（5 个）
//        <cxx14/type_traits/type_traits.hpp>   类型萃取（纯 C++98，不用内建 trait）
//        <cxx14/move/move.hpp>                 移动语义（tag / rvalue / move）
//        <cxx14/variadic/variadic.hpp>         可变参数模拟（typelist + construct）
//        <cxx14/atomic/atomic.hpp>             原子与锁（GCC/Clang 内建 + 锁退化）
//        <cxx14/smart_ptr/smart_ptr.hpp>       智能指针（GCC 6.4 源码改造）
//        └─ 细头（模块内部，例：<cxx14/variadic/typelist.hpp>）
//           <cxx14/detail/*.hpp>（库内部实现：libstdc++ 兼容层/兼容垫片）
//
// 纪律：消费者只包含伞头或某个**模块聚合头**；不要直接包含细头（如
// typelist.hpp）或 detail/ 下的实现细节——它们不承诺兼容。该纪律由
// src/tools/check_layout.py 机器校验（ctest 里的 layout_guard 用例）。
// ===========================================================================

#include <cxx14/version.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>

#endif // _CXX14_CXX14_HPP
