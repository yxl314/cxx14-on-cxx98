#ifndef CXX14_MEMORY_MEMORY_HPP
#define CXX14_MEMORY_MEMORY_HPP 1

#include <cstddef>
#include <new>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>
#include <cxx14/variadic/variadic.hpp>

#include <cxx14/container/container.hpp>
#include <cxx14/detail/memory/pointer_traits.hpp>
#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/detail/memory/align.hpp>
#include <cxx14/detail/memory/pointer_safety.hpp>

#include <cxx14/memory/allocator.hpp>

namespace cxx14
{

using detail::memory::pointer_traits;
using detail::memory::__ptr_rebind;
using detail::memory::align;
using detail::memory::default_delete;

#if defined(CXX14_UNIQUE_PTR_H)
using ::cxx14::make_unique;
#endif

using detail::memory::pointer_safety;
using detail::memory::get_pointer_safety;
using detail::memory::declare_reachable;
using detail::memory::undeclare_reachable;
using detail::memory::declare_no_pointers;
using detail::memory::undeclare_no_pointers;

}

#endif
