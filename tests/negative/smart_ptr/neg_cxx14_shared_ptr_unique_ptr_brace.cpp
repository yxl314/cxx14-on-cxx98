#include <cxx14/smart_ptr/smart_ptr.hpp>

struct base { virtual ~base() { } };
struct derived : base { };

int main()
{
  cxx14::unique_ptr<derived> __u1(new derived());
  cxx14::unique_ptr<derived> __u2(new derived());
  cxx14::unique_ptr<int[]> __arr(new int[3]);
  cxx14::shared_ptr<base> __sp1(cxx14::move(__u1), {});
  cxx14::shared_ptr<base> __sp2 = cxx14::shared_ptr<base>(cxx14::move(__u2), {});
  cxx14::shared_ptr<int[]> __sp3(cxx14::move(__arr), {});
  return __sp1.use_count() + __sp2.use_count() + __sp3.use_count();
}
