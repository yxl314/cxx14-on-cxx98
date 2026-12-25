#ifndef CXX14_DETAIL_PLATFORM_PLATFORM_HPP
#define CXX14_DETAIL_PLATFORM_PLATFORM_HPP 1

#include <cxx14/detail/platform/detect.hpp>
#include <cxx14/detail/platform/select/platform_id.hpp>
#include <cxx14/detail/platform/select/traits.hpp>
#include <cxx14/detail/platform/select/backend.hpp>
#include <cxx14/detail/platform/select/exception_ops.hpp>

#include <cxx14/detail/platform/compiler/compiler.hpp>
#include <cxx14/detail/platform/compiler/type_traits_probe.hpp>
#include <cxx14/detail/platform/compiler/stdint.hpp>
#include <cxx14/detail/platform/compiler/types.hpp>
#include <cxx14/detail/platform/compiler/constexpr_spec.hpp>
#include <cxx14/detail/platform/compiler/override_spec.hpp>
#include <cxx14/detail/platform/compiler/atomic_backend.hpp>
#include <cxx14/detail/platform/compiler/atomic_raw.hpp>

#include <cxx14/detail/platform/support/traits_minimal.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

typedef platform_traits<CXX14_PLATFORM_ID> current_platform_traits;
typedef platform_backend<CXX14_PLATFORM_ID> current_platform_backend;
typedef platform_os_tag<CXX14_PLATFORM_ID>::type current_os_tag;

}
}
}

#include <cxx14/detail/platform/os/backend.hpp>

#endif
