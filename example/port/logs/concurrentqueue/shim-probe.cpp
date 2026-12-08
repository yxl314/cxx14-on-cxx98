#include "internal/cxx14_compat.hpp"

struct Foo { int x; };

template<typename A, typename T>
void exercise(A& a, T v)
{
	T expected = v;
	a.store(v, portstd::memory_order_relaxed);
	(void)a.load(portstd::memory_order_acquire);
	(void)a.exchange(v, portstd::memory_order_seq_cst);
	(void)a.compare_exchange_weak(expected, v, portstd::memory_order_acq_rel, portstd::memory_order_relaxed);
	(void)a.compare_exchange_strong(expected, v, portstd::memory_order_seq_cst);
	(void)a.is_lock_free();
	(void)(a = v);
	(void)(T)a;
	(void)a++;
	(void)++a;
	(void)a--;
	(void)--a;
	(void)(a += v);
	(void)(a -= v);
	(void)(a &= v);
	(void)(a |= v);
	(void)(a ^= v);
	(void)a.fetch_add(v);
	(void)a.fetch_sub(v, portstd::memory_order_relaxed);
	(void)a.fetch_and(v);
	(void)a.fetch_or(v, portstd::memory_order_relaxed);
	(void)a.fetch_xor(v);
}

int main()
{
	portstd::atomic<unsigned long> a(0); exercise(a, (unsigned long)1);
	portstd::atomic<unsigned> b(0);      exercise(b, (unsigned)1);
	portstd::atomic<int> c(0);           exercise(c, (int)1);
	portstd::atomic<short> d(0);         exercise(d, (short)1);
	portstd::atomic<char> e(0);          exercise(e, (char)1);
	portstd::atomic<unsigned char> f(0); exercise(f, (unsigned char)1);
	portstd::atomic<bool> g(false);
	g.store(true, portstd::memory_order_relaxed);
	(void)g.load(portstd::memory_order_seq_cst);
	(void)g.exchange(false);
	(void)(g = true);
	(void)(bool)g;
	portstd::atomic<Foo*> p((Foo*)0);
	Foo* expected = (Foo*)0;
	(void)p.load(portstd::memory_order_relaxed);
	p.store((Foo*)0, portstd::memory_order_release);
	(void)p.exchange((Foo*)0);
	(void)p.compare_exchange_strong(expected, (Foo*)0, portstd::memory_order_acq_rel, portstd::memory_order_relaxed);
	(void)(p = (Foo*)0);
	(void)p++;
	(void)++p;
	(void)p--;
	(void)--p;
	(void)(p += (std::ptrdiff_t)1);
	(void)(p -= (std::ptrdiff_t)1);
	portstd::atomic_flag flag;
	flag.clear(portstd::memory_order_relaxed);
	(void)flag.test_and_set(portstd::memory_order_acquire);
	flag.clear();
	(void)flag.test_and_set();
	portstd::atomic_thread_fence(portstd::memory_order_acquire);
	portstd::atomic_signal_fence(portstd::memory_order_seq_cst);
	unsigned x = 1, y = 2; portstd::swap(x, y);
	Foo *u = 0, *v = 0; portstd::swap(u, v);
	return (int)x;
}
