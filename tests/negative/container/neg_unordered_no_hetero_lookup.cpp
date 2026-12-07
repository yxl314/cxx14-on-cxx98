// 无序容器异构查找是 C++20，不提供（B 类边界：仅有序容器支持 is_transparent）。
// NEG-EXPECT: no matching function|no viable conversion|no matching member function
#include <cxx14/container/container.hpp>

struct strict_key
{
};

int main()
{
  cxx14::unordered_map<strict_key, int, cxx14::hash<strict_key> > m;
  const char *probe = "x";
  return m.find(probe) == m.end() ? 0 : 1; // NEG-LINE
}
