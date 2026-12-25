#include <cxx14/cxx14.hpp>
struct MoveOnly {
	MoveOnly() {}
	MoveOnly(MoveOnly&&) {}
	MoveOnly& operator=(MoveOnly&&) { return *this; }
	MoveOnly(MoveOnly const&) = delete;
	MoveOnly& operator=(MoveOnly const&) = delete;
};
static_assert(!cxx14::is_copy_constructible<MoveOnly>::value, "copy must be false");
static_assert(cxx14::is_move_constructible<MoveOnly>::value, "EXPECTED move constructible, but cxx14 says false");
int main() {}
