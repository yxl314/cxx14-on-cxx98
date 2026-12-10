#ifndef CXX14_DETAIL_FUNCTION_BASE_HPP
#define CXX14_DETAIL_FUNCTION_BASE_HPP 1

// cxx14/detail/platform/support/function_base.hpp —— 函数对象基座（less / reference_wrapper）
//
// 把 cxx14::less（主模板 + less<void> 透明形态）与 cxx14::reference_wrapper
// （+ ref/cref）唯一化：ext_shim.hpp（smart_ptr 非独立包含时）与 functional
// 模块聚合头都经本头取得同一份定义，避免同名类型两份定义与语义漂移。
//
// 依赖：functional 模块的两个细头；不含任何 C++11 标准设施。

#include <cxx14/functional/functional.hpp>

#endif // CXX14_DETAIL_FUNCTION_BASE_HPP
