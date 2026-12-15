// B 类边界（docs/test-contract/smart_ptr.md S14）：make_shared 的变参工厂为 0~8 元
// 定长重载；9 个实参必须被拒绝。
#include <cxx14/smart_ptr/smart_ptr.hpp>

struct Nine
{
  Nine(int, int, int, int, int, int, int, int, int) { }
};

// NEG-EXPECT: no matching function|no viable|candidate
int main()
{
  cxx14::shared_ptr<Nine> p = cxx14::make_shared<Nine>(0, 1, 2, 3, 4, 5, 6, 7, 8); // NEG-LINE
  return p ? 0 : 1;
}
