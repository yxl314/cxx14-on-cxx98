// 共享：代理引用 + 自定义 operator-> 的迭代器（探针 A/B 的公共部分）。
#include <iterator>
#include <cstddef>
struct Proxy { int v; };
struct ProxyIt
{
	typedef std::random_access_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int* pointer;
	typedef Proxy reference;
	int* p;
	Proxy operator*() const { Proxy x; x.v = *p; return x; }
	int* operator->() const { return p; }
	ProxyIt& operator++() { ++p; return *this; }
	ProxyIt operator++(int) { ProxyIt t = *this; ++p; return t; }
	ProxyIt& operator--() { --p; return *this; }
	ProxyIt operator--(int) { ProxyIt t = *this; --p; return t; }
	ProxyIt operator+(difference_type n) const { ProxyIt t; t.p = p + n; return t; }
	ProxyIt operator-(difference_type n) const { ProxyIt t; t.p = p - n; return t; }
	difference_type operator-(const ProxyIt& o) const { return p - o.p; }
	bool operator==(const ProxyIt& o) const { return p == o.p; }
	bool operator!=(const ProxyIt& o) const { return p != o.p; }
	bool operator<(const ProxyIt& o) const { return p < o.p; }
};
