#ifndef CXX14_TESTS_ALGORITHM_COMPLEXITY_CASES_HPP
#define CXX14_TESTS_ALGORITHM_COMPLEXITY_CASES_HPP 1

/* ===========================================================================
 * algorithm 复杂度契约实测 —— 共享设施（被测 C++98 侧 & std C++14 参考侧）。
 *
 * 目标（task-48 重点）：用「操作计次」断言把复杂度契约变成可执行测试：
 *   对同一算法、同一规模、同一输入，统计 cxx14 与 std 的比较/写入/谓词调用
 *   次数，断言两者**同阶**（允许常数因子，但禁止数量级退化，例如 O(n²) 冒充
 *   O(n log n)）。
 *
 * 机制：Tracked 元素在 operator</==/!= 里累加比较次数，在拷贝/赋值/swap 里
 * 累加写入次数；计数器用「inline 函数内 static 局部」实现（GCC/Clang/MSVC
 * 均按 ODR 合并，C++98 合法）。两侧 TU 各自调用 tt_reset_counts() 后独立运行。
 *
 * 本文件只允许 C++98 语法（被测 TU 是 -std=c++98）。
 * =========================================================================== */

#include <cstddef>

/* ---------------- 计数器（inline 函数内 static 局部，跨 TU 唯一） ------------- */
inline long &tt_cmp_count()
{
	static long __v = 0;
	return __v;
}

inline long &tt_write_count()
{
	static long __v = 0;
	return __v;
}

inline void tt_reset_counts()
{
	tt_cmp_count() = 0;
	tt_write_count() = 0;
}

/* ---------------- 计次元素类型 ---------------- */
struct Tracked
{
	int v;

	Tracked() : v(0) {}
	explicit Tracked(int __v) : v(__v) {}

	Tracked(const Tracked &__o) : v(__o.v) { ++tt_write_count(); }

	Tracked &operator=(const Tracked &__o)
	{
		v = __o.v;
		++tt_write_count();
		return *this;
	}

	bool operator<(const Tracked &__o) const
	{
		++tt_cmp_count();
		return v < __o.v;
	}
	bool operator>(const Tracked &__o) const
	{
		++tt_cmp_count();
		return v > __o.v;
	}
	bool operator<=(const Tracked &__o) const
	{
		++tt_cmp_count();
		return v <= __o.v;
	}
	bool operator>=(const Tracked &__o) const
	{
		++tt_cmp_count();
		return v >= __o.v;
	}
	bool operator==(const Tracked &__o) const
	{
		++tt_cmp_count();
		return v == __o.v;
	}
	bool operator!=(const Tracked &__o) const
	{
		++tt_cmp_count();
		return v != __o.v;
	}
};

/* ADL swap（std::iter_swap 走无限定 swap）也计入写次数 */
inline void swap(Tracked &__a, Tracked &__b)
{
	++tt_write_count();
	const int __t = __a.v;
	__a.v = __b.v;
	__b.v = __t;
}

/* 非计次比较器（场景做「结果规范化」时用，不能污染测量） */
struct TTRawLess
{
	bool operator()(const Tracked &__a, const Tracked &__b) const
	{
		return __a.v < __b.v;
	}
};

/* ---------------- 数据生成（确定性 LCG，两侧逐位相同） ---------------- */
inline unsigned int tt_rand(unsigned int &__state)
{
	__state = __state * 1664525u + 1013904223u;
	return __state;
}

inline void tt_fill_random(Tracked *__p, int __n, unsigned int __seed)
{
	unsigned int __s = __seed;
	for (int __i = 0; __i < __n; ++__i)
		__p[__i] = Tracked((int)(tt_rand(__s) % 100000u) - 50000);
}

inline void tt_fill_sorted(Tracked *__p, int __n)
{
	for (int __i = 0; __i < __n; ++__i)
		__p[__i] = Tracked(__i);
}

inline void tt_fill_reverse(Tracked *__p, int __n)
{
	for (int __i = 0; __i < __n; ++__i)
		__p[__i] = Tracked(__n - __i);
}

inline void tt_fill_same(Tracked *__p, int __n)
{
	for (int __i = 0; __i < __n; ++__i)
		__p[__i] = Tracked(42);
}

/* 摘要（按当前顺序，无符号运算无 UB） */
inline unsigned long tt_checksum(const Tracked *__p, int __n)
{
	unsigned long __s = 0;
	for (int __i = 0; __i < __n; ++__i)
		__s = __s * 131u + (unsigned long)(__p[__i].v + 100000) + 1u;
	return __s;
}

/* ---------------- 复杂度场景表（两侧各用自己的 ALG 命名空间实现） ---------------- */
struct TT_COMPLEXITY_COUNTS
{
	long primary;      /* 主操作次数（比较 / 谓词调用 / 二元运算） */
	long aux;          /* 辅助操作次数（写入 / 拷贝） */
	unsigned long checksum;
};

/* 参考侧（std，C++14）导出接口 */
extern "C" int tt_complexity_std_count(void);
extern "C" const char *tt_complexity_std_name(int __i);
extern "C" int tt_complexity_std_check(int __i);
extern "C" void tt_complexity_std_run(int __i, long *__primary, long *__aux,
                                      unsigned long *__checksum);

#endif /* CXX14_TESTS_ALGORITHM_COMPLEXITY_CASES_HPP */
