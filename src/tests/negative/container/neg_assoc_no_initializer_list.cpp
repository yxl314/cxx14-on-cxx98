// initializer_list 构造不提供（C 类：C++98 无 initializer_list 语法/类型）。
// NEG-EXPECT: initializer_list
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::map<int, int> m(cxx14::initializer_list<cxx14::map<int, int>::value_type>()); // NEG-LINE
  return 0;
}
