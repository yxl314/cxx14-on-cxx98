// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* B 类边界（[reverse.iterator] DR 2188 / C++14 `&(operator*())` 语义）：
 * 当迭代器的 operator* 返回“代理引用值类型”且自定义 operator-> 时，
 * reverse_iterator::operator-> 无法取临时对象地址（实例化即硬错误）；现代
 * libstdc++ 的 `_S_to_pointer`（C++20 语义）才支持该形态。属文档化边界，
 * 本负向用例锁定“C++14 目标语义下确实编译失败”。 */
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

// NEG-EXPECT: cannot bind non-const lvalue reference|invalid initialization of non-const reference|from a temporary|no matching function|no matching constructor|no viable|cannot convert

int main()
{
	int a[3] = {1, 2, 3};
	cxx14::reverse_iterator<ProxyIt> r(ProxyIt(a + 3));
	int *p = r.operator->(); // NEG-LINE: 代理引用 + 自定义 operator-> 取临时地址硬错误
	return p ? *p : 0;
}
