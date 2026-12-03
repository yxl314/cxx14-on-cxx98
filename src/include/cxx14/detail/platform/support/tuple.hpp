#ifndef _CXX14_TUPLE_HPP
#define _CXX14_TUPLE_HPP 1

// cxx14/detail/platform/support/tuple.hpp —— 兼容垫片（W1 起由 <cxx14/tuple/tuple.hpp> 提供实现）
//
// 历史：unique_ptr 需要 std::tuple<typename _Pointer::type, _Dp> 的最小等价物，
// 本头曾内联定义 cxx14::tuple（两元素、get<0>/get<1>、swap）。W1 引入完整
// tuple 模块后，同一个 cxx14::tuple 不能定义两次；本文件保留为兼容入口，
// 原样转发到新模块（两元素用法是其 0~8 元实现的子集，get/swap 语义不变）。
//
// 纪律：detail/ 是实现细节；消费者应包含模块聚合头 <cxx14/tuple/tuple.hpp>
// 或伞头 <cxx14/cxx14.hpp>，不要直接包含本文件。

#include <cxx14/tuple/tuple.hpp>

#endif // _CXX14_TUPLE_HPP
