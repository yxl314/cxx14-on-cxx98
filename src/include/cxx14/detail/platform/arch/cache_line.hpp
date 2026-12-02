#ifndef _CXX14_DETAIL_PLATFORM_ARCH_CACHE_LINE_HPP
#define _CXX14_DETAIL_PLATFORM_ARCH_CACHE_LINE_HPP 1

// ===========================================================================
// cxx14/detail/platform/arch/cache_line.hpp —— 架构轴接口（P1 占位）
//
// 平台层差异优化方案 P1：本文件是 P5 的 arch 接口占位。P1 不定义任何宏/类型，
// 也不改变现有行为 —— 当前 cache line / 对齐 / 32 位撕裂相关分支仍散在
// atomic 模块里，由 P5 收拢到本目录。
//
// P5 负责：cache line 大小/伪共享间隔、原子宽度与 32 位撕裂相关常量、
// wait_address 的 arch 相关选型（Linux futex / macOS 回退 / Win32 事件）。
// 架构事实由 detect.hpp 的 CXX14_ARCH_* 归一化宏给出，本目录只做后端映射，
// 不重复探测。
//
// 本目录是后端轴：允许原始架构宏/系统头/内建/内联汇编。
// ===========================================================================

#endif // _CXX14_DETAIL_PLATFORM_ARCH_CACHE_LINE_HPP
