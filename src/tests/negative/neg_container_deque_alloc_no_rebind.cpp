// 容器契约：分配器必须提供 rebind（map 节点与元素节点用不同 value_type 的
// 分配器）。缺少 rebind 的分配器必须实例化失败，而不是静默用错类型。
#include <cxx14/container/container.hpp>
#include <cstddef>

struct BadAlloc
{
	typedef int value_type;
	typedef std::size_t size_type;
	typedef std::ptrdiff_t difference_type;
	typedef int* pointer;
	typedef const int* const_pointer;
	int* allocate(size_type, const void* = 0);
	void deallocate(int*, size_type);
	size_type max_size() const;
};

// NEG-EXPECT: rebind|no type named|no class template
int main()
{
	cxx14::deque<int, BadAlloc> d; // NEG-LINE: 分配器缺少 rebind
	return 0;
}
