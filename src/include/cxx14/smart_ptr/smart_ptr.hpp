#ifndef _CXX14_SMART_PTR_SMART_PTR_HPP
#define _CXX14_SMART_PTR_SMART_PTR_HPP 1

// ===========================================================================
// cxx14/smart_ptr/smart_ptr.hpp —— 智能指针模块聚合头
//
// 智能指针本体由 GCC 6.4 libstdc++ 源码逐条改造为纯 C++98：
//   unique_ptr.hpp         unique_ptr / default_delete / make_unique
//   shared_ptr_base.hpp    _Sp_counted_base 控制块、__shared_count、__shared_ptr
//   shared_ptr.hpp         shared_ptr / weak_ptr / make_shared / allocate_shared
//   shared_ptr_atomic.hpp  shared_ptr 原子自由函数
//
// 依赖的基础模块（本聚合头一并引入，使用者只需包含本头或伞头
// <cxx14/cxx14.hpp>）：
//   <cxx14/type_traits/type_traits.hpp>   类型萃取
//   <cxx14/move/move.hpp>                 移动语义（tag / rvalue / move）
//   <cxx14/variadic/variadic.hpp>         可变参数模拟（typelist + construct）
//   <cxx14/atomic/atomic.hpp>             原子与锁
// 内部实现细节（ext_shim / pre47_compat / tuple 等）在 <cxx14/detail/> 下，
// 属库内部实现，不承诺兼容，消费者不要直接包含。
//
// 原始 C++14 源码与生成脚本保留在 third_party/gcc-6.4/reference/，仅作溯源。
// ===========================================================================

#include <cxx14/version.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/atomic/atomic.hpp>

#include "unique_ptr.hpp"
#include "shared_ptr.hpp"
#include "shared_ptr_atomic.hpp"

#endif // _CXX14_SMART_PTR_SMART_PTR_HPP
