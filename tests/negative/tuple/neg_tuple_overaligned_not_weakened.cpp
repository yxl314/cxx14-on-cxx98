#include <cxx14/tuple/tuple.hpp>

struct alignas(32) Over32
{
  int value;
};

static_assert(!(alignof(cxx14::tuple<Over32, int>) >= 32),
              "over-aligned 元素对齐不得被 tuple 弱化");
