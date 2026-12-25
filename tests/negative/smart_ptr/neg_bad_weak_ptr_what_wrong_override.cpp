#include <cxx14/smart_ptr/smart_ptr.hpp>

struct BadWeakBadOverride final : cxx14::bad_weak_ptr
{
  char const* what() override { return "bad"; }
};

int main()
{
  BadWeakBadOverride object;
  return object.what() != 0 ? 0 : 1;
}
