#include <cxx14/type_traits/type_traits.hpp>

typedef cxx14::aligned_storage<0, 8>::type tt_neg_zero_length;
int main() { return 0; }
