#ifndef CXX14_TEST_INTEGRATION_XINTEGRATION_ERROR_FUTURE_TEST_SHARED_HPP
#define CXX14_TEST_INTEGRATION_XINTEGRATION_ERROR_FUTURE_TEST_SHARED_HPP 1

#include <cxx14/error/error.hpp>

namespace xintegration_error_future_support
{

struct cross_tu_error
{
  int code;

  explicit cross_tu_error(int __code) : code(__code) { }
};

cxx14::exception_ptr capture_cross_tu_exception(int code);

cxx14::exception_ptr make_cross_tu_exception_ptr(int code);

}

#endif
