#include <cxx14/container/container.hpp>

class PrivCopy
{
public:
  PrivCopy() { }
private:
  PrivCopy(const PrivCopy &);
  PrivCopy &operator=(const PrivCopy &);
};

int main()
{
  cxx14::array<PrivCopy, 2> a;
  cxx14::array<PrivCopy, 2> b(a);
  (void)b;
  return 0;
}
