#include <memory>
#include <cxx14/smart_ptr/smart_ptr.hpp>
int main()
{
  cxx14::unique_ptr<int> u(new int(1));
  cxx14::shared_ptr<int> p(cxx14::move(u));
  return p && *p == 1 ? 0 : 1;
}
