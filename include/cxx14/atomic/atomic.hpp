// -*- C++ -*- header.

// Copyright (C) 2008-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the
// Free Software Foundation; either version 3, or (at your option)
// any later version.

// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// Under Section 7 of GPL version 3, you are granted additional
// permissions described in the GCC Runtime Library Exception, version
// 3.1, as published by the Free Software Foundation.

// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.

#ifndef CXX14_ATOMIC_HPP
#define CXX14_ATOMIC_HPP 1

/* BUG-CXX14-003 修复（task-127）：libstdc++ 词汇宏窗口。聚合头 include 前
 * 诸宏状态由本头 push，末尾经对称 end 头 pop 恢复（libc++/MSVC 宿主不再
 * 永久泄漏 __try/__glibcxx_* 等宏；GNU 宿主窗口内行为不变）。 */
#include <cxx14/atomic/detail/cxx98_vocab_begin_include.hpp>

// GCC 4.4 的 -Wstrict-aliasing 对 GCC 原始 atomic_base.h 的指针类型双关
// （CXX14_ATOMIC_RAW_FETCH_ADD 等把 _PTp** 视作 char** 做指针算术）会误报；GCC 6.4 源码
// 本身如此（其头作为系统头屏蔽该告警）。本移植头是用户头，故仅在 GCC < 4.6 上
// 把本文件标记为 system header 定点屏蔽（与 functional/function.hpp、
// container/priority_queue.hpp 的既有做法一致；GCC 4.6+ / clang 不受影响）。
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/atomic/detail/traits_minimal_include.hpp>
#include <cxx14/detail/platform/platform.hpp>

#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION < 4006
CXX14_SYSTEM_HEADER
#endif

// ===========================================================================
// cxx14/atomic/atomic.hpp —— C++98 版 <atomic>（GCC 6.4 libstdc++ C++14 分支改造）
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - <atomic>（1256 行）                ：atomic<T>/atomic<T*>/整型特化/别名/自由函数
//   - bits/atomic_base.h（796 行）       ：CXX14_ATOMIC_BASE/atomic_flag/内建分派
//   - bits/atomic_lockfree_defines.h（63）：ATOMIC_*_LOCK_FREE 宏
//
// 口径（docs/cxx14差分-02-STL.md §0）：按 __cplusplus == 201402L 求值 GCC 源，
// 逐段拷贝 C++14 分支；保留类名/成员名/参数名/注释/语句顺序/__atomic_* 内建分派，
// 只做 C++98 词汇替换。
//
// ★ 公开面判定（权威：docs/cxx14差分-04-并发套件.md §6、
//   docs/cxx14模拟-04-并发套件.md §2–§4；单一 seq_cst 政策另见
//   docs/cxx14差分-04-并发套件.md）：
//
//   提供（A/B）：
//     * atomic_flag；atomic<bool>；
//     * 整型特化：char / signed char / unsigned char / short / unsigned short /
//       int / unsigned int / long / unsigned long / long long / unsigned long long /
//       wchar_t（经 CXX14_ATOMIC_BASE，含 fetch_*/++/--/复合赋值）；
//     * 指针特化 atomic<T*>（含指针算术 fetch_add/fetch_sub）；
//     * 非 explicit 自由函数族（atomic_is_lock_free/store/load/exchange/
//       compare_exchange_weak/strong/fetch_*/atomic_flag_*）；
//     * atomic_* 类型别名（剔除了 char16_t/char32_t 两项 C 类别名）；
//     * ATOMIC_*_LOCK_FREE 宏（取值与后端一致，见「0b」节与文件末 B 边界）。
//
//   C 类不提供（C++98 无法诚实兑现；负向用例 neg_atomic_* 固化）：
//     * memory_order 枚举/弱序族、全部 *_explicit、atomic_thread_fence /
//       atomic_signal_fence 公开接口、kill_dependency；
//     * **泛型 atomic<T>**：C++98 无法判定 trivially-copyable，泛化会破坏原子性
//       保证 → 只保留主模板声明（供特化语法），**不给定义**；可用的只有上列
//       整型/指针/bool 特化；
//     * atomic_char16_t / atomic_char32_t（C++98 无 char16_t/char32_t 类型）。
//
//   D 类不提供（C++14 之后废弃/移除）：atomic_init、ATOMIC_VAR_INIT、
//     ATOMIC_FLAG_INIT、volatile 原子操作。
//
//   语义偏差（有意、文档化）：默认构造零初始化（C++14 的 atomic<T> 默认构造
//   不初始化，本库给确定值）；atomic_flag 默认构造即 clear（C++14 依赖
//   ATOMIC_FLAG_INIT，该宏已按 D 类删除，故默认构造必须给出确定状态）。
//   `CXX14_ATOMIC_BASE<>` / `cxx14::spinlock` / `CXX14_ATOMIC_LOCK_GUARD` 是内部/兼容
//   设施，不属 C++14 公开面。
//
//   特性宏 `CXX14_ATOMIC_SEQ_CST_ONLY`（=1）明示「只有单一 seq_cst、无 order
//   形参」。保真度让位于「好 API + 单一强序」：与 GCC 原文的逐行同源率因此
//   下降（见 docs/cxx14差分-04-并发套件.md 的偏差预算 D20–D27）。
//
// C++98 词汇映射（源码行内另有标注）：
//   * 关键字/属性：本头在 C++98 模式下把 `noexcept`、`constexpr`、`alignas(x)`、
//     `alignof(x)` 定义为宏（C++98 里它们都还是普通标识符），于是 GCC 原文的
//     这些 token 可以**逐字保留**；文件末尾 #undef 还原，不污染包含方。
//   * `= delete`：C++98 无该语法且 `delete` 是关键字无法宏化 → 改为同形的
//     「私有未定义拷贝构造/赋值」，可见行为仍为「用即编译失败」（形制差异）。
//   * `= default`：C++98 无该语法 → 改为等价的显式空体/成员初始化。
//   * `template<typename...>`：本模块无变参模板（GCC <atomic> 也没有），无适配。
//   * 右值引用/完美转发：本模块 GCC 源里没有（atomic 的接口全是值/引用形参），
//     无需 move 模块介入。
//   * `auto`/`decltype`：GCC 源本文件未使用。
//
// 后端分派（detail 层，旧自研三后端复用为 GCC `__atomic_*` 内建的 C++98 替身）：
//   __atomic_*（GCC>=4.7/Clang） > __sync_*（GCC>=4.1） > MSVC _Interlocked* > 锁池。
//   检测到 `__atomic_*` 时，类体里的 `CXX14_ATOMIC_RAW_LOAD_N(...)` 等名字直接落到编译器
//   内建（与 GCC 原文一致）；没有内建时（el6 g++ 4.4.7），本头在
//   `detail::atomic_builtin_shim` 里提供**同名**函数并经 using-directive 引入，
//   类体源码不变。MSVC（_MSC_VER，x86/x64）没有 __atomic_*，走
//   <cxx14/detail/platform/compiler/msvc_atomic.hpp> 的 _Interlocked* 后端，同样经 shim 路由；
//   要求 /std:c++14（库本身仍保持 C++98 词汇），实测 19.51 x64/x86。详细矩阵见
//   docs/cxx14差分-04-并发套件.md。
//
// C++17+/C++20 不实现（文档化）：is_always_lock_free、atomic_ref、
// atomic<T>::wait/notify_*。C++14 的 `atomic<T>::value_type`/`difference_type`
// 也非 GCC 6.4 头所提供（C++17 才标准化），但**旧自研版已公开、测试与使用方
// 依赖**，故保留为「非 GCC 原文的兼容成员」并在类内标注。
// ===========================================================================

#include <cstddef>
#include <cstring>
/* 深度扫描 T3：不直接依赖 C99 <stdint.h>——定宽类型由 detail 头统一提供
 * （优先编译器内建宏 __INT8_TYPE__…，无则回退 <stdint.h>；见该头注释）。 */
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/platform.hpp>

/* GCC < 4.7（CentOS 6 的 4.4.7 等）补齐 __ATOMIC_* 常量与 __is_final；
 * 必须在能力探测/后端实现之前包含。 */
#include <cxx14/atomic/detail/pre47_compat_include.hpp>

// GCC 词汇兼容宏（__try/__glibcxx_* 等；宿主非 libstdc++ 时自备）
#include <cxx14/atomic/detail/cxx98_vocab_include.hpp>

/* 平台层 P6b：编译器/内建能力探测、后端选择、C++14 无锁属性宏整体在
 * <cxx14/detail/platform/compiler/atomic_backend.hpp>（原块逐字迁移）；
 * 本头只消费归一化结果（CXX14_ATOMIC_USE_* / CXX14_ATOMIC_BACKEND）。 */
#include <cxx14/detail/platform/platform.hpp>

/* ======================================================================
 * 0c. C++98 词法适配宏（文件末尾 #undef 还原，不污染包含方）
 *
 * C++98 里 noexcept/constexpr/alignas/alignof/static_assert 都还不是关键字，
 * 因此可以把它们定义成宏，让 GCC 6.4 原文里的这些 token **逐字保留**。
 * 语义映射：noexcept→throw()、constexpr→空、alignas(x)→空（C++98 无对齐指定，
 * 本库锁路/内建路都不要求该对齐）、alignof(x)→__alignof__(x)（GNU 扩展）。
 *
 * MSVC 例外（_MSC_VER）：本库在 MSVC 上以 /std:c++14 编译，但 MSVC 默认
 * __cplusplus == 199711L（未开 /Zc:__cplusplus），若照样宏化会把真关键字
 * noexcept/constexpr/alignas/alignof 覆盖成宏。MSVC 本身已支持这些 C++11
 * 关键字，故该分支整体跳过（alignas 因此真正生效，正好满足 msvc_atomic.hpp
 * 的 8 字节对齐要求）；GCC 原文两处 `-__alignof(_M_i)` 的 token 改经
 * CXX14_DETAIL_ALIGNOF 宏（MSVC 上补 int 转换，消除 C4146 告警）。
 * ====================================================================== */
#if __cplusplus < 201103L && !CXX14_COMPILER_MSVC
/* BUG-CXX14-002 修复：用户（或前置兼容头）可能已把 noexcept/constexpr/
 * alignas/alignof 定义成宏（C++98 复用 C++11 源码的常见手法）。旧实现直接
 * 覆盖、文件末再 #undef，会把用户宏永久删除、破坏包含方后续代码。现用
 * #pragma push_macro/pop_macro 配对：本头作用域内使用本头的词法映射，文件末
 * 恢复包含本头之前的用户定义（未定义则恢复为未定义）。仅 GNU/Clang 有该
 * pragma；平台判定经 CXX14_COMPILER_* 归一化宏（platform_guard R1）。 */
# if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG
#  pragma push_macro("noexcept")
#  pragma push_macro("constexpr")
#  pragma push_macro("alignas")
#  pragma push_macro("alignof")
#  define CXX14_ATOMIC_KEYWORD_MACROS_PUSHED 1
/* 先 #undef 再 #define：消除用户已定义同名宏时的 redefinition 告警
 * （与 ext_shim.hpp 对 __glibcxx_assert 的 push/undef/define 手法一致）。 */
#  undef noexcept
#  undef constexpr
#  undef alignas
#  undef alignof
# endif
/* C++98 档：关键字还是普通标识符，故可宏化，让 GCC 原文 token 逐字保留。 */
# define noexcept throw()
/* GCC 的 constexpr 函数隐含 inline；C++98 宏化的同时补 inline，避免命名空间
 * 作用域函数多 TU 重复定义。 */
# define constexpr inline
# define alignas(x)
# define alignof(x) CXX14_ALIGNOF(x)
#endif
#if CXX14_COMPILER_MSVC
/* MSVC 的 __alignof 返回无符号值，直接取负会触发 C4146；本头只拿它构造
 * "最小对齐的假指针"，加一级 int 转换既保持 GCC 原义又零告警。 */
# define CXX14_DETAIL_ALIGNOF(x) (static_cast<int>(CXX14_ALIGNOF_OBJ(x)))
#else
/* 传的是成员表达式（_M_i），用表达式口径（AUD-002 后 CXX14_ALIGNOF 在
 * i386 上只接受类型实参；这里必须保持 AUD-002 之前的 __alignof__ 值）。 */
# define CXX14_DETAIL_ALIGNOF(x) CXX14_ALIGNOF_OBJ(x)
#endif
/* 内联提示统一走平台层属性宏（GNU: inline + always_inline；MSVC: __forceinline）。 */
#define CXX14_ALWAYS_INLINE CXX14_FORCE_INLINE
/* cxx14 适配：libstdc++ 的 __glibcxx_assert 在非 _GLIBCXX_ASSERTIONS 档是空宏，
 * GCC 原文里被断言的局部变量会变成"未使用"（-Wextra 警告）。本头内改成
 * "只做 sizeof 引用、不求值"的断言：零开销、无副作用、变量视为已使用。
 *
 * BUG-atomic-003 修复：原实现 #undef 后重新定义且文件末尾不还原，导致包含本头
 * 的 TU 里宿主（libstdc++）的 __glibcxx_assert 被永久替换成 sizeof 空断言，
 * -D_GLIBCXX_ASSERTIONS 下后续标准头断言被静默关闭（经 cxx14 伞头扩散到多个
 * 聚合头）。改为 push_macro/pop_macro 配对（参照 detail/platform/support/
 * ext_shim.hpp 的既有手法）：本头作用域内保持原行为，文件末尾恢复宿主定义，
 * 不污染包含方。 */
/* 平台判定经 detail/platform/detect.hpp 的归一化宏（原子头已包含
 * platform.hpp），不在公共模块头里直接出现 __GNUC__/__clang__/_MSC_VER。 */
#if CXX14_COMPILER_GNU || CXX14_COMPILER_CLANG || CXX14_COMPILER_MSVC
# pragma push_macro("__glibcxx_assert")
# define CXX14_ATOMIC_ASSERT_PUSHED 1
#endif
#ifdef __glibcxx_assert
# undef __glibcxx_assert
#endif
#define __glibcxx_assert(_Condition) ((void)sizeof(_Condition))
/* C 类不提供 atomic_char16_t/atomic_char32_t：C++98 没有 char16_t/char32_t
 * 类型，本库也不用 __CHAR16_TYPE__/__CHAR32_TYPE__ 宏伪造标准类型名
 * （红线「不用 #define 伪造标准库类型」）。 */

namespace cxx14
{

/* 定宽整型别名（GCC 6.4 <atomic> 别名族用 int_least8_t…、int_fast8_t…、
 * intptr_t/uintptr_t/intmax_t/uintmax_t；C++98 无 <cstdint>，由 detail 头提供）。
 * 这里把名字提到 cxx14 作用域，让 GCC 原文的未限定拼写逐字保留。
 * 注：intmax_t/uintmax_t 不在此列——<chrono>/ratio.hpp 在 cxx14 作用域给了
 * 它们 long long 形制（本库既有公开面），而 <atomic> 别名族要的是 C++14
 * <cstdint> 的 __INTMAX_TYPE__ 形制；两处同名不同类型会在伞头下冲突，故
 * atomic_uintmax_t/atomic_intmax_t 两行改用 detail:: 限定（非 GCC 原文的
 * 2 行差异，已记入 docs/cxx14差分-04-并发套件.md 偏差预算）。 */
using detail::int_least8_t;
using detail::int_least16_t;
using detail::int_least32_t;
using detail::int_least64_t;
using detail::uint_least8_t;
using detail::uint_least16_t;
using detail::uint_least32_t;
using detail::uint_least64_t;
using detail::int_fast8_t;
using detail::int_fast16_t;
using detail::int_fast32_t;
using detail::int_fast64_t;
using detail::uint_fast8_t;
using detail::uint_fast16_t;
using detail::uint_fast32_t;
using detail::uint_fast64_t;
using detail::intptr_t;
using detail::uintptr_t;

/* ======================================================================
 * 2. C++98 基础设施（非 GCC <atomic> 原文；C++98 后端 + 编译期断言）
 *
 * GCC 原文直接使用 libstdc++ 的 type_traits / 内建原语；本库在 detail 里给出
 * C++98 等价物，供三后端分派与"用即编译失败"的约束使用。
 * ====================================================================== */
namespace detail
{

// P21（分析 D7）：最小元编程设施统一来自 detail/traits_minimal.hpp，
// 这里只把名字引入 cxx14::detail（atomic 正文沿用 detail:: 限定名）。
using ::cxx14::detail::minimal::bool_constant;
using ::cxx14::detail::minimal::true_type;
using ::cxx14::detail::minimal::false_type;
using ::cxx14::detail::minimal::is_same;
using ::cxx14::detail::minimal::remove_const;
using ::cxx14::detail::minimal::remove_volatile;
using ::cxx14::detail::minimal::remove_cv;

/* 是否为"完整对象类型"：指针算术 T* + n 的准入条件。
 * void / 函数类型 / 不完整类型都不能做指针算术（std 同样 ill-formed），
 * 用 sizeof(U) 的 SFINAE 探测；三端（GCC 4.4.7 / GCC 9 / GCC 15）一致。 */
template <typename T>
struct is_complete_object_type
{
	template <typename U>
	static char probe(char (*)[sizeof(U)]);
	template <typename U>
	static long probe(...);
	enum { value = sizeof(probe<T>(0)) == 1 };
};

/* C++98 没有 `long long` 的 ISO 拼写许可（-pedantic 会告警）。P22（D5）：
 * 64 位扩展整型统一由 platform/compiler/types.hpp 提供（long_long /
 * unsigned_long_long，诊断抑制同处收口），这里只做本地别名。 */
typedef platform::compiler::long_long cxx14_long_long;
typedef platform::compiler::unsigned_long_long cxx14_unsigned_long_long;

/* 编译期断言：false 档主模板不完整，sizeof 处给出含 static_check 的诊断。 */
template <bool B>
struct static_check;

template <>
struct static_check<true>
{
};

/* BUG-atomic-001 修复：有符号整型二补回绕的加/减，避免 C++ 层有符号溢出 UB。
 * GCC 6.4 原文的 operator++/--/+=/-= 直接调用 __atomic_add_fetch/__sync_*_and_fetch
 * （内建语义为二补回绕、无 UB）；本库需要为“锁池/无内建/MSVC”后端提供同语义原语：
 * 先提升到无符号 64 位做模运算，再转回 T（目标编译器均为二补码截断，实现定义但无 UB）。
 * 仅实例化于 1/2/4/8 字节整型（原子类型全集），不用于指针/浮点/超过 64 位类型。 */
template <typename _Tp>
inline _Tp atomic_wrap_add(_Tp __a, _Tp __b)
{
	return static_cast<_Tp>(
	    static_cast<cxx14_unsigned_long_long>(__a)
	    + static_cast<cxx14_unsigned_long_long>(__b));
}

template <typename _Tp>
inline _Tp atomic_wrap_sub(_Tp __a, _Tp __b)
{
	return static_cast<_Tp>(
	    static_cast<cxx14_unsigned_long_long>(__a)
	    - static_cast<cxx14_unsigned_long_long>(__b));
}

} // namespace detail

/* ======================================================================
 * 3. 自旋锁与 lock_guard（非 GCC <atomic> 原文；锁后端与兼容层使用）
 * ====================================================================== */

/**
 * @brief 不可重入、不可拷贝的自旋锁。
 *
 * 优先 CXX14_ATOMIC_RAW_TEST_AND_SET/CXX14_ATOMIC_RAW_CLEAR（acquire/release），退化到
 * CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET/CXX14_ATOMIC_RAW_SYNC_LOCK_RELEASE（全栅栏）。自旋体按架构插入
 * pause（x86）或 yield（ARM）。用途：锁后端、非原生类型原子操作、ext_shim 的
 * __gnu_cxx::__mutex。局限：不保证异步信号安全；可抢占单核上会空转。
 */
class spinlock
{
public:
	spinlock() : _M_lock(0) { }
	~spinlock() { }

	/// 获得锁；已被占用时忙等。
	void lock()
	{
#if CXX14_ATOMIC_USE_BUILTINS
		while (CXX14_ATOMIC_RAW_TEST_AND_SET(&_M_lock, __ATOMIC_ACQUIRE))
			CXX14_DETAIL_CPU_RELAX();
#elif CXX14_ATOMIC_USE_MSVC
		while (detail::msvc_atomic::flag_test_and_set(&_M_lock))
			CXX14_DETAIL_CPU_RELAX();
#else
		while (CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(&_M_lock, 1))
			CXX14_DETAIL_CPU_RELAX();
#endif
	}

	/// 尝试获得锁；成功返回 true。
	bool try_lock()
	{
#if CXX14_ATOMIC_USE_BUILTINS
		return !CXX14_ATOMIC_RAW_TEST_AND_SET(&_M_lock, __ATOMIC_ACQUIRE);
#elif CXX14_ATOMIC_USE_MSVC
		return !detail::msvc_atomic::flag_test_and_set(&_M_lock);
#else
		return CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(&_M_lock, 1) == 0;
#endif
	}

	/// 释放锁（release 语义）。
	void unlock()
	{
#if CXX14_ATOMIC_USE_BUILTINS
		CXX14_ATOMIC_RAW_CLEAR(&_M_lock, __ATOMIC_RELEASE);
#elif CXX14_ATOMIC_USE_MSVC
		// 单序政策：clear 用 seq_cst 全栅栏实现（比 GCC 原文的 release 更强，合法）。
		detail::msvc_atomic::flag_clear(&_M_lock);
#else
		CXX14_ATOMIC_RAW_SYNC_LOCK_RELEASE(&_M_lock);
#endif
	}

private:
	spinlock(const spinlock&);
	spinlock& operator=(const spinlock&);

	unsigned char _M_lock; // 0 = 空闲，1 = 已占用
};

/**
 * @brief 作用域锁：构造时 lock()，析构时 unlock()。不可拷贝。
 *
 * cxx14 适配（task-40，与并发套件 T9 <mutex> 模块协同）：<mutex> 模块
 * （GCC 6.4 bits/std_mutex.h 移植）已提供公开的 `cxx14::lock_guard<_Mutex>`；
 * atomic 内部自旋锁 guard 若继续用 `cxx14::lock_guard`，伞头同址包含时会重定义。
 * 故内部 guard 改名为 `cxx14::CXX14_ATOMIC_LOCK_GUARD`（保留在 cxx14 作用域，供
 * `atomic_test.cpp` 等直接引用；等价语义、纯内部设施）。公开的
 * `cxx14::spinlock` 与 atomic 全部公开接口保持不变。
 */
template <typename Lock>
class CXX14_ATOMIC_LOCK_GUARD
{
public:
	explicit CXX14_ATOMIC_LOCK_GUARD(Lock& lock) : _M_lock(lock) { _M_lock.lock(); }
	~CXX14_ATOMIC_LOCK_GUARD() { _M_lock.unlock(); }

private:
	CXX14_ATOMIC_LOCK_GUARD(const CXX14_ATOMIC_LOCK_GUARD&);
	CXX14_ATOMIC_LOCK_GUARD& operator=(const CXX14_ATOMIC_LOCK_GUARD&);

	Lock& _M_lock;
};

namespace detail
{

/* ======================================================================
 * 4. 后端原语（非 GCC <atomic> 原文；GCC __atomic_* / __sync_* 的 C++98 替身）
 * ====================================================================== */

enum atomic_backend_id
{
	atomic_backend_lock = 0,
	atomic_backend_sync = 1,
	atomic_backend_atomic = 2,
	atomic_backend_msvc = 3
};

/**
 * @brief 锁后端使用的自旋锁池：按对象地址散列到 64 把锁。
 *
 * 不在每个原子对象内嵌锁（否则 sizeof(atomic<T>) 不再是 sizeof(T)）。
 * 静态存储期对象先零初始化，锁字在池构造前已是 0（空闲）。
 */
template <typename Tag>
struct spinlock_pool
{
	enum { lock_count = 64 };

	static spinlock& select(const void* address)
	{
		::std::size_t index = reinterpret_cast< ::std::size_t>(address) >> 4;
		return locks_[index & (lock_count - 1)];
	}

private:
	static spinlock locks_[lock_count];
};

template <typename Tag>
spinlock spinlock_pool<Tag>::locks_[spinlock_pool<Tag>::lock_count];

struct atomic_lock_pool_tag
{
};

typedef spinlock_pool<atomic_lock_pool_tag> atomic_lock_pool;

/**
 * @brief 编译期"该类型原子宽度是否恒定无锁"的判据。
 *
 * 有 CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE 时直接问编译器（避免 8 字节原子拖进 libatomic
 * 导致链接失败）；没有时按"不宽于指针"的保守判据近似。
 */
#if CXX14_ATOMIC_USE_ALWAYS_LOCK_FREE
template <typename T>
struct compile_time_lock_free
{
	/* BUG-atomic-002 修复：判据只信 __atomic_always_lock_free（编译器保证该宽度
	 * 在所有地址上恒无锁）。原实现额外叠加 `sizeof(T) <= sizeof(void*)` 的保守
	 * 上限：32 位目标上 8 字节原子会被强制降级到锁池，而 ATOMIC_LLONG_LOCK_FREE
	 * 仍取编译器权威值 2（恒无锁）→ 宏与运行期 is_lock_free() 自相矛盾，且与
	 * std::atomic 差分（std 在 i686 为 is_lock_free()==true）。
	 * 现在：编译器判定恒无锁（如 i686 的 cmpxchg8b）→ 用 __atomic_* 内建，宏 2
	 * 与运行期 true 一致；判定不能恒无锁（如无 cmpxchg8b 的 i386）→ 仍降级锁池
	 * （不会拖入 libatomic，宏为 1/0 时允许运行期 false，见“B 边界”注释）。 */
	enum
	{
		value = CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE(sizeof(T), 0) ? 1 : 0
	};
};
#elif CXX14_ATOMIC_USE_MSVC
/* MSVC 后端覆盖的宽度（1/2/4/8 字节）在 x86/x64 上恒无锁。 */
template <typename T>
struct compile_time_lock_free
{
	enum { value = msvc_atomic::is_lock_free_size<sizeof(T)>::value };
};
#else
template <typename T>
struct compile_time_lock_free
{
	enum { value = (sizeof(T) <= sizeof(void*)) ? 1 : 0 };
};
#endif

/**
 * @brief 单个类型 T 的后端选择：默认后端 + 非恒定无锁时降级到锁后端。
 */
template <typename T>
struct selected_backend
{
#if (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_ATOMIC) \
    && CXX14_ATOMIC_USE_ALWAYS_LOCK_FREE \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_ATOMIC
		            : CXX14_ATOMIC_BACKEND_LOCK
	};
#elif CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_SYNC
	/* __sync_* 没有原子的 load/store。32 位平台上 8 字节类型的普通
	   读写会分两次 32 位访问；用锁池而不是普通读写冒充原子访问。
	   该降级同时让 is_lock_free() 的 false 与实际后端一致。 */
	enum
	{
		value = (sizeof(T) <= sizeof(void *))
		            ? CXX14_ATOMIC_BACKEND_SYNC

		            : CXX14_ATOMIC_BACKEND_LOCK
	};
#elif (CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_MSVC) \
    && CXX14_ATOMIC_USE_MSVC
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_MSVC

		            : CXX14_ATOMIC_BACKEND_LOCK
	};
#else
	enum { value = CXX14_ATOMIC_BACKEND };
#endif
};

/**
 * @brief `is_lock_free()` 的编译期判据（BUG-atomic-002 修复配套）。
 *
 * 原实现运行期调用 `__atomic_is_lock_free`：32 位目标上该符号由 libatomic 提供，
 * 一旦 8 字节原子改走 __atomic 内建就直接链接失败（libstdc++ 自己链了 libatomic，
 * 本库是 header-only 用户代码，不能要求 -latomic）。改为编译期常量：
 *   * LOCK 后端                         -> 0（自旋锁池实现，恒非无锁）
 *   * ATOMIC 后端 + always_lock_free 可用 -> __atomic_always_lock_free（编译期常量）
 *   * MSVC 后端                         -> msvc_atomic::is_lock_free_size<尺寸>
 *   * SYNC 后端                         -> 1（<=指针宽度，__sync RMW 恒无锁；
 *                                          宽于指针的已在 selected_backend 降级 LOCK）
 * 该判据与 selected_backend / ATOMIC_*_LOCK_FREE 宏同源，三者保持一致。
 */
template <typename T>
struct lock_free_check
{
#if CXX14_ATOMIC_USE_ALWAYS_LOCK_FREE
	enum
	{
		value = (static_cast<int>(selected_backend<T>::value)
		             == static_cast<int>(atomic_backend_lock))
		            ? 0
		            : (CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE(sizeof(T), 0) ? 1 : 0)
	};
#elif CXX14_ATOMIC_USE_MSVC
	/* BUG-ATOMIC-006 修复：与上面两个后端分支同源——先尊重 selected_backend，
	 * FORCE_LOCK_BACKEND（或宽类型降级）时 selected_backend==lock => 非无锁；
	 * 只有后端确为 MSVC _Interlocked* 路径时才按宽度判据报 true。
	 * 修复前本分支无条件 msvc_atomic::is_lock_free_size → MSVC 上
	 * CXX14_FORCE_LOCK_BACKEND 的 TU 里 atomic<int>::is_lock_free() 仍为 true，
	 * 与原子后端矩阵哨兵（atomic_backend_lock_test）的宏/is_lock_free 一致性断言冲突。 */
	enum
	{
		value = (static_cast<int>(selected_backend<T>::value)
		             == static_cast<int>(atomic_backend_lock))
		            ? 0
		            : (msvc_atomic::is_lock_free_size<sizeof(T)>::value ? 1 : 0)
	};
#else
	enum
	{
		value = (static_cast<int>(selected_backend<T>::value)
		             == static_cast<int>(atomic_backend_lock))
		            ? 0
		            : 1
	};
#endif
};

/**
 * @brief 后端原语表：Backend 为 atomic_backend_id，T 为整型（或指针）。
 *
 * 每个后端提供同一组静态函数（T1 单序政策：无 order 形参，语义固定 seq_cst）：
 *   load(const T*) -> T
 *   store(T*, T)
 *   exchange(T*, T) -> T
 *   compare_exchange(T*, T&, T) -> bool（失败序同为 seq_cst）
 *   fetch_add/fetch_sub/fetch_and/fetch_or/fetch_xor(T*, T) -> T（旧值）
 */
template <int Backend, typename T>
struct atomic_ops;

#if CXX14_ATOMIC_USE_BUILTINS
/// __atomic_* 后端：一律 `__ATOMIC_SEQ_CST`（T1：单一强序）。
template <typename T>
struct atomic_ops<atomic_backend_atomic, T>
{
	static T load(const T* address)
	{
		/* A4（v8.3.1 真实项目 canary）：GCC 14/15 在 -O2/-O3 下对这里深度内联
		 * 的 8 字节 __atomic_load_n 产生 -Wstringop-overflow 误报：
		 *   atomic.hpp:600:24: warning: '__atomic_load_8' writing 8 bytes into
		 *   a region of size 0 overflows the destination
		 * 证据/定位（_matrix/canary/README.md §A4）：
		 *   * 最小复现：g++ 14.3.0 / 15.2.0，-std=c++11|14 -O2|-O3 + 本库
		 *     include，ConcurrentQueue 显式 producer enqueue_bulk（BLOCK_SIZE=4）
		 *     即可复现；g++ 11.5.0、clang 22 与 -O0/-O1 不复现；
		 *   * 同一误报在宿主 libstdc++ 的 std::atomic load
		 *     （bits/atomic_base.h:501）上同样出现 ⇒ 不是本 wrapper 写法问题；
		 *     改写为 __atomic_load/volatile 指针/临时变量后告警只是迁移到新行，
		 *     不消失，故不改热路径。
		 * 因此只做「本函数一行」的最小范围抑制（GCC 版本守卫取 >= 12：14/15
		 * 实测复现、11 不复现，12/13 未实测按保守上界纳入）。抑制范围不含任何
		 * 内存写入语义，库的原子语义/性能路径不变。
		 * 守卫用平台层归一化宏（CXX14_COMPILER_*，business 头不得出现原始
		 * __GNUC__/__clang__）；GCC 诊断 pragma 由本文件就近使用（编译器轴
		 * 已有 CXX14_DETAIL_DIAG_* 通用封装，但无该告警专用宏；如需全库复用
		 * 再收进 detail/platform/compiler/diagnostics.hpp）。 */
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 12000
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wstringop-overflow"
#endif
		return CXX14_ATOMIC_RAW_LOAD_N(const_cast<T*>(address), __ATOMIC_SEQ_CST);
#if CXX14_COMPILER_GNU && CXX14_COMPILER_VERSION >= 12000
# pragma GCC diagnostic pop
#endif
	}

	static void store(T* address, T value)
	{
		CXX14_ATOMIC_RAW_STORE_N(address, value, __ATOMIC_SEQ_CST);
	}

	static T exchange(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_EXCHANGE_N(address, value, __ATOMIC_SEQ_CST);
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		return CXX14_ATOMIC_RAW_COMPARE_EXCHANGE_N(address, &expected, desired, 0,
		                                   __ATOMIC_SEQ_CST,
		                                   __ATOMIC_SEQ_CST);
	}

	static T fetch_add(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_ADD(address, value, __ATOMIC_SEQ_CST);
	}

	static T fetch_sub(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_SUB(address, value, __ATOMIC_SEQ_CST);
	}

	static T fetch_and(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_AND(address, value, __ATOMIC_SEQ_CST);
	}

	static T fetch_or(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_OR(address, value, __ATOMIC_SEQ_CST);
	}

	static T fetch_xor(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_XOR(address, value, __ATOMIC_SEQ_CST);
	}

	/* BUG-atomic-001 修复：GCC 6.4 原文 operator++/--/+=/-= 直接使用
	 * __atomic_add_fetch/__atomic_sub_fetch（返回值=新值、二补回绕无 UB）。 */
	static T add_fetch(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_ADD_FETCH(address, value, __ATOMIC_SEQ_CST);
	}

	static T sub_fetch(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_SUB_FETCH(address, value, __ATOMIC_SEQ_CST);
	}
};
#endif // CXX14_ATOMIC_USE_BUILTINS

#if CXX14_ATOMIC_USE_SYNC
/// __sync_* 后端：__sync_* 本身即全栅栏，前后补 CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE()；语义 seq_cst。
template <typename T>
struct atomic_ops<atomic_backend_sync, T>
{
	/* BUG-atomic-004 修复：__sync_* 没有原子 load/store，原先用普通读写冒充，
	 * 与并发 RMW 构成 C++ 数据竞争（TSAN 报 race，形式 UB）。改为：
	 *   load  = CAS(p, 0, 0) 的返回值（__sync_val_compare_and_swap 无论是否交换
	 *           都原子返回旧值，是标准的“CAS 读”）；
	 *   store = CAS 循环（把当前值 CAS 成新值），全程原子。 */
	static T load(const T* address)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T value = CXX14_ATOMIC_RAW_SYNC_LOAD(const_cast<T*>(address),
		                                     static_cast<T>(0));
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return value;
	}

	static void store(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T expected = load(address);
		while (!compare_exchange(address, expected, value))
		{
			// compare_exchange 失败时已把最新值写回 expected，直接重试。
		}
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
	}

	static T exchange(T* address, T value)
	{
		T old = load(address);
		while (!compare_exchange(address, old, value))
		{
			// compare_exchange 失败时已把最新值写回 old，直接重试。
		}
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_VAL_CAS(address, expected, desired);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		if (old == expected)
			return true;
		expected = old; // 失败：按 C++11 语义把当前值写回 expected
		return false;
	}

	static T fetch_add(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_ADD(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	static T fetch_sub(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_SUB(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	static T fetch_and(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_AND(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	static T fetch_or(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_OR(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	static T fetch_xor(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T old = CXX14_ATOMIC_RAW_SYNC_FETCH_XOR(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return old;
	}

	/* BUG-atomic-001 修复：__sync_add_and_fetch/__sync_sub_and_fetch 内建
	 * 返回值=新值、二补回绕无 UB，供 operator++/--/+=/-= 使用。 */
	static T add_fetch(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T nv = CXX14_ATOMIC_RAW_SYNC_ADD_AND_FETCH(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return nv;
	}

	static T sub_fetch(T* address, T value)
	{
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		T nv = CXX14_ATOMIC_RAW_SYNC_SUB_AND_FETCH(address, value);
		CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
		return nv;
	}
};
#endif // CXX14_ATOMIC_USE_SYNC

#if CXX14_ATOMIC_USE_MSVC
/// MSVC xxx_Interlocked* 后端：全部操作 seq_cst（见 detail/platform/compiler/msvc_atomic.hpp）。
/// 只覆盖 1/2/4/8 字节整型与指针；selected_backend 会把其它宽度降级到锁后端。
template <typename T>
struct atomic_ops<atomic_backend_msvc, T>
{
	typedef msvc_atomic::ops<T> _Ops;

	static T load(const T* address)
	{
		return _Ops::load(address);
	}

	static void store(T* address, T value)
	{
		_Ops::store(address, value);
	}

	static T exchange(T* address, T value)
	{
		return _Ops::exchange(address, value);
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		return _Ops::compare_exchange(address, expected, desired);
	}

	static T fetch_add(T* address, T value)
	{
		return _Ops::fetch_add(address, value);
	}

	static T fetch_sub(T* address, T value)
	{
		return _Ops::fetch_sub(address, value);
	}

	static T fetch_and(T* address, T value)
	{
		return _Ops::fetch_and(address, value);
	}

	static T fetch_or(T* address, T value)
	{
		return _Ops::fetch_or(address, value);
	}

	static T fetch_xor(T* address, T value)
	{
		return _Ops::fetch_xor(address, value);
	}

	/* BUG-atomic-001 修复：MSVC 后端无 *_and_fetch 原语，用 fetch_* 的旧值 +
	 * 无符号回绕辅助函数计算新值（不再触发 C++ 有符号溢出 UB）。 */
	static T add_fetch(T* address, T value)
	{
		T old = _Ops::fetch_add(address, value);
		return atomic_wrap_add(old, value);
	}

	static T sub_fetch(T* address, T value)
	{
		T old = _Ops::fetch_sub(address, value);
		return atomic_wrap_sub(old, value);
	}
};
#endif // CXX14_ATOMIC_USE_MSVC

/// 锁后端：用全局自旋锁池保护普通读写；临界区即 full barrier，语义 seq_cst。
template <typename T>
struct atomic_ops<atomic_backend_lock, T>
{
	static spinlock& mutex_for(const void* address)
	{
		return atomic_lock_pool::select(address);
	}

	static T load(const T* address)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		return *address;
	}

	static void store(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		*address = value;
	}

	static T exchange(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = value;
		return old;
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		if (*address == expected)
		{
			*address = desired;
			return true;
		}
		expected = *address;
		return false;
	}

	/* BUG-atomic-001 修复：原实现用 C++ 有符号加法 old + value，在 INT_MAX /
	 * INT_MIN 处是 signed overflow UB；改用无符号回绕辅助函数（结果与 std 的
	 * 二补回绕一致）。 */
	static T fetch_add(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = atomic_wrap_add(old, value);
		return old;
	}

	static T fetch_sub(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = atomic_wrap_sub(old, value);
		return old;
	}

	static T fetch_and(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old & value);
		return old;
	}

	static T fetch_or(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old | value);
		return old;
	}

	static T fetch_xor(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		T old = *address;
		*address = static_cast<T>(old ^ value);
		return old;
	}

	/* BUG-atomic-001 修复：供 operator++/--/+=/-= 使用的新值原语（无有符号 UB）。 */
	static T add_fetch(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		*address = atomic_wrap_add(*address, value);
		return *address;
	}

	static T sub_fetch(T* address, T value)
	{
		CXX14_ATOMIC_LOCK_GUARD<spinlock> guard(mutex_for(address));
		*address = atomic_wrap_sub(*address, value);
		return *address;
	}
};

/* ======================================================================
 * 5. 编译器 __atomic_* 内建名的 C++98 替身（仅无内建的编译器需要）
 *
 * GCC 源码在类体里直接写 CXX14_ATOMIC_RAW_LOAD_N / CXX14_ATOMIC_RAW_STORE_N / ... 本库在
 * 有内建时原样交给编译器；没有内建时（g++ 4.4.7）在同名 shim 里用三后端实现，
 * 再经 using-directive 引入 cxx14，使类体源码不变。
 * ====================================================================== */
#if !CXX14_ATOMIC_USE_BUILTINS
namespace atomic_builtin_shim
{

/* 形参写成「指针模板参数 + remove_cv」形态：GCC 类体里 load() 是 const 成员，
 * 会把 `const T*` 传给内建；C++98 的普通模板无法同时推导 const 指针与值，
 * 故把类型退化到 remove_cv 后再走三后端（语义不变；不带运行期断言）。 */

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_LOAD_N_SHIM(const _PTp* __p, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::load(
      const_cast<_Tp*>(__p));
}

template <typename _PTp>
inline void
CXX14_ATOMIC_STORE_N_SHIM(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  atomic_ops<selected_backend<_Tp>::value, _Tp>::store(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_EXCHANGE_N(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  (void)__order;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::exchange(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline bool
CXX14_ATOMIC_COMPARE_EXCHANGE_N_SHIM(_PTp* __p,
                                 typename remove_cv<_PTp>::type* __expected,
                                 typename remove_cv<_PTp>::type __desired,
                                 bool __is_weak, int __succ, int __fail)
{
  typedef typename remove_cv<_PTp>::type _Tp;
  // __is_weak：允许伪失败的内建形态；本实现不主动制造伪失败（合法）。
  (void)__is_weak;
  (void)__succ;
  (void)__fail;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::compare_exchange(
      const_cast<_Tp*>(__p), *__expected, __desired);
}

#define CXX14_DETAIL_FETCH_SHIM(_Name, _RawName)                              \
  template <typename _PTp>                                                    \
  inline typename remove_cv<_PTp>::type                                       \
  _RawName(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)        \
  {                                                                           \
    typedef typename remove_cv<_PTp>::type _Tp;                               \
    (void)__order;                                                            \
    return atomic_ops<selected_backend<_Tp>::value, _Tp>::_Name(              \
        const_cast<_Tp*>(__p), __v);      \
  }

/* 无内建编译器（g++4.4.7 / MSVC intrinsics 后端）的替身名必须与类体里
 * CXX14_ATOMIC_RAW_* 宏名同集合：本区函数用 using-directive 引入 cxx14，
 * 因此名字必须完全一致（raw 重构时漏改了这 5 个整型 fetch 族，MSVC 上表现为
 * “未找到匹配的重载函数”）。指针重载在下方单独提供（第二参数是字节偏移）。 */
CXX14_DETAIL_FETCH_SHIM(fetch_add, CXX14_ATOMIC_RAW_FETCH_ADD)
CXX14_DETAIL_FETCH_SHIM(fetch_sub, CXX14_ATOMIC_RAW_FETCH_SUB)
CXX14_DETAIL_FETCH_SHIM(fetch_and, CXX14_ATOMIC_RAW_FETCH_AND)
CXX14_DETAIL_FETCH_SHIM(fetch_or, CXX14_ATOMIC_RAW_FETCH_OR)
CXX14_DETAIL_FETCH_SHIM(fetch_xor, CXX14_ATOMIC_RAW_FETCH_XOR)


#undef CXX14_DETAIL_FETCH_SHIM

/* 指针变量的 +/-：GCC 内建的 CXX14_ATOMIC_RAW_FETCH_ADD(指针地址, 元素偏移, 序) 形式
 * 第二实参是整数偏移（不是指针值），C++98 用"按字节指针 CAS 循环"等价实现。 */
template <typename _PTp, typename _Diff>
inline _PTp*
CXX14_ATOMIC_RAW_FETCH_ADD(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old + static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__old);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
CXX14_ATOMIC_RAW_FETCH_SUB(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old - static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__old);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
CXX14_ATOMIC_RAW_ADD_FETCH(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old + static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__new);
    }
}

template <typename _PTp, typename _Diff>
inline _PTp*
CXX14_ATOMIC_RAW_SUB_FETCH(_PTp** __p, _Diff __v, int __order)
{
  (void)__order;
  typedef char* __byte_ptr;
  typedef atomic_ops<selected_backend<__byte_ptr>::value, __byte_ptr> __ops;
  __byte_ptr* __bp = reinterpret_cast<__byte_ptr*>(
      const_cast<void*>(static_cast<const void*>(__p)));
  __byte_ptr __old = __ops::load(__bp);
  for (;;)
    {
      __byte_ptr __new = __old - static_cast< ::std::ptrdiff_t>(__v);
      if (__ops::compare_exchange(__bp, __old, __new))
        return reinterpret_cast<_PTp*>(__new);
    }
}

/* 整型的 add/sub/or/and/xor_fetch（GCC 内建语义：返回新值）。 */
template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_ADD_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  /* BUG-atomic-001 修复：fetch_add 的旧值 + __v 是 C++ 有符号加法（溢出 UB）；
   * 改走各后端的 add_fetch（返回值=新值、二补回绕无 UB）。 */
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::add_fetch(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_SUB_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  /* BUG-atomic-001 修复：同 ADD_FETCH，改为 sub_fetch（无有符号 UB）。 */
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::sub_fetch(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_AND_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_and(
             const_cast<_Tp*>(__p), __v)
         & __v;
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_OR_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_or(
             const_cast<_Tp*>(__p), __v)
         | __v;
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_XOR_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::fetch_xor(
             const_cast<_Tp*>(__p), __v)
         ^ __v;
}

inline bool
CXX14_ATOMIC_RAW_IS_LOCK_FREE(::std::size_t __size, const void* __p)
{
  (void)__p;
#if CXX14_ATOMIC_USE_MSVC
  return msvc_atomic::is_lock_free(__size);
#else
  return __size <= sizeof(void*) && __size <= 8;
#endif
}

/* atomic_flag 的内建替身（GCC 类体直接调用 CXX14_ATOMIC_RAW_TEST_AND_SET/CXX14_ATOMIC_RAW_CLEAR）。
 * T1 去 volatile：形参改为普通 void*（类体传 &_M_i，POD 成员地址）；语义 seq_cst。 */
inline bool
CXX14_ATOMIC_RAW_TEST_AND_SET(void* __p, int __order)
{
  (void)__order;
  unsigned char* __q = static_cast<unsigned char*>(__p);
#if CXX14_ATOMIC_USE_MSVC
  return msvc_atomic::flag_test_and_set(__q);
#elif CXX14_ATOMIC_USE_SYNC
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
  unsigned char __old
      = CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(__q, static_cast<unsigned char>(1));
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
  return __old != 0;
#else
  unsigned char __old = *__q;
  *__q = 1;
  CXX14_COMPILER_MEMORY_BARRIER();
  return __old != 0;
#endif
}

inline void
CXX14_ATOMIC_RAW_CLEAR(void* __p, int __order)
{
  (void)__order;
  unsigned char* __q = static_cast<unsigned char*>(__p);
#if CXX14_ATOMIC_USE_MSVC
  msvc_atomic::flag_clear(__q);
#elif CXX14_ATOMIC_USE_SYNC
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
  *__q = 0;
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
#else
  *__q = 0;
  CXX14_COMPILER_MEMORY_BARRIER();
#endif
}





} // namespace atomic_builtin_shim
#endif // !CXX14_ATOMIC_USE_BUILTINS

} // namespace detail

#if !CXX14_ATOMIC_USE_BUILTINS
/* GCC 源码里的 __atomic_* 名字在无内建的编译器上解析到 detail 的同名 shim。
 * 其余名字（CXX14_ATOMIC_RAW_EXCHANGE_N / fetch_* 族 / test_and_set / clear /
 * is_lock_free）用 using-directive 引入即可；下面 3 个名字在宏作用域内改用
 * 宏路由到 _shim 函数（本头末尾 #undef），供本头自身 class body 的 token
 * 使用；下游（smart_ptr）的 token 由 ext_shim.hpp 在 cxx14 顶层薄转发同一
 * 套 atomic_ops 包装（P23/D6：不再各写一套实现）。 */
using namespace detail::atomic_builtin_shim;

# define CXX14_ATOMIC_RAW_LOAD_N(__p, __order) \
    ::cxx14::detail::atomic_builtin_shim::CXX14_ATOMIC_LOAD_N_SHIM((__p), (__order))
# define CXX14_ATOMIC_RAW_STORE_N(__p, __v, __order) \
    ::cxx14::detail::atomic_builtin_shim::CXX14_ATOMIC_STORE_N_SHIM((__p), (__v), (__order))
# define CXX14_ATOMIC_RAW_COMPARE_EXCHANGE_N(__p, __e, __d, __w, __s, __f) \
    ::cxx14::detail::atomic_builtin_shim::CXX14_ATOMIC_COMPARE_EXCHANGE_N_SHIM( \
        (__p), (__e), (__d), (__w), (__s), (__f))
#endif

  /* ======================================================================
   * 5b. 指针原子 fetch 操作的按后端分派（BUG-atomic-005 修复）
   *
   * GCC 6.4 原文的指针特化直接用 __atomic_fetch_add/... 内建；本库在
   * -DCXX14_FORCE_LOCK_BACKEND / _FORCE_SYNC_BACKEND 下必须让 atomic<T*> 也走
   * 选中的后端，否则三后端矩阵对指针是假覆盖（is_lock_free() 报 false 但操作
   * 仍是 __atomic_* 内建）。分派规则：
   *   * ATOMIC / MSVC 后端：沿用 GCC 6.4 原文的内建路径（第二参数是“字节
   *     偏移”，与 _M_type_size 配套，保持与原实现逐字一致）；
   *   * SYNC / LOCK 后端：CAS 循环 + 元素指针算术（每次重试重算目标地址；
   *     fetch_* 返回旧值、add_fetch/sub_fetch 返回新值，契约与 std 一致）。
   * 完整性检查仍由调用点 _M_type_size(__d) 的 static_check 保证：void / 函数 /
   * 不完整类型指针的算术照旧编译失败（负向用例不变）。
   * ====================================================================== */
  template <typename _P, int _Backend>
  struct atomic_pointer_ops
  {
    typedef detail::atomic_ops<_Backend, _P> _Ops;

    static _P fetch_add(_P* __p, ptrdiff_t __d, ptrdiff_t)
    {
      _P __old = _Ops::load(__p);
      for (;;)
	{
	  _P __new = __old + __d;
	  if (_Ops::compare_exchange(__p, __old, __new))
	    return __old;
	}
    }

    static _P fetch_sub(_P* __p, ptrdiff_t __d, ptrdiff_t)
    {
      _P __old = _Ops::load(__p);
      for (;;)
	{
	  _P __new = __old - __d;
	  if (_Ops::compare_exchange(__p, __old, __new))
	    return __old;
	}
    }

    static _P add_fetch(_P* __p, ptrdiff_t __d, ptrdiff_t)
    {
      _P __old = _Ops::load(__p);
      for (;;)
	{
	  _P __new = __old + __d;
	  if (_Ops::compare_exchange(__p, __old, __new))
	    return __new;
	}
    }

    static _P sub_fetch(_P* __p, ptrdiff_t __d, ptrdiff_t)
    {
      _P __old = _Ops::load(__p);
      for (;;)
	{
	  _P __new = __old - __d;
	  if (_Ops::compare_exchange(__p, __old, __new))
	    return __new;
	}
    }
  };

#if CXX14_ATOMIC_USE_BUILTINS
  template <typename _P>
  struct atomic_pointer_ops<_P, detail::atomic_backend_atomic>
  {
    static _P fetch_add(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_FETCH_ADD(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P fetch_sub(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_FETCH_SUB(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P add_fetch(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_ADD_FETCH(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P sub_fetch(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_SUB_FETCH(__p, __bytes, __ATOMIC_SEQ_CST); }
  };
#endif

#if CXX14_ATOMIC_USE_MSVC
  /* MSVC 无 __atomic_*：无内建 shim 已把同名函数路由到 msvc_atomic（第二参数
   * 同样是字节偏移），保持与迁移前一致的实现路径。 */
  template <typename _P>
  struct atomic_pointer_ops<_P, detail::atomic_backend_msvc>
  {
    static _P fetch_add(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_FETCH_ADD(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P fetch_sub(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_FETCH_SUB(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P add_fetch(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_ADD_FETCH(__p, __bytes, __ATOMIC_SEQ_CST); }

    static _P sub_fetch(_P* __p, ptrdiff_t, ptrdiff_t __bytes)
    { return CXX14_ATOMIC_RAW_SUB_FETCH(__p, __bytes, __ATOMIC_SEQ_CST); }
  };
#endif

  // C 类不提供：kill_dependency 只配合 memory_order_consume 有意义（consume
  // 不提供，见 docs/cxx14模拟-04-并发套件.md §3）；D 类不提供：ATOMIC_VAR_INIT
  // 与 atomic_init（C++20 移除）。负向用例 neg_atomic_* 固化「不存在」。

  // Base types for atomics.
  template<typename _IntTp>
    struct CXX14_ATOMIC_BASE;

  /* 泛型 atomic<T> 主模板只声明、不定义（C 类不提供，见文件头「公开面判定」）；
   * 下列整型/指针/bool 特化是唯一可实例化的原子类型。 */
  template<typename _Tp>
    struct atomic;

  template<typename _Tp>
    struct atomic<_Tp*>;

    /* The target's "set" value for test-and-set may not be exactly 1.  */
#ifndef __GCC_ATOMIC_TEST_AND_SET_TRUEVAL
# define __GCC_ATOMIC_TEST_AND_SET_TRUEVAL 1
#endif
#if __GCC_ATOMIC_TEST_AND_SET_TRUEVAL == 1
    typedef bool CXX14_ATOMIC_FLAG_DATA_TYPE;
#else
    typedef unsigned char CXX14_ATOMIC_FLAG_DATA_TYPE;
#endif

  namespace detail
  {
  /* BUG-atomic-005 修复：atomic_flag 也必须按“选中后端”分派。
   * 原实现无条件调用 __atomic_test_and_set/__atomic_clear（能力宏判定），
   * -DCXX14_FORCE_LOCK_BACKEND 下锁池不接管 → 三后端矩阵对 atomic_flag 是
   * 假覆盖。这里按 CXX14_ATOMIC_BACKEND 选择与整型原子一致的实现：
   *   LOCK  -> atomic_ops<lock>（自旋锁池，非原子机器码）
   *   SYNC  -> __sync_lock_test_and_set / __sync_lock_release（+ 全栅栏）
   *   MSVC  -> msvc_atomic::flag_test_and_set/flag_clear
   *   ATOMIC-> __atomic_test_and_set/__atomic_clear（GCC 原文路径）
   * 真值统一取 __GCC_ATOMIC_TEST_AND_SET_TRUEVAL（目标可能不是 1）。 */
  template <typename _FlagDataT>
  inline bool
  atomic_flag_test_and_set_impl(_FlagDataT* __p)
  {
#if CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_LOCK
    typedef atomic_ops<atomic_backend_lock, _FlagDataT> _Ops;
    return _Ops::exchange(__p,
                          static_cast<_FlagDataT>(
                              __GCC_ATOMIC_TEST_AND_SET_TRUEVAL))
           != static_cast<_FlagDataT>(0);
#elif CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_SYNC
    /* 用 unsigned char* 访问等待字：__sync 内建对 bool 的 1 字节支持允许，
     * 但按字节访问与“set 值可为 2”的目标语义更贴合。 */
    unsigned char* __q = reinterpret_cast<unsigned char*>(__p);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    unsigned char __old = CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(
        __q, static_cast<unsigned char>(__GCC_ATOMIC_TEST_AND_SET_TRUEVAL));
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    return __old != 0;
#elif CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_MSVC
    return msvc_atomic::flag_test_and_set(__p);
#else
    return CXX14_ATOMIC_RAW_TEST_AND_SET(__p, __ATOMIC_SEQ_CST);
#endif
  }

  template <typename _FlagDataT>
  inline void
  atomic_flag_clear_impl(_FlagDataT* __p)
  {
#if CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_LOCK
    typedef atomic_ops<atomic_backend_lock, _FlagDataT> _Ops;
    _Ops::store(__p, static_cast<_FlagDataT>(0));
#elif CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_SYNC
    unsigned char* __q = reinterpret_cast<unsigned char*>(__p);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    CXX14_ATOMIC_RAW_SYNC_LOCK_RELEASE(__q);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
#elif CXX14_ATOMIC_BACKEND == CXX14_ATOMIC_BACKEND_MSVC
    msvc_atomic::flag_clear(__p);
#else
    CXX14_ATOMIC_RAW_CLEAR(__p, __ATOMIC_SEQ_CST);
#endif
  }
  } // namespace detail

  /**
   * @brief Base type for atomic_flag.
   *
   * Base type is POD with data, allowing atomic_flag to derive from
   * it and meet the standard layout type requirement. In addition to
   * compatibility with a C interface, this allows different
   * implementations of atomic_flag to use the same atomic operation
   * functions, via a standard conversion to the CXX14_ATOMIC_FLAG_BASE
   * argument.
   */
  struct CXX14_ATOMIC_FLAG_BASE
  {
    CXX14_ATOMIC_FLAG_DATA_TYPE _M_i;
  };


  /// atomic_flag
  //
  // cxx14 适配（D 类）：ATOMIC_FLAG_INIT 及其配套的 `atomic_flag(bool)` 转换
  // 构造（GCC 6.4 为 ATOMIC_FLAG_INIT 提供的非标准扩展）整体删除。默认构造
  // **显式清零**，因此 `atomic_flag f;` 可直接 test_and_set/clear（有意偏离
  // C++14 的「默认构造未初始化、必须用 ATOMIC_FLAG_INIT」；文档化差异）。
  struct atomic_flag : public CXX14_ATOMIC_FLAG_BASE
  {
    atomic_flag() noexcept : CXX14_ATOMIC_FLAG_BASE() { }

    CXX14_ALWAYS_INLINE bool
    test_and_set() noexcept
    {
      return detail::atomic_flag_test_and_set_impl(&_M_i);
    }


    CXX14_ALWAYS_INLINE void
    clear() noexcept
    {
      detail::atomic_flag_clear_impl(&_M_i);
    }


  private:
    // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
    atomic_flag(const atomic_flag&);
    atomic_flag& operator=(const atomic_flag&);
  };

  /// Base class for atomic integrals.
  //
  // For each of the integral types, define atomic_[integral type] struct
  //
  // atomic_bool     bool
  // atomic_char     char
  // atomic_schar    signed char
  // atomic_uchar    unsigned char
  // atomic_short    short
  // atomic_ushort   unsigned short
  // atomic_int      int
  // atomic_uint     unsigned int
  // atomic_long     long
  // atomic_ulong    unsigned long
  // atomic_llong    long long
  // atomic_ullong   unsigned long long
  // atomic_wchar_t  wchar_t
  // （C 类：atomic_char16_t / atomic_char32_t 不提供，见文件头「公开面判定」）
  //
  // NB: Assuming _ITp is an integral scalar type that is 1, 2, 4, or
  // 8 bytes, since that is what GCC built-in functions for atomic
  // memory access expect.
  template<typename _ITp>
    struct CXX14_ATOMIC_BASE
    {
    private:
      typedef _ITp 	__int_type;
      typedef detail::atomic_ops<detail::selected_backend<_ITp>::value, _ITp> _M_ops;

      // cxx14 适配：GCC 原文是 `static constexpr int _S_alignment = ...`；C++98
      // 不允许类内初始化依赖模板形参的静态数据成员，改等价 enum 常量（只被
      // alignas 使用，而 alignas 在本档为空）。
      enum
      {
	_S_alignment = sizeof(_ITp) > alignof(_ITp) ? sizeof(_ITp) : alignof(_ITp)
      };

      alignas(_S_alignment) __int_type _M_i;

    public:
      // 非 GCC 6.4 原文：C++17 才给 value_type/difference_type；旧自研版已公开、
      // 测试与使用方依赖，保留（整型特化的 difference_type = value_type）。
      typedef _ITp value_type;
      typedef _ITp difference_type;

      // cxx14 适配：`= default` → 显式值初始化（本库默认零初始化，文档化差异）；
      // `= delete` 的拷贝封印下移到 atomic<> 特化（C++98 的 using-declaration
      // 不能取私有基类成员，故基类不封印）。
      CXX14_ATOMIC_BASE() noexcept : _M_i() { }

      // Requires __int_type convertible to _M_i.
      constexpr CXX14_ATOMIC_BASE(__int_type __i) noexcept : _M_i (__i) { }

      operator __int_type() const noexcept
      { return load(); }


      __int_type
      operator=(__int_type __i) noexcept
      {
	store(__i);
	return __i;
      }


      __int_type
      operator++(int) noexcept
      { return fetch_add(1); }


      __int_type
      operator--(int) noexcept
      { return fetch_sub(1); }


      /* BUG-atomic-001 修复：GCC 6.4 原文即 __atomic_add_fetch/__atomic_sub_fetch
       * （返回值=新值）。原移植写成 fetch_* + 运算，在 INT_MAX/MIN 触发 C++ 层
       * signed overflow UB（三后端都一样）；改用 add_fetch/sub_fetch 原语。 */
      __int_type
      operator++() noexcept
      { return _M_ops::add_fetch(&_M_i, 1); }


      __int_type
      operator--() noexcept
      { return _M_ops::sub_fetch(&_M_i, 1); }


      __int_type
      operator+=(__int_type __i) noexcept
      { return _M_ops::add_fetch(&_M_i, __i); }


      __int_type
      operator-=(__int_type __i) noexcept
      { return _M_ops::sub_fetch(&_M_i, __i); }


      __int_type
      operator&=(__int_type __i) noexcept
      { return (_M_ops::fetch_and(&_M_i, __i) & __i); }


      __int_type
      operator|=(__int_type __i) noexcept
      { return (_M_ops::fetch_or(&_M_i, __i) | __i); }


      __int_type
      operator^=(__int_type __i) noexcept
      { return (_M_ops::fetch_xor(&_M_i, __i) ^ __i); }


      bool
      is_lock_free() const noexcept
      {
	/* BUG-atomic-002 修复：改用编译期判据（与 selected_backend /
	 * ATOMIC_*_LOCK_FREE 同源），避免 32 位 8 字节原子链接 libatomic。 */
	return detail::lock_free_check<__int_type>::value != 0;
      }


      CXX14_ALWAYS_INLINE void
      store(__int_type __i) noexcept
      {

	_M_ops::store(&_M_i, __i);
      }


      CXX14_ALWAYS_INLINE __int_type
      load() const noexcept
      {

	return _M_ops::load(&_M_i);
      }


      CXX14_ALWAYS_INLINE __int_type
      exchange(__int_type __i) noexcept
      {
	return _M_ops::exchange(&_M_i, __i);
      }



      CXX14_ALWAYS_INLINE bool
      compare_exchange_weak(__int_type& __i1, __int_type __i2) noexcept
      {

	return _M_ops::compare_exchange(&_M_i, __i1, __i2);
      }




      CXX14_ALWAYS_INLINE bool
      compare_exchange_strong(__int_type& __i1, __int_type __i2) noexcept
      {

	return _M_ops::compare_exchange(&_M_i, __i1, __i2);
      }




      CXX14_ALWAYS_INLINE __int_type
      fetch_add(__int_type __i) noexcept
      { return _M_ops::fetch_add(&_M_i, __i); }


      CXX14_ALWAYS_INLINE __int_type
      fetch_sub(__int_type __i) noexcept
      { return _M_ops::fetch_sub(&_M_i, __i); }


      CXX14_ALWAYS_INLINE __int_type
      fetch_and(__int_type __i) noexcept
      { return _M_ops::fetch_and(&_M_i, __i); }


      CXX14_ALWAYS_INLINE __int_type
      fetch_or(__int_type __i) noexcept
      { return _M_ops::fetch_or(&_M_i, __i); }


      CXX14_ALWAYS_INLINE __int_type
      fetch_xor(__int_type __i) noexcept
      { return _M_ops::fetch_xor(&_M_i, __i); }

    };


  /// Partial specialization for pointer types.
  //
  // cxx14 适配（T1）：不再有 volatile 成员函数，`&_M_p` 直接就是
  // `__pointer_type*`，GCC 原文的 6 处 const_cast 已不需要（已删）。
  template<typename _PTp>
    struct CXX14_ATOMIC_BASE<_PTp*>
    {
    private:
      typedef _PTp* 	__pointer_type;

      /* BUG-atomic-005 修复：load/store/exchange/CAS 也经“选中后端”分派
       * （原实现无条件走 CXX14_ATOMIC_RAW_* 内建，FORCE_LOCK/FORCE_SYNC 下
       * 指针原子不接管，三后端矩阵假覆盖且 is_lock_free() 与实现相反）。
       * fetch_* / ++ / -- / += / -= 另见 atomic_pointer_ops（锁/sync 用 CAS
       * 循环 + 元素指针算术；atomic/MSVC 保持 GCC 6.4 原文内建路径）。 */
      typedef detail::atomic_ops<
	  detail::selected_backend<__pointer_type>::value,
	  __pointer_type> _M_ops;
      typedef atomic_pointer_ops<
	  __pointer_type,
	  detail::selected_backend<__pointer_type>::value> _M_fetch_ops;

      __pointer_type 	_M_p;

      // Factored out to facilitate explicit specialization.
      // cxx14 适配：静态断言"指针算术需要完整对象类型"（std 同样 ill-formed；
      // C++98 无 static_assert，用含 static_check 的编译期断言，负向用例依赖）。
      // C++11 兼容（消费者修复）：C++11 的 constexpr 函数体只允许单条 return
      // 语句，函数体内的 enum 声明是 C++14 才放宽的扩展（clang++ -std=c++11
      // -pedantic -Werror 报 "type definition in a constexpr function is a
      // C++14 extension"）。本函数只在运行期上下文被调用（fetch_add/sub 实参），
      // 不参与常量表达式，去掉 constexpr 后语义/布局/诊断面不变；C++98 档原本
      // 就把 constexpr 宏化成 inline（类内定义仍隐式 inline）。
      ptrdiff_t
      _M_type_size(ptrdiff_t __d) const
      {
	enum
	{
	  __cxx14_atomic_pointer_arithmetic_requires_complete_object_type
	  = sizeof(detail::static_check<
		   detail::is_complete_object_type<_PTp>::value>)
	    - 1
	};
	return __d * sizeof(_PTp);
      }


    public:
      // cxx14 适配：同整型基类——`= default` 改显式值初始化、拷贝封印下移。
      CXX14_ATOMIC_BASE() noexcept : _M_p() { }

      // Requires __pointer_type convertible to _M_p.
      constexpr CXX14_ATOMIC_BASE(__pointer_type __p) noexcept : _M_p (__p) { }

      operator __pointer_type() const noexcept
      { return load(); }


      __pointer_type
      operator=(__pointer_type __p) noexcept
      {
	store(__p);
	return __p;
      }


      __pointer_type
      operator++(int) noexcept
      { return fetch_add(1); }


      __pointer_type
      operator--(int) noexcept
      { return fetch_sub(1); }


      __pointer_type
      operator++() noexcept
      { return _M_fetch_ops::add_fetch(&_M_p, 1, _M_type_size(1)); }


      __pointer_type
      operator--() noexcept
      { return _M_fetch_ops::sub_fetch(&_M_p, 1, _M_type_size(1)); }


      __pointer_type
      operator+=(ptrdiff_t __d) noexcept
      { return _M_fetch_ops::add_fetch(&_M_p, __d, _M_type_size(__d)); }


      __pointer_type
      operator-=(ptrdiff_t __d) noexcept
      { return _M_fetch_ops::sub_fetch(&_M_p, __d, _M_type_size(__d)); }


      bool
      is_lock_free() const noexcept
      {
	/* BUG-atomic-002 修复：同整型基类，改编译期判据。 */
	return detail::lock_free_check<__pointer_type>::value != 0;
      }


      CXX14_ALWAYS_INLINE void
      store(__pointer_type __p) noexcept
      {
	_M_ops::store(&_M_p, __p);
      }


      CXX14_ALWAYS_INLINE __pointer_type
      load() const noexcept
      {
	return _M_ops::load(&_M_p);
      }


      CXX14_ALWAYS_INLINE __pointer_type
      exchange(__pointer_type __p) noexcept
      {
	return _M_ops::exchange(&_M_p, __p);
      }



      CXX14_ALWAYS_INLINE bool
      compare_exchange_strong(__pointer_type& __p1, __pointer_type __p2) noexcept
      {
	return _M_ops::compare_exchange(&_M_p, __p1, __p2);
      }


      CXX14_ALWAYS_INLINE __pointer_type
      fetch_add(ptrdiff_t __d) noexcept
      { return _M_fetch_ops::fetch_add(&_M_p, __d, _M_type_size(__d)); }


      CXX14_ALWAYS_INLINE __pointer_type
      fetch_sub(ptrdiff_t __d) noexcept
      { return _M_fetch_ops::fetch_sub(&_M_p, __d, _M_type_size(__d)); }

    };

  /// atomic<bool>
  // NB: No operators or fetch-operations for this type.
  template<>
  struct atomic<bool>
  {
  private:
    CXX14_ATOMIC_BASE<bool>	_M_base;

  public:
    // cxx14 适配：= default → 显式值初始化（本库默认零初始化）；
    atomic() noexcept : _M_base() { }

    constexpr atomic(bool __i) noexcept : _M_base(__i) { }

    // 非 GCC 6.4 原文：C++17 才给 value_type；旧自研版已公开，测试依赖。
    typedef bool value_type;

    bool
    operator=(bool __i) noexcept
    { return _M_base.operator=(__i); }


    operator bool() const noexcept
    { return _M_base.load(); }


    bool
    is_lock_free() const noexcept { return _M_base.is_lock_free(); }


    void
    store(bool __i) noexcept
    { _M_base.store(__i); }


    bool
    load() const noexcept
    { return _M_base.load(); }


    bool
    exchange(bool __i) noexcept
    { return _M_base.exchange(__i); }


    bool
    compare_exchange_weak(bool& __i1, bool __i2) noexcept
    { return _M_base.compare_exchange_weak(__i1, __i2); }




    bool
    compare_exchange_strong(bool& __i1, bool __i2) noexcept
    { return _M_base.compare_exchange_strong(__i1, __i2); }




  private:
    // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
    atomic(const atomic&);
    atomic& operator=(const atomic&);
  };


  /* ====================================================================
   * C 类不提供：泛型 atomic<T>（主模板）**只声明、不定义**。
   *
   * docs/cxx14差分-04-并发套件.md §6 与 docs/cxx14模拟-04-并发套件.md §3：
   * C++98 无法判定 trivially-copyable，对任意 T 泛化（锁 + memcpy/memcmp）
   * 会破坏原子性保证，故不提供。`atomic<X>` 对未特化的 X 是**不完整类型**，
   * 任何实例化/成员访问都是编译错误（负向用例 neg_atomic_generic_type.cpp
   * 固化）。可用的只有：atomic<bool>、上列整型特化、atomic<T*> 指针偏特化。
   *
   * D 类不提供的初始化族（atomic_init / ATOMIC_VAR_INIT / ATOMIC_FLAG_INIT）
   * 已在上面相应位置删除；默认构造即可给出确定值（见文件头「语义偏差」）。
   * ==================================================================== */

  /// Partial specialization for pointer types.
  template<typename _Tp>
    struct atomic<_Tp*>
    {
      typedef _Tp* 			__pointer_type;
      typedef CXX14_ATOMIC_BASE<_Tp*>	__base_type;
      __base_type			_M_b;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : _M_b() { }

      constexpr atomic(__pointer_type __p) noexcept : _M_b(__p) { }

      // 非 GCC 6.4 原文：C++17 才给 value_type/difference_type；旧版已公开。
      typedef _Tp* value_type;
      typedef ::std::ptrdiff_t difference_type;

      operator __pointer_type() const noexcept
      { return __pointer_type(_M_b); }


      __pointer_type
      operator=(__pointer_type __p) noexcept
      { return _M_b.operator=(__p); }


      __pointer_type
      operator++(int) noexcept
      { return _M_b++; }


      __pointer_type
      operator--(int) noexcept
      { return _M_b--; }


      __pointer_type
      operator++() noexcept
      { return ++_M_b; }


      __pointer_type
      operator--() noexcept
      { return --_M_b; }


      __pointer_type
      operator+=(ptrdiff_t __d) noexcept
      { return _M_b.operator+=(__d); }


      __pointer_type
      operator-=(ptrdiff_t __d) noexcept
      { return _M_b.operator-=(__d); }


      bool
      is_lock_free() const noexcept
      { return _M_b.is_lock_free(); }


      void
      store(__pointer_type __p) noexcept
      { return _M_b.store(__p); }


      __pointer_type
      load() const noexcept
      { return _M_b.load(); }


      __pointer_type
      exchange(__pointer_type __p) noexcept
      { return _M_b.exchange(__p); }


      bool
      compare_exchange_weak(__pointer_type& __p1, __pointer_type __p2) noexcept
      { return _M_b.compare_exchange_strong(__p1, __p2); }




      bool
      compare_exchange_strong(__pointer_type& __p1, __pointer_type __p2) noexcept
      { return _M_b.compare_exchange_strong(__p1, __p2); }




      __pointer_type
      fetch_add(ptrdiff_t __d) noexcept
      { return _M_b.fetch_add(__d); }


      __pointer_type
      fetch_sub(ptrdiff_t __d) noexcept
      { return _M_b.fetch_sub(__d); }

    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for char.
  template<>
    struct atomic<char> : CXX14_ATOMIC_BASE<char>
    {
      typedef char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<char> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for signed char.
  template<>
    struct atomic<signed char> : CXX14_ATOMIC_BASE<signed char>
    {
      typedef signed char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<signed char> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned char.
  template<>
    struct atomic<unsigned char> : CXX14_ATOMIC_BASE<unsigned char>
    {
      typedef unsigned char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned char> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for short.
  template<>
    struct atomic<short> : CXX14_ATOMIC_BASE<short>
    {
      typedef short 			__integral_type;
      typedef CXX14_ATOMIC_BASE<short> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned short.
  template<>
    struct atomic<unsigned short> : CXX14_ATOMIC_BASE<unsigned short>
    {
      typedef unsigned short 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned short> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for int.
  template<>
    struct atomic<int> : CXX14_ATOMIC_BASE<int>
    {
      typedef int 			__integral_type;
      typedef CXX14_ATOMIC_BASE<int> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned int.
  template<>
    struct atomic<unsigned int> : CXX14_ATOMIC_BASE<unsigned int>
    {
      typedef unsigned int 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned int> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for long.
  template<>
    struct atomic<long> : CXX14_ATOMIC_BASE<long>
    {
      typedef long 			__integral_type;
      typedef CXX14_ATOMIC_BASE<long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned long.
  template<>
    struct atomic<unsigned long> : CXX14_ATOMIC_BASE<unsigned long>
    {
      typedef unsigned long 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  // cxx14 适配：C++98 无 `long long` 的 ISO 拼写（-pedantic 报错），
  // 用 __extension__ typedef 别名；特化与别名的 token 与 GCC 原文不同（4~6 行）。
  /// Explicit specialization for long long.
  template<>
    struct atomic<detail::cxx14_long_long> : CXX14_ATOMIC_BASE<detail::cxx14_long_long>
    {
      typedef detail::cxx14_long_long 		__integral_type;
      typedef CXX14_ATOMIC_BASE<detail::cxx14_long_long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for unsigned long long.
  template<>
    struct atomic<detail::cxx14_unsigned_long_long>
      : CXX14_ATOMIC_BASE<detail::cxx14_unsigned_long_long>
    {
      typedef detail::cxx14_unsigned_long_long       	__integral_type;
      typedef CXX14_ATOMIC_BASE<detail::cxx14_unsigned_long_long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };

  /// Explicit specialization for wchar_t.
  template<>
    struct atomic<wchar_t> : CXX14_ATOMIC_BASE<wchar_t>
    {
      typedef wchar_t 			__integral_type;
      typedef CXX14_ATOMIC_BASE<wchar_t> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() noexcept : __base_type() { }

      constexpr atomic(__integral_type __i) noexcept : __base_type(__i) { }

      using __base_type::operator __integral_type;
      using __base_type::operator=;
    private:
      // cxx14 适配：GCC 的 `= delete` → 私有未定义（C++98 无该语法）。
      atomic(const atomic&);
      atomic& operator=(const atomic&);
    };


  /// atomic_bool
  typedef atomic<bool>			atomic_bool;

  /// atomic_char
  typedef atomic<char>			atomic_char;

  /// atomic_schar
  typedef atomic<signed char>		atomic_schar;

  /// atomic_uchar
  typedef atomic<unsigned char>		atomic_uchar;

  /// atomic_short
  typedef atomic<short>			atomic_short;

  /// atomic_ushort
  typedef atomic<unsigned short>	atomic_ushort;

  /// atomic_int
  typedef atomic<int>			atomic_int;

  /// atomic_uint
  typedef atomic<unsigned int>		atomic_uint;

  /// atomic_long
  typedef atomic<long>			atomic_long;

  /// atomic_ulong
  typedef atomic<unsigned long>		atomic_ulong;

  /// atomic_llong
  typedef atomic<detail::cxx14_long_long>		atomic_llong;

  /// atomic_ullong
  typedef atomic<detail::cxx14_unsigned_long_long>	atomic_ullong;

  /// atomic_wchar_t
  typedef atomic<wchar_t>		atomic_wchar_t;


  /// atomic_int_least8_t
  typedef atomic<int_least8_t>		atomic_int_least8_t;

  /// atomic_uint_least8_t
  typedef atomic<uint_least8_t>		atomic_uint_least8_t;

  /// atomic_int_least16_t
  typedef atomic<int_least16_t>		atomic_int_least16_t;

  /// atomic_uint_least16_t
  typedef atomic<uint_least16_t>	atomic_uint_least16_t;

  /// atomic_int_least32_t
  typedef atomic<int_least32_t>		atomic_int_least32_t;

  /// atomic_uint_least32_t
  typedef atomic<uint_least32_t>	atomic_uint_least32_t;

  /// atomic_int_least64_t
  typedef atomic<int_least64_t>		atomic_int_least64_t;

  /// atomic_uint_least64_t
  typedef atomic<uint_least64_t>	atomic_uint_least64_t;


  /// atomic_int_fast8_t
  typedef atomic<int_fast8_t>		atomic_int_fast8_t;

  /// atomic_uint_fast8_t
  typedef atomic<uint_fast8_t>		atomic_uint_fast8_t;

  /// atomic_int_fast16_t
  typedef atomic<int_fast16_t>		atomic_int_fast16_t;

  /// atomic_uint_fast16_t
  typedef atomic<uint_fast16_t>		atomic_uint_fast16_t;

  /// atomic_int_fast32_t
  typedef atomic<int_fast32_t>		atomic_int_fast32_t;

  /// atomic_uint_fast32_t
  typedef atomic<uint_fast32_t>		atomic_uint_fast32_t;

  /// atomic_int_fast64_t
  typedef atomic<int_fast64_t>		atomic_int_fast64_t;

  /// atomic_uint_fast64_t
  typedef atomic<uint_fast64_t>		atomic_uint_fast64_t;


  /// atomic_intptr_t
  typedef atomic<intptr_t>		atomic_intptr_t;

  /// atomic_uintptr_t
  typedef atomic<uintptr_t>		atomic_uintptr_t;

  /// atomic_size_t
  typedef atomic<size_t>		atomic_size_t;

  /// atomic_intmax_t
  typedef atomic<detail::intmax_t>	atomic_intmax_t;

  /// atomic_uintmax_t
  typedef atomic<detail::uintmax_t>	atomic_uintmax_t;

  /// atomic_ptrdiff_t
  typedef atomic<ptrdiff_t>		atomic_ptrdiff_t;


  // Function definitions, atomic_flag operations.
  //
  // cxx14 单序政策（T1）：本库不再有 order 形参，也不再提供 *_explicit 家族。
  // 下列非 explicit 自由函数即唯一入口，语义固定 seq_cst；函数体直接调用
  // 类成员（成员实现自身即 seq_cst），不再像 GCC 原文那样转调 explicit 版本。

  inline bool
  atomic_flag_test_and_set(atomic_flag* __a) noexcept
  { return __a->test_and_set(); }

  inline void
  atomic_flag_clear(atomic_flag* __a) noexcept
  { __a->clear(); }

  // Function templates generally applicable to atomic types.
  template<typename _ITp>
    inline bool
    atomic_is_lock_free(const atomic<_ITp>* __a) noexcept
    { return __a->is_lock_free(); }

  template<typename _ITp>
    inline void
    atomic_store(atomic<_ITp>* __a, _ITp __i) noexcept
    { __a->store(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_load(const atomic<_ITp>* __a) noexcept
    { return __a->load(); }

  template<typename _ITp>
    inline _ITp
    atomic_exchange(atomic<_ITp>* __a, _ITp __i) noexcept
    { return __a->exchange(__i); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_weak(atomic<_ITp>* __a,
				 _ITp* __i1, _ITp __i2) noexcept
    { return __a->compare_exchange_weak(*__i1, __i2); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_strong(atomic<_ITp>* __a,
				   _ITp* __i1, _ITp __i2) noexcept
    { return __a->compare_exchange_strong(*__i1, __i2); }

  // Function templates for atomic_integral operations only, using
  // CXX14_ATOMIC_BASE. Template argument should be constricted to
  // intergral types as specified in the standard, excluding address
  // types.

  template<typename _ITp>
    inline _ITp
    atomic_fetch_add(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_add(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_sub(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_sub(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_and(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_and(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_or(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_or(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_xor(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) noexcept
    { return __a->fetch_xor(__i); }

  // Partial specializations for pointers.

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_add(atomic<_ITp*>* __a, ptrdiff_t __d) noexcept
    { return __a->fetch_add(__d); }

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_sub(atomic<_ITp*>* __a, ptrdiff_t __d) noexcept
    { return __a->fetch_sub(__d); }

/* ======================================================================
 * 6. shared_ptr 控制块底层接口（detail；非 GCC <atomic> 原文，旧版公开面）
 *
 * 语义对齐 libstdc++ _Sp_counted_base::_M_add_ref_copy / _M_release /
 * _M_add_ref_lock：increment 计数 +1；decrement_and_test 用 fetch_sub 的旧值
 * 判断归零；add_ref_lock 用 CAS 循环实现"非 0 才 +1"。ext_shim.hpp 依赖这些
 * 名字，签名保持向后兼容。
 * ====================================================================== */
namespace detail
{

template <typename T>
struct refcount_ops
{
private:
	typedef atomic_ops<selected_backend<T>::value, T> _Ops;

public:
	/// acquire 语义读计数。
	static T load(const T* address)
	{
		return _Ops::load(address);
	}

	/// relaxed 语义读计数（对应 _M_get_use_count 的取值口径）。
	static T load_relaxed(const T* address)
	{
		return _Ops::load(address);
	}

	/// 计数 +1（add_ref 语义，全栅栏以保证发布后被其他线程看见）。
	static void increment(T* address)
	{
		_Ops::fetch_add(address, T(1));
	}

	/// 计数 -1；返回 true 表示本次递减把计数归零（旧值 == 1）。
	static bool decrement_and_test(T* address)
	{
		return _Ops::fetch_sub(address, T(1)) == T(1);
	}

	/**
	 * @brief "若引用计数非 0 则 +1"（add_ref_lock 语义）。
	 * @return true 表示成功 +1；false 表示计数为 0（未修改计数）。
	 */
	static bool add_ref_lock(T* address)
	{
		T expected = _Ops::load(address);
		for (;;)
		{
			if (expected == T(0))
				return false;
			if (_Ops::compare_exchange(address, expected, T(expected + 1)))
				return true;
			// CAS 失败：expected 已被写回最新值，直接重试。
		}
	}
};

} // namespace detail

/* ======================================================================
 * 6b. smart_ptr 控制块使用的原子引用原语（atomic owner 唯一实现）
 *
 * smart_ptr 不得再出现 __atomic_* / __gnu_cxx::__atomic_* 裸调用（first batch
 * raw 穿透收口）；统一经本模块 atomic_ops<selected_backend> 的 int 计数封装。
 * 语义与原 libstdc++ dispatch 包装一致：计数增减/ACQ_REL 栅栏/relaxed load/
 * compare_exchange 全部固定 seq_cst 后端；只覆盖 int（_Atomic_word 即 int）。
 * ====================================================================== */
namespace detail
{

inline void
atomic_ref_add(int *__p, int __v)
{
	(void)atomic_ops<selected_backend<int>::value, int>::fetch_add(__p, __v);
}

inline int
atomic_ref_exchange_add(int *__p, int __v)
{
	return atomic_ops<selected_backend<int>::value, int>::fetch_add(__p, __v);
}

inline void
atomic_ref_fence_acq_rel()
{
	/* C++98 无 std::atomic_thread_fence；用同一后端的 seq_cst RMW 表达 ACQ_REL
	 * 栅栏，避免引入第二套同步机制（与计数增减共用 atomic_ops 后端）。 */
	static int __s_fence_word = 0;
	(void)atomic_ops<selected_backend<int>::value, int>::fetch_add(
	    &__s_fence_word, 0);
}

inline int
atomic_ref_load_relaxed(const int *__p)
{
	return atomic_ops<selected_backend<int>::value, int>::load(__p);
}

inline bool
atomic_ref_compare_exchange(int *__p, int &__expected, int __desired)
{
	return atomic_ops<selected_backend<int>::value, int>::compare_exchange(
	    __p, __expected, __desired);
}

} // namespace detail

/* ======================================================================
 * 7. B 边界（平台层 / 后端 / ATOMIC_*_LOCK_FREE 的一致性）
 *
 * 平台层（docs/cxx14兼容说明.md §10、模拟-04 §2）：
 *   * 后端优先级：编译器 `__atomic_*` 内建（GCC >= 4.7 / Clang）→ `__sync_*`
 *     （GCC >= 4.1）→ 自旋锁池。探测宏由本头顶部给出，平台族判定见
 *     detail/platform/detect.hpp；atomic 层**不依赖 pthread**，无 pthread/单线程平台
 *     也可编译（锁池只用 CXX14_ATOMIC_RAW_TEST_AND_SET / CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET 或
 *     内存栅栏）。
 *   * 非原生宽度的整型/指针在 ATOMIC 后端下按 CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE 判据
 *     降级到锁池（selected_backend，避免拖进 libatomic 导致链接失败）；
 *     强制档：-DCXX14_FORCE_ATOMIC_BACKEND / _FORCE_SYNC_BACKEND /
 *     _FORCE_LOCK_BACKEND（测试三后端矩阵用）。
 *
 *   ATOMIC_*_LOCK_FREE 与后端实现一致（「0b」节）：
 *     * LOCK 后端一律 0（全部类型由自旋锁池实现）；
 *     * 其余后端有 __GCC_ATOMIC_*_LOCK_FREE 时取编译器权威值（0/1/2），
 *       无该宏的老编译器（GCC 4.4）按 __sync_* 可用性给保守值 1；
 *     * 运行期以 `is_lock_free()` 为权威。已知 B 边界：ATOMIC 后端对
 *       "非恒定无锁"的宽度降级到锁池时，宏可能报 1（"有时无锁"）而运行期
 *       is_lock_free() 返回 false——两者不矛盾（1 的语义即"取决于运行期"），
 *       文档化于此。
 *
 * 语义：所有公开操作固定 seq_cst（CXX14_ATOMIC_SEQ_CST_ONLY==1）。C++98 无
 * std::atomic 可逐项对照，seq_cst 的可观察性由 stress_atomic_seq_cst.cpp
 * （发布订阅/Dekker/计数器）在三后端矩阵下验证。
 * ====================================================================== */

} // namespace cxx14

/* 内部宏清理（不污染包含方）：词法适配宏、CPU relax、后端判据宏。 */
#if __cplusplus < 201103L && !CXX14_COMPILER_MSVC
# undef noexcept
# undef constexpr
# undef alignas
# undef alignof
/* BUG-CXX14-002 修复：恢复包含本头之前的用户关键字宏定义（见文件上方
 * push_macro）；未定义则保持未定义。 */
# ifdef CXX14_ATOMIC_KEYWORD_MACROS_PUSHED
#  pragma pop_macro("alignof")
#  pragma pop_macro("alignas")
#  pragma pop_macro("constexpr")
#  pragma pop_macro("noexcept")
#  undef CXX14_ATOMIC_KEYWORD_MACROS_PUSHED
# endif
#endif
#undef CXX14_DETAIL_ALIGNOF
#undef CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS
#undef CXX14_DETAIL_CPU_RELAX
#undef CXX14_ALWAYS_INLINE
/* 见文件中部：无 __atomic_* 内建时按名路由到 detail shim 的 4 个宏。 */
#if !CXX14_ATOMIC_USE_BUILTINS
# undef CXX14_ATOMIC_RAW_LOAD_N
# undef CXX14_ATOMIC_RAW_STORE_N
# undef CXX14_ATOMIC_RAW_COMPARE_EXCHANGE_N
#endif

/* 跨模块共享的 futex 等待实现（owner=atomic；消费者经本聚合头取得）。
 * 放在文件末尾：本头已完成 atomic_ops/后端定义，futex 头回包含本头时
 * guard 已生效，不会形成递归展开。
 *
 * 自足性（task-124）：atomic_futex.hpp 独立包含本头时，本头末尾的 using-
 * declaration 需要在 futex 头真正定义前可见；先做 owner 类型的 forward
 * declaration，打破「atomic.hpp -> futex 头 -> atomic.hpp」的声明顺序死锁。
 * 仅前向声明，不改变定义/布局/API。 */
namespace cxx14
{
namespace detail
{
namespace atomic_futex
{
struct CXX14_ATOMIC_FUTEX_UNSIGNED_BASE;
template <unsigned _Waiter_bit> class CXX14_ATOMIC_FUTEX_UNSIGNED;
} // namespace atomic_futex
} // namespace detail
} // namespace cxx14

#include <cxx14/detail/atomic/atomic_futex.hpp>

/* -------------------------------------------------------------------------
 * owner 内部契约（非 std 公共 API；跨模块只允许经 atomic 聚合头使用）
 *
 * smart_ptr 的引用计数原语与 future 的 futex 状态类型仍需跨模块复用；
 * 这里经 using-declaration 公开为 `cxx14::atomic_contract::*` 内部契约。
 * 绑定同一实体，ABI/布局/语义不变。
 * ------------------------------------------------------------------------- */
namespace cxx14
{
namespace atomic_contract
{

using detail::atomic_ref_add;
using detail::atomic_ref_exchange_add;
using detail::atomic_ref_fence_acq_rel;
using detail::atomic_ref_load_relaxed;
using detail::atomic_ref_compare_exchange;
using detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED;
using detail::atomic_futex::CXX14_ATOMIC_FUTEX_UNSIGNED_BASE;

} // namespace atomic_contract
} // namespace cxx14

/* BUG-atomic-003 修复：恢复包含本头之前的宿主 __glibcxx_assert 定义（见上方
 * push_macro），避免把本头的 sizeof 空断言泄漏到包含方 TU。 */
#ifdef CXX14_ATOMIC_ASSERT_PUSHED
# undef __glibcxx_assert
# pragma pop_macro("__glibcxx_assert")
# undef CXX14_ATOMIC_ASSERT_PUSHED
#endif


/* BUG-CXX14-003：恢复本聚合头 include 之前的 libstdc++ 词汇宏状态。 */
#include <cxx14/atomic/detail/cxx98_vocab_end_include.hpp>
#endif // CXX14_ATOMIC_HPP
