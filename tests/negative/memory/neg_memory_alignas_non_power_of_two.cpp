#include <cxx14/memory/memory.hpp>

struct alignas(3) BadAlignedType { cxx14::pointer_safety value; };

int main() { return 0; }
