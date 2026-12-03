// D 类：C++17 std::uninitialized_default_construct 不提供。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
#include <cxx14/memory/memory.hpp>

void case_uninitialized_default_construct()
{
  int storage[1];
  cxx14::uninitialized_default_construct(storage, storage + 1); // NEG-LINE
}
