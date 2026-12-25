#ifndef CXX14_TEST_UNIT_CXX14_SUPPORT_UMBRELLA_LINKAGE_HPP
#define CXX14_TEST_UNIT_CXX14_SUPPORT_UMBRELLA_LINKAGE_HPP 1

#include <cxx14/error/error.hpp>

namespace cxx14_test_umbrella_linkage
{

typedef const char *(*version_fn_type)(void);

version_fn_type platform_only_version_function();
const char *platform_only_version_string();
int platform_only_reverse_first();

version_fn_type error_tu_version_function();
const void *error_tu_placeholder_1_addr();
const void *error_tu_placeholder_29_addr();
::cxx14::exception_ptr error_tu_make_exception_ptr(int __code);
::cxx14::exception_ptr error_tu_current_capture(int __code);
int error_tu_rethrow_code(const ::cxx14::exception_ptr &__ptr);

}

#endif
