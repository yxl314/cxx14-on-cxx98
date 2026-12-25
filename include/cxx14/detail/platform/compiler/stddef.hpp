#ifndef CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP
#define CXX14_DETAIL_PLATFORM_COMPILER_STDDEF_HPP 1

#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/compiler/version.hpp>

namespace cxx14
{
namespace detail
{

#if CXX14_COMPILER_MSVC
struct max_align_t
#else
struct __attribute__((aligned)) max_align_t
#endif
{
	long double __cxx14_max_align_long_double;
	::cxx14::detail::platform::compiler::long_long __cxx14_max_align_long_long;
	void *__cxx14_max_align_void_pointer;
	void (*__cxx14_max_align_function_pointer)();
};

}
}

#endif
