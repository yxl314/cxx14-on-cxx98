#include <cxx14/smart_ptr/smart_ptr.hpp>

struct alignas(512) Over512
{
  int value;
};

int main()
{
  cxx14::allocator<Over512> a;
  cxx14::shared_ptr<Over512> p = cxx14::allocate_shared<Over512>(a, 1);
  return p ? 0 : 1;
}
