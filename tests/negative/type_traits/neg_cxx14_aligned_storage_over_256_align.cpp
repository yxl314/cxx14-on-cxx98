#include <cxx14/type_traits/type_traits.hpp>

struct alignas(512) OverAligned512
{
  long long value;
};

typedef cxx14::aligned_storage<sizeof(OverAligned512), alignof(OverAligned512)>::type tt_neg_over_256;
int main() { return 0; }
