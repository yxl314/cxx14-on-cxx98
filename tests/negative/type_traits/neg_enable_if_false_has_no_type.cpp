#include <cxx14/type_traits/type_traits.hpp>

typedef cxx14::enable_if<false, int>::type tt_neg_use;
