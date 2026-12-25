#include <cxx14/smart_ptr/smart_ptr.hpp>

static_assert(!noexcept(cxx14::bad_weak_ptr().what()),
              "bad_weak_ptr::what() must be noexcept; this guard must fail");

int main()
{
  return 0;
}
