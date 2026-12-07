#ifndef _CXX14_DETAIL_CONCURRENCY_ABI_SELECT_INCLUDE_HPP
#define _CXX14_DETAIL_CONCURRENCY_ABI_SELECT_INCLUDE_HPP 1

// first batch 收口：future 需要的异常 ABI 能力宏（CXX14_ABI_*_EH_AVAILABLE /
// CXX14_HAS_ITANIUM_EH 消费）由 detail 层薄转发；facade 不再反包含 abi 后端
// （layer_guard L9）。
#include <cxx14/detail/platform/abi/select.hpp>

#endif
