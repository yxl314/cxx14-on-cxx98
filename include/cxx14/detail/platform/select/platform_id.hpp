#ifndef CXX14_DETAIL_PLATFORM_SELECT_PLATFORM_ID_HPP
#define CXX14_DETAIL_PLATFORM_SELECT_PLATFORM_ID_HPP 1

#include <cxx14/detail/platform/detect.hpp>

namespace cxx14
{
namespace detail
{
namespace platform
{

enum platform_id
{
  id_posix  = 0,
  id_win32  = 1,
  id_single = 2
};

enum compiler_id
{
  compiler_gnu   = 0,
  compiler_clang = 1,
  compiler_msvc  = 2,
  compiler_other = 3
};

enum arch_id
{
  arch_x86     = 0,
  arch_x86_64  = 1,
  arch_arm     = 2,
  arch_arm64   = 3,
  arch_generic = 4
};

enum abi_id
{
  abi_itanium = 0,
  abi_msvc    = 1,
  abi_unknown = 2
};

}
}
}

#endif
