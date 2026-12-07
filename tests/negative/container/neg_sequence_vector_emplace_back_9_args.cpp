// 负向用例：emplace 族是 B 类（最多 8 个实参，见兼容说明 §3/§4）。
// 第 9 个实参应无匹配重载 —— 证明上限真实存在而不是无限变参。
#include <cxx14/container/container.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

int main()
{
  cxx14::vector<Nine> v;
  v.emplace_back(1, 2, 3, 4, 5, 6, 7, 8, 9); // NEG-LINE: 超出 0~8 元定长上限
  return 0;
}

// NEG-EXPECT: no matching (function|member function)|no match for .call|no matching function for call
