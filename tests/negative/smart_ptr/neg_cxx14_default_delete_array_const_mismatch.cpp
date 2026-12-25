#include <cxx14/smart_ptr/smart_ptr.hpp>

int main()
{
  cxx14::default_delete<const int[]> src;
  cxx14::default_delete<int[]> dst(src);
  (void)dst;
  return 0;
}
