#include <cxx14/variadic/variadic.hpp>

struct no_default_target {
  explicit no_default_target(int value) : value(value) {}
  int value;
};

void neg_variadic_thread_local_no_default_ctor()
{
  thread_local no_default_target *value =
      cxx14::variadic::construct<no_default_target, cxx14::null_type>::apply();
  (void)value;
}
