#include <cxx14/tuple/tuple.hpp>

struct Empty
{
};

static_assert(!(sizeof(cxx14::tuple<Empty, int>) <= sizeof(int)),
              "非 final 空元素 EBO 不得回退");
