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
// condition_variable/thread/clock 的 typedef 由 P2（后端）与 P3（公开层接线）
// 在各自任务里补充 —— P1 不引入任何后端语义、不改公开类型布局。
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

/* 主模板不定义：未特化 ID 是编译期错误。 */
template<platform_id P>
struct platform_backend;

/* POSIX 后端骨架。
 * TODO(P2a/P3/P5)：补 mutex / recursive_mutex / condition_variable / thread /
 * once / this_thread / clock / wait_address 的类型与适配入口（方案 §接口）。 */
template<>
struct platform_backend<id_posix>
{
  typedef os_posix_backend_tag os_tag;
  enum
  {
    available = 1
  };
};

/* Win32 后端骨架（P2b 实现；P5 的 Win32 wait_address 也挂在这里）。 */
template<>
struct platform_backend<id_win32>
{
  typedef os_win32_backend_tag os_tag;
  enum
  {
    available = 1
  };
};

/* 单线程退化后端骨架（P2b 实现；等待能力按 platform_traits 静态拒绝）。 */
template<>
struct platform_backend<id_single>
{
  typedef os_single_backend_tag os_tag;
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
