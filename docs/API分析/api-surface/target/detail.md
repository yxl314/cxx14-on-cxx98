# target 公开面：detail

> 自动生成，勿手工编辑；完整字段见同目录 CSV/JSONL。

| kind | qualname | signature | template/constraints | 多态 | include | source |
|---|---|---|---|---|---|---|
| macro | CXX14_ABI_ITANIUM | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:198 |
| macro | CXX14_ABI_MSVC | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:197 |
| macro | CXX14_ABI_SYMBOL_PREFIX | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/symbols.hpp:34 |
| macro | CXX14_ARCH_ARM | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:144 |
| macro | CXX14_ARCH_ARM64 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:145 |
| macro | CXX14_ARCH_X86 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:143 |
| macro | CXX14_ARCH_X86_64 | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:142 |
| macro | CXX14_COMPILER_CLANG | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:126 |
| macro | CXX14_COMPILER_GNU | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:127 |
| macro | CXX14_COMPILER_GNU_AT_LEAST_12000 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:91 |
| macro | CXX14_COMPILER_GNU_AT_LEAST_14000 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:102 |
| macro | CXX14_COMPILER_GNU_AT_LEAST_4006 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:76 |
| macro | CXX14_COMPILER_GNU_BEFORE_4005 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:53 |
| macro | CXX14_COMPILER_GNU_BEFORE_4006 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:60 |
| macro | CXX14_COMPILER_GNU_BEFORE_4007 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:68 |
| macro | CXX14_COMPILER_GNU_BEFORE_5000 | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:84 |
| macro | CXX14_COMPILER_HAS_BUILTIN | (x) CXX14_HAS_BUILTIN(x) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:140 |
| macro | CXX14_COMPILER_HAS_BUILTIN_IS_TRIVIALLY_DESTRUCTIBLE | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:147 |
| macro | CXX14_COMPILER_HAS_DEPENDENT_SFINAE_IN_PARAMETER | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:90 |
| macro | CXX14_COMPILER_HAS_EXCEPTIONS | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:52 |
| macro | CXX14_COMPILER_HAS_GNU_SYSTEM_HEADER_PRAGMA | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:74 |
| macro | CXX14_COMPILER_HAS_MSVC_WARNING_PRAGMA | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:69 |
| macro | CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:81 |
| macro | CXX14_COMPILER_HAS_STRERROR_S | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:97 |
| macro | CXX14_COMPILER_KNOWN | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:23 |
| macro | CXX14_COMPILER_MEMORY_BARRIER | __asm__ __volatile__("" ::: "memory") |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:164 |
| macro | CXX14_COMPILER_MSVC | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:125 |
| macro | CXX14_COMPILER_VERSION | (__clang_major__ * 1000 + __clang_minor__) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/version.hpp:32 |
| macro | CXX14_EP_BACKEND_HOST_LIBSTDCXX | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:68 |
| macro | CXX14_EP_BACKEND_ID | CXX14_EP_BACKEND_HOST_LIBSTDCXX |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:77 |
| macro | CXX14_EP_BACKEND_LIBCXXABI | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:69 |
| macro | CXX14_EP_BACKEND_MSVC_VCRUNTIME | 2 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:70 |
| macro | CXX14_EP_BACKEND_UNAVAILABLE | 3 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:71 |
| macro | CXX14_EP_LIBCXX_ABI_ID | CXX14_EP_LIBCXX_ABI_OLD |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:111 |
| macro | CXX14_EP_LIBCXX_ABI_NEW | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:96 |
| macro | CXX14_EP_LIBCXX_ABI_OLD | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:95 |
| macro | CXX14_FORCE_INLINE | inline __attribute__((always_inline)) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:84 |
| macro | CXX14_GTHREAD_HAS_RWLOCK_TIMED | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/os/posix/gthread.hpp:389 |
| macro | CXX14_GTHREAD_ONCE_INIT | PTHREAD_ONCE_INIT |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/os/posix/gthread.hpp:42 |
| macro | CXX14_GTHREAD_PTHREAD | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:103 |
| macro | CXX14_GTHREAD_RECURSIVE_MUTEX_INIT | PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/os/posix/gthread.hpp:46 |
| macro | CXX14_HASHTABLE_EBO_ACCESS | private |  |  | cxx14/cxx14.hpp | include/cxx14/detail/container/hashtable_policy.hpp:73 |
| macro | CXX14_HAS_ALWAYS_LOCK_FREE | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/atomic_backend.hpp:70 |
| macro | CXX14_HAS_ATOMIC_BUILTINS | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/atomic_backend.hpp:53 |
| macro | CXX14_HAS_BUILTIN | (x) __has_builtin(x) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:26 |
| macro | CXX14_HAS_FEATURE | (x) __has_feature(x) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/builtins.hpp:133 |
| macro | CXX14_HAS_ITANIUM_EH | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:37 |
| macro | CXX14_HAS_MSVC_ATOMIC | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/atomic_backend.hpp:81 |
| macro | CXX14_HAS_MSVC_EH | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/abi/select.hpp:49 |
| macro | CXX14_HAS_MSVC_X86_BACK_INSERT_ALIAS_BUG | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:184 |
| macro | CXX14_HAS_RTTI | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:45 |
| macro | CXX14_HAS_STABLE_LVALUE_CALLABLE_PROBE | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/traits.hpp:62 |
| macro | CXX14_HAS_SYNC_BUILTINS | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/atomic_backend.hpp:31 |
| macro | CXX14_LONG_LONG_DIAG_POP | _Pragma("clang diagnostic pop") |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/types.hpp:31 |
| macro | CXX14_LONG_LONG_DIAG_PUSH | _Pragma("clang diagnostic push") _Pragma("clang diagnostic ignored \"-Wc++11-long-long\"") |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/types.hpp:28 |
| macro | CXX14_NORETURN | __attribute__((noreturn)) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:83 |
| macro | CXX14_PLATFORM_HAS_CLOCK_GETTIME | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:75 |
| macro | CXX14_PLATFORM_HAS_FUTEX | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:60 |
| macro | CXX14_PLATFORM_HAS_PTHREAD | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:51 |
| macro | CXX14_PLATFORM_HAS_SYSCALL | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:66 |
| macro | CXX14_PLATFORM_ID | ::cxx14::detail::platform::id_posix |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:213 |
| macro | CXX14_PLATFORM_POSIX | 1 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:37 |
| macro | CXX14_PLATFORM_WINDOWS | 0 |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/detect.hpp:29 |
| macro | CXX14_PP_NARG | (...) CXX14_DETAIL_PP_EXPAND( CXX14_PP_NARG_(__VA_ARGS__, 16, 15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0)) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/support/variadic_pp.hpp:45 |
| macro | CXX14_PP_NARG_ | (a1,a2,a3,a4,a5,a6,a7,a8,a9,a10,a11,a12,a13,a14,a15,a16,n,...) n |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/support/variadic_pp.hpp:49 |
| macro | CXX14_PURE | __attribute__((pure)) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:87 |
| macro | CXX14_SYSTEM_HEADER | _Pragma("GCC system_header") |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:180 |
| macro | CXX14_TYPEOF | (x) __typeof__(x) |  |  | cxx14/cxx14.hpp | include/cxx14/detail/platform/compiler/attributes.hpp:168 |
