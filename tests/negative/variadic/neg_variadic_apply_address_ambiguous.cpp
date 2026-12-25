#include <cxx14/variadic/variadic.hpp>

struct target_probe {
  target_probe(int) {}
};

typedef cxx14::typelist<int> one_arg_list;

void neg_variadic_apply_address_ambiguous()
{
  auto p = &cxx14::variadic::construct<target_probe, one_arg_list>::apply;
  (void)p;
}
