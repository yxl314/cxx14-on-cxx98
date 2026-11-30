#ifndef _CXX14_DETAIL_FUNCTION_BASE_HPP
#define _CXX14_DETAIL_FUNCTION_BASE_HPP 1

// ===========================================================================
// cxx14/detail/function_base.hpp —— 函数对象基座（less / reference_wrapper）
//
// 背景：smart_ptr 兼容层 detail/ext_shim.hpp 历史上自带一份最小的
//   `cxx14::less` 与 `cxx14::reference_wrapper`（GCC 原文 shared_ptr 源码
//   依赖 std::less / std::reference_wrapper）。W1 functional 模块按 GCC 6.4
//   C++14 源码改造后，提供了完整版（less 主模板 + less<void> 透明形态、
//   reference_wrapper + ref/cref）。本头把两者**唯一化**：
//     - ext_shim.hpp（smart_ptr 非独立包含时）包含本头；
//     - functional 模块聚合头也经本头取得同一份定义；
//   从而避免同名类型两份定义（重定义错误）与语义漂移。
//
// 依赖：functional 模块的两个细头；不含任何 C++11 标准设施。
// ===========================================================================

#include <cxx14/functional/function_objects.hpp>
#include <cxx14/functional/reference_wrapper.hpp>

#endif // _CXX14_DETAIL_FUNCTION_BASE_HPP
