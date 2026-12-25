#include "unit/cxx14/umbrella_linkage_test_shared.hpp"

#include <cxx14/version.hpp>
#include <cxx14/error/error.hpp>
#include <cxx14/functional/functional.hpp>

namespace cxx14_test_umbrella_linkage
{

version_fn_type error_tu_version_function()
{
  return &::cxx14::smart_ptr_module_version;
}

const void *error_tu_placeholder_1_addr()
{
  return static_cast<const void *>(&::cxx14::placeholders::_1);
}

const void *error_tu_placeholder_29_addr()
{
  return static_cast<const void *>(&::cxx14::placeholders::_29);
}

::cxx14::exception_ptr error_tu_make_exception_ptr(int __code)
{
  return ::cxx14::make_exception_ptr(__code);
}

::cxx14::exception_ptr error_tu_current_capture(int __code)
{
  try
    {
      throw __code;
    }
  catch (...)
    {
      return ::cxx14::current_exception();
    }
}

int error_tu_rethrow_code(const ::cxx14::exception_ptr &__ptr)
{
  try
    {
      ::cxx14::rethrow_exception(__ptr);
    }
  catch (int __code)
    {
      return __code;
    }
  catch (...)
    {
      return -1;
    }
}

}
