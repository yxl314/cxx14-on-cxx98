#include <cxx14/iterator/iterator.hpp>
#include <cstddef>

struct Proxy
{
	int v;
};

struct ProxyIt
{
	typedef cxx14::random_access_iterator_tag iterator_category;
	typedef int value_type;
	typedef std::ptrdiff_t difference_type;
	typedef int *pointer;
	typedef Proxy reference;

	int *p;

	ProxyIt() : p(0) {}
	explicit ProxyIt(int *__p) : p(__p) {}
	Proxy operator*() const
	{
		Proxy x;
		x.v = *p;
		return x;
	}
	int *operator->() const { return p; }
	ProxyIt &operator++() { ++p; return *this; }
	ProxyIt operator++(int) { ProxyIt t(*this); ++p; return t; }
	ProxyIt &operator--() { --p; return *this; }
	ProxyIt operator--(int) { ProxyIt t(*this); --p; return t; }
	ProxyIt operator+(difference_type __n) const { return ProxyIt(p + __n); }
	ProxyIt operator-(difference_type __n) const { return ProxyIt(p - __n); }
	difference_type operator-(const ProxyIt &__o) const { return p - __o.p; }
	bool operator==(const ProxyIt &__o) const { return p == __o.p; }
	bool operator!=(const ProxyIt &__o) const { return p != __o.p; }
	bool operator<(const ProxyIt &__o) const { return p < __o.p; }
};

int main()
{
	int a[3] = {1, 2, 3};
	cxx14::reverse_iterator<ProxyIt> r(ProxyIt(a + 3));
	int *p = r.operator->();
	return p ? *p : 0;
}
