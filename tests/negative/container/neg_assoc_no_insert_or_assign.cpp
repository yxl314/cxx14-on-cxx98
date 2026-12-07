// C++17 insert_or_assign 不提供（D 类：C++14 无）。
// NEG-EXPECT: insert_or_assign
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m;
  m.insert_or_assign(1, 10); // NEG-LINE
  return 0;
}
