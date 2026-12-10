#ifndef CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP
#define CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP 1

// cxx14/detail/platform/os/clock.hpp —— platform::clock 接口（占位）
//
// clock 原语接口占位：不定义任何类型/函数；当前计时实现分布在各模块的
// CXX14_PLATFORM_HAS_CLOCK_GETTIME 分支里（chrono / atomic_futex / gthread）。
// 各后端在 os/<name>/ 下实现：POSIX clock_gettime / gettimeofday 兼容路径（含
// macOS 无 pthread_mutex_timedlock 的回退口径）；Win32 GetSystemTimeAsFileTime /
// QueryPerformanceCounter 等；SINGLE time() 级退化（诚实降级，不拿墙钟冒充
// 单调时钟）。公开层经 platform_backend<id> 选择。
// 本目录是后端轴：允许系统头/原始宏；不实现 C++14 语义（steady_clock 等仍由
// chrono 模块组合）。

#endif // CXX14_DETAIL_PLATFORM_OS_CLOCK_HPP
