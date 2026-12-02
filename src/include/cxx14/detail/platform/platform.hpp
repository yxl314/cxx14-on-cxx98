#ifndef _CXX14_DETAIL_PLATFORM_PLATFORM_HPP
#define _CXX14_DETAIL_PLATFORM_PLATFORM_HPP 1

// ===========================================================================
// cxx14/detail/platform/platform.hpp —— 平台层总伞头（P1）
//
// 平台层差异优化方案的分层：
//
//   detect.hpp    唯一探测边界：原始宏 → 归一化宏/平台 ID（不含系统头）
//   platform.hpp  本文件：detect + select/* 的总入口；旧宏兼容语义在此收口
//   select/       platform_id / platform_traits / platform_backend /
//                 exception_ptr_ops（局部 TMP 分发，只消费归一化宏/ID）
//   compiler/ os/ arch/ abi/   各轴后端（允许系统头/原始宏；P2/P4/P5 实现）
//
// 本头**不包含任何系统头**，也不 include 具体 OS 后端 —— 与旧
// detail/platform.hpp 的既有约束一致：平台总头可被任意实现头安全包含，不会把
// <pthread.h>/<windows.h> 带进公共 TU。条件 include（选哪个 OS 后端）仍由预
// 处理完成，当前收口在 `detail/concurrency/gthread.hpp` 这个薄转发层；后续
// P3/P5 迁移公开层时同样遵循「选择用宏、实现用模板 trait」的边界。
//
// 旧宏兼容（保持不变，P1 不改任何取值/语义）：
//   CXX14_PLATFORM_POSIX / _WINDOWS
//   CXX14_PLATFORM_HAS_PTHREAD / _HAS_FUTEX / _HAS_CLOCK_GETTIME / _HAS_SYSCALL
//   CXX14_GTHREAD_PTHREAD / _WIN32 / _SINGLE
//   —— 全部由 detect.hpp 定义；旧 include 路径 <cxx14/detail/platform.hpp> 经
//      兼容 shim 转到本头（两个 include 可混用，guard 保证只展开一次）。
//
// 新增归一化入口（P1）：
//   CXX14_PLATFORM_SINGLE
//   CXX14_COMPILER_GNU / _CLANG / _MSVC
//   CXX14_ARCH_X86 / _X86_64 / _ARM / _ARM64 / _GENERIC
//   CXX14_ABI_ITANIUM / _MSVC
//   CXX14_PLATFORM_ID / CXX14_COMPILER_ID / CXX14_ARCH_ID / CXX14_ABI_ID
//   platform_traits<CXX14_PLATFORM_ID>   当前平台能力（编译期）
//   platform_backend<CXX14_PLATFORM_ID>  当前平台 OS 后端选择（编译期）
//
// 使用纪律（方案 §规则，P6a platform_guard 会机器校验）：
//   * 业务头/select/ 不写原始平台宏、不包含平台系统头、不写裸属性；
//     需要能力判断时用 platform_traits，需要后端类型时用 platform_backend；
//   * 原始平台事实只在 detail/platform/detect.hpp 出现；
//   * 本头是 detail 内部实现，只允许库头包含（check_layout L5）。
// ===========================================================================

#include <cxx14/detail/platform/detect.hpp>
#include <cxx14/detail/platform/select/platform_id.hpp>
#include <cxx14/detail/platform/select/traits.hpp>
#include <cxx14/detail/platform/select/backend.hpp>
#include <cxx14/detail/platform/select/exception_ops.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* 当前构建的平台能力与 OS 后端选择（编译期常量/类型，无运行时开销）。
 * P2/P3/P5 迁移时直接用这两个特化，不再在业务头写能力 #if。 */
typedef platform_traits<CXX14_PLATFORM_ID> current_platform_traits;
typedef platform_backend<CXX14_PLATFORM_ID> current_platform_backend;
typedef platform_os_tag<CXX14_PLATFORM_ID>::type current_os_tag;

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_PLATFORM_HPP
