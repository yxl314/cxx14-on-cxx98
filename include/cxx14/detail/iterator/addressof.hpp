#ifndef CXX14_CONTAINER_ADDRESSOF_HPP
#define CXX14_CONTAINER_ADDRESSOF_HPP 1

// ===========================================================================
// cxx14/detail/iterator/addressof.hpp —— addressof 兼容转发入口
//
// v8.1（T5 门禁收口）：addressof 的**唯一实现**已迁到
// `<cxx14/detail/platform/support/addressof.hpp>`（共享 support 层，owner =
// platform）；本头保留为兼容转发入口，供 iterator/memory/container/
// smart_ptr 的既有 detail include 点继续工作（与 support/tuple.hpp 转发到
// tuple 模块同一「兼容入口」形态），避免为一次归属调整改动大量业务头。
//
// 新代码请只包含公开头/聚合头；模块公共头若需要 addressof，应经本模块的
// 私有 detail 适配层（如 move/detail/addressof_include.hpp）引入，不得直接
// 包含平台 support 子头（module_guard 规则）。
// ===========================================================================

#include <cxx14/detail/platform/support/addressof.hpp>

#endif // CXX14_CONTAINER_ADDRESSOF_HPP
