// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
#ifndef CXX14_DETAIL_PLATFORM_ARCH_CACHE_LINE_HPP
#define CXX14_DETAIL_PLATFORM_ARCH_CACHE_LINE_HPP 1

// cxx14/detail/platform/arch/cache_line.hpp —— 架构轴（cache line / 对齐 /
// 原子宽度与 32 位撕裂）
//
// 架构事实来自 detect.hpp 的归一化宏（CXX14_ARCH_X86 / _X86_64 / _ARM / _ARM64 /
// _GENERIC）；本文件只做「架构 → 常量/工具」的映射，不重复探测原始宏、不引入
// 系统头、不做条件 include。atomic_futex 的等待字（32 位）用
// is_native_atomic_width<4> 做编译期自检：futex/WaitOnAddress 直接按 32 位字地址
// 等待，等待字必须是原生原子宽度。现有代码没有 cache line 伪共享填充；padding
// 工具不改变任何现有类型布局。
//
// 口径：
//   * max_native_atomic_size（无撕裂原生 load/store 最大宽度，保守口径）：
//     x86_64/arm64=8（对齐 8 字节 load/store 原子/单指令）；x86/arm（32 位）=4
//     （对齐 8 字节普通 load/store 可能撕裂，需 RMW/锁）；generic=4（保守）。
//   * max_native_rmw_size（硬件原子 RMW 可达最大宽度）：x86-32（lock cmpxchg8b
//     循环）/x86_64/arm64=8，arm32=4；这是「可无锁实现」口径，非单指令保证。
//   * cache_line_size 取该架构最常见值（x86/x86_64/arm64=64，arm32=32），仅用于
//     伪共享隔离/填充建议，不参与正确性判断。
//
// 本目录是后端轴：允许原始架构宏/系统头/内建/内联汇编；本文件当前不需要它们
// （只消费归一化宏与编译器属性宏）。

#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/compiler/compiler.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{
namespace arch
{

/* ---------------------------------------------------------------------------
 * 1. 架构归一化常量（C++98 enum 常量；全部来自 detect.hpp 的归一化宏）
 *
 * 注意：这些宏是 0/1 整型常量，组合用**按位或**而非逻辑或——clang 3.4 的
 * -Wconstant-logical-operand 会对「常量 || 常量」告警；按位或在整型常量上
 * 语义等价且无告警。
 * ------------------------------------------------------------------------- */
enum
{
	/// 是否 32 位目标（x86 / arm 视为 32 位；x86_64/arm64 为 64 位）。
	is_32bit = (CXX14_ARCH_X86 | CXX14_ARCH_ARM) ? 1 : 0,

	/// 指针宽度（位；generic 保守取 32）。
	pointer_bits = is_32bit ? 32 : 64,

	/// cache line 字节数（伪共享隔离建议值；不参与正确性）。
	cache_line_size = (CXX14_ARCH_X86 | CXX14_ARCH_X86_64
	                   | CXX14_ARCH_ARM64)
	                      ? 64
	                      : (CXX14_ARCH_ARM ? 32 : 64),

	/// 无撕裂原生 load/store 的最大宽度（字节；见文件头口径）。
	max_native_atomic_size = (CXX14_ARCH_X86_64 | CXX14_ARCH_ARM64)
	                             ? 8
	                             : (CXX14_ARCH_X86 | CXX14_ARCH_ARM ? 4 : 4),

	/// 硬件原子 RMW 可达的最大宽度（字节；见文件头口径）。
	max_native_rmw_size = (CXX14_ARCH_X86 | CXX14_ARCH_X86_64
	                       | CXX14_ARCH_ARM64)
	                          ? 8
	                          : 4,

	/// 是否有单指令 64 位 CAS（x86: cmpxchg8b；x86_64/arm64: 原生）。
	has_64bit_cmpxchg = (CXX14_ARCH_X86 | CXX14_ARCH_X86_64
	                     | CXX14_ARCH_ARM64)
	                        ? 1
	                        : 0,

	/// wait_address 契约的等待字宽度/对齐（完整 32 位字）。
	wait_word_size = 4,
	wait_word_align = 4
};

/* ---------------------------------------------------------------------------
 * 2. 宽度判据模板（C++98：非类型模板参数 + enum 常量，无 SFINAE）
 * ------------------------------------------------------------------------- */

/// _Size 字节是否是不超过「无撕裂原生宽度」的 2 的幂宽度。
template <unsigned _Size>
struct is_native_atomic_width
{
	enum
	{
		value = (_Size != 0 && (_Size & (_Size - 1)) == 0
		         && _Size <= (unsigned)::cxx14::detail::platform::arch::
		                max_native_atomic_size)
		            ? 1
		            : 0
	};
};

/// _Size 字节是否是硬件原子 RMW 可无锁实现的 2 的幂宽度。
template <unsigned _Size>
struct is_native_rmw_width
{
	enum
	{
		value = (_Size != 0 && (_Size & (_Size - 1)) == 0
		         && _Size <= (unsigned)::cxx14::detail::platform::arch::
		                max_native_rmw_size)
		            ? 1
		            : 0
	};
};

/// 该宽度在 32 位目标上做普通 load/store 是否需要走 RMW/锁以免撕裂。
template <unsigned _Size>
struct requires_rmw_for_teardown_free_load_store
{
	enum
	{
		value = _Size > (unsigned)::cxx14::detail::platform::arch::
		            max_native_atomic_size
		            ? 1
		            : 0
	};
};

/* ---------------------------------------------------------------------------
 * 3. 伪共享隔离工具（C++98，无运行期开销）
 *
 * 现有类型布局**不改变**：这些工具供需要显式隔开热点数据的新代码使用。
 * 用法示例（非现有代码）：
 *   struct counters { arch::cache_line_padding<arch::cache_line_size> pad;
 *                     long value; };
 * ------------------------------------------------------------------------- */

/// 指定字节数的填充（放在热点数据前/后把相邻字段推到下一个 cache line）。
template <unsigned _Bytes>
struct cache_line_padding
{
	char _M_pad[_Bytes];
};

/// 一个完整 cache line 大小的填充块。
struct cache_line
{
	char _M_line[::cxx14::detail::platform::arch::cache_line_size];
};

} // namespace arch
} // namespace platform
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_PLATFORM_ARCH_CACHE_LINE_HPP
