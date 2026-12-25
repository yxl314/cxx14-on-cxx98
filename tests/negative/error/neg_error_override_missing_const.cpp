#include <cxx14/error/error.hpp>

class neg_override_missing_const : public cxx14::error_category
{
 public:
  const char *name() noexcept override
  { return "neg"; }
  ::std::string message(int) const override { return "neg"; }
};
