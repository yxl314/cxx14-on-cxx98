#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

static_assert(cxx14::is_trivial<cxx14::chrono::seconds>::value, "B #11: duration default ctor must stay user-provided (non-trivial); trivializing it trips this tripwire");

int main() { return 0; }
