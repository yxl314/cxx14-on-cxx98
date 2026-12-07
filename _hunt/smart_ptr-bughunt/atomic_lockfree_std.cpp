#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <memory>
#include <cstdio>
int main()
{
  cxx14::shared_ptr<int> c = cxx14::make_shared<int>(1);
  std::shared_ptr<int> s = std::make_shared<int>(1);
  const bool c14 = cxx14::atomic_is_lock_free(&c);
  const bool s14 = std::atomic_is_lock_free(&s);
  std::printf("SUMMARY lockfree cxx14=%d std=%d same=%d\n", c14 ? 1 : 0, s14 ? 1 : 0, c14 == s14 ? 1 : 0);
  return c14 == s14 ? 0 : 1;
}
