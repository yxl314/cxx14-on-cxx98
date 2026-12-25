#include <cxx14/utility/utility.hpp>

struct over_aligned_probe {
  int value;
};
struct alignas(32) aligned_probe_32 {
  int value;
};

static_assert(alignof(cxx14::pair<int, int>) > alignof(aligned_probe_32),
              "pair<int,int> must not be over-aligned: natural element alignment only");
