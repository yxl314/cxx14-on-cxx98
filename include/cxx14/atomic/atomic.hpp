// -*- C++ -*- header.

// 版权与许可 —— 本文件改造自 GCC 6.4 libstdc++ <对应 GCC 6.4 libstdc++ 头>（third_party 只读参考），
// 属 GNU ISO C++ Library 的衍生作品，版权与许可随原文件：
//
// Copyright (C) 2008-2016 Free Software Foundation, Inc.
//
// This file is part of the GNU ISO C++ Library.  This library is free
// software; you can redistribute it and/or modify it under the terms of the
// GNU General Public License as published by the Free Software Foundation;
// either version 3, or (at your option) any later version.
//
// This library is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// Under Section 7 of GPL version 3, you are granted additional permissions
// described in the GCC Runtime Library Exception, version 3.1, as published
// by the Free Software Foundation.
//
// You should have received a copy of the GNU General Public License and
// a copy of the GCC Runtime Library Exception along with this program;
// see the files COPYING3 and COPYING.RUNTIME respectively.  If not, see
// <http://www.gnu.org/licenses/>.
//
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
//

#ifndef CXX14_ATOMIC_HPP
#define CXX14_ATOMIC_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>

// GCC 4.4 的 -Wstrict-aliasing 对 GCC 原始 atomic_base.h 的指针类型双关
// （CXX14_ATOMIC_RAW_FETCH_ADD 等把 _PTp** 视作 char** 做指针算术）会误报；GCC 6.4 源码
// 本身如此（其头作为系统头屏蔽该告警）。本移植头是用户头，故仅在 GCC < 4.6 上
// 把本文件标记为 system header 定点屏蔽（与 functional/function.hpp、
// container/priority_queue.hpp 的既有做法一致；GCC 4.6+ / clang 不受影响）。
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/atomic/detail/traits_minimal_include.hpp>
#include <cxx14/detail/platform/platform.hpp>

#if CXX14_COMPILER_GNU_BEFORE_4006
CXX14_SYSTEM_HEADER
#endif

/* C++98 版 <atomic>：按 GCC 6.4 libstdc++（third_party 只读参考）C++14 分支逐段改造，只做 C++98 词汇替换。
 *
 * 提供（A/B）：atomic_flag、atomic<bool>、整型/指针特化、非 explicit 自由函数族、
 *   atomic_* 别名、ATOMIC_*_LOCK_FREE 宏；特性宏 CXX14_ATOMIC_SEQ_CST_ONLY 明示单一 seq_cst。
 * 语义偏差（文档化）：atomic<T> 默认构造零初始化；atomic_flag 默认构造即 clear。
 * C 类不提供：memory_order/弱序族、全部 *_explicit、atomic_thread_fence /
 *   atomic_signal_fence、kill_dependency、atomic_char16_t/char32_t；
 *   泛型 atomic<T> 只声明不定义（C++98 无法判定 trivially-copyable，泛化会破坏原子性）。
 * D 类不提供：atomic_init、ATOMIC_VAR_INIT、ATOMIC_FLAG_INIT；
 *   C++17+ 的 is_always_lock_free/atomic_ref/wait/notify_* 亦不实现。
 * C++14 volatile 重载（1.1.1 补齐）：volatile / const volatile 对象上的
 *   load/store/exchange/compare_exchange/fetch 系列运算符、atomic_flag 的
 *   test_and_set/clear，以及非成员 atomic_* 的 volatile 指针重载全部提供
 *   （这些重载在 C++20 移除；本库按 C++14 语义提供。实现复用同一 seq_cst
 *   原子后端，即在 volatile 成员上去 cv 后调用对应非 volatile 成员——与
 *   GCC 6.4 volatile 重载把 volatile 指针交给同一原子内建的可观察语义一致）。
 * 后端（detail 层）：__atomic_*（GCC>=4.7/Clang）> __sync_*（GCC>=4.1）> MSVC
 *   _Interlocked* > 锁池；无内建时同名 shim 路由，见「后端原语」「B 边界」注释。
 * C++98 词汇映射：noexcept->CXX14_DETAIL_NOEXCEPT、constexpr->CXX14_DETAIL_CONSTEXPR（C++14+
 *   落成 constexpr、C++98/C++11 展开为空；1.1.6 起值构造与指针基类 _M_type_size 走该宏）、alignas(...) 删除；
 *   C++11+ 档 `= delete` 保持原形（1.1.10 起：标准要求删除拷贝构造/赋值，私有
 *   未定义会破坏 trivially copyable），C++98 档无 `= delete` 语法，改私有未定义；
 *   `= default` 改显式值初始化（文件内逐处标注）。
 */

#include <cstddef>
#include <cstring>
#include <cxx14/detail/platform/platform.hpp>
#include <cxx14/detail/platform/platform.hpp>

/* GCC < 4.7 补齐 __ATOMIC_* 常量与 __is_final；须在能力探测/后端实现之前包含。 */
#include <cxx14/atomic/detail/pre47_compat_include.hpp>

/* 后端选择与无锁属性宏在 detail/platform/compiler/atomic_backend.hpp；本头只消费归一化结果。 */
#include <cxx14/detail/platform/platform.hpp>

/* 纯 C++98 词汇适配：上游 GCC 6.4 源码里的 C++11 关键字 token 经平台宏映射
 * （noexcept->CXX14_DETAIL_NOEXCEPT、constexpr->CXX14_DETAIL_CONSTEXPR、alignas(...) 删除、alignof 无使用），
 * 头内不直接写标准版本分支或裸 C++11 关键字。 */
/* 内联提示统一走平台层属性宏（GNU: inline + always_inline；MSVC: __forceinline）。 */
/* C 类不提供 atomic_char16_t/atomic_char32_t：C++98 无该类型，也不用宏伪造标准类型名。 */

/* 1.1.10：标准 [atomics.types.generic]/3 与 [atomics.flag]/3 要求拷贝构造/拷贝赋值
 * （及 volatile 拷贝赋值）已删除；GCC 6.4 对 atomic_flag/atomic 特化/__atomic_base
 * 均写 `= delete`。C++11+ 档保持 `= delete`（错误形态与 GCC 6.4 一致，且不破坏
 * is_trivially_copyable）；C++98 无 `= delete` 语法，保留私有未定义（负向
 * neg_copy_constructor_private.cpp 锁定）。 */
#if CXX14_TT_CXX11
# define CXX14_DETAIL_ATOMIC_COPY_SEAL(_Type) \
    _Type(const _Type&) = delete; \
    _Type& operator=(const _Type&) = delete; \
    _Type& operator=(const _Type&) volatile = delete
#else
# define CXX14_DETAIL_ATOMIC_COPY_SEAL(_Type) \
    _Type(const _Type&); \
    _Type& operator=(const _Type&); \
    _Type& operator=(const _Type&) volatile
#endif

namespace cxx14
{

/* 定宽整型别名取自 detail 头（C++98 无 <cstdint>），提入 cxx14 作用域以保留 GCC 原文的未限定拼写。
 * atomic_intmax_t/atomic_uintmax_t 须用 detail:: 限定：<chrono> 在 cxx14 作用域给了 intmax_t
 * 的 long long 形制，与 <cstdint> 形制同名不同类型，伞头下会冲突。 */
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

/* ---- 2. C++98 基础设施（minimal 元编程 + 编译期断言；非 GCC 原文） ---- */
namespace detail
{

/* 只引入本头内部实际使用的 minimal 设施。禁止把 minimal::true_type /
 * false_type / bool_constant / is_same 等导入 cxx14::detail：它们会被同一
 * namespace 的其它 detail 头以非依赖名查找到，与 cxx14::integral_constant 系
 * 是不同类实体，造成 include 顺序相关的类型不匹配（pair 的 tag 赋值曾因此
 * 在伞头顺序下编译失败）。remove_cv 只产生内建类型结果，无身份问题。 */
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

/* C++98 没有 `long long` 的 ISO 拼写许可（-pedantic 告警）；64 位扩展整型由
 * platform/compiler/types.hpp 提供，这里只做本地别名。 */
typedef platform::compiler::long_long cxx14_long_long;
typedef platform::compiler::unsigned_long_long cxx14_unsigned_long_long;

/* 编译期断言：false 档主模板不完整，sizeof 处给出含 static_check 的诊断。 */
template <bool B>
struct static_check;

template <>
struct static_check<true>
{
};

/* 有符号整型二补回绕加/减（供锁池/无内建/MSVC 后端）：先提升到无符号 64 位做模运算，
 * 再转回 T，避免 C++ 层有符号溢出 UB；仅实例化于 1/2/4/8 字节整型。 */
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

/* ---- 3. 自旋锁与 lock_guard（非 GCC 原文；锁后端与兼容层使用） ---- */

/**
 * @brief 不可重入、不可拷贝的自旋锁。
 * 优先 RAW_TEST_AND_SET/CLEAR（acquire/release），退化到 __sync 全栅栏；自旋体按架构插
 * pause（x86）或 yield（ARM）。局限：不保证异步信号安全；可抢占单核上会空转。
 */
class spinlock
{
public:
	spinlock() : _M_lock(0) { }
	~spinlock() { }

	void lock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		while (CXX14_ATOMIC_RAW_TEST_AND_SET(&_M_lock, __ATOMIC_ACQUIRE))
			CXX14_DETAIL_CPU_RELAX();
#elif CXX14_HAS_MSVC_ATOMIC
		while (detail::msvc_atomic::flag_test_and_set(&_M_lock))
			CXX14_DETAIL_CPU_RELAX();
#else
		while (CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(&_M_lock, 1))
			CXX14_DETAIL_CPU_RELAX();
#endif
	}

	bool try_lock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		return !CXX14_ATOMIC_RAW_TEST_AND_SET(&_M_lock, __ATOMIC_ACQUIRE);
#elif CXX14_HAS_MSVC_ATOMIC
		return !detail::msvc_atomic::flag_test_and_set(&_M_lock);
#else
		return CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(&_M_lock, 1) == 0;
#endif
	}

	void unlock()
	{
#if CXX14_HAS_ATOMIC_BUILTINS
		CXX14_ATOMIC_RAW_CLEAR(&_M_lock, __ATOMIC_RELEASE);
#elif CXX14_HAS_MSVC_ATOMIC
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
 * @brief 作用域锁：构造 lock()、析构 unlock()。不可拷贝。
 * 不复用公开的 cxx14::lock_guard：伞头同址包含会重定义，故用独立内部名 CXX14_ATOMIC_LOCK_GUARD。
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

/* ---- 4. 后端原语（非 GCC 原文；GCC __atomic_* / __sync_* 的 C++98 替身） ---- */

enum atomic_backend_id
{
	atomic_backend_lock = 0,
	atomic_backend_sync = 1,
	atomic_backend_atomic = 2,
	atomic_backend_msvc = 3
};

/**
 * @brief 锁后端的自旋锁池：按对象地址散列到 64 把锁。
 * 不内嵌到原子对象（否则 sizeof(atomic<T>) 不再是 sizeof(T)）；静态存储期对象先零初始化。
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
 * 有 ALWAYS_LOCK_FREE 时直接问编译器（避免 8 字节原子拖进 libatomic）；否则按"不宽于指针"近似。
 */
#if CXX14_HAS_ALWAYS_LOCK_FREE
template <typename T>
struct compile_time_lock_free
{
	/* 只信 __atomic_always_lock_free（编译器保证该宽度在所有地址上恒无锁）；不要再叠加
	 * sizeof(T) <= sizeof(void*) 上限，否则 32 位目标 8 字节原子会被错误降级到锁池，
	 * 与 ATOMIC_LLONG_LOCK_FREE 矛盾（i686 上 std 为 is_lock_free()==true）。 */
	enum
	{
		value = CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE(sizeof(T), 0) ? 1 : 0
	};
};
#elif CXX14_HAS_MSVC_ATOMIC
/* MSVC 后端覆盖的 1/2/4/8 字节宽度在 x86/x64 上恒无锁。 */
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

/* 单个类型 T 的后端选择：默认后端 + 非恒定无锁时降级到锁后端。 */
template <typename T>
struct selected_backend
{
#if (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_ATOMIC) \
    && CXX14_HAS_ALWAYS_LOCK_FREE \
    && !defined(CXX14_FORCE_ATOMIC_BACKEND)
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_ID_ATOMIC
		            : CXX14_ATOMIC_BACKEND_ID_LOCK
	};
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC
	/* __sync_* 没有原子的 load/store。32 位平台上 8 字节类型的普通
	   读写会分两次 32 位访问；用锁池而不是普通读写冒充原子访问。
	   该降级同时让 is_lock_free() 的 false 与实际后端一致。 */
	enum
	{
		value = (sizeof(T) <= sizeof(void *))
		            ? CXX14_ATOMIC_BACKEND_ID_SYNC

		            : CXX14_ATOMIC_BACKEND_ID_LOCK
	};
#elif (CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_MSVC) \
    && CXX14_HAS_MSVC_ATOMIC
	enum
	{
		value = compile_time_lock_free<T>::value
		            ? CXX14_ATOMIC_BACKEND_ID_MSVC

		            : CXX14_ATOMIC_BACKEND_ID_LOCK
	};
#else
	enum { value = CXX14_ATOMIC_BACKEND_ID };
#endif
};

/**
 * @brief is_lock_free() 的编译期判据（与 selected_backend / ATOMIC_*_LOCK_FREE 同源）：
 * 运行期 __atomic_is_lock_free 在 32 位目标需 libatomic，header-only 不能要求 -latomic。
 * LOCK->0；ATOMIC+always_lock_free->编译期常量；MSVC->按宽度；SYNC->1（宽于指针的已降级 LOCK）。
 */
template <typename T>
struct lock_free_check
{
#if CXX14_HAS_ALWAYS_LOCK_FREE
	enum
	{
		value = (static_cast<int>(selected_backend<T>::value)
		             == static_cast<int>(atomic_backend_lock))
		            ? 0
		            : (CXX14_ATOMIC_RAW_ALWAYS_LOCK_FREE(sizeof(T), 0) ? 1 : 0)
	};
#elif CXX14_HAS_MSVC_ATOMIC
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

/* 后端原语表（T1 单序政策：无 order 形参，语义固定 seq_cst）：每个后端提供同一组静态函数
 * load/store/exchange/compare_exchange，以及 fetch_add/sub/and/or/xor 与 add_fetch/sub_fetch。 */
template <int Backend, typename T>
struct atomic_ops;

#if CXX14_HAS_ATOMIC_BUILTINS
/// __atomic_* 后端：一律 `__ATOMIC_SEQ_CST`（T1：单一强序）。
template <typename T>
struct atomic_ops<atomic_backend_atomic, T>
{
	/* BUG-atomic-007：__atomic_* 的 -Watomic-alignment 以**指针实参的
	 * 类型对齐**判定，经本原语表的 `T*` 形参转发会丢掉存储对象的对齐
	 * 承诺（ILP32 上 8 字节原子存储由 CXX14_ATOMIC_BASE 的 _M_aligner
	 * 抬到 8 字节对齐，但 `long long*` 的 ABI 对齐仍是 4）。转发点用
	 * CXX14_ALIGNED_TYPE 重新声明该存储承诺：实际对象确实按 sizeof(T)
	 * 对齐（存储侧保证），语义与 libstdc++ 的 aligned 成员一致。 */
	typedef CXX14_ALIGNED_TYPE(T, sizeof(T)) _Aligned;
	typedef CXX14_ALIGNED_TYPE(const T, sizeof(T)) _ConstAligned;

	static T load(const T* address)
	{
		/* GCC >= 12（14/15 复现、11 不复现）在 -O2/-O3 下对这里内联的 8 字节
		 * __atomic_load_n 误报 -Wstringop-overflow（宿主 libstdc++ std::atomic 同样出现，
		 * 非本 wrapper 写法问题）；仅本函数一行抑制，不改热路径，原子语义不变。 */
#if CXX14_COMPILER_GNU_AT_LEAST_12000
# pragma GCC diagnostic push
# pragma GCC diagnostic ignored "-Wstringop-overflow"
#endif
		return CXX14_ATOMIC_RAW_LOAD_N(
		    reinterpret_cast<_ConstAligned*>(const_cast<T*>(address)),
		    __ATOMIC_SEQ_CST);
#if CXX14_COMPILER_GNU_AT_LEAST_12000
# pragma GCC diagnostic pop
#endif
	}

	static void store(T* address, T value)
	{
		CXX14_ATOMIC_RAW_STORE_N(reinterpret_cast<_Aligned*>(address), value,
		                         __ATOMIC_SEQ_CST);
	}

	static T exchange(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_EXCHANGE_N(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static bool compare_exchange(T* address, T& expected, T desired)
	{
		return CXX14_ATOMIC_RAW_COMPARE_EXCHANGE_N(
		    reinterpret_cast<_Aligned*>(address),
		    reinterpret_cast<_Aligned*>(&expected), desired, 0,
		    __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST);
	}

	static T fetch_add(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_ADD(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T fetch_sub(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_SUB(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T fetch_and(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_AND(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T fetch_or(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_OR(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T fetch_xor(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_FETCH_XOR(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}


	static T add_fetch(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_ADD_FETCH(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}

	static T sub_fetch(T* address, T value)
	{
		return CXX14_ATOMIC_RAW_SUB_FETCH(
		    reinterpret_cast<_Aligned*>(address), value, __ATOMIC_SEQ_CST);
	}
};
#endif // CXX14_HAS_ATOMIC_BUILTINS

#if CXX14_HAS_SYNC_BUILTINS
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
#endif // CXX14_HAS_SYNC_BUILTINS

#if CXX14_HAS_MSVC_ATOMIC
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
#endif // CXX14_HAS_MSVC_ATOMIC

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

/* ---- 5. 编译器 __atomic_* 内建名的 C++98 替身（仅无内建的编译器需要） ----
 * 有内建时原样交给编译器；无内建时（g++ 4.4.7）在同名 shim 里用三后端实现，
 * 再经 using-directive 引入 cxx14，使类体源码不变。 */
#if !CXX14_HAS_ATOMIC_BUILTINS
namespace atomic_builtin_shim
{

/* 形参用「指针模板参数 + remove_cv」：类体把 const T* 传给内建，C++98 普通模板
 * 无法同时推导 const 指针与值，故退化到 remove_cv 再走三后端（语义不变）。 */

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

/* 本区函数经 using-directive 引入 cxx14，名字必须与类体 CXX14_ATOMIC_RAW_* 宏名
 * 完全一致；指针重载在下方单独提供（第二参数是字节偏移）。 */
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
  /* 整型 add/sub/or/and/xor_fetch（GCC 内建语义：返回新值）。 */
  return atomic_ops<selected_backend<_Tp>::value, _Tp>::add_fetch(
      const_cast<_Tp*>(__p), __v);
}

template <typename _PTp>
inline typename remove_cv<_PTp>::type
CXX14_ATOMIC_RAW_SUB_FETCH(_PTp* __p, typename remove_cv<_PTp>::type __v, int __order)
{
  (void)__order;
  typedef typename remove_cv<_PTp>::type _Tp;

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
#if CXX14_HAS_MSVC_ATOMIC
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
#if CXX14_HAS_MSVC_ATOMIC
  return msvc_atomic::flag_test_and_set(__q);
#elif CXX14_HAS_SYNC_BUILTINS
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
#if CXX14_HAS_MSVC_ATOMIC
  msvc_atomic::flag_clear(__q);
#elif CXX14_HAS_SYNC_BUILTINS
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
  *__q = 0;
  CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
#else
  *__q = 0;
  CXX14_COMPILER_MEMORY_BARRIER();
#endif
}

} // namespace atomic_builtin_shim
#endif // !CXX14_HAS_ATOMIC_BUILTINS

#if !CXX14_HAS_ATOMIC_BUILTINS
/* 无内建时：GCC 源码里的 __atomic_* 名字解析到 detail 的同名 shim；其余名字用
 * using-directive 引入。CXX14_ATOMIC_RAW_{LOAD_N,STORE_N,COMPARE_EXCHANGE_N}
 * 的 shim 路由定义在平台层 compiler/atomic_raw.hpp（唯一 raw token 入口），本头
 * 只消费，并在末尾恢复包含前状态（#undef）。
 * 1.1.9 声明/链接审查 P0 修复：using-directive 只能位于 detail 作用域内（本头只在
 * detail 内以未限定名消费 shim 名）；旧位置在 cxx14 命名空间顶层，会在
 * !CXX14_HAS_ATOMIC_BUILTINS 配置（MSVC 默认、无 __atomic_* 内建的老编译器、
 * -DCXX14_HAS_ATOMIC_BUILTINS=0）下把 17 个 shim 名泄漏为 cxx14::NAME 可观察名。
 * 负向用例 tests/negative/atomic/neg_atomic_shim_names_not_leaked.cpp 锁定。 */
using namespace atomic_builtin_shim;
#endif

} // namespace detail

  /* ---- 5b. 指针原子 fetch 操作按后端分派 ----
   * ATOMIC/MSVC 沿用 GCC 6.4 原文内建路径（第二参数是字节偏移，与 _M_type_size 配套）；
   * SYNC/LOCK 用 CAS 循环 + 元素指针算术（每次重试重算目标地址；fetch_* 返回旧值、
   * add_fetch/sub_fetch 返回新值，契约同 std）。完整性仍由 _M_type_size 的 static_check
   * 保证：void/函数/不完整类型指针的算术编译失败（负向用例不变）。 */
  namespace detail
  {
  /* 1.0.3 公开面收缩（extra-audit L2）：指针 fetch_* 的后端分派实现是
   * CXX14_ATOMIC_BASE<T*> 的内部设施，只在 detail::atomic 内可见。 */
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

#if CXX14_HAS_ATOMIC_BUILTINS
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

#if CXX14_HAS_MSVC_ATOMIC
  /* MSVC 无 __atomic_*：无内建 shim 已把同名函数路由到 msvc_atomic（第二参数同是字节偏移）。 */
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
  } // namespace detail

  // Base types for atomics.
  template<typename _IntTp>
    struct CXX14_ATOMIC_BASE;

  /* 泛型 atomic<T> 主模板只声明、不定义（C 类不提供）；下列整型/指针/bool 特化是唯一可实例化的原子类型。 */
  template<typename _Tp>
    struct atomic;

  template<typename _Tp>
    struct atomic<_Tp*>;

    /* The target's "set" value for test-and-set may not be exactly 1.  */
#ifndef __GCC_ATOMIC_TEST_AND_SET_TRUEVAL
# define __GCC_ATOMIC_TEST_AND_SET_TRUEVAL 1
#endif

  namespace detail
  {
  /* 1.0.3 公开面收缩（extra-audit L1）：atomic_flag 的内部存储类型名
   * （CXX14_ 前缀）只在 detail::atomic 内可见；公开的
   * CXX14_ATOMIC_FLAG_BASE 成员类型拼写为 detail::...，布局/ABI 不变。 */
#if __GCC_ATOMIC_TEST_AND_SET_TRUEVAL == 1
  typedef bool CXX14_ATOMIC_FLAG_DATA_TYPE;
#else
  typedef unsigned char CXX14_ATOMIC_FLAG_DATA_TYPE;
#endif

  /* atomic_flag 也按 CXX14_ATOMIC_BACKEND_ID 分派（LOCK 走锁池、SYNC 走 __sync_lock_*、
   * MSVC 走 msvc_atomic、ATOMIC 走 __atomic_test_and_set/clear）；真值统一取
   * __GCC_ATOMIC_TEST_AND_SET_TRUEVAL（目标可能不是 1）。 */
  template <typename _FlagDataT>
  inline bool
  atomic_flag_test_and_set_impl(_FlagDataT* __p)
  {
#if CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_LOCK
    typedef atomic_ops<atomic_backend_lock, _FlagDataT> _Ops;
    return _Ops::exchange(__p,
                          static_cast<_FlagDataT>(
                              __GCC_ATOMIC_TEST_AND_SET_TRUEVAL))
           != static_cast<_FlagDataT>(0);
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC
    /* 用 unsigned char* 访问等待字：__sync 内建对 bool 的 1 字节支持允许，
     * 但按字节访问与“set 值可为 2”的目标语义更贴合。 */
    unsigned char* __q = reinterpret_cast<unsigned char*>(__p);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    unsigned char __old = CXX14_ATOMIC_RAW_SYNC_LOCK_TEST_AND_SET(
        __q, static_cast<unsigned char>(__GCC_ATOMIC_TEST_AND_SET_TRUEVAL));
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    return __old != 0;
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_MSVC
    return msvc_atomic::flag_test_and_set(__p);
#else
    return CXX14_ATOMIC_RAW_TEST_AND_SET(__p, __ATOMIC_SEQ_CST);
#endif
  }

  template <typename _FlagDataT>
  inline void
  atomic_flag_clear_impl(_FlagDataT* __p)
  {
#if CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_LOCK
    typedef atomic_ops<atomic_backend_lock, _FlagDataT> _Ops;
    _Ops::store(__p, static_cast<_FlagDataT>(0));
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_SYNC
    unsigned char* __q = reinterpret_cast<unsigned char*>(__p);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
    CXX14_ATOMIC_RAW_SYNC_LOCK_RELEASE(__q);
    CXX14_ATOMIC_RAW_SYNC_SYNCHRONIZE();
#elif CXX14_ATOMIC_BACKEND_ID == CXX14_ATOMIC_BACKEND_ID_MSVC
    msvc_atomic::flag_clear(__p);
#else
    CXX14_ATOMIC_RAW_CLEAR(__p, __ATOMIC_SEQ_CST);
#endif
  }
  } // namespace detail

  /**
   * @brief atomic_flag 的基类型（POD）：派生后仍满足 standard-layout，并可与 C 接口互操作。
   */
  struct CXX14_ATOMIC_FLAG_BASE
  {
    detail::CXX14_ATOMIC_FLAG_DATA_TYPE _M_i;
  };

  // D 类：ATOMIC_FLAG_INIT 与 atomic_flag(bool) 转换构造整体删除；默认构造显式清零，
  // 故 `atomic_flag f;` 可直接 test_and_set/clear（有意偏离 C++14，文档化差异）。
  struct atomic_flag : public CXX14_ATOMIC_FLAG_BASE
  {
    atomic_flag() CXX14_DETAIL_NOEXCEPT : CXX14_ATOMIC_FLAG_BASE() { }

    CXX14_FORCE_INLINE bool
    test_and_set() CXX14_DETAIL_NOEXCEPT
    {
      return detail::atomic_flag_test_and_set_impl(&_M_i);
    }

    CXX14_FORCE_INLINE void
    clear() CXX14_DETAIL_NOEXCEPT
    {
      detail::atomic_flag_clear_impl(&_M_i);
    }

    /* C++14 volatile 重载（[atomics.flag]；C++20 移除）：去 cv 后复用同一
     * seq_cst 实现（原子序/原子性不由 volatile 限定决定，见文件头说明）。 */
    CXX14_FORCE_INLINE bool
    test_and_set() volatile CXX14_DETAIL_NOEXCEPT
    {
      return const_cast<atomic_flag*>(this)->test_and_set();
    }

    CXX14_FORCE_INLINE void
    clear() volatile CXX14_DETAIL_NOEXCEPT
    {
      const_cast<atomic_flag*>(this)->clear();
    }

  private:
    /* 1.1.10：GCC 6.4 `atomic_flag` 三连 `= delete`；C++11+ 同形（保持
     * is_trivially_copyable 与错误形态），C++98 保留私有未定义。 */
    CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic_flag);
  };

  /* 原子整型基类；typedef 别名族见下方 atomic_<integral>。假设 _ITp 是 1/2/4/8 字节
   * 整型标量（GCC 原子内建要求的宽度）。 */
  template<typename _ITp>
    struct CXX14_ATOMIC_BASE
    {
    private:
      typedef _ITp 	__int_type;
      typedef detail::atomic_ops<detail::selected_backend<_ITp>::value, _ITp> _M_ops;

      /* C++98 无 alignas：不能写 `alignas(8)`。但 8 字节整型在 ILP32
       * （i386 SysV）上的 ABI 自然对齐只有 4，而 __atomic_* 对 8 字节宽度
       * 要求 8 字节对齐（clang -m32 报 -Watomic-alignment，且真实的多核
       * 原子性在未对齐时无保证）。用平台层的 CXX14_ALIGNAS 把存储抬到
       * sizeof(_ITp) 对齐：1/2/4 字节类型上该属性是 no-op，只有 8 字节
       * 类型在 32 位目标上从 4 抬到 8。对齐器与 _M_i 同宽，union 的
       * sizeof 仍等于 sizeof(_ITp)（std/本库契约：atomic<T> 的尺寸即 T 的
       * 尺寸），alignof(atomic<T>) 在 32 位 8 字节类型上变为 8，与 std 一致。 */
      struct CXX14_ALIGNAS(sizeof(__int_type)) _M_aligner
      {
	char _M_pad[sizeof(__int_type)];
      };

      union
      {
	__int_type _M_i;
	_M_aligner _M_align;
      };

    public:
      // 非 GCC 6.4 原文：C++17 才给 value_type/difference_type；旧自研版已公开、
      // 测试与使用方依赖，保留（整型特化的 difference_type = value_type）。
      typedef _ITp value_type;
      typedef _ITp difference_type;

      // cxx14 适配：`= default` → 显式值初始化（本库默认零初始化，文档化差异）；
      // `= delete` 的拷贝封印下移到 atomic<> 特化（C++98 的 using-declaration
      // 不能取私有基类成员，故基类不封印）。
      CXX14_ATOMIC_BASE() CXX14_DETAIL_NOEXCEPT : _M_i() { }

      // Requires __int_type convertible to _M_i.
      // 1.1.6：C++14 [atomics.types.generic]/3 要求 atomic 特化具备 constexpr 值构造；
      // GCC 6.4 bits/atomic_base.h:256 __atomic_base(_IntTp) 亦为 constexpr。
      CXX14_DETAIL_CONSTEXPR inline CXX14_ATOMIC_BASE(__int_type __i) CXX14_DETAIL_NOEXCEPT : _M_i (__i) { }

      /* 1.1.4：转换运算符只保留单一 `const volatile` 形态（见 volatile 区）。
       * C++98 [stmt.switch]/2 要求“恰有一个到整型/枚举的转换函数”；双份
       * （const 与 const volatile）会使 Clang -std=c++98 下 `switch (atomic<int>)`
       * 报 multiple conversions（GCC 与 C++11+ 模式接受）。单一 const volatile
       * 转换对非 volatile / const / volatile / const volatile 对象均可用，
       * 1.1.1 的 volatile 转换语义保持不变。 */

      __int_type
      operator=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      {
	store(__i);
	return __i;
      }

      __int_type
      operator++(int) CXX14_DETAIL_NOEXCEPT
      { return fetch_add(1); }

      __int_type
      operator--(int) CXX14_DETAIL_NOEXCEPT
      { return fetch_sub(1); }

      /* GCC 6.4 原文即 __atomic_add_fetch 语义（返回新值）；用 add/sub_fetch 避免有符号溢出 UB。 */
      __int_type
      operator++() CXX14_DETAIL_NOEXCEPT
      { return _M_ops::add_fetch(&_M_i, 1); }

      __int_type
      operator--() CXX14_DETAIL_NOEXCEPT
      { return _M_ops::sub_fetch(&_M_i, 1); }

      __int_type
      operator+=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::add_fetch(&_M_i, __i); }

      __int_type
      operator-=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::sub_fetch(&_M_i, __i); }

      __int_type
      operator&=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return (_M_ops::fetch_and(&_M_i, __i) & __i); }

      __int_type
      operator|=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return (_M_ops::fetch_or(&_M_i, __i) | __i); }

      __int_type
      operator^=(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return (_M_ops::fetch_xor(&_M_i, __i) ^ __i); }

      bool
      is_lock_free() const CXX14_DETAIL_NOEXCEPT
      {

	return detail::lock_free_check<__int_type>::value != 0;
      }

      CXX14_FORCE_INLINE void
      store(__int_type __i) CXX14_DETAIL_NOEXCEPT
      {

	_M_ops::store(&_M_i, __i);
      }

      CXX14_FORCE_INLINE __int_type
      load() const CXX14_DETAIL_NOEXCEPT
      {

	return _M_ops::load(&_M_i);
      }

      CXX14_FORCE_INLINE __int_type
      exchange(__int_type __i) CXX14_DETAIL_NOEXCEPT
      {
	return _M_ops::exchange(&_M_i, __i);
      }

      CXX14_FORCE_INLINE bool
      compare_exchange_weak(__int_type& __i1, __int_type __i2) CXX14_DETAIL_NOEXCEPT
      {

	return _M_ops::compare_exchange(&_M_i, __i1, __i2);
      }

      CXX14_FORCE_INLINE bool
      compare_exchange_strong(__int_type& __i1, __int_type __i2) CXX14_DETAIL_NOEXCEPT
      {

	return _M_ops::compare_exchange(&_M_i, __i1, __i2);
      }

      CXX14_FORCE_INLINE __int_type
      fetch_add(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_add(&_M_i, __i); }

      CXX14_FORCE_INLINE __int_type
      fetch_sub(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_sub(&_M_i, __i); }

      CXX14_FORCE_INLINE __int_type
      fetch_and(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_and(&_M_i, __i); }

      CXX14_FORCE_INLINE __int_type
      fetch_or(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_or(&_M_i, __i); }

      CXX14_FORCE_INLINE __int_type
      fetch_xor(__int_type __i) CXX14_DETAIL_NOEXCEPT
      { return _M_ops::fetch_xor(&_M_i, __i); }

      /* ---- C++14 volatile 重载（[atomics.types.operations]；C++20 移除）----
       * volatile/const volatile 对象上的完整操作族；去 cv 后复用同一
       * seq_cst 成员实现（见文件头「C++14 volatile 重载」说明）。
       * 1.1.4：转换运算符为全类唯一的 `const volatile` 形态（非 volatile
       * 对象亦可调用；C++98 单转换函数规则下 switch 等语境可用）。 */
      operator __int_type() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->load(); }

      __int_type
      operator=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator=(__i); }

      __int_type
      operator++(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator++(0); }

      __int_type
      operator--(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator--(0); }

      __int_type
      operator++() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator++(); }

      __int_type
      operator--() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator--(); }

      __int_type
      operator+=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator+=(__i); }

      __int_type
      operator-=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator-=(__i); }

      __int_type
      operator&=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator&=(__i); }

      __int_type
      operator|=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator|=(__i); }

      __int_type
      operator^=(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator^=(__i); }

      bool
      is_lock_free() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->is_lock_free(); }

      CXX14_FORCE_INLINE void
      store(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { const_cast<CXX14_ATOMIC_BASE*>(this)->store(__i); }

      CXX14_FORCE_INLINE __int_type
      load() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->load(); }

      CXX14_FORCE_INLINE __int_type
      exchange(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->exchange(__i); }

      CXX14_FORCE_INLINE bool
      compare_exchange_weak(__int_type& __i1, __int_type __i2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->compare_exchange_weak(__i1, __i2); }

      CXX14_FORCE_INLINE bool
      compare_exchange_strong(__int_type& __i1, __int_type __i2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->compare_exchange_strong(__i1, __i2); }

      CXX14_FORCE_INLINE __int_type
      fetch_add(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_add(__i); }

      CXX14_FORCE_INLINE __int_type
      fetch_sub(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_sub(__i); }

      CXX14_FORCE_INLINE __int_type
      fetch_and(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_and(__i); }

      CXX14_FORCE_INLINE __int_type
      fetch_or(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_or(__i); }

      CXX14_FORCE_INLINE __int_type
      fetch_xor(__int_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_xor(__i); }

    private:
      /* 1.1.3：C++14 的 __atomic_base 拷贝构造/拷贝赋值/volatile 拷贝赋值均
       * = delete（GCC 6.4 bits/atomic_base.h `__atomic_base` 三连封印）。
       * 此前本基类隐式可拷贝（公开类型，用户可复制/赋值 CXX14_ATOMIC_BASE），
       * 现与参考实现对齐：基类本身 move-only（不可拷贝）；具体 atomic<T>
       * 的拷贝由各特化各自封印，值赋值由特化显式转发。 */
      CXX14_DETAIL_ATOMIC_COPY_SEAL(CXX14_ATOMIC_BASE);
    };

  // cxx14 适配（T1）：非 volatile 成员 `&_M_p` 直接就是 `__pointer_type*`。
  // 1.1.1：恢复 C++14 volatile/const volatile 重载（C++20 移除）——这些重载
  // 去 cv 后转调对应非 volatile 成员，实现集中一处（见文件头说明）。
  template<typename _PTp>
    struct CXX14_ATOMIC_BASE<_PTp*>
    {
    private:
      typedef _PTp* 	__pointer_type;

      /* load/store/exchange/CAS 也经"选中后端"分派（原实现无条件走 RAW_* 内建，
       * FORCE_LOCK/FORCE_SYNC 下指针原子不接管，且 is_lock_free() 与实现相反）。
       * fetch_add/sub 等与 ++/--/+=/-= 另见 atomic_pointer_ops。 */
      typedef detail::atomic_ops<
	  detail::selected_backend<__pointer_type>::value,
	  __pointer_type> _M_ops;
      typedef detail::atomic_pointer_ops<
	  __pointer_type,
	  detail::selected_backend<__pointer_type>::value> _M_fetch_ops;

      __pointer_type 	_M_p;

      // 静态断言"指针算术需要完整对象类型"（std 同样 ill-formed；C++98 无 static_assert，
      // 用含 static_check 的编译期断言，负向用例依赖）。
      // 1.1.6：GCC 6.4 bits/atomic_base.h:573/576 __atomic_base<_PTp*>::_M_type_size 为 constexpr；
      // 函数体内局部 enum 是 C++14 扩展，C++14+ 档经 CXX14_DETAIL_CONSTEXPR 恢复 constexpr，
      // C++98/C++11 档宏为空（C++11 constexpr 单 return 限制）；语义/布局/诊断面不变。
      CXX14_DETAIL_CONSTEXPR ptrdiff_t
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
      CXX14_ATOMIC_BASE() CXX14_DETAIL_NOEXCEPT : _M_p() { }

      // Requires __pointer_type convertible to _M_p.
      // 1.1.6：C++14 [atomics.types.generic]/3；GCC 6.4 bits/atomic_base.h:587
      // __atomic_base(_PTp*) 为 constexpr。
      CXX14_DETAIL_CONSTEXPR inline CXX14_ATOMIC_BASE(__pointer_type __p) CXX14_DETAIL_NOEXCEPT : _M_p (__p) { }

      /* 1.1.4：转换运算符只保留单一 `const volatile` 形态（C++98 单转换函数
       * 规则；非 volatile 对象亦可调用；见整型基类同名说明）。 */

      __pointer_type
      operator=(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      {
	store(__p);
	return __p;
      }

      __pointer_type
      operator++(int) CXX14_DETAIL_NOEXCEPT
      { return fetch_add(1); }

      __pointer_type
      operator--(int) CXX14_DETAIL_NOEXCEPT
      { return fetch_sub(1); }

      __pointer_type
      operator++() CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::add_fetch(&_M_p, 1, _M_type_size(1)); }

      __pointer_type
      operator--() CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::sub_fetch(&_M_p, 1, _M_type_size(1)); }

      __pointer_type
      operator+=(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::add_fetch(&_M_p, __d, _M_type_size(__d)); }

      __pointer_type
      operator-=(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::sub_fetch(&_M_p, __d, _M_type_size(__d)); }

      bool
      is_lock_free() const CXX14_DETAIL_NOEXCEPT
      {

	return detail::lock_free_check<__pointer_type>::value != 0;
      }

      CXX14_FORCE_INLINE void
      store(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      {
	_M_ops::store(&_M_p, __p);
      }

      CXX14_FORCE_INLINE __pointer_type
      load() const CXX14_DETAIL_NOEXCEPT
      {
	return _M_ops::load(&_M_p);
      }

      CXX14_FORCE_INLINE __pointer_type
      exchange(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      {
	return _M_ops::exchange(&_M_p, __p);
      }

      CXX14_FORCE_INLINE bool
      compare_exchange_strong(__pointer_type& __p1, __pointer_type __p2) CXX14_DETAIL_NOEXCEPT
      {
	return _M_ops::compare_exchange(&_M_p, __p1, __p2);
      }

      CXX14_FORCE_INLINE __pointer_type
      fetch_add(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::fetch_add(&_M_p, __d, _M_type_size(__d)); }

      CXX14_FORCE_INLINE __pointer_type
      fetch_sub(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_fetch_ops::fetch_sub(&_M_p, __d, _M_type_size(__d)); }

      /* ---- C++14 volatile 重载（[atomics.types.operations]；C++20 移除）----
       * 1.1.4：转换运算符为全类唯一的 `const volatile` 形态。 */
      operator __pointer_type() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->load(); }

      __pointer_type
      operator=(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator=(__p); }

      __pointer_type
      operator++(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator++(0); }

      __pointer_type
      operator--(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator--(0); }

      __pointer_type
      operator++() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator++(); }

      __pointer_type
      operator--() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator--(); }

      __pointer_type
      operator+=(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator+=(__d); }

      __pointer_type
      operator-=(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->operator-=(__d); }

      bool
      is_lock_free() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->is_lock_free(); }

      CXX14_FORCE_INLINE void
      store(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { const_cast<CXX14_ATOMIC_BASE*>(this)->store(__p); }

      CXX14_FORCE_INLINE __pointer_type
      load() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->load(); }

      CXX14_FORCE_INLINE __pointer_type
      exchange(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->exchange(__p); }

      /* 1.1.5：GCC 6.4 的 `__atomic_base<_Tp*>` 不提供 weak（指针 atomic 的
       * weak 由 `atomic<T*>` 提供并委托 strong）。1.1.1 补 volatile 重载时本
       * 函数误委托给基类不存在的非 volatile weak，一经调用即编译失败；现委托
       * `compare_exchange_strong`（与 `atomic<T*>::compare_exchange_weak` 的
       * weak-as-strong 口径一致），保留已公开的 volatile 重载形态。 */
      CXX14_FORCE_INLINE bool
      compare_exchange_weak(__pointer_type& __p1,
			    __pointer_type __p2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->
	  compare_exchange_strong(__p1, __p2); }

      CXX14_FORCE_INLINE bool
      compare_exchange_strong(__pointer_type& __p1,
			      __pointer_type __p2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->
	  compare_exchange_strong(__p1, __p2); }

      CXX14_FORCE_INLINE __pointer_type
      fetch_add(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_add(__d); }

      CXX14_FORCE_INLINE __pointer_type
      fetch_sub(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<CXX14_ATOMIC_BASE*>(this)->fetch_sub(__d); }

    private:
      /* 1.1.3：同整型基类 —— GCC 6.4 `__atomic_base<_Tp*>` 的拷贝构造/拷贝赋值/
       * volatile 拷贝赋值均 = delete，本库此前隐式可拷贝，现对齐封印。 */
      CXX14_DETAIL_ATOMIC_COPY_SEAL(CXX14_ATOMIC_BASE);
    };

  // NB: No operators or fetch-operations for this type.
  template<>
  struct atomic<bool>
  {
  private:
    CXX14_ATOMIC_BASE<bool>	_M_base;

  public:
    // cxx14 适配：= default → 显式值初始化（本库默认零初始化）；
    atomic() CXX14_DETAIL_NOEXCEPT : _M_base() { }

    // 1.1.6：C++14 [atomics.types.generic]/3 要求 constexpr 值构造（GCC 6.4 atomic:70）。
    CXX14_DETAIL_CONSTEXPR inline atomic(bool __i) CXX14_DETAIL_NOEXCEPT : _M_base(__i) { }

    // 非 GCC 6.4 原文：C++17 才给 value_type；旧自研版已公开，测试依赖。
    typedef bool value_type;

    bool
    operator=(bool __i) CXX14_DETAIL_NOEXCEPT
    { return _M_base.operator=(__i); }

    /* 1.1.4：转换运算符只保留单一 `const volatile` 形态（C++98 单转换函数
     * 规则；非 volatile 对象亦可调用）。 */

    bool
    is_lock_free() const CXX14_DETAIL_NOEXCEPT { return _M_base.is_lock_free(); }

    void
    store(bool __i) CXX14_DETAIL_NOEXCEPT
    { _M_base.store(__i); }

    bool
    load() const CXX14_DETAIL_NOEXCEPT
    { return _M_base.load(); }

    bool
    exchange(bool __i) CXX14_DETAIL_NOEXCEPT
    { return _M_base.exchange(__i); }

    bool
    compare_exchange_weak(bool& __i1, bool __i2) CXX14_DETAIL_NOEXCEPT
    { return _M_base.compare_exchange_weak(__i1, __i2); }

    bool
    compare_exchange_strong(bool& __i1, bool __i2) CXX14_DETAIL_NOEXCEPT
    { return _M_base.compare_exchange_strong(__i1, __i2); }

    /* ---- C++14 volatile 重载（[atomics.types.operations]；C++20 移除）---- */
    bool
    operator=(bool __i) volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->operator=(__i); }

    /* 1.1.4：转换运算符为全类唯一的 `const volatile` 形态。 */
    operator bool() const volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->load(); }

    bool
    is_lock_free() const volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->is_lock_free(); }

    void
    store(bool __i) volatile CXX14_DETAIL_NOEXCEPT
    { const_cast<atomic*>(this)->store(__i); }

    bool
    load() const volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->load(); }

    bool
    exchange(bool __i) volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->exchange(__i); }

    bool
    compare_exchange_weak(bool& __i1, bool __i2) volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->compare_exchange_weak(__i1, __i2); }

    bool
    compare_exchange_strong(bool& __i1, bool __i2) volatile CXX14_DETAIL_NOEXCEPT
    { return const_cast<atomic*>(this)->compare_exchange_strong(__i1, __i2); }

  private:
    /* 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable
     * 与错误形态），C++98 保留私有未定义。 */
    CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
  };

  /* C 类不提供泛型 atomic<T>：主模板只声明不定义；C++98 无法判定 trivially-copyable，
   * 泛化（锁 + memcpy/memcmp）会破坏原子性。任何实例化/成员访问都是编译错误。
   * 可用的只有 atomic<bool>、整型特化、atomic<T*> 指针偏特化。 */

  template<typename _Tp>
    struct atomic<_Tp*>
    {
      typedef _Tp* 			__pointer_type;
      typedef CXX14_ATOMIC_BASE<_Tp*>	__base_type;
      __base_type			_M_b;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : _M_b() { }

      // 1.1.6：C++14 [atomics.types.generic]/3；GCC 6.4 atomic:336 指针特化值构造为 constexpr。
      CXX14_DETAIL_CONSTEXPR inline atomic(__pointer_type __p) CXX14_DETAIL_NOEXCEPT : _M_b(__p) { }

      // 非 GCC 6.4 原文：C++17 才给 value_type/difference_type；旧版已公开。
      typedef _Tp* value_type;
      typedef ::std::ptrdiff_t difference_type;

      /* 1.1.4：转换运算符只保留单一 `const volatile` 形态（C++98 单转换函数
       * 规则；非 volatile 对象亦可调用）。 */

      __pointer_type
      operator=(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      { return _M_b.operator=(__p); }

      __pointer_type
      operator++(int) CXX14_DETAIL_NOEXCEPT
      { return _M_b++; }

      __pointer_type
      operator--(int) CXX14_DETAIL_NOEXCEPT
      { return _M_b--; }

      __pointer_type
      operator++() CXX14_DETAIL_NOEXCEPT
      { return ++_M_b; }

      __pointer_type
      operator--() CXX14_DETAIL_NOEXCEPT
      { return --_M_b; }

      __pointer_type
      operator+=(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_b.operator+=(__d); }

      __pointer_type
      operator-=(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_b.operator-=(__d); }

      bool
      is_lock_free() const CXX14_DETAIL_NOEXCEPT
      { return _M_b.is_lock_free(); }

      void
      store(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      { return _M_b.store(__p); }

      __pointer_type
      load() const CXX14_DETAIL_NOEXCEPT
      { return _M_b.load(); }

      __pointer_type
      exchange(__pointer_type __p) CXX14_DETAIL_NOEXCEPT
      { return _M_b.exchange(__p); }

      bool
      compare_exchange_weak(__pointer_type& __p1, __pointer_type __p2) CXX14_DETAIL_NOEXCEPT
      { return _M_b.compare_exchange_strong(__p1, __p2); }

      bool
      compare_exchange_strong(__pointer_type& __p1, __pointer_type __p2) CXX14_DETAIL_NOEXCEPT
      { return _M_b.compare_exchange_strong(__p1, __p2); }

      __pointer_type
      fetch_add(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_b.fetch_add(__d); }

      __pointer_type
      fetch_sub(ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
      { return _M_b.fetch_sub(__d); }

      /* ---- C++14 volatile 重载（[atomics.types.operations]；C++20 移除）----
       * 1.1.4：转换运算符为全类唯一的 `const volatile` 形态。 */
      operator __pointer_type() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->load(); }

      __pointer_type
      operator=(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator=(__p); }

      __pointer_type
      operator++(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator++(0); }

      __pointer_type
      operator--(int) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator--(0); }

      __pointer_type
      operator++() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator++(); }

      __pointer_type
      operator--() volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator--(); }

      __pointer_type
      operator+=(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator+=(__d); }

      __pointer_type
      operator-=(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->operator-=(__d); }

      bool
      is_lock_free() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->is_lock_free(); }

      void
      store(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { const_cast<atomic*>(this)->store(__p); }

      __pointer_type
      load() const volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->load(); }

      __pointer_type
      exchange(__pointer_type __p) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->exchange(__p); }

      bool
      compare_exchange_weak(__pointer_type& __p1,
			    __pointer_type __p2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->compare_exchange_weak(__p1, __p2); }

      bool
      compare_exchange_strong(__pointer_type& __p1,
			      __pointer_type __p2) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->
	  compare_exchange_strong(__p1, __p2); }

      __pointer_type
      fetch_add(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->fetch_add(__d); }

      __pointer_type
      fetch_sub(ptrdiff_t __d) volatile CXX14_DETAIL_NOEXCEPT
      { return const_cast<atomic*>(this)->fetch_sub(__d); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<char> : CXX14_ATOMIC_BASE<char>
    {
      typedef char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<char> 	__base_type;

      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<signed char> : CXX14_ATOMIC_BASE<signed char>
    {
      typedef signed char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<signed char> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<unsigned char> : CXX14_ATOMIC_BASE<unsigned char>
    {
      typedef unsigned char 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned char> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<short> : CXX14_ATOMIC_BASE<short>
    {
      typedef short 			__integral_type;
      typedef CXX14_ATOMIC_BASE<short> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<unsigned short> : CXX14_ATOMIC_BASE<unsigned short>
    {
      typedef unsigned short 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned short> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<int> : CXX14_ATOMIC_BASE<int>
    {
      typedef int 			__integral_type;
      typedef CXX14_ATOMIC_BASE<int> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<unsigned int> : CXX14_ATOMIC_BASE<unsigned int>
    {
      typedef unsigned int 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned int> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<long> : CXX14_ATOMIC_BASE<long>
    {
      typedef long 			__integral_type;
      typedef CXX14_ATOMIC_BASE<long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<unsigned long> : CXX14_ATOMIC_BASE<unsigned long>
    {
      typedef unsigned long 			__integral_type;
      typedef CXX14_ATOMIC_BASE<unsigned long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  // cxx14 适配：C++98 无 `long long` 的 ISO 拼写（-pedantic 报错），
  // 用 __extension__ typedef 别名；特化与别名的 token 与 GCC 原文不同（4~6 行）。
  template<>
    struct atomic<detail::cxx14_long_long> : CXX14_ATOMIC_BASE<detail::cxx14_long_long>
    {
      typedef detail::cxx14_long_long 		__integral_type;
      typedef CXX14_ATOMIC_BASE<detail::cxx14_long_long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<detail::cxx14_unsigned_long_long>
      : CXX14_ATOMIC_BASE<detail::cxx14_unsigned_long_long>
    {
      typedef detail::cxx14_unsigned_long_long       	__integral_type;
      typedef CXX14_ATOMIC_BASE<detail::cxx14_unsigned_long_long> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  template<>
    struct atomic<wchar_t> : CXX14_ATOMIC_BASE<wchar_t>
    {
      typedef wchar_t 			__integral_type;
      typedef CXX14_ATOMIC_BASE<wchar_t> 	__base_type;

      // cxx14 适配：= default → 显式值初始化；= delete → 私有未定义。
      atomic() CXX14_DETAIL_NOEXCEPT : __base_type() { }

      CXX14_DETAIL_CONSTEXPR inline atomic(__integral_type __i) CXX14_DETAIL_NOEXCEPT : __base_type(__i) { }

      using __base_type::operator __integral_type;

      /* 1.1.3：基类拷贝封印后不能再写 `using __base_type::operator=;`
       * （using 声明命名私有成员在 C++98 即非法）；值赋值在此显式转发，
       * 非 volatile / volatile 两档与 GCC 6.4 `using __base_type::operator=;`
       * 的可观察行为一致（返回新值）。拷贝赋值仍由下方 private 声明封印。 */
      __integral_type
      operator=(__integral_type __i) CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

      __integral_type
      operator=(__integral_type __i) volatile CXX14_DETAIL_NOEXCEPT
      { return __base_type::operator=(__i); }

    private:
      // 1.1.10：GCC 6.4 三连 `= delete`；C++11+ 同形（保持 trivially copyable），
      // C++98 保留私有未定义（CXX14_DETAIL_ATOMIC_COPY_SEAL 按标准档展开）。
      CXX14_DETAIL_ATOMIC_COPY_SEAL(atomic);
    };

  typedef atomic<bool>			atomic_bool;

  typedef atomic<char>			atomic_char;

  typedef atomic<signed char>		atomic_schar;

  typedef atomic<unsigned char>		atomic_uchar;

  typedef atomic<short>			atomic_short;

  typedef atomic<unsigned short>	atomic_ushort;

  typedef atomic<int>			atomic_int;

  typedef atomic<unsigned int>		atomic_uint;

  typedef atomic<long>			atomic_long;

  typedef atomic<unsigned long>		atomic_ulong;

  typedef atomic<detail::cxx14_long_long>		atomic_llong;

  typedef atomic<detail::cxx14_unsigned_long_long>	atomic_ullong;

  typedef atomic<wchar_t>		atomic_wchar_t;

  typedef atomic<detail::int8_t>		atomic_int8_t;

  typedef atomic<detail::uint8_t>		atomic_uint8_t;

  typedef atomic<detail::int16_t>		atomic_int16_t;

  typedef atomic<detail::uint16_t>		atomic_uint16_t;

  typedef atomic<detail::int32_t>		atomic_int32_t;

  typedef atomic<detail::uint32_t>		atomic_uint32_t;

  typedef atomic<detail::int64_t>		atomic_int64_t;

  typedef atomic<detail::uint64_t>		atomic_uint64_t;

  typedef atomic<int_least8_t>		atomic_int_least8_t;

  typedef atomic<uint_least8_t>		atomic_uint_least8_t;

  typedef atomic<int_least16_t>		atomic_int_least16_t;

  typedef atomic<uint_least16_t>	atomic_uint_least16_t;

  typedef atomic<int_least32_t>		atomic_int_least32_t;

  typedef atomic<uint_least32_t>	atomic_uint_least32_t;

  typedef atomic<int_least64_t>		atomic_int_least64_t;

  typedef atomic<uint_least64_t>	atomic_uint_least64_t;

  typedef atomic<int_fast8_t>		atomic_int_fast8_t;

  typedef atomic<uint_fast8_t>		atomic_uint_fast8_t;

  typedef atomic<int_fast16_t>		atomic_int_fast16_t;

  typedef atomic<uint_fast16_t>		atomic_uint_fast16_t;

  typedef atomic<int_fast32_t>		atomic_int_fast32_t;

  typedef atomic<uint_fast32_t>		atomic_uint_fast32_t;

  typedef atomic<int_fast64_t>		atomic_int_fast64_t;

  typedef atomic<uint_fast64_t>		atomic_uint_fast64_t;

  typedef atomic<intptr_t>		atomic_intptr_t;

  typedef atomic<uintptr_t>		atomic_uintptr_t;

  typedef atomic<size_t>		atomic_size_t;

  typedef atomic<detail::intmax_t>	atomic_intmax_t;

  typedef atomic<detail::uintmax_t>	atomic_uintmax_t;

  typedef atomic<ptrdiff_t>		atomic_ptrdiff_t;

  // cxx14 单序政策（T1）：本库不再有 order 形参，也不再提供 *_explicit 家族。
  // 下列非 explicit 自由函数即唯一入口，语义固定 seq_cst；函数体直接调用
  // 类成员（成员实现自身即 seq_cst），不再像 GCC 原文那样转调 explicit 版本。

  inline bool
  atomic_flag_test_and_set(atomic_flag* __a) CXX14_DETAIL_NOEXCEPT
  { return __a->test_and_set(); }

  inline void
  atomic_flag_clear(atomic_flag* __a) CXX14_DETAIL_NOEXCEPT
  { __a->clear(); }

  /* C++14 volatile 指针重载（C++20 移除；见文件头说明）。 */
  inline bool
  atomic_flag_test_and_set(volatile atomic_flag* __a) CXX14_DETAIL_NOEXCEPT
  { return __a->test_and_set(); }

  inline void
  atomic_flag_clear(volatile atomic_flag* __a) CXX14_DETAIL_NOEXCEPT
  { __a->clear(); }

  // Function templates generally applicable to atomic types.
  template<typename _ITp>
    inline bool
    atomic_is_lock_free(const atomic<_ITp>* __a) CXX14_DETAIL_NOEXCEPT
    { return __a->is_lock_free(); }

  template<typename _ITp>
    inline void
    atomic_store(atomic<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { __a->store(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_load(const atomic<_ITp>* __a) CXX14_DETAIL_NOEXCEPT
    { return __a->load(); }

  template<typename _ITp>
    inline _ITp
    atomic_exchange(atomic<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->exchange(__i); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_weak(atomic<_ITp>* __a,
				 _ITp* __i1, _ITp __i2) CXX14_DETAIL_NOEXCEPT
    { return __a->compare_exchange_weak(*__i1, __i2); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_strong(atomic<_ITp>* __a,
				   _ITp* __i1, _ITp __i2) CXX14_DETAIL_NOEXCEPT
    { return __a->compare_exchange_strong(*__i1, __i2); }

  /* C++14 volatile 指针重载（C++20 移除；见文件头说明）。 */
  template<typename _ITp>
    inline bool
    atomic_is_lock_free(const volatile atomic<_ITp>* __a) CXX14_DETAIL_NOEXCEPT
    { return __a->is_lock_free(); }

  template<typename _ITp>
    inline void
    atomic_store(volatile atomic<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { __a->store(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_load(const volatile atomic<_ITp>* __a) CXX14_DETAIL_NOEXCEPT
    { return __a->load(); }

  template<typename _ITp>
    inline _ITp
    atomic_exchange(volatile atomic<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->exchange(__i); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_weak(volatile atomic<_ITp>* __a,
				 _ITp* __i1, _ITp __i2) CXX14_DETAIL_NOEXCEPT
    { return __a->compare_exchange_weak(*__i1, __i2); }

  template<typename _ITp>
    inline bool
    atomic_compare_exchange_strong(volatile atomic<_ITp>* __a,
				   _ITp* __i1, _ITp __i2) CXX14_DETAIL_NOEXCEPT
    { return __a->compare_exchange_strong(*__i1, __i2); }

  // Function templates for atomic_integral operations only, using
  // CXX14_ATOMIC_BASE. Template argument should be constricted to
  // intergral types as specified in the standard, excluding address
  // types.

  template<typename _ITp>
    inline _ITp
    atomic_fetch_add(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_add(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_sub(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_sub(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_and(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_and(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_or(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_or(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_xor(CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_xor(__i); }

  /* C++14 volatile 指针重载（C++20 移除；见文件头说明）。 */
  template<typename _ITp>
    inline _ITp
    atomic_fetch_add(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_add(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_sub(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_sub(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_and(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_and(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_or(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_or(__i); }

  template<typename _ITp>
    inline _ITp
    atomic_fetch_xor(volatile CXX14_ATOMIC_BASE<_ITp>* __a, _ITp __i) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_xor(__i); }

  // Partial specializations for pointers.

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_add(atomic<_ITp*>* __a, ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_add(__d); }

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_sub(atomic<_ITp*>* __a, ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_sub(__d); }

  /* C++14 volatile 指针重载（C++20 移除；见文件头说明）。 */
  template<typename _ITp>
    inline _ITp*
    atomic_fetch_add(volatile atomic<_ITp*>* __a, ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_add(__d); }

  template<typename _ITp>
    inline _ITp*
    atomic_fetch_sub(volatile atomic<_ITp*>* __a, ptrdiff_t __d) CXX14_DETAIL_NOEXCEPT
    { return __a->fetch_sub(__d); }

/* ---- 6. shared_ptr 控制块底层接口（detail；非 GCC 原文，旧版公开面） ----
 * 语义对齐 libstdc++ _Sp_counted_base：increment 计数 +1；decrement_and_test 用 fetch_sub
 * 的旧值判断归零；add_ref_lock 用 CAS 循环实现"非 0 才 +1"。smart_ptr 依赖这些名字。 */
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

	/// "若引用计数非 0 则 +1"（add_ref_lock 语义）；返回 true=成功 +1，false=计数为 0。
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

/* ---- 6b. smart_ptr 控制块的原子引用原语（atomic owner 唯一实现） ----
 * smart_ptr 不得出现 __atomic_* 裸调用；统一经本模块
 * atomic_ops<selected_backend> 的 int 计数封装，全部固定 seq_cst 后端（只覆盖 int）。 */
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
 * 后端优先级：__atomic_* 内建（GCC >= 4.7 / Clang）→ __sync_*（GCC >= 4.1）→ 自旋锁池。
 * atomic 层不依赖 pthread，无 pthread/单线程平台也可编译。
 * 非原生宽度在 ATOMIC 后端下按 ALWAYS_LOCK_FREE 判据降级到锁池（selected_backend），
 * 避免拖进 libatomic；强制档：-DCXX14_FORCE_ATOMIC/_SYNC/_LOCK_BACKEND（三后端矩阵用）。
 *
 * ATOMIC_*_LOCK_FREE：LOCK 后端一律 0；其余取编译器权威值（0/1/2），无该宏的老编译器
 * （GCC 4.4）按 __sync_* 可用性给保守值 1。运行期以 is_lock_free() 为权威：ATOMIC 后端
 * 把"非恒定无锁"宽度降级锁池时，宏可能报 1（"有时无锁"）而运行期返回 false，二者不矛盾。
 *
 * 语义：所有公开操作固定 seq_cst（CXX14_ATOMIC_SEQ_CST_ONLY==1）。
 * ====================================================================== */

} // namespace cxx14

/* 内部宏清理（不污染包含方）：CPU relax、后端判据宏。 */
#undef CXX14_DETAIL_ATOMIC_USE_COMPILER_LF_MACROS
#undef CXX14_DETAIL_CPU_RELAX
#undef CXX14_DETAIL_ATOMIC_COPY_SEAL

/* 无 __atomic_* 内建时按名路由到 detail shim 的 3 个 raw 宏（定义在平台层
 * compiler/atomic_raw.hpp）；保持「本头包含窗口内才可见」的纪律。 */
#if !CXX14_HAS_ATOMIC_BUILTINS
# undef CXX14_ATOMIC_RAW_LOAD_N
# undef CXX14_ATOMIC_RAW_STORE_N
# undef CXX14_ATOMIC_RAW_COMPARE_EXCHANGE_N
#endif

/* 跨模块共享的 futex 实现（owner=atomic；消费者经本聚合头取得），放在文件末尾避免递归展开。
 * 先做 owner 类型的前向声明，打破「atomic.hpp -> futex 头 -> atomic.hpp」的声明顺序死锁；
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

/* owner 内部契约（非 std 公共 API；跨模块只允许经 atomic 聚合头使用）：
 * smart_ptr 的引用计数原语与 future 的 futex 状态类型经 using-declaration 公开为
 * `cxx14::atomic_contract::*`。绑定同一实体，ABI/布局/语义不变。 */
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

#endif // CXX14_ATOMIC_HPP
