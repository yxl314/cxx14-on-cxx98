#include <cxx14/error/error.hpp>

static_assert(alignof(cxx14::error_code) < alignof(void *),
              "error_code natural alignment must be at least pointer alignment");
