#include <cxx14/smart_ptr/smart_ptr.hpp>

struct base
{
  virtual ~base() { }
};

struct derived : base
{
};

int main()
{
  cxx14::unique_ptr<derived[]> src(new derived[1]);
  cxx14::unique_ptr<base[]> dst(cxx14::move(src));
  (void)dst;
  return 0;
}
