#ifndef CXX14_VERSION_HPP
#define CXX14_VERSION_HPP 1

#define CXX14_VERSION_MAJOR 1
#define CXX14_VERSION_MINOR 1
#define CXX14_VERSION_PATCH 12

#define CXX14_VERSION_ENCODE(major, minor, patch) \
  (((major) * 10000) + ((minor) * 100) + (patch))

#define CXX14_VERSION \
  CXX14_VERSION_ENCODE(CXX14_VERSION_MAJOR, CXX14_VERSION_MINOR, \
                       CXX14_VERSION_PATCH)

#define CXX14_VERSION_STRING "1.1.12"

#define CXX14_VERSION_ATLEAST(major, minor, patch) \
  (CXX14_VERSION >= CXX14_VERSION_ENCODE(major, minor, patch))

namespace cxx14
{

const char *smart_ptr_module_version();

}

#endif
