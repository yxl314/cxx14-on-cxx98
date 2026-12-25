#include <cxx14/smart_ptr/smart_ptr.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
  cxx14::shared_ptr<Nine> p = cxx14::make_shared<Nine>(0, 1, 2, 3, 4, 5, 6, 7, 8);
  return p ? 0 : 1;
}
