#include <cxx14/smart_ptr/smart_ptr.hpp>

static_assert(noexcept(cxx14::shared_ptr<int>(cxx14::weak_ptr<int>())),
              "shared_ptr(const weak_ptr&) may throw bad_weak_ptr; this guard must fail");

int main()
{
  return 0;
}
