#ifndef CXX14_MEMORY_ALLOCATOR_HPP
#define CXX14_MEMORY_ALLOCATOR_HPP 1

#include <cstddef>

#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/variadic/variadic.hpp>
#include <cxx14/container/container.hpp>
#include <cxx14/detail/memory/allocator_traits.hpp>
#include <cxx14/detail/memory/uses_allocator.hpp>

namespace cxx14
{

namespace memory
{
using ::cxx14::container::allocator;
using ::cxx14::container::new_allocator;
using ::cxx14::container::__alloc_rebind;
using ::cxx14::container::__alloc_traits;
using ::cxx14::container::__alloc_rebind_traits;
using detail::memory::allocator_traits;
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;
}

using ::cxx14::container::allocator;
using ::cxx14::container::new_allocator;
using ::cxx14::container::__alloc_rebind;
using ::cxx14::container::__alloc_traits;
using ::cxx14::container::__alloc_rebind_traits;
using detail::memory::allocator_traits;
using detail::memory::allocator_arg_t;
using detail::memory::allocator_arg;
using detail::memory::uses_allocator;

}

#endif
