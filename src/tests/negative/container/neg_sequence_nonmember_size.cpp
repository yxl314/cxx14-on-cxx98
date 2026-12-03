// 负向用例：C 类「非成员 size/empty/data 不提供」（C++17 设施，超出 C++14 目标）。
// 证明 cxx14 公开面没有 cxx14::size 这个非成员函数。
#include <cxx14/container/container.hpp>

int main()
{
  cxx14::vector<int> v(3, 1);
  (void)cxx14::size(v); // NEG-LINE: C++17 非成员 size 不在提供范围
  return 0;
}

// NEG-EXPECT: is not a member|no matching function|no member named|has not been declared
