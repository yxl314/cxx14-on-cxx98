#include <cxx14/memory/memory.hpp>

struct alignas(512) OverAligned512 { char c; };

int main()
{
  cxx14::shared_ptr<OverAligned512> sp =
      cxx14::allocate_shared<OverAligned512>(cxx14::allocator<OverAligned512>());
  (void)sp;
  return 0;
}
