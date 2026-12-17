// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP
#define CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP 1

// cxx14/detail/platform/abi/select.hpp —— 异常 ABI / exception_ptr 宿主后端选择
//
// 异常维度的「唯一选择点」：只消费 detect.hpp 的归一化宏（CXX14_ABI_ITANIUM/
// _MSVC、CXX14_COMPILER_*），把两个选择维度收敛成归一化能力宏 + 单值 ID：
//
//   1) EH 能力（能力宏，供业务头条件化）：
//        CXX14_HAS_ITANIUM_EH：Itanium ABI 族 + 开异常（__EXCEPTIONS）→ 1；
//        CXX14_HAS_MSVC_EH   ：MS ABI + /EH 开档（_CPPUNWIND）→ 1；
//        其余 → 0。允许 -D 覆盖且优先（既有语义不变）。
//   2) exception_ptr 宿主运行时后端（单值选择）：
//        CXX14_EP_BACKEND_ID ∈ {host_libstdcxx, libcxxabi, msvc_vcruntime,
//        unavailable}。由上面两个能力 + 宿主运行库事实（_LIBCPP_VERSION）一次
//        推导；abi/itanium.hpp、abi/msvc.hpp 只按 ID 分派，不再并列布尔。
//   3) libc++ exception_ptr ABI 代次（单值选择，仅 libcxxabi 档有意义）：
//        CXX14_EP_LIBCXX_ABI_ID ∈ {old, new}。检测顺序与旧实现一致：
//        -DCXX14_EP_LIBCXX_ABI_ID 显式覆盖 > __has_include 头布局 >
//        _LIBCPP_VERSION >= 190000 回退。
//
// 该头是 detail 内部实现，旧 abi/eh.hpp 兼容转发经过本头。

#include <cxx14/detail/platform/platform.hpp>

/* ---------------------------------------------------------------------------
 * 1. EH 能力宏（旧名/取值/覆盖语义不变）
 * ------------------------------------------------------------------------- */

/* 兼容宏 CXX14_HAS_ITANIUM_EH（语义与 P4b 前一致）：判断「Itanium ABI 族的
   exception_ptr 族是否可用」，用 CXX14_COMPILER_MSVC + CXX14_ABI_ITANIUM 表达
   （detect.hpp 已把编译器族归一化）。 */
#ifndef CXX14_HAS_ITANIUM_EH
# if CXX14_COMPILER_MSVC
#  define CXX14_HAS_ITANIUM_EH 0
# elif CXX14_ABI_ITANIUM && defined(__EXCEPTIONS)
#  define CXX14_HAS_ITANIUM_EH 1
#  else
#  define CXX14_HAS_ITANIUM_EH 0
# endif
#endif

/* MSVC EH 后端可用性：MS ABI + /EH 开档（_CPPUNWIND）。
 * 注意：_CPPUNWIND 是 MSVC 的原始宏，abi/ 后端目录允许。 */
#ifndef CXX14_HAS_MSVC_EH
# if CXX14_ABI_MSVC && defined(_CPPUNWIND)
#  define CXX14_HAS_MSVC_EH 1
# else
#  define CXX14_HAS_MSVC_EH 0
# endif
#endif

/* ---------------------------------------------------------------------------
 * 2. exception_ptr 宿主运行时后端（单值选择；唯一 owner）
 *
 * 语义：
 *   host_libstdcxx  ：GNU 运行库（libsupc++）——exception_ptr 委托宿主 libstdc++
 *                     的 C++11 稳定 ABI 入口（CXXABI_1.3.3 起），由宿主按自己的
 *                     内部布局处理引用计数/dependent exception（GCC 4.4.7 到 15
 *                     的 exception_ptr 都是单 void* 成员，按 void* 传址等价）。
 *   libcxxabi       ：libc++/libc++abi——委托 libc++abi 原语 / 宿主
 *                     std::rethrow_exception 的稳定 ABI 入口。
 *   msvc_vcruntime  ：MSVC STL——直接使用宿主 std::exception_ptr，生命周期/
 *                     引用计数/重抛全部委托 vcruntime。
 *   unavailable     ：无可用 EH 实现（未知 ABI / -fno-exceptions / MSVC /EHs-），
 *                     exception_ptr/nested_exception 族由业务头诚实降级。
 * ------------------------------------------------------------------------- */
#define CXX14_EP_BACKEND_HOST_LIBSTDCXX 0
#define CXX14_EP_BACKEND_LIBCXXABI      1
#define CXX14_EP_BACKEND_MSVC_VCRUNTIME 2
#define CXX14_EP_BACKEND_UNAVAILABLE    3

#if CXX14_HAS_ITANIUM_EH
# if defined(_LIBCPP_VERSION) || defined(__LLVM_LIBCPP_VERSION__)
#  define CXX14_EP_BACKEND_ID CXX14_EP_BACKEND_LIBCXXABI
# else
#  define CXX14_EP_BACKEND_ID CXX14_EP_BACKEND_HOST_LIBSTDCXX
# endif
#elif CXX14_HAS_MSVC_EH
# define CXX14_EP_BACKEND_ID CXX14_EP_BACKEND_MSVC_VCRUNTIME
#else
# define CXX14_EP_BACKEND_ID CXX14_EP_BACKEND_UNAVAILABLE
#endif

/* ---------------------------------------------------------------------------
 * 3. libc++ exception_ptr ABI 代次（单值选择；唯一 owner）
 *
 * libc++ 有两代 exception_ptr mangling：旧 ABI（< LLVM 19）为
 * std::__exception_ptr::exception_ptr（_ZSt17rethrow_exceptionNSt15__exception_ptr13exception_ptrE）；
 * 新 ABI（LLVM 19+）class 直接在 std（_ZSt17rethrow_exceptionSt13exception_ptr）。
 * 两代 mangled 名不同、彼此不兼容，必须编译期二选一（不能用弱导入：Mach-O 的
 * weak_import 对“没有 dylib 提供”的符号仍会链接报错）。
 * 仅在 CXX14_EP_BACKEND_ID == libcxxabi 时被消费；其它后端不读该值。
 * ------------------------------------------------------------------------- */
#define CXX14_EP_LIBCXX_ABI_OLD 0
#define CXX14_EP_LIBCXX_ABI_NEW 1

#ifndef CXX14_EP_LIBCXX_ABI_ID
# if defined(__has_include)
#  if __has_include(<__exception/exception_ptr.h>)
#   define CXX14_EP_LIBCXX_ABI_ID CXX14_EP_LIBCXX_ABI_NEW
#  elif __has_include(<__exception_ptr/exception_ptr.h>)
#   define CXX14_EP_LIBCXX_ABI_ID CXX14_EP_LIBCXX_ABI_OLD
#  endif
# endif
#endif
#ifndef CXX14_EP_LIBCXX_ABI_ID
# if defined(_LIBCPP_VERSION) && (_LIBCPP_VERSION >= 190000)
#  define CXX14_EP_LIBCXX_ABI_ID CXX14_EP_LIBCXX_ABI_NEW
# else
#  define CXX14_EP_LIBCXX_ABI_ID CXX14_EP_LIBCXX_ABI_OLD
# endif
#endif

#endif // CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP
