#ifndef _CXX14_SMART_PTR_H
#define _CXX14_SMART_PTR_H 1

// cxx14::smart_ptr 伞头。
//
// 结构：
//   基础模块（纯 C++98，不依赖编译器内建 trait）
//     type_traits.hpp  类型萃取
//     move.hpp         移动语义（tag / rvalue / move）
//     variadic.hpp     可变参数模拟（typelist + 固定元数 construct）
//   原子模块（允许 GCC/Clang 内建 __atomic_* / __sync_*，带锁退化）
//     atomic.hpp
//   智能指针（由 GCC 6.4 libstdc++ 源码逐条改造为纯 C++98）
//     unique_ptr.hpp
//     shared_ptr_base.hpp / shared_ptr.hpp / shared_ptr_atomic.hpp
//
// 原始 C++14 源码与生成脚本保留在 third_party/gcc-6.4/reference/，仅作溯源。

#include "type_traits.hpp"
#include "move.hpp"
#include "variadic.hpp"
#include "tuple.hpp"
#include "atomic.hpp"

#include "unique_ptr.hpp"
#include "shared_ptr.hpp"
#include "shared_ptr_atomic.hpp"

namespace cxx14
{

// 版本标识，实现在 src/src/libs.cpp。
const char *smart_ptr_module_version();

} // namespace cxx14

#endif // _CXX14_SMART_PTR_H
