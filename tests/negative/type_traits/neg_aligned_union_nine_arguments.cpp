#include <cxx14/type_traits/type_traits.hpp>

typedef cxx14::aligned_union<1, int, long, char, short, unsigned int, float,
                            double, long double, bool>::type tt_neg_use;
