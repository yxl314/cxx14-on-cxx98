#ifndef _CXX14_DETAIL_PLATFORM_COMPILER_ATOMIC_RAW_HPP
#define _CXX14_DETAIL_PLATFORM_COMPILER_ATOMIC_RAW_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/atomic_raw.hpp
//
// raw_guard 收口（task-85）：编译器原子内建/保留名的唯一平台入口。atomic 模块
// 只保留语义与公开接口，正文通过 CXX14_ATOMIC_RAW_* 宏调用本头；raw token
// 只允许出现在 detail/platform/** 内。
//
// 契约：宏名稳定、参数按 GCC 内建同名签名；本头不定义任何公开类型。
// ===========================================================================

#if CXX14_ATOMIC_USE_BUILTINS
# define CXX14_ATOMIC_RAW_LOAD_N(__p, __o) \
    __atomic_load_n((__p), (__o))
# define CXX14_ATOMIC_RAW_STORE_N(__p, __v, __o) \
    __atomic_store_n((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_EXCHANGE_N(__p, __v, __o) \
    __atomic_exchange_n((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_COMPARE_EXCHANGE_N(__p, __e, __d, __w, __s, __f) \
    __atomic_compare_exchange_n((__p), (__e), (__d), (__w), (__s), (__f))
# define CXX14_ATOMIC_RAW_FETCH_ADD(__p, __v, __o) \
    __atomic_fetch_add((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_FETCH_SUB(__p, __v, __o) \
    __atomic_fetch_sub((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_FETCH_AND(__p, __v, __o) \
    __atomic_fetch_and((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_FETCH_OR(__p, __v, __o) \
    __atomic_fetch_or((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_FETCH_XOR(__p, __v, __o) \
    __atomic_fetch_xor((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_ADD_FETCH(__p, __v, __o) \
    __atomic_add_fetch((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_SUB_FETCH(__p, __v, __o) \
    __atomic_sub_fetch((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_AND_FETCH(__p, __v, __o) \
    __atomic_and_fetch((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_OR_FETCH(__p, __v, __o) \
    __atomic_or_fetch((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_XOR_FETCH(__p, __v, __o) \
    __atomic_xor_fetch((__p), (__v), (__o))
# define CXX14_ATOMIC_RAW_TEST_AND_SET(__p, __o) \
    __atomic_test_and_set((__p), (__o))
# define CXX14_ATOMIC_RAW_CLEAR(__p, __o) \
    __atomic_clear((__p), (__o))
# define CXX14_ATOMIC_RAW_IS_LOCK_FREE(__s, __p) \
    __atomic_is_lock_free((__s), (__p))
#endif

#if CXX14_ATOMIC_USE_SYNC
# define CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE() __sync_synchronize()
# define CXX14_ATOMIC_RAW_SYNC_VAL_CAS(__p, __e, __d) \
    __sync_val_compare_and_swap((__p), (__e), (__d))
# define CXX14_ATOMIC_RAW_SYNC_FETCH_ADD(__p, __v) \
    __sync_fetch_and_add((__p), (__v))
# define CXX14_ATOMIC_RAW_SYNC_FETCH_SUB(__p, __v) \
    __sync_fetch_and_sub((__p), (__v))
# define CXX14_ATOMIC_RAW_SYNC_FETCH_AND(__p, __v) \
    __sync_fetch_and_and((__p), (__v))
# define CXX14_ATOMIC_RAW_SYNC_FETCH_OR(__p, __v) \
    __sync_fetch_and_or((__p), (__v))
# define CXX14_ATOMIC_RAW_SYNC_FETCH_XOR(__p, __v) \
    __sync_fetch_and_xor((__p), (__v))
/* BUG-atomic-001/004 修复：__sync_* 无原子 load/store；用“CAS 读回当前值”的
 * 标准手法实现原子 load（expected/desired 传同一值，返回的必是原子读到的旧值），
 * 以及 add/sub_and_fetch 内建（二补回绕、无 C++ 有符号 UB）。 */
# define CXX14_ATOMIC_RAW_SYNC_LOAD(__p, __zero) \
    __sync_val_compare_and_swap((__p), (__zero), (__zero))
# define CXX14_ATOMIC_RAW_SYNC_ADD_AND_FETCH(__p, __v) \
    __sync_add_and_fetch((__p), (__v))
# define CXX14_ATOMIC_RAW_SYNC_SUB_AND_FETCH(__p, __v) \
    __sync_sub_and_fetch((__p), (__v))
# define CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(__p, __v) \
    __sync_lock_test_and_set((__p), (__v))
# define CXX14_ATOMIC_RAW_SYNC_LOCK_RELEASE(__p) \
    __sync_lock_release((__p))
#endif

#if CXX14_ATOMIC_USE_ALWAYS_LOCK_FREE
# define CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE(__s, __p) \
    __atomic_always_lock_free((__s), (__p))
#endif

#endif
