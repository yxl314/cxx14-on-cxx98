#include <cxx14/type_traits/type_traits.hpp>

typedef cxx14::common_type<int, void *>::type tt_neg_use;
