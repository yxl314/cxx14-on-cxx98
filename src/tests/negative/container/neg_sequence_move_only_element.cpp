// 负向用例：A/B 类约束 —— 不可拷贝元素不能经拷贝入口进容器。
// C++98 口径的移动是显式 tag 路径；直接传左值需要可拷贝，move-only 类型
// 必须走 cxx14::move(x) 的 tag 重载。这里故意传左值，期望被拒绝。
#include <cxx14/container/container.hpp>

class MoveOnly
{
public:
  explicit MoveOnly(int) { }
private:
  MoveOnly(const MoveOnly&);              // 禁止拷贝
  MoveOnly& operator=(const MoveOnly&);   // 禁止拷贝赋值
};

int main()
{
  cxx14::vector<MoveOnly> v;
  MoveOnly x(1);
  v.push_back(x); // NEG-LINE: 拷贝入口对 move-only 类型必须被拒绝
  return 0;
}

// NEG-EXPECT: is private|within this context|cannot access|no matching function|calling a private constructor
