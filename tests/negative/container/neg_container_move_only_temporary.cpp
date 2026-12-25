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
  cxx14::vector<PrivCopy> v;
  v.push_back(PrivCopy());
  (void)v;
  return 0;
}
