#ifndef _CXX14_PRE47_COMPAT_HPP
#define _CXX14_PRE47_COMPAT_HPP 1

// GCC < 4.7 兼容垫片（例：CentOS 6 自带 GCC 4.4.7）。
//
// GCC 6.4 libstdc++ 的智能指针源码依赖两个 GCC 4.7 才引入的编译器设施：
//   1) __ATOMIC_* 内存序常量（配合 ext_shim 提供的 __atomic_* 同名包装函数使用）；
//   2) __is_final 内建 trait（_Sp_ebo_helper 的 EBO 选择）。
// 本头在缺失时补齐，使改造版源码行可以原样编译。
//
// 只做"名字可用"的补齐，运行语义由 ext_shim 的 C++98 包装与自研模块负责：
//   - __ATOMIC_* 取值与 cxx14::memory_order 的枚举值一一对应（0..5）；
//   - 老编译器一律把类型当作"不是 final"（C++98 本就没有 final 语义）。

// 注意：不依赖 CXX14_HAS_ATOMIC_BUILTINS 是否已定义（本头可能被任意顺序包含），
// 直接用 #ifndef 探测编译器是否已提供这些宏（GCC 4.7+ / Clang 预定义）。
// 取值与 cxx14::memory_order 枚举一致，供 ext_shim 的同名包装函数使用。
#ifndef __ATOMIC_RELAXED
# define __ATOMIC_RELAXED 0
# define __ATOMIC_CONSUME 1
# define __ATOMIC_ACQUIRE 2
# define __ATOMIC_RELEASE 3
# define __ATOMIC_ACQ_REL 4
# define __ATOMIC_SEQ_CST 5
#endif

#if !defined(__clang__) && defined(__GNUC__) \
    && (__GNUC__ < 4 || (__GNUC__ == 4 && __GNUC_MINOR__ < 7))
# ifndef __is_final
#  define __is_final(_Tp) 0
# endif
#endif

// ---------------------------------------------------------------------------
// #pragma GCC diagnostic 的版本兼容：push/pop 是 GCC 4.6 才支持的，
// GCC 4.4 上会报 "‘#pragma GCC diagnostic’后需要 error、warning 或 ignored"。
// 用宏包一层，老编译器上退化为空操作（该环境本来也没有对应告警）。
//
// 注：变参宏**定义**（__glibcxx_function_requires）的 -Wvariadic-macros 告警
// 不能用本组宏解决（GCC 4.4 无 diagnostic pragma），改由
// <cxx14/detail/ext_shim_variadic.hpp> 的 #pragma GCC system_header 隔离；
// 但 pop_macro 恢复宿主变参宏（__glibcxx_assert 等）时新建的定义仍需本组宏
// 在新编译器上就地屏蔽。
// ---------------------------------------------------------------------------
#if defined(__clang__)
# define CXX14_DETAIL_DIAG_PUSH _Pragma("clang diagnostic push")
# define CXX14_DETAIL_DIAG_POP _Pragma("clang diagnostic pop")
# define CXX14_DETAIL_DIAG_IGNORE_CXX11COMPAT \
	_Pragma("clang diagnostic ignored \"-Wc++11-compat\"")
# define CXX14_DETAIL_DIAG_IGNORE_VARIADIC \
	_Pragma("clang diagnostic ignored \"-Wvariadic-macros\"")
#elif defined(__GNUC__) && (__GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 6))
# define CXX14_DETAIL_DIAG_PUSH _Pragma("GCC diagnostic push")
# define CXX14_DETAIL_DIAG_POP _Pragma("GCC diagnostic pop")
# define CXX14_DETAIL_DIAG_IGNORE_CXX11COMPAT \
	_Pragma("GCC diagnostic ignored \"-Wc++11-compat\"")
# define CXX14_DETAIL_DIAG_IGNORE_VARIADIC \
	_Pragma("GCC diagnostic ignored \"-Wvariadic-macros\"")
#else
# define CXX14_DETAIL_DIAG_PUSH
# define CXX14_DETAIL_DIAG_POP
# define CXX14_DETAIL_DIAG_IGNORE_CXX11COMPAT
# define CXX14_DETAIL_DIAG_IGNORE_VARIADIC
#endif

#endif // _CXX14_PRE47_COMPAT_HPP
