#include <cxx14/type_traits/type_traits.hpp>

struct tt_neg_override_nonvirtual_base
{
  virtual ~tt_neg_override_nonvirtual_base() {}
  int value() const { return 1; }
};

struct tt_neg_override_nonvirtual_derived : tt_neg_override_nonvirtual_base
{
  int value() const override { return 2; }
};
