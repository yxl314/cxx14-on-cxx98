#ifndef _CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP
#define _CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP 1

// ===========================================================================
// cxx14/detail/platform/os/clock.hpp —— platform::clock 接口（P1 占位）
//
// 平台层差异优化方案 P1：本文件是 P2a/P2b 的 clock 原语接口占位。P1 不定义
// 任何类型/函数，也不改变现有行为 —— 当前计时实现分布在各模块的
// CXX14_PLATFORM_HAS_CLOCK_GETTIME 分支里（chrono / atomic_futex / gthread）。
//
// P2a（POSIX）与 P2b（Win32/SINGLE）分别在各自 os/<name>/ 下实现：
//   * POSIX：clock_gettime / gettimeofday 兼容路径（含 macOS 无
//     pthread_mutex_timedlock 的既有回退口径）；
//   * Win32：GetSystemTimeAsFileTime / QueryPerformanceCounter 等；
//   * SINGLE：time() 级退化（诚实降级，不拿墙钟冒充单调时钟）。
// 然后由 P3 在公开层经 platform_backend<id> 选择。
//
// 本目录是后端轴：允许系统头/原始宏；不实现 C++14 语义（steady_clock 等仍由
// chrono 模块组合）。
// ===========================================================================

#endif // _CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP
