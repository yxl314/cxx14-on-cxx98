#ifndef _CXX14_DETAIL_PLATFORM_PLATFORM_HPP
#define _CXX14_DETAIL_PLATFORM_PLATFORM_HPP 1

// ===========================================================================
// cxx14/detail/platform/platform.hpp —— 平台层总伞头（P1）
//
// 平台层差异优化方案的分层：
//
//   detect.hpp    唯一探测边界：原始宏 → 归一化宏/平台 ID（不含系统头）
//   platform.hpp  本文件：detect + select/* + compiler 聚合 + os/backend glue
//                 的总入口；旧宏兼容语义在此收口（first batch/B2 扩展）
//   select/       platform_id / platform_traits / platform_backend /
//                 exception_ptr_ops（局部 TMP 分发，只消费归一化宏/ID）
//   compiler/ os/ arch/ abi/   各轴后端（允许系统头/原始宏；P2/P4/P5 实现）
//
// 说明（first batch / B2 facade 扩展）：本头现在聚合 compiler/* 归一化设施，
// 并在**文件末尾**包含 os/backend.hpp（经条件 include 选择当前 OS 后端）。
// 因此本头会间接带入当前 OS 后端所需的系统头；平台层独占这些系统头，公共
// 模块不再直连 compiler/os/abi/select 子头。条件 include 仍由预处理完成；
// 选择用宏、实现用模板 trait 的边界不变。
// 从 detail/ 根迁移来的、无模块 owner 的基础设施头统一放在
// detail/platform/support/（owner = platform），任何模块头不得直接包含；
// ext_shim 等宏配对头由各模块私有 detail 适配层在正确位置包含。
//
// 旧宏兼容（保持不变，P1 不改任何取值/语义）：
//   CXX14_PLATFORM_POSIX / _WINDOWS
//   CXX14_PLATFORM_HAS_PTHREAD / _HAS_FUTEX / _HAS_CLOCK_GETTIME / _HAS_SYSCALL
//   CXX14_GTHREAD_PTHREAD / _WIN32 / _SINGLE
//   —— 全部由 detect.hpp 定义；旧 include 路径 <cxx14/detail/platform.hpp> 的
//      兼容 shim 已在 P6b 删除（本头是唯一入口）。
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

/* B2 facade 扩展：平台层对业务的唯一入口，聚合编译期事实/ABI 选择/OS 能力。
 * 说明：facade 是平台层内部头，允许向业务屏蔽这些后端的 include 选择。 */
#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/detail/platform/compiler/type_traits_probe.hpp>
#include <cxx14/detail/platform/compiler/stdint.hpp>
#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/compiler/atomic_backend.hpp>
#include <cxx14/detail/platform/compiler/atomic_raw.hpp>

/* support 层由平台 facade 统一带入：模块头不得直接 include support/。 */
#include <cxx14/detail/platform/support/traits_minimal.hpp>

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

/* OS 后端 glue 放在 facade 末尾：os/backend.hpp 会回包含本文件，需先完成
 * current_platform_traits/current_platform_backend/current_os_tag 的定义。 */
#include <cxx14/detail/platform/os/backend.hpp>

/* 旧的 raw 源码兼容别名已全部删除：库/测试统一使用 CXX14_* 平台安全名。 */

#endif // _CXX14_DETAIL_PLATFORM_PLATFORM_HPP
