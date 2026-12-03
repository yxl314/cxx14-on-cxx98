#ifndef _CXX14_DETAIL_PLATFORM_COMPAT_RAW_NAMES_HPP
#define _CXX14_DETAIL_PLATFORM_COMPAT_RAW_NAMES_HPP 1

// ===========================================================================
// cxx14/detail/platform/compat/raw_names.hpp
//
// raw_guard 收口：把公共/测试仍在沿用的旧 raw 标识符映射到平台层内部名。
// 只允许出现在 detail/platform/**；模块头统一使用右侧的 CXX14_* 名。
//
// 说明：这些是**源码兼容别名**（宏），不改变 ABI/布局；公共头本身不再出现
// raw 标识符。gthread_active_p 的替换同时让 OS 后端定义落到平台内部名，
// 保证 win32 测试的旧拼写仍可编译。
// ===========================================================================

#define __atomic_base                  CXX14_ATOMIC_BASE
#define __atomic_lock_guard            CXX14_ATOMIC_LOCK_GUARD
#define __atomic_flag_base             CXX14_ATOMIC_FLAG_BASE
#define __atomic_flag_data_type        CXX14_ATOMIC_FLAG_DATA_TYPE
#define __atomic_futex_unsigned        CXX14_ATOMIC_FUTEX_UNSIGNED
#define __atomic_futex_unsigned_base   CXX14_ATOMIC_FUTEX_UNSIGNED_BASE
#define __atomic_futex_word_check      CXX14_ATOMIC_FUTEX_WORD_CHECK
#define __atomic_futex_word_check_t    CXX14_ATOMIC_FUTEX_WORD_CHECK_T
#define __cxa_exception_type           CXX14_EXCEPTION_TYPE_CXA
#define __gthread_active_p             CXX14_PLATFORM_THREAD_ACTIVE_P

#endif
