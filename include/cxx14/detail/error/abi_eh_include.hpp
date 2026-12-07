#ifndef _CXX14_DETAIL_ERROR_ABI_EH_INCLUDE_HPP
#define _CXX14_DETAIL_ERROR_ABI_EH_INCLUDE_HPP 1

// 无主 detail 收口（first batch）：error 模块私有转发头。
// error/exception.hpp 需要 ABI 异常操作（exception_ptr_abi_storage/ops），
// 但 platform facade 不能反向包含 abi/eh.hpp（abi/eh -> itanium ->
// compiler/atomicity -> atomic 模块 atomic_ops，形成平台<->模块环）。
// 该薄转发头由 error 模块 owner 持有，公共头只包含本模块私有 detail；平台
// 后端 include 选择仍只在 detail/platform/ 内，不在公共头出现。
#include <cxx14/detail/platform/abi/eh.hpp>

#endif
