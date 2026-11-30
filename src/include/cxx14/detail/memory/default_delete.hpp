#ifndef _CXX14_DETAIL_MEMORY_DEFAULT_DELETE_HPP
#define _CXX14_DETAIL_MEMORY_DEFAULT_DELETE_HPP 1

// ===========================================================================
// cxx14/detail/memory/default_delete.hpp —— default_delete / make_unique 公开化
//
// 来源：GCC 6.4 libstdc++ `bits/unique_ptr.h` 的 `default_delete`（C++14 分支）
// 与 `<memory>` 的 `make_unique`。本库 smart_ptr/unique_ptr.hpp 已提供同名
// 实现（task-19）；为避免重复定义：
//   - 若已包含 unique_ptr.hpp（_CXX14_UNIQUE_PTR_H 已定义），本头只把
//     `cxx14::default_delete` / `cxx14::make_unique` 转发进 cxx14::memory；
//   - 否则本头提供一份与 unique_ptr.hpp 语义一致的独立定义，供单独的
//     <cxx14/memory/memory.hpp> 使用；两者不要在同一 TU 混用（文档说明，
//     推荐包含顺序：smart_ptr 先、memory 后，走转发路径）。
//
// `make_unique` 在本库是 C++98 载体（返回 cxx14::rvalue<unique_ptr<...>>），
// 因此单独 memory 头只在 smart_ptr 已包含时公开它（避免重复实现 unique_ptr）。
// ===========================================================================

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>

#if defined(_CXX14_UNIQUE_PTR_H)
// ---------------------------------------------------------------------------
// 已包含 smart_ptr/unique_ptr.hpp：只做 using 转发（GCC 原文在 unique_ptr.h）
// ---------------------------------------------------------------------------
namespace cxx14
{
namespace detail
{
namespace memory
{
using ::cxx14::default_delete;
using ::cxx14::make_unique;
} // namespace memory
} // namespace detail

namespace memory
{
using detail::memory::default_delete;
using detail::memory::make_unique;
} // namespace memory
} // namespace cxx14

#else
// ---------------------------------------------------------------------------
// 独立路径：与 unique_ptr.hpp 的 default_delete 同源（GCC 6.4 unique_ptr.h）
// ---------------------------------------------------------------------------
namespace cxx14
{
namespace detail
{
namespace memory
{

/// Primary template of default_delete, used by unique_ptr
template<typename _Tp>
struct default_delete
{
  default_delete() { }

  /// Calls @c delete @p __ptr
  void
  operator()(_Tp* __ptr) const
  {
    CXX14_STATIC_ASSERT_DEPENDENT(!cxx14::is_void<_Tp>::value,
				  mem_del_no_void);
    CXX14_STATIC_ASSERT_DEPENDENT((sizeof(_Tp) > 0), mem_del_size);
    delete __ptr;
  }
};

/// Specialization for arrays, default_delete.
template<typename _Tp>
struct default_delete<_Tp[]>
{
  default_delete() { }

  template<typename _Up>
    void
    operator()(_Up* __ptr) const
    { delete[] __ptr; }
};

} // namespace memory
} // namespace detail

namespace memory
{
using detail::memory::default_delete;
} // namespace memory

#ifndef _CXX14_EXT_SHIM_HPP
using detail::memory::default_delete;
#endif
} // namespace cxx14

#endif // _CXX14_UNIQUE_PTR_H

#endif // _CXX14_DETAIL_MEMORY_DEFAULT_DELETE_HPP
