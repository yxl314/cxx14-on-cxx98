#include <cxx14/type_traits/type_traits.hpp>

struct tt_neg_override_sig_base
{
  virtual ~tt_neg_override_sig_base() {}
  virtual int value() const { return 1; }
};

struct tt_neg_override_sig_derived : tt_neg_override_sig_base
{
  int value() override { return 2; }
};
