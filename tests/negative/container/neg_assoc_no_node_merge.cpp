// C++17 node handle（extract/merge）不提供（D 类：C++14 无）。
// NEG-EXPECT: merge|extract
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::set<int> a, b;
  a.merge(b); // NEG-LINE
  return 0;
}
