#ifndef CXX14_DETAIL_MEMORY_ALIGN_HPP
#define CXX14_DETAIL_MEMORY_ALIGN_HPP 1


#include <cxx14/detail/platform/compiler/noexcept_spec.hpp>

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace memory
{

inline void*
align(::std::size_t __alignment, ::std::size_t __size,
      void*& __ptr, ::std::size_t& __space) CXX14_DETAIL_NOEXCEPT
{
  if (__alignment == 0 || (__alignment & (__alignment - 1)) != 0)
    return 0;

  const ::std::size_t __uintptr =
    reinterpret_cast< ::std::size_t>(__ptr);
  ::std::size_t __aligned =
    (__uintptr + __alignment - 1) & ~(__alignment - 1);
  if (__aligned < __uintptr)
    return 0;

  const ::std::size_t __diff = __aligned - __uintptr;
  if (__space < __diff || __space - __diff < __size)
    return 0;

  __ptr = reinterpret_cast<void*>(__aligned);
  __space -= __diff;
  return __ptr;
}

}
}

using detail::memory::align;

}

#endif
