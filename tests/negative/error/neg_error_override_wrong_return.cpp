#include <cxx14/error/error.hpp>

class neg_override_wrong_return : public cxx14::error_category
{
 public:
  const char *name() const noexcept override { return "neg"; }
  int message(int) const override
  { return 0; }
};
