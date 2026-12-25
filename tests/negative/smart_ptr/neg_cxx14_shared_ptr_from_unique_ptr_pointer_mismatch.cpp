#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
  cxx14::unique_ptr<double> __u(new double(1.5));
  cxx14::shared_ptr<int> __sp(cxx14::move(__u));
  return __sp.use_count();
}
