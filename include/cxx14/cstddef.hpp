#ifndef CXX14_CSTDDEF_HPP
#define CXX14_CSTDDEF_HPP 1

#include <cstddef>

#include <cxx14/detail/platform/compiler/stddef.hpp>

namespace cxx14
{

using ::std::ptrdiff_t;
using ::std::size_t;

using detail::max_align_t;

}

#endif
