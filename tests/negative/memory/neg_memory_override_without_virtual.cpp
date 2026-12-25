#include <cxx14/memory/memory.hpp>

struct MemoryNegNoVirtual
{
  void f() {}
  void g() override;
};

int main()
{
  return 0;
}
