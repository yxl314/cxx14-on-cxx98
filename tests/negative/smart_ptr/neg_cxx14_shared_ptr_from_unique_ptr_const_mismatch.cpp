#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
  cxx14::unique_ptr<const int> __u(new int(2));
  cxx14::shared_ptr<int> __sp(cxx14::move(__u));
  return __sp.use_count();
}
