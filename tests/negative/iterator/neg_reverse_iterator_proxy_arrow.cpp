// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

/* N1（C++14 [reverse.iterator] 24.5.1.3 operator-> 返回 &(operator*())）：
 * operator* 返回代理引用值类型且自定义 operator-> 时，无法取临时对象地址 →
 * 实例化即硬错误（GCC 6.4 bits/stl_iterator.h:174 报 taking address of rvalue）。
 * 现代 libstdc++ 经 DR 2188（_S_to_pointer）在 C++14 模式接受该形态——属 B/P3
 * 边界注记：本库按 GCC 6.4/C++14 语义锁定「编译失败」，不做代理迭代器适配；
 * 替代写法：直接用 (*r).member 或 r.base()->member 取得底层 operator->。 */
// NEG-STD: c++14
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
