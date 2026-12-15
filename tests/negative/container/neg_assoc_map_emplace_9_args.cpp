// 负向用例：container-emplace 是 B 类（emplace/emplace_hint 0~8 元定长上限，1.0.5 B 边界）。
// map::emplace(a1..a8) 是上限；第 9 个实参起无匹配重载 —— 证明有序关联容器
// emplace 族的定长上限真实存在（无序/多值容器同族同一口径）。
#include <cxx14/container/container.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
  cxx14::map<int, Nine> values;
  values.emplace(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 0~8 元定长上限
  return 0;
}

// NEG-EXPECT: no matching (function|member function)|no match for .call|no matching function for call|too many arguments
