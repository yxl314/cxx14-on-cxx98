#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cstdio>
int main()
{
  cxx14::shared_ptr<int> p = cxx14::make_shared<int>(3);
  cxx14::weak_ptr<int> w(p);
  cxx14::unique_ptr<int[]> a(cxx14::make_unique<int[]>(2));
  a[0] = 1;
  cxx14::shared_ptr<int> q = w.lock();
  return (p && q && *q == 3 && a[0] == 1) ? 0 : 1;
}
