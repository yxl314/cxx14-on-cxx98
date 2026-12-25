#include <cxx14/functional/functional.hpp>

struct neg_functional_bad_call_looser_noexcept : cxx14::bad_function_call
{
  const char* what() const override { return "looser"; }
};

int main() { return 0; }
