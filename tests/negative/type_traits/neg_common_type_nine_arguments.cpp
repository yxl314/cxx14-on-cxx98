#include <cxx14/type_traits/type_traits.hpp>

typedef cxx14::common_type<int, long, char, short, unsigned int, float, double,
                          long double, bool>::type tt_neg_use;
