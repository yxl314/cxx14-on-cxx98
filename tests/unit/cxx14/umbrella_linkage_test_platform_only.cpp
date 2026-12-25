#include <cxx14/version.hpp>
#include <cxx14/algorithm/algorithm.hpp>

namespace cxx14_test_umbrella_linkage
{

typedef const char *(*version_fn_type)(void);

version_fn_type platform_only_version_function()
{
  return &::cxx14::smart_ptr_module_version;
}

const char *platform_only_version_string()
{
  return CXX14_VERSION_STRING;
}

int platform_only_reverse_first()
{
  int __values[3] = { 1, 2, 3 };
  ::cxx14::reverse(__values, __values + 3);
  return __values[0] * 100 + __values[1] * 10 + __values[2];
}

}
