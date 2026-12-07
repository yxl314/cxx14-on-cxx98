// C++17 try_emplace 不提供（D 类：C++14 无）。
// NEG-EXPECT: try_emplace
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m;
  m.try_emplace(1, 10); // NEG-LINE
  return 0;
}
