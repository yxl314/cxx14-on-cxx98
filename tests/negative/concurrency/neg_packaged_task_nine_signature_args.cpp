// B 类边界（docs/test-contract/concurrency.md #18）：packaged_task<R(Args...)> 只对
// 0~8 元签名提供特化（变参模板的 C++98 定长展开）；9 元签名的特化必须不存在
// （主模板只有前向声明 → 不完整类型），不得静默接受。
#include <cxx14/concurrency/concurrency.hpp>

// NEG-EXPECT: incomplete type|invalid use of incomplete|aggregate
int main()
{
  cxx14::packaged_task<int(int, int, int, int, int, int, int, int, int)> t; // NEG-LINE
  return t.valid() ? 1 : 0;
}
