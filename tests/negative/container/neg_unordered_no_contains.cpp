// C++20 contains 不提供（C++14 无）。
// NEG-EXPECT: contains
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::unordered_set<int> s;
  return s.contains(1) ? 1 : 0; // NEG-LINE
}
