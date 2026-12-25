#include <cxx14/error/error.hpp>

class neg_override_looser_noexcept : public cxx14::error_category
{
 public:
  const char *name() const override
  { return "neg"; }
  ::std::string message(int) const override { return "neg"; }
};
