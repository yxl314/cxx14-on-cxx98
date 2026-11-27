// C++14 [priority_queue] 要求 container_type 是随机访问容器（GCC 6.4 用
// std::make_heap/push_heap 的随机访问迭代器算术）。用双向迭代器容器
// （std::list 的迭代器）实例化 priority_queue 的 push() 必须编译失败。
#include <cxx14/container/container.hpp>
#include <cstddef>
#include <list>

namespace
{

struct NonRandomSeq
{
	typedef int value_type;
	typedef int &reference;
	typedef const int &const_reference;
	typedef std::size_t size_type;
	typedef std::list<int>::iterator iterator;
	typedef std::list<int>::const_iterator const_iterator;

	bool empty() const { return data.empty(); }
	size_type size() const { return data.size(); }
	reference front() { return data.front(); }
	const_reference front() const { return data.front(); }
	void push_back(const int &__x) { data.push_back(__x); }
	void pop_back() { data.pop_back(); }
	iterator begin() { return data.begin(); }
	iterator end() { return data.end(); }
	void swap(NonRandomSeq &__o) { data.swap(__o.data); }

	std::list<int> data;
};

} // namespace

// NEG-EXPECT: no match for.*operator-
int main()
{
	cxx14::priority_queue<int, NonRandomSeq> q;
	q.push(1); // NEG-LINE: push_heap 需要随机访问迭代器（begin/end 相减）
	return 0;
}
