#include "integration/xintegration_error_future_test_shared.hpp"

namespace xintegration_error_future_support
{

cxx14::exception_ptr capture_cross_tu_exception(int code)
{
  try
    {
      throw cross_tu_error(code);
    }
  catch (...)
    {
      return cxx14::current_exception();
    }
}

cxx14::exception_ptr make_cross_tu_exception_ptr(int code)
{
  return cxx14::make_exception_ptr(cross_tu_error(code));
}

}
