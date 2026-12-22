# target 公开面：detail

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| macro | CXX14_ABI_ITANIUM | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:206 |
| macro | CXX14_ABI_MSVC | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:205 |
| macro | CXX14_ABI_SYMBOL_PREFIX | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/symbols.hpp:40 |
| macro | CXX14_ALIGNOF_DIRECT | (T) __alignof__(T) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:114 |
| macro | CXX14_ARCH_ARM | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:150 |
| macro | CXX14_ARCH_ARM64 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:151 |
| macro | CXX14_ARCH_X86 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:149 |
| macro | CXX14_ARCH_X86_64 | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:148 |
| macro | CXX14_COMPILER_CLANG | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:132 |
| macro | CXX14_COMPILER_GNU | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:133 |
| macro | CXX14_COMPILER_GNU_AT_LEAST_12000 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:97 |
| macro | CXX14_COMPILER_GNU_AT_LEAST_14000 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:108 |
| macro | CXX14_COMPILER_GNU_AT_LEAST_4006 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:82 |
| macro | CXX14_COMPILER_GNU_BEFORE_4005 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:59 |
| macro | CXX14_COMPILER_GNU_BEFORE_4006 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:66 |
| macro | CXX14_COMPILER_GNU_BEFORE_4007 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:74 |
| macro | CXX14_COMPILER_GNU_BEFORE_5000 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:90 |
| macro | CXX14_COMPILER_HAS_BUILTIN | (x) CXX14_HAS_BUILTIN(x) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:146 |
| macro | CXX14_COMPILER_HAS_BUILTIN_IS_TRIVIALLY_DESTRUCTIBLE | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:153 |
| macro | CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:96 |
| macro | CXX14_COMPILER_HAS_EXCEPTIONS | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:58 |
| macro | CXX14_COMPILER_HAS_GNU_SYSTEM_HEADER_PRAGMA | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:80 |
| macro | CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:75 |
| macro | CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:87 |
| macro | CXX14_COMPILER_HAS_STRERROR_S | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:103 |
| macro | CXX14_COMPILER_KNOWN | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:29 |
| macro | CXX14_COMPILER_MEMORY_BARRIER | __asm__ __volatile__("" ::: "memory") |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:170 |
| macro | CXX14_COMPILER_MSVC | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:131 |
| macro | CXX14_COMPILER_VERSION | (__clang_major__ * 1000 + __clang_minor__) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:38 |
| macro | CXX14_EP_BACKEND_HOST_LIBSTDCXX | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:74 |
| macro | CXX14_EP_BACKEND_ID | CXX14_EP_BACKEND_HOST_LIBSTDCXX |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:83 |
| macro | CXX14_EP_BACKEND_LIBCXXABI | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:75 |
| macro | CXX14_EP_BACKEND_MSVC_VCRUNTIME | 2 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:76 |
| macro | CXX14_EP_BACKEND_UNAVAILABLE | 3 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:77 |
| macro | CXX14_EP_LIBCXX_ABI_ID | CXX14_EP_LIBCXX_ABI_OLD |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:117 |
| macro | CXX14_EP_LIBCXX_ABI_NEW | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:102 |
| macro | CXX14_EP_LIBCXX_ABI_OLD | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:101 |
| macro | CXX14_FORCE_INLINE | inline __attribute__((always_inline)) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:119 |
| macro | CXX14_GTHREAD_COND_INIT | PTHREAD_COND_INITIALIZER |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/os/posix/gthread.hpp:75 |
| macro | CXX14_GTHREAD_HAS_RWLOCK_TIMED | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/os/posix/gthread.hpp:423 |
| macro | CXX14_GTHREAD_MUTEX_INIT | PTHREAD_MUTEX_INITIALIZER |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/os/posix/gthread.hpp:74 |
| macro | CXX14_GTHREAD_ONCE_INIT | PTHREAD_ONCE_INIT |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/os/posix/gthread.hpp:68 |
| macro | CXX14_GTHREAD_PTHREAD | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:109 |
| macro | CXX14_GTHREAD_RECURSIVE_MUTEX_INIT | PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/os/posix/gthread.hpp:80 |
| macro | CXX14_HASHTABLE_EBO_ACCESS | private |  |  | cxx14/cxx14.hpp | include/cxx14/detail/container/hashtable_policy.hpp:80 |
| macro | CXX14_HAS_ALWAYS_LOCK_FREE | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/atomic_backend.hpp:76 |
| macro | CXX14_HAS_ATOMIC_BUILTINS | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/atomic_backend.hpp:59 |
| macro | CXX14_HAS_BUILTIN | (x) __has_builtin(x) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:32 |
| macro | CXX14_HAS_FEATURE | (x) __has_feature(x) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:139 |
| macro | CXX14_HAS_ITANIUM_EH | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:43 |
| macro | CXX14_HAS_MSVC_ATOMIC | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/atomic_backend.hpp:87 |
| macro | CXX14_HAS_MSVC_EH | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:55 |
| macro | CXX14_HAS_MSVC_X86_BACK_INSERT_ALIAS_BUG | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:192 |
| macro | CXX14_HAS_RTTI | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:51 |
| macro | CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:68 |
| macro | CXX14_HAS_SYNC_BUILTINS | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/atomic_backend.hpp:37 |
| macro | CXX14_LONG_LONG_DIAG_POP | _Pragma("clang diagnostic pop") |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/types.hpp:37 |
| macro | CXX14_LONG_LONG_DIAG_PUSH | _Pragma("clang diagnostic push") _Pragma("clang diagnostic ignored \"-Wc++11-long-long\"") |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/types.hpp:34 |
| macro | CXX14_NORETURN | __attribute__((noreturn)) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:116 |
| macro | CXX14_PLATFORM_HAS_CLOCK_GETTIME | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:81 |
| macro | CXX14_PLATFORM_HAS_FUTEX | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:66 |
| macro | CXX14_PLATFORM_HAS_PTHREAD | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:57 |
| macro | CXX14_PLATFORM_HAS_SYSCALL | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:72 |
| macro | CXX14_PLATFORM_ID | ::cxx14::detail::platform::id_posix |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:221 |
| macro | CXX14_PLATFORM_POSIX | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:43 |
| macro | CXX14_PLATFORM_WINDOWS | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:35 |
| macro | CXX14_PP_NARG | (...) CXX14_DETAIL_PP_EXPAND( CXX14_PP_NARG_(__VA_ARGS__, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/support/variadic_pp.hpp:51 |
| macro | CXX14_PP_NARG_ | (a1,a2,a3,a4,a5,a6,a7,a8,a9,a10,a11,a12,a13,a14,a15,a16,n,...) n |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/support/variadic_pp.hpp:55 |
| macro | CXX14_PURE | __attribute__((pure)) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:122 |
| macro | CXX14_SYSTEM_HEADER | _Pragma("GCC system_header") |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:219 |
| macro | CXX14_TYPEOF | (x) __typeof__(x) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:207 |
