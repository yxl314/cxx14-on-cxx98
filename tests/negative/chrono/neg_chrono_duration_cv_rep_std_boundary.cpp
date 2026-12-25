#include <cxx14/chrono/chrono.hpp>
#include <cxx14/type_traits/type_traits.hpp>

static_assert(!cxx14::is_default_constructible<cxx14::chrono::duration<const int> >::value, "B #61: duration<const int> must stay default-constructible in this library; std-strict tightening trips this tripwire");

int main() { return 0; }
