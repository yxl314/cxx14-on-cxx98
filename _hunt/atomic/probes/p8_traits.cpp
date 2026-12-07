// p8_traits.cpp —— 编译期类型属性差分（C++11/14 模式；与宿主 std::atomic 对照）
// 标准要求：atomic<T> 应为 standard-layout 且 trivially destructible；
// 与 std 逐项对比，找出未文档化的编译期偏差。
#include <cxx14/atomic/atomic.hpp>
#include <atomic>
#include <cstdio>
#include <type_traits>

template <typename A, typename S>
static void cmp(const char *name)
{
	std::printf("%-12s sizeof=%zu/%zu alignof=%zu/%zu "
	            "std_layout=%d/%d triv_dtor=%d/%d triv_copy=%d/%d "
	            "triv_default_ctor=%d/%d\n",
	            name, sizeof(A), sizeof(S), alignof(A), alignof(S),
	            (int)std::is_standard_layout<A>::value,
	            (int)std::is_standard_layout<S>::value,
	            (int)std::is_trivially_destructible<A>::value,
	            (int)std::is_trivially_destructible<S>::value,
	            (int)std::is_trivially_copyable<A>::value,
	            (int)std::is_trivially_copyable<S>::value,
	            (int)std::is_trivially_default_constructible<A>::value,
	            (int)std::is_trivially_default_constructible<S>::value);
}

int main()
{
	cmp<cxx14::atomic<bool>, std::atomic<bool> >("bool");
	cmp<cxx14::atomic<char>, std::atomic<char> >("char");
	cmp<cxx14::atomic<short>, std::atomic<short> >("short");
	cmp<cxx14::atomic<int>, std::atomic<int> >("int");
	cmp<cxx14::atomic<long>, std::atomic<long> >("long");
	cmp<cxx14::atomic<long long>, std::atomic<long long> >("llong");
	cmp<cxx14::atomic<void *>, std::atomic<void *> >("void*");
	cmp<cxx14::atomic_flag, std::atomic_flag>("flag");
	std::printf("-- backend=%d ATOMIC_LLONG_LOCK_FREE=%d\n",
	            (int)CXX14_ATOMIC_BACKEND, (int)ATOMIC_LLONG_LOCK_FREE);
	return 0;
}
