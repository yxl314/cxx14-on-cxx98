#ifndef CXX14_DETAIL_MEMORY_ALIGN_HPP
#define CXX14_DETAIL_MEMORY_ALIGN_HPP 1

// cxx14/detail/memory/align.hpp —— std::align（C++11，GCC 6.4 <memory>）
//
// 来源：GCC 6.4 libstdc++ `<memory>` 的 `align`（转发到 `std::__align`，
// 定义在 bits/align.h；语义按 C++11 [ptr.align]）。
// C++98 改写：去掉 noexcept；libstdc++ 内部 __align 用 uintptr_t 化简，
// 本库直接用 size_t 算地址（C++98/POSIX 目标下 size_t 足以容纳指针）。
// 非 2 的幂 alignment 在 [ptr.align] 中是未定义行为；本实现返回 0
// （与 libstdc++ `__align` 的断言前行为一致，便于测试负向边界）。

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace memory
{

inline void*
align(::std::size_t __alignment, ::std::size_t __size,
      void*& __ptr, ::std::size_t& __space)
{
  if (__alignment == 0 || (__alignment & (__alignment - 1)) != 0)
    return 0;

  const ::std::size_t __uintptr =
    reinterpret_cast< ::std::size_t>(__ptr);
  ::std::size_t __aligned =
    (__uintptr + __alignment - 1) & ~(__alignment - 1);
  if (__aligned < __uintptr)          // 地址回绕（理论上不会发生）
    return 0;

  const ::std::size_t __diff = __aligned - __uintptr;
  if (__space < __diff || __space - __diff < __size)
    return 0;

  __ptr = reinterpret_cast<void*>(__aligned);
  __space -= __diff;
  return __ptr;
}

} // namespace memory
} // namespace detail

using detail::memory::align;

} // namespace cxx14

#endif // CXX14_DETAIL_MEMORY_ALIGN_HPP
