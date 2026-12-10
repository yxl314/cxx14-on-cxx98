// R02（C 类·库缺口）：cxx14 的 tag 移动模型要求被搬类型提供
// T(const cxx14::tag<T>&)；队列是泛型容器（元素类型由消费方定义），该要求不可满足。
// 故队列内部对“未 opt-in tag 模型”的元素改用 C++11 语言层右值转换（见 compat 注释）。
// 编译：g++ -std=c++11 -I<worktree>/include -fsyntax-only r02_tag_move_model_generic.cpp
#include <cxx14/cxx14.hpp>
struct User { User() {} User(User&&) {} };
int main() {
	User x;
	User y(cxx14::move(x));	// EXPECTED: hard error: no matching ctor for cxx14::tag<User>
	(void)y;
}
