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
//      detail/platform/abi/（P6b 起旧 detail/exception/abi.hpp 转发已删除），
//      不改变判断规则：
//        * MSVC 工具链（含 clang-cl，_MSC_VER）→ 0（MS ABI，无 __cxa_*）
//        * Itanium ABI 族（GCC/Clang，含 MinGW）+ 开异常（__EXCEPTIONS）→ 1
//        * Itanium ABI 族 + -fno-exceptions → 0（诚实降级）
//        * 其它 ABI → 0
//        * 允许 -DCXX14_HAS_ITANIUM_EH=0/1 覆盖，覆盖优先（既有研究/门禁用）。
//   3) CXX14_ABI_ITANIUM/_MSVC 本身由 detect.hpp 给出；这里只补「Itanium ABI
//      是否真的可提供 exception_ptr」这一层（异常开关）与旧宏兼容。
//
// 该头是 detail 内部实现；旧的 <cxx14/detail/platform/abi/eh.hpp>（P1 占位）
// 与 P6b 前 detail/exception/abi.hpp 兼容转发都会经过本头。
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


/* ---------------------------------------------------------------------------
 * 业务头归一化消费名（P6b）：异常 ABI 能力事实仍在本后端探测；业务头不再写
 * `#if CXX14_HAS_ITANIUM_EH` / `#if CXX14_HAS_MSVC_EH` 能力分支，改消费：
 *
 *   CXX14_ABI_ITANIUM_EH_AVAILABLE  Itanium ABI 族且异常开启（= CXX14_HAS_ITANIUM_EH）
 *   CXX14_ABI_MSVC_EH_AVAILABLE     MSVC /EH 开档（= CXX14_HAS_MSVC_EH）
 *
 * 旧兼容宏 CXX14_HAS_ITANIUM_EH 的名字/取值/-D 覆盖语义不变（测试/文档用）。
 * ------------------------------------------------------------------------- */
#define CXX14_ABI_ITANIUM_EH_AVAILABLE CXX14_HAS_ITANIUM_EH
#define CXX14_ABI_MSVC_EH_AVAILABLE    CXX14_HAS_MSVC_EH

#endif // _CXX14_DETAIL_PLATFORM_ABI_SELECT_HPP
