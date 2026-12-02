#ifndef _CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP
#define _CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP 1

// ===========================================================================
// cxx14/detail/platform/abi/select.hpp —— 异常 ABI 选择与兼容宏
//
// 平台层差异优化方案 P4b：异常 ABI 的「选择事实」收敛点。
//
//   1) 只消费 detect.hpp 的归一化宏（CXX14_ABI_ITANIUM / _MSVC、
//      CXX14_COMPILER_*），不出现原始平台宏（本目录是 ABI 后端，允许原始
//      ABI 宏，但选择优先级统一放在本头，避免 abi/eh.hpp 与后端各写一份）。
//   2) 维持旧兼容宏 CXX14_HAS_ITANIUM_EH 的**名字/取值/覆盖语义**不变：
//      它是业务头 <cxx14/error/exception.hpp>、<cxx14/concurrency/future.hpp>、
//      负向测试与文档共同使用的既有能力宏；P4b 只把它从
//      detail/exception/abi.hpp 搬到平台层，不改变判断规则：
//        * MSVC 工具链（含 clang-cl，_MSC_VER）→ 0（MS ABI，无 __cxa_*）
//        * Itanium ABI 族（GCC/Clang，含 MinGW）+ 开异常（__EXCEPTIONS）→ 1
//        * Itanium ABI 族 + -fno-exceptions → 0（诚实降级）
//        * 其它 ABI → 0
//        * 允许 -DCXX14_HAS_ITANIUM_EH=0/1 覆盖，覆盖优先（既有研究/门禁用）。
//   3) CXX14_ABI_ITANIUM/_MSVC 本身由 detect.hpp 给出；这里只补「Itanium ABI
//      是否真的可提供 exception_ptr」这一层（异常开关）与旧宏兼容。
//
// 该头是 detail 内部实现；旧的 <cxx14/detail/platform/abi/eh.hpp>（P1 占位）
// 与兼容转发 <cxx14/detail/exception/abi.hpp> 都会经过本头。
// ===========================================================================

#include <cxx14/detail/platform/platform.hpp>

/* ---------------------------------------------------------------------------
 * 兼容宏 CXX14_HAS_ITANIUM_EH（语义与 P4b 前逐字一致）
 *
 * 说明：__EXCEPTIONS 是 ABI 后端允许的原始编译器宏；这里判断的是「Itanium
 * ABI 族的 exception_ptr 族是否可用」，与 <cxx14/detail/exception/abi.hpp>
 * 旧实现完全等价（旧实现按 _MSC_VER → __clang__ → __GNUC__ 顺序探测；
 * detect.hpp 已把编译器族归一化，故这里直接用 CXX14_COMPILER_MSVC +
 * CXX14_ABI_ITANIUM 表达）。
 * ------------------------------------------------------------------------- */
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

#endif // _CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP
