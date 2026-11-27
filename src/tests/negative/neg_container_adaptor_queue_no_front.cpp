// C++14 [queue] 要求 container_type 提供 front()/back()/push_back()/
// pop_front() 等接口（GCC 6.4 queue::front 直接调用 c.front()）。底层容器
// 缺少 front() 时 front() 必须编译失败。
#include <cxx14/container/container.hpp>
#include <cstddef>

namespace
{

struct NoFrontSeq
{
	typedef int value_type;
	typedef int &reference;
	typedef const int &const_reference;
	typedef std::size_t size_type;

	void push_back(const int &) {}
	void pop_front() {}
	bool empty() const { return true; }
	size_type size() const { return 0; }
	reference back() { return value; }
	const_reference back() const { return value; }
	void swap(NoFrontSeq &) {}
	int value;
};

} // namespace

// NEG-EXPECT: has no member named|no member named
int main()
{
	cxx14::queue<int, NoFrontSeq> q;
	return q.front(); // NEG-LINE: NoFrontSeq 没有 front()
}
