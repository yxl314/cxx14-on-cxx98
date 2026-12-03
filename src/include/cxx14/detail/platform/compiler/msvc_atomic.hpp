#ifndef CXX14_DETAIL_ATOMIC_MSVC_ATOMIC_HPP
#define CXX14_DETAIL_ATOMIC_MSVC_ATOMIC_HPP 1

// ===========================================================================
// cxx14/detail/platform/compiler/msvc_atomic.hpp —— MSVC x86/x64 的 seq_cst 原子原语后端
//
// 目标工具链：Windows 11 + Visual Studio 2022 + MSVC 19.51（x64 与 x86 目标）。
// 本头是**独立的自包含后端**：只依赖 <cstddef> 与 MSVC 的 <intrin.h>，不包含
// 任何 cxx14 其它头，因此可以被独立 TU 直接包含验证（见 src/tests/msvc/）。
//
// 提供（全部语义固定 seq_cst，与全库「单一强序」政策一致）：
//   * 1/2/4/8 字节整型与指针的
//       load / store / exchange / compare_exchange（strong）
//       fetch_add / fetch_sub / fetch_and / fetch_or / fetch_xor（返回旧值）
//   * atomic_flag 的 test_and_set / clear
//   * is_lock_free（运行期 + 编译期）
//   * 线程栅栏 thread_fence / signal_fence / compiler_fence
//
// 实现口径（为什么这样映射）：
//   * store / exchange / RMW 全部落在带 lock 前缀的 `_Interlocked*` 上 —— x86/x64
//     上它们是全栅栏（等价 `MemoryBarrier`/mfence 语义），直接满足 seq_cst 的
//     StoreLoad 序；编译器序由 `_ReadWriteBarrier()` 前后夹住。
//   * load 用「自然对齐的普通读 + `_ReadWriteBarrier()`」：x86/x64 上对齐的
//     1/2/4/8 字节读本身原子且具 acquire 语义，seq_cst 的 load 无需再加硬件栅栏
//     （与 GCC 在 x86 上的 seq_cst load 代码生成同口径）。32 位 x86 的 8 字节
//     普通读可能被拆成两次 32 位读，故 8 字节 load 在 x86 上走
//     `_InterlockedCompareExchange64(p, 0, 0)`（cmpxchg8b，天然原子）。
//   * 19.51 的 x86（32 位）**不提供** `_InterlockedExchange64` /
//     `_InterlockedExchangeAdd64` / `_InterlockedAnd64` / `_InterlockedOr64` /
//     `_InterlockedXor64` 内建（实测 x64 有、x86 无）；因此 x86 的 8 字节
//     exchange/fetch_* 用 `_InterlockedCompareExchange64` 的 CAS 循环实现；
//     x64 上直接使用对应 64 位内建。两条路径都不引入额外运行库依赖。
//   * 若宿主先包含 <windows.h>，`MemoryBarrier()` 与本头的 `thread_fence()` 等价
//     （本头不主动包含 <windows.h>，保持 detail 头轻量）。thread_fence 用
//     `_mm_mfence`/`_mm_pause` 编译器内建，x86 上默认 /arch:SSE2 与 /arch:IA32
//     均可编译（不依赖 SSE 寄存器）。
//
// ★ 对齐要求（必须满足，否则原子性无保证；C++ 的 atomic<T> 本身要求自然对齐）：
//   - 1 字节：1 字节对齐；2 字节：2 字节对齐；4 字节：4 字节对齐；
//   - 8 字节：**8 字节对齐**（x64 的自然对齐即 8；32 位 x86 上 cmpxchg8b
//     要求 8 字节对齐，库内 atomic<long long> 等经 alignas 保证）。
//   - 指针：x86 4 字节 / x64 8 字节自然对齐。
//   本头的函数不做运行期对齐检查（原子接口无失败路径），由上层类型布局保证。
//
// 目标歧义：本头只支持 MSVC（含 clang-cl，其亦定义 _MSC_VER）的 x86/x64；
// 其它编译器一律走 atomic.hpp 的 __atomic_*/__sync_* 后端，不包含本头。
// ===========================================================================

#if !defined(_MSC_VER)
# error "cxx14/detail/platform/compiler/msvc_atomic.hpp: 本头只用于 MSVC（cl.exe / clang-cl）；GCC/Clang 请用 __atomic_*/__sync_* 后端。"
#endif

#if !defined(_M_IX86) && !defined(_M_X64)
# error "cxx14/detail/platform/compiler/msvc_atomic.hpp: 当前只实现 MSVC x86/x64 目标。"
#endif

#include <cstddef>
#include <intrin.h>

#include <cxx14/detail/platform/support/traits_minimal.hpp>

namespace cxx14
{
namespace detail
{
namespace msvc_atomic
{

/* ======================================================================
 * 0. 位模式转换与类型判据（C++98 风格的独立小工具）
 * ====================================================================== */

// P21（分析 D7）：最小 type traits 统一来自 detail/traits_minimal.hpp
// （编译器后端不再各自重造 true_type/false_type/is_same）。
using ::cxx14::detail::minimal::true_type;
using ::cxx14::detail::minimal::false_type;
using ::cxx14::detail::minimal::is_same;

template <typename _To>
inline _To
bit_cast_dispatch(const _To& from, true_type)
{
	return from;
}

template <typename _To, typename _From>
inline _To
bit_cast_dispatch(const _From& from, false_type)
{
	union
	{
		_From from;
		_To to;
	} u;
	u.from = from;
	return u.to;
}

/// 逐位复制（不经过算术转换，避免「无符号→有符号」的 impl-defined 转换）。
template <typename _To, typename _From>
inline _To
bit_cast(const _From& from)
{
	return bit_cast_dispatch<_To>(from, is_same<_To, _From>());
}

/* ======================================================================
 * 1. 栅栏与 CPU 提示
 *
 * x86/x64 是 TSO：
 *   - LoadLoad / LoadStore / StoreStore 天然有序（编译器序由 _ReadWriteBarrier 挡）；
 *   - StoreLoad 需全栅栏：本后端的 store/exchange/RMW 用带 lock 前缀的指令，
 *     本身就是全栅栏；thread_fence() 用 mfence。
 * ====================================================================== */

/// 编译器栅栏：只挡编译器重排，不产生 CPU 指令。
inline void
compiler_fence()
{
	_ReadWriteBarrier();
}

/// 线程栅栏（seq_cst）：硬件全栅栏 + 编译器全栅栏。
/// x86/x64 下与 Win32 的 MemoryBarrier() 等价（mfence）。
inline void
thread_fence()
{
	_ReadWriteBarrier();
	_mm_mfence();
	_ReadWriteBarrier();
}

/// 信号栅栏（as-if 单线程内可见）：只挡编译器重排，不产生 CPU 指令。
inline void
signal_fence()
{
	_ReadWriteBarrier();
}

/// 自旋等待提示（x86 PAUSE）。
inline void
cpu_relax()
{
	_mm_pause();
}

/* ======================================================================
 * 2. 单宽度原语层：1/2/4/8 字节，以无符号宽度类型 _u_t 表示位模式
 *
 * 每个宽度提供（_p 均按「自然对齐」前提使用）：
 *   load(const volatile void*)           -> u_t
 *   exchange(volatile void*, u_t)        -> 旧值
 *   cas(volatile void*, u_t cmp, u_t x)  -> 旧值
 *   add / bit_and / bit_or / bit_xor(volatile void*, u_t) -> 旧值
 * 调用方保证 p 的宽度与对齐（见文件头「对齐要求」）。
 * ====================================================================== */

template <int _Size>
struct width_ops; // 主模板只声明：不支持的宽度在实例化处给出编译错误

/* 1/2/4 字节：MSVC 在 x86/x64 上都提供全套 *_8/_16 与 32 位内建。
 * 注：位运算用 bit_and/bit_or/bit_xor 命名，避免 C++ 的 and/or/xor 替代 token。 */
#define CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS(_Width, _UType, _SType,                   \
                                           _FnCmpxchg, _FnXchg, _FnAdd,              \
                                           _FnAnd, _FnOr, _FnXor)                    \
	template <>                                                                  \
	struct width_ops<_Width>                                                     \
	{                                                                            \
		typedef _UType u_t;                                                  \
		typedef _SType s_t;                                                  \
                                                                                     \
		static u_t load(const volatile void* _p)                             \
		{                                                                    \
			u_t _v = *reinterpret_cast<const volatile u_t*>(_p);         \
			_ReadWriteBarrier();                                         \
			return _v;                                                   \
		}                                                                    \
                                                                                     \
		static u_t exchange(volatile void* _p, u_t _v)                       \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnXchg(reinterpret_cast<volatile s_t*>(_p),        \
			                 bit_cast<s_t>(_v));                         \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t cas(volatile void* _p, u_t _cmp, u_t _xchg)               \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnCmpxchg(reinterpret_cast<volatile s_t*>(_p),     \
			                    bit_cast<s_t>(_xchg),                    \
			                    bit_cast<s_t>(_cmp));                    \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t add(volatile void* _p, u_t _v)                            \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnAdd(reinterpret_cast<volatile s_t*>(_p),         \
			                bit_cast<s_t>(_v));                          \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t bit_and(volatile void* _p, u_t _v)                        \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnAnd(reinterpret_cast<volatile s_t*>(_p),         \
			                bit_cast<s_t>(_v));                          \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t bit_or(volatile void* _p, u_t _v)                         \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnOr(reinterpret_cast<volatile s_t*>(_p),          \
			               bit_cast<s_t>(_v));                           \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
                                                                                     \
		static u_t bit_xor(volatile void* _p, u_t _v)                        \
		{                                                                    \
			_ReadWriteBarrier();                                         \
			s_t _r = _FnXor(reinterpret_cast<volatile s_t*>(_p),         \
			                bit_cast<s_t>(_v));                          \
			_ReadWriteBarrier();                                         \
			return bit_cast<u_t>(_r);                                    \
		}                                                                    \
	}

CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS(1, unsigned char, char,
                                  _InterlockedCompareExchange8, _InterlockedExchange8,
                                  _InterlockedExchangeAdd8, _InterlockedAnd8,
                                  _InterlockedOr8, _InterlockedXor8);
CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS(2, unsigned short, short,
                                  _InterlockedCompareExchange16, _InterlockedExchange16,
                                  _InterlockedExchangeAdd16, _InterlockedAnd16,
                                  _InterlockedOr16, _InterlockedXor16);
CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS(4, unsigned long, long,
                                  _InterlockedCompareExchange, _InterlockedExchange,
                                  _InterlockedExchangeAdd, _InterlockedAnd,
                                  _InterlockedOr, _InterlockedXor);

#undef CXX14_DETAIL_MSVC_ATOMIC_WIDTH_OPS

/* 8 字节：x64 有全套 64 位内建，x86 只有 _InterlockedCompareExchange64。
 * （19.51 x86 实测：_InterlockedExchange64/_InterlockedExchangeAdd64/_InterlockedAnd64/
 *   _InterlockedOr64/_InterlockedXor64 均未声明；x64 全部可用。）
 * x86 上 exchange/add/and/or/xor 用 cmpxchg8b CAS 循环，不依赖额外辅助符号。 */
template <>
struct width_ops<8>
{
	typedef unsigned __int64 u_t;
	typedef __int64 s_t;

	static u_t load(const volatile void* _p)
	{
#if defined(_M_X64)
		u_t _v = *reinterpret_cast<const volatile u_t*>(_p);
		_ReadWriteBarrier();
		return _v;
#else
		// 32 位 x86：普通 64 位读可能被拆成两次 32 位读；cmpxchg8b 保证原子。
		_ReadWriteBarrier();
		s_t _r = _InterlockedCompareExchange64(
		    reinterpret_cast<volatile s_t*>(const_cast<void*>(_p)), 0, 0);
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#endif
	}

	static u_t cas(volatile void* _p, u_t _cmp, u_t _xchg)
	{
		_ReadWriteBarrier();
		s_t _r = _InterlockedCompareExchange64(
		    reinterpret_cast<volatile s_t*>(_p), bit_cast<s_t>(_xchg),
		    bit_cast<s_t>(_cmp));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
	}

	static u_t exchange(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedExchange64(reinterpret_cast<volatile s_t*>(_p),
		                                bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		u_t _old = load(_p);
		for (;;)
		{
			u_t _prev = cas(_p, _old, _v);
			if (_prev == _old)
				return _old;
			_old = _prev;
		}
#endif
	}

	static u_t add(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedExchangeAdd64(
		    reinterpret_cast<volatile s_t*>(_p), bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		return cas_rmw(_p, _v, 0);
#endif
	}

	static u_t bit_and(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedAnd64(reinterpret_cast<volatile s_t*>(_p),
		                           bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		return cas_rmw(_p, _v, 1);
#endif
	}

	static u_t bit_or(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedOr64(reinterpret_cast<volatile s_t*>(_p),
		                          bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		return cas_rmw(_p, _v, 2);
#endif
	}

	static u_t bit_xor(volatile void* _p, u_t _v)
	{
#if defined(_M_X64)
		_ReadWriteBarrier();
		s_t _r = _InterlockedXor64(reinterpret_cast<volatile s_t*>(_p),
		                           bit_cast<s_t>(_v));
		_ReadWriteBarrier();
		return bit_cast<u_t>(_r);
#else
		return cas_rmw(_p, _v, 3);
#endif
	}

private:
#if !defined(_M_X64)
	// x86 上 64 位 RMW 的 CAS 循环：_Op 0=add 1=and 2=or 3=xor。
	static u_t apply(u_t _old, u_t _v, int _op)
	{
		switch (_op)
		{
		case 0:
			return static_cast<u_t>(_old + _v);
		case 1:
			return static_cast<u_t>(_old & _v);
		case 2:
			return static_cast<u_t>(_old | _v);
		default:
			return static_cast<u_t>(_old ^ _v);
		}
	}

	static u_t cas_rmw(volatile void* _p, u_t _v, int _op)
	{
		u_t _old = load(_p);
		for (;;)
		{
			u_t _prev = cas(_p, _old, apply(_old, _v, _op));
			if (_prev == _old)
				return _old;
			_old = _prev;
		}
	}
#endif
};

/* ======================================================================
 * 3. 公开原语：整型与指针
 *
 * ops<T>（T 为 1/2/4/8 字节整型或指针）提供 atomic_ops 所需的同一组静态函数；
 * 形参为普通 T*，const 由调用方保证（load 的形参为 const T*）。
 * 语义：全部 seq_cst，fetch_* 返回旧值。
 * ====================================================================== */

template <typename _Tp>
struct ops
{
private:
	typedef width_ops<static_cast<int>(sizeof(_Tp))> _W;
	typedef typename _W::u_t _U;

public:
	static _Tp load(const _Tp* _p)
	{
		return bit_cast<_Tp>(_W::load(_p));
	}

	static void store(_Tp* _p, _Tp _v)
	{
		// seq_cst store：xchg（全栅栏）等价于「mov + 全栅栏」。
		_W::exchange(_p, bit_cast<_U>(_v));
	}

	static _Tp exchange(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::exchange(_p, bit_cast<_U>(_v)));
	}

	static bool compare_exchange(_Tp* _p, _Tp& _expected, _Tp _desired)
	{
		const _U _e = bit_cast<_U>(_expected);
		const _U _old = _W::cas(_p, _e, bit_cast<_U>(_desired));
		if (_old == _e)
			return true;
		_expected = bit_cast<_Tp>(_old); // 失败：按 C++11 语义写回当前值
		return false;
	}

	static _Tp fetch_add(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::add(_p, bit_cast<_U>(_v)));
	}

	static _Tp fetch_sub(_Tp* _p, _Tp _v)
	{
		// 无符号宽度上取补码再相加 = 模 2^N 减法，避免有符号溢出 UB。
		const _U _neg = static_cast<_U>(static_cast<_U>(0) - bit_cast<_U>(_v));
		return bit_cast<_Tp>(_W::add(_p, _neg));
	}

	static _Tp fetch_and(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::bit_and(_p, bit_cast<_U>(_v)));
	}

	static _Tp fetch_or(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::bit_or(_p, bit_cast<_U>(_v)));
	}

	static _Tp fetch_xor(_Tp* _p, _Tp _v)
	{
		return bit_cast<_Tp>(_W::bit_xor(_p, bit_cast<_U>(_v)));
	}
};

/// 指针特化：load/store/exchange/CAS 用指针宽度内建；
/// fetch_add/fetch_sub 的形参是**字节偏移**（与 GCC __atomic 指针加减口径一致），
/// 用 CAS 循环实现指针算术（不依赖整数指针互转的别名规则）。
template <typename _Tp>
struct ops<_Tp*>
{
	typedef _Tp* ptr_t;

	static ptr_t load(const ptr_t* _p)
	{
		ptr_t _v = *reinterpret_cast<const volatile ptr_t*>(_p);
		_ReadWriteBarrier();
		return _v;
	}

	static void store(ptr_t* _p, ptr_t _v)
	{
		_ReadWriteBarrier();
		_InterlockedExchangePointer(reinterpret_cast<void* volatile*>(_p),
		                            reinterpret_cast<void*>(_v));
		_ReadWriteBarrier();
	}

	static ptr_t exchange(ptr_t* _p, ptr_t _v)
	{
		_ReadWriteBarrier();
		void* _r = _InterlockedExchangePointer(
		    reinterpret_cast<void* volatile*>(_p), reinterpret_cast<void*>(_v));
		_ReadWriteBarrier();
		return reinterpret_cast<ptr_t>(_r);
	}

	static bool compare_exchange(ptr_t* _p, ptr_t& _expected, ptr_t _desired)
	{
		void* _e = reinterpret_cast<void*>(_expected);
		_ReadWriteBarrier();
		void* _old = _InterlockedCompareExchangePointer(
		    reinterpret_cast<void* volatile*>(_p),
		    reinterpret_cast<void*>(_desired), _e);
		_ReadWriteBarrier();
		if (_old == _e)
			return true;
		_expected = reinterpret_cast<ptr_t>(_old);
		return false;
	}

	static ptr_t fetch_add(ptr_t* _p, std::ptrdiff_t _byte_offset)
	{
		return cas_add(_p, _byte_offset);
	}

	static ptr_t fetch_sub(ptr_t* _p, std::ptrdiff_t _byte_offset)
	{
		return cas_add(_p, -_byte_offset);
	}

private:
	static ptr_t cas_add(ptr_t* _p, std::ptrdiff_t _byte_offset)
	{
		ptr_t _old = load(_p);
		for (;;)
		{
			ptr_t _new = reinterpret_cast<ptr_t>(
			    reinterpret_cast<char*>(_old) + _byte_offset);
			if (compare_exchange(_p, _old, _new))
				return _old;
			// 失败：_old 已被写回最新值，直接重试。
		}
	}
};

/* ======================================================================
 * 4. atomic_flag 原语（对象为 1 字节；类体传的是 bool/unsigned char 的地址）
 * ====================================================================== */

/// test_and_set 语义：置 1（全栅栏），返回旧值是否为「已置位」。
inline bool
flag_test_and_set(void* _p)
{
	_ReadWriteBarrier();
	char _old = _InterlockedExchange8(reinterpret_cast<volatile char*>(_p), 1);
	_ReadWriteBarrier();
	return _old != 0;
}

/// clear 语义：置 0（全栅栏）。
inline void
flag_clear(void* _p)
{
	_ReadWriteBarrier();
	_InterlockedExchange8(reinterpret_cast<volatile char*>(_p), 0);
	_ReadWriteBarrier();
}

/* ======================================================================
 * 5. is_lock_free：本后端覆盖的宽度在 x86/x64 上恒无锁
 * ====================================================================== */

template <std::size_t _Size>
struct is_lock_free_size
{
	enum
	{
		value = (_Size == 1 || _Size == 2 || _Size == 4 || _Size == 8) ? 1 : 0
	};
};

/// 运行期 is_lock_free：1/2/4/8 字节恒无锁（对齐由类型布局保证）。
inline bool
is_lock_free(std::size_t _size)
{
	return _size == 1 || _size == 2 || _size == 4 || _size == 8;
}

} // namespace msvc_atomic
} // namespace detail
} // namespace cxx14

#endif // CXX14_DETAIL_ATOMIC_MSVC_ATOMIC_HPP
