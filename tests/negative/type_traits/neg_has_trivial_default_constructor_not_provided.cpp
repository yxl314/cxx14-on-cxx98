#include <cxx14/type_traits/type_traits.hpp>

int tt_neg_use = cxx14::has_trivial_default_constructor<int>::value;
