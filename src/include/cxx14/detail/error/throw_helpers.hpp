#ifndef _CXX14_DETAIL_ERROR_THROW_HELPERS_HPP
#define _CXX14_DETAIL_ERROR_THROW_HELPERS_HPP 1

// ===========================================================================
// cxx14/detail/error/throw_helpers.hpp —— __throw_* 异常助手唯一实现（P22 / D4）
//
// GCC 6.4 的 bits/functexcept.h 提供一组 __throw_* 助手（libstdc++ 内部；
// 调用点不依赖 <stdexcept> 的类定义顺序，只在此处集中抛出）。本移植原先有
// 四组重复实现：
//   * container/vector.hpp 与 container/array.hpp（用 _CXX14_CONTAINER_THROW_HELPERS
//     宏互相规避重复定义）；
//   * bitset/bitset.hpp（含 __throw_out_of_range_fmt / __throw_overflow_error）；
//   * error/system_error.hpp（runtime/invalid_argument/out_of_range/logic_error）；
//   * detail/container/allocator.hpp（__throw_bad_alloc）。
// P22 起本头是唯一实现；上述位置只做 using 转发（异常类型/消息与 GCC 原文一致）：
//   std::length_error / std::out_of_range / std::logic_error / std::invalid_argument
//   / std::overflow_error / std::runtime_error / std::bad_alloc。
//
// system_error 的 __throw_system_error(int) 依赖 cxx14::system_error 类型，仍留在
// error/system_error.hpp（避免 error 模块内的循环依赖）。
//
// cxx14 适配（BUG-ERROR-007）：GCC 6.4 原文用 __try/__throw_exception_again 宏
// （bits/exception_defines.h）在 -fno-exceptions 下把 throw 退化为手动
// __builtin_abort()；本库同样的降级通过 CXX14_COMPILER_HAS_EXCEPTIONS 实现：
// 无异常时 __throw_* 助手直接 abort()（保持 CXX14_NORETURN 契约），使
// <cxx14/error/error.hpp> 在 -fno-exceptions 下可编译/可用（不抛路径）。
// ===========================================================================

#include <cstdarg>
#include <cstdio>
#include <new>
#include <stdexcept>

#include <cxx14/detail/platform/compiler/compiler.hpp>

/* 抛异常原语：异常开启 → throw；异常的关闭（-fno-exceptions）→ abort()。
 * 命名遵守 S3（CXX14_ 前缀），文件末尾 #undef（不泄漏）。 */
#if CXX14_COMPILER_HAS_EXCEPTIONS
# define CXX14_DETAIL_ERROR_THROW(__exception_object) throw __exception_object
#else
# define CXX14_DETAIL_ERROR_THROW(__exception_object) CXX14_BUILTIN_ABORT()
#endif

namespace cxx14
{
namespace detail
{
namespace error
{

CXX14_NORETURN inline void
__throw_length_error(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::length_error(__s)); }

CXX14_NORETURN inline void
__throw_out_of_range(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::out_of_range(__s)); }

CXX14_NORETURN inline void
__throw_logic_error(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::logic_error(__s)); }

CXX14_NORETURN inline void
__throw_invalid_argument(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::invalid_argument(__s)); }

CXX14_NORETURN inline void
__throw_overflow_error(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::overflow_error(__s)); }

CXX14_NORETURN inline void
__throw_runtime_error(const char *__s)
{ (void)__s; CXX14_DETAIL_ERROR_THROW(::std::runtime_error(__s)); }

CXX14_NORETURN inline void
__throw_bad_alloc()
{ CXX14_DETAIL_ERROR_THROW(::std::bad_alloc()); }

// GCC: std::__throw_out_of_range_fmt（C++11 起带格式串）；C++98 用 vsnprintf
// 组装消息后抛 out_of_range（语义一致，消息文本尽量保持 GCC 形制）。
CXX14_NORETURN inline void
__throw_out_of_range_fmt(const char *__fmt, ...)
{
	char __buf[256];
	va_list __ap;
	va_start(__ap, __fmt);
	::std::vsnprintf(__buf, sizeof(__buf), __fmt, __ap);
	va_end(__ap);
	CXX14_DETAIL_ERROR_THROW(::std::out_of_range(__buf));
}

} // namespace error
} // namespace detail
} // namespace cxx14

#undef CXX14_DETAIL_ERROR_THROW

#endif // _CXX14_DETAIL_ERROR_THROW_HELPERS_HPP
