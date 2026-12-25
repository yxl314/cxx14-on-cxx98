#include <cxx14/cxx14.hpp>

struct umbrella_neg_override_bad_function_call : cxx14::bad_function_call
{
  const char *what() override
  { return "neg"; }
};
