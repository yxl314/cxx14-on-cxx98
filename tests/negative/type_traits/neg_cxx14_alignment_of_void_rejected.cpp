#include <cxx14/type_traits/type_traits.hpp>

int tt_neg_void_alignment = cxx14::alignment_of<void>::value;
int main() { return 0; }
