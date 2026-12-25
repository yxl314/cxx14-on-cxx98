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
  cxx14::vector<PrivCopy> a;
  cxx14::vector<PrivCopy> b(a);
  (void)b;
  return 0;
}
