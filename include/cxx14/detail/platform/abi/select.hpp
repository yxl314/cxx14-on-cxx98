#ifndef CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP
#define CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP 1

// cxx14/detail/platform/abi/select.hpp —— 异常 ABI 选择与兼容宏
//
// 异常 ABI 的「选择事实」收敛点：只消费 detect.hpp 的归一化宏
// （CXX14_ABI_ITANIUM/_MSVC、CXX14_COMPILER_*），选择优先级统一放在本头。
// 维持旧兼容宏 CXX14_HAS_ITANIUM_EH 的名字/取值/覆盖语义：MSVC 工具链（含
// clang-cl）→ 0；Itanium ABI 族（GCC/Clang，含 MinGW）+ 开异常（__EXCEPTIONS）
// → 1；-fno-exceptions → 0（诚实降级）；其它 ABI → 0；允许 -D 覆盖且优先。
// 该头是 detail 内部实现，旧 abi/eh.hpp 兼容转发经过本头。

#include <cxx14/detail/platform/platform.hpp>

/* 兼容宏 CXX14_HAS_ITANIUM_EH（语义与 P4b 前一致）：判断「Itanium ABI 族的
   exception_ptr 族是否可用」，用 CXX14_COMPILER_MSVC + CXX14_ABI_ITANIUM 表达
   （detect.hpp 已把编译器族归一化）。 */
#ifndef CXX14_HAS_ITANIUM_EH
# if CXX14_COMPILER_MSVC
#  define CXX14_HAS_ITANIUM_EH 0
# elif CXX14_ABI_ITANIUM && defined(__EXCEPTIONS)
#  define CXX14_HAS_ITANIUM_EH 1
# else
#  define CXX14_HAS_ITANIUM_EH 0
# endif
#endif

/* MSVC EH 后端可用性：MS ABI + /EH 开档（_CPPUNWIND）。旧实现在
 * detail/exception/msvc_exception.hpp 里用
 *   #if defined(_MSC_VER) && defined(_CPPUNWIND)
 * 判断；这里收拢为 ABI 层归一化事实，供 abi/eh.hpp 的条件 include 使用。
 * 注意：_CPPUNWIND 是 MSVC 的原始宏，abi/ 后端目录允许。 */
#if defined(_MSC_VER) && defined(_CPPUNWIND)
# define CXX14_HAS_MSVC_EH 1
#else
# define CXX14_HAS_MSVC_EH 0
#endif


/* 业务头归一化消费名：CXX14_ABI_ITANIUM_EH_AVAILABLE（= CXX14_HAS_ITANIUM_EH）、
   CXX14_ABI_MSVC_EH_AVAILABLE（= CXX14_HAS_MSVC_EH）。 */
#define CXX14_ABI_ITANIUM_EH_AVAILABLE CXX14_HAS_ITANIUM_EH
#define CXX14_ABI_MSVC_EH_AVAILABLE    CXX14_HAS_MSVC_EH

#endif // CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP
