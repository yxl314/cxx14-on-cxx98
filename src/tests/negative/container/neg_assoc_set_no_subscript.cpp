// set 不提供 operator[]（C++14 语义：set 无此成员）。
// NEG-EXPECT: operator\[\]|does not provide a subscript operator
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::set<int> s;
  return s[0]; // NEG-LINE
}
