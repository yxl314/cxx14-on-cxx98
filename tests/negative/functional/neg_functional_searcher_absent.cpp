#include <cxx14/functional/functional.hpp>

int main()
{
  cxx14::default_searcher<const char *> __s("ab");
  (void)__s;
  return 0;
}
