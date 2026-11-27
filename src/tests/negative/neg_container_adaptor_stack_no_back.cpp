// C++14 [stack] 要求 container_type 提供 back()/push_back()/pop_back() 等
// 后备序列接口（GCC 6.4 stack::top 直接调用 c.back()）。底层容器缺少
// back() 时 top() 必须编译失败，不能静默退化。
#include <cxx14/container/container.hpp>
#include <cstddef>

namespace
{

struct NoBackSeq
{
	typedef int value_type;
	typedef int &reference;
	typedef const int &const_reference;
	typedef std::size_t size_type;

	void push_back(const int &) {}
	void pop_back() {}
	bool empty() const { return true; }
	size_type size() const { return 0; }
	void swap(NoBackSeq &) {}
};

} // namespace

// NEG-EXPECT: has no member named|no member named
int main()
{
	cxx14::stack<int, NoBackSeq> s;
	return s.top(); // NEG-LINE: NoBackSeq 没有 back()
}
