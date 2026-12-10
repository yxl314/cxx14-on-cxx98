#ifndef CXX14_TUPLE_HPP
#define CXX14_TUPLE_HPP 1

// cxx14/detail/platform/support/tuple.hpp —— 兼容垫片（实现由 <cxx14/tuple/tuple.hpp> 提供）
//
// 同一个 cxx14::tuple 不能定义两次，故本头只转发到完整 tuple 模块：两元素用法
// 是其 0~8 元实现的子集，get/swap 语义不变（unique_ptr 依赖这一最小用法）。
//
// 纪律：detail/ 是实现细节；消费者应包含模块聚合头 <cxx14/tuple/tuple.hpp>
// 或伞头 <cxx14/cxx14.hpp>，不要直接包含本文件。

#include <cxx14/tuple/tuple.hpp>

#endif // CXX14_TUPLE_HPP
