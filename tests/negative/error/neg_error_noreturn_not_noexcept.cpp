#include <cxx14/error/error.hpp>

static_assert(noexcept(cxx14::rethrow_exception(cxx14::exception_ptr())),
              "rethrow_exception must remain [[noreturn]] without noexcept (GCC 6.4 bits/exception_ptr.h:67)");
