// D 类：C++17 std::launder 不提供（C++98 无该语义需求，库公开面不提供）。
// NEG-EXPECT: is not a member|has not been declared|no member named|no matching
#include <cxx14/memory/memory.hpp>

void case_launder()
{
  int x = 1;
  (void)cxx14::launder(&x); // NEG-LINE
}
