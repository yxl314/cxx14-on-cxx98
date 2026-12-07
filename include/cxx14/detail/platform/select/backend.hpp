#ifndef _CXX14_DETAIL_PLATFORM_SELECT_BACKEND_HPP
#define _CXX14_DETAIL_PLATFORM_SELECT_BACKEND_HPP 1

// ===========================================================================
// cxx14/detail/platform/select/backend.hpp —— platform_backend<id> 后端类型选择
//
// 平台层差异优化方案 P1：这层把「哪个 OS 后端」做成编译期选择（非类型模板
// 参数 + 全特化），目标接口（方案 §3）：
//
//   platform_backend<id_posix>::mutex / condition_variable / thread / clock
//   platform_backend<id_win32>::...
//   platform_backend<id_single>::...
//
// P1 只搭空特化骨架：给出三套 OS 后端的**标签类型**（os_tag）与 available
// 标记，供 P2a/P2b 的后端实现挂接、P3/P5 的上层选择使用。mutex/
// condition_variable/thread 的 typedef 由 P3（公开层接线）补充；clock /
// wait_address 的 typedef 由 P5 补齐（P2a/P2b 已分别提供三个 OS 后端的同名
// 结构，INTERFACE.md §2/§3）。本头只做 typedef，不引入任何后端语义、不改公开
// 类型布局，也不包含系统头/OS 后端头：目标类型在此**前向声明**，完整定义由
// detail/platform/os/backend.hpp 按归一化 gthread 宏 include 一个后端提供。
//
// 约束（方案 §规则）：
//   * select/ 不出现原始宏、系统头、裸属性；只消费 ID/能力值；
//   * TMP 只做选择/适配，层级不超过两层（P 后续任务勿在此再加一层模板）；
//   * 公开类型保持原布局：本头只做 typedef/tag，不定义存储。
// ===========================================================================

#include <cxx14/detail/platform/select/platform_id.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

/* OS 后端标签：P2a/P2b 的 gthread 原语与 P3 的公开类型适配都从这里取
 * 「当前是哪个 OS 后端」，不用再看原始宏。 */
struct os_posix_backend_tag
{
};

struct os_win32_backend_tag
{
};

struct os_single_backend_tag
{
};

/* P1/D9：并发后端胶水的类型也收进本选择表（实现/定义在
 * detail/concurrency/concurrency_backend.hpp；select/ 只前向声明 + typedef，
 * 不引入 gthread/系统头）。os/backend.hpp 与 concurrency_backend.hpp 都经
 * platform_backend<id> 取后端类型，选择规则只在本文件一份。 */
struct concurrency_ops;

/* P5：三个 OS 后端的 clock / wait_address 类型前向声明（完整定义在
 * detail/platform/os/<name>/{clock,wait_address}.hpp，由 os/backend.hpp 按
 * CXX14_GTHREAD_* 选择 include 一个）。select/ 只做选择，不引入系统头，故
 * 这里只前向声明 + typedef；上层需要完整接口时改走
 * platform::backend_clock / platform::backend_wait_address。 */
namespace posix
{
struct clock;
struct wait_address;
} // namespace posix

namespace win32
{
struct clock;
struct wait_address;
} // namespace win32

namespace single
{
struct clock;
struct wait_address;
} // namespace single

/* 主模板不定义：未特化 ID 是编译期错误。 */
template<platform_id P>
struct platform_backend;

/* POSIX 后端：clock / wait_address typedef 由 P5 补；mutex/thread 等公开类型
 * 的适配入口由 P3 补（P2a 已提供 __gthread_* / wait_address / clock 实现）。 */
template<>
struct platform_backend<id_posix>
{
  typedef os_posix_backend_tag os_tag;
  typedef concurrency_ops concurrency;  /* P1/D9：并发原语胶水 */
  typedef posix::clock clock;
  typedef posix::wait_address wait_address;
  enum
  {
    available = 1
  };
};

/* Win32 后端（P2b 实现；P5 补 clock / wait_address typedef）。 */
template<>
struct platform_backend<id_win32>
{
  typedef os_win32_backend_tag os_tag;
  typedef concurrency_ops concurrency;  /* P1/D9：并发原语胶水 */
  typedef win32::clock clock;
  typedef win32::wait_address wait_address;
  enum
  {
    available = 1
  };
};

/* 单线程退化后端（P2b 实现；等待为显式忙等退化，能力见 platform_traits）。 */
template<>
struct platform_backend<id_single>
{
  typedef os_single_backend_tag os_tag;
  typedef concurrency_ops concurrency;  /* P1/D9：并发原语胶水 */
  typedef single::clock clock;
  typedef single::wait_address wait_address;
  enum
  {
    available = 1
  };
};

/* 便捷别名：当前平台（CXX14_PLATFORM_ID 由 detect.hpp 给出）的 OS 后端标签。 */
template<platform_id P>
struct platform_os_tag
{
  typedef typename platform_backend<P>::os_tag type;
};

} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // _CXX14_DETAIL_PLATFORM_SELECT_BACKEND_HPP
