/* ===========================================================================
 * algorithm 复杂度契约实测场景表（两侧 TU 以不同 ALG 宏 include：cxx14 / std）。
 *
 * 每个场景：构造相同输入 → tt_reset_counts() → 调 ALG:: 算法 → 记录
 *   primary（比较/谓词/二元运算次数）、aux（写入/拷贝次数）、checksum（结果摘要）。
 * 断言在 complexity_test.cpp：cxx14 与 std 的 primary/aux **同阶**
 * （常数因子 ≤ 10 + 常数松弛），checksum 在语义确定处必须逐位相同。
 *
 * 场景选择依据：历史上本模块 3 条复杂度退化缺陷都在「排序族 / 堆族 /
 * nth_element」——因此这些族的每种形态都单独计量；另覆盖查找/归并/集合/
 * 划分/复制/数值族作为「线性族」回归。
 * =========================================================================== */

#define TT_COMPLEXITY_SCENARIOS(X)                                             \
	X(sort_random, scen_sort_random, 1)                                    \
	X(sort_sorted, scen_sort_sorted, 1)                                    \
	X(sort_reverse, scen_sort_reverse, 1)                                  \
	X(sort_same, scen_sort_same, 1)                                        \
	X(sort_organic, scen_sort_organic, 1)                                  \
	X(sort_compare, scen_sort_compare, 1)                                  \
	X(stable_sort_random, scen_stable_sort_random, 1)                      \
	X(partial_sort, scen_partial_sort, 1)                                  \
	X(partial_sort_copy, scen_partial_sort_copy, 1)                        \
	X(nth_element, scen_nth_element, 3)                                    \
	X(make_heap, scen_make_heap, 2)                                        \
	X(pop_heap, scen_pop_heap, 2)                                          \
	X(push_heap, scen_push_heap, 2)                                        \
	X(sort_heap, scen_sort_heap, 1)                                        \
	X(is_heap, scen_is_heap, 1)                                            \
	X(is_sorted, scen_is_sorted, 1)                                        \
	X(minmax_element, scen_minmax_element, 1)                              \
	X(binary_search, scen_binary_search, 1)                                \
	X(merge, scen_merge, 1)                                                \
	X(inplace_merge, scen_inplace_merge, 1)                                \
	X(set_operations, scen_set_operations, 1)                              \
	X(includes, scen_includes, 1)                                          \
	X(lexicographical_compare, scen_lexicographical_compare, 1)            \
	X(find, scen_find, 1)                                                  \
	X(find_if, scen_find_if, 1)                                            \
	X(equal, scen_equal, 1)                                                \
	X(search, scen_search, 1)                                              \
	X(partition, scen_partition, 2)                                        \
	X(stable_partition, scen_stable_partition, 1)                          \
	X(reverse, scen_reverse, 1)                                            \
	X(rotate, scen_rotate, 1)                                              \
	X(unique, scen_unique, 1)                                              \
	X(remove, scen_remove, 1)                                              \
	X(copy, scen_copy, 1)                                                  \
	X(fill, scen_fill, 1)                                                  \
	X(transform, scen_transform, 1)                                        \
	X(accumulate, scen_accumulate, 1)                                      \
	X(inner_product, scen_inner_product, 1)                                \
	X(partial_sum, scen_partial_sum, 1)                                    \
	X(adjacent_difference, scen_adjacent_difference, 1)                    \
	X(replace, scen_replace, 1)                                            \
	X(is_permutation, scen_is_permutation, 1)

/* ------------------------------------------------------------------------- */
/* 固定规模（两侧相同；顺序：小规模语义场景 + n 量级复杂度场景）             */
/* ------------------------------------------------------------------------- */
#define TTC_N_SORT 2048
#define TTC_N_STABLE 1024
#define TTC_N_HEAP 1024
#define TTC_N_FIND 4096
#define TTC_N_MERGE 1024
#define TTC_N_SET 1024
#define TTC_N_PERM 64

/* 工作缓冲区（file-static；场景顺序执行，互不干扰） */
static Tracked g_work[TTC_N_FIND];
static Tracked g_work2[TTC_N_FIND];
static Tracked g_scratch[TTC_N_FIND];

/* 带指针计数器的谓词/运算（C++98 不允许局部类型作模板实参 → 命名空间作用域） */
struct TTC_EvenPred
{
	long *calls;
	explicit TTC_EvenPred(long *__c) : calls(__c) {}
	bool operator()(const Tracked &__t) const
	{
		++(*calls);
		return (__t.v % 2) == 0;
	}
};

struct TTC_LessPred
{
	long *calls;
	explicit TTC_LessPred(long *__c) : calls(__c) {}
	bool operator()(const Tracked &__a, const Tracked &__b) const
	{
		++(*calls);
		return __a.v < __b.v;
	}
};

struct TTC_AddOp
{
	long *calls;
	explicit TTC_AddOp(long *__c) : calls(__c) {}
	int operator()(int __a, const Tracked &__b) const
	{
		++(*calls);
		return __a + __b.v;
	}
};

/* inner_product 的 op1：init(int) ⊕ 积(int) -> int */
struct TTC_IntAdd2
{
	long *calls;
	explicit TTC_IntAdd2(long *__c) : calls(__c) {}
	int operator()(int __a, int __b) const
	{
		++(*calls);
		return __a + __b;
	}
};

/* inner_product 的 op2：Tracked × Tracked -> int */
struct TTC_IntMul2
{
	long *calls;
	explicit TTC_IntMul2(long *__c) : calls(__c) {}
	int operator()(const Tracked &__a, const Tracked &__b) const
	{
		++(*calls);
		return __a.v * __b.v;
	}
};

/* transform 一元：Tracked -> Tracked（结果类型 = 元素类型，写入可计量） */
struct TTC_DoubleOp
{
	long *calls;
	explicit TTC_DoubleOp(long *__c) : calls(__c) {}
	Tracked operator()(const Tracked &__a) const
	{
		++(*calls);
		return Tracked(__a.v * 2);
	}
};

/* partial_sum / adjacent_difference 的二元运算：Tracked, Tracked -> Tracked */
struct TTC_TrackedAdd
{
	long *calls;
	explicit TTC_TrackedAdd(long *__c) : calls(__c) {}
	Tracked operator()(const Tracked &__a, const Tracked &__b) const
	{
		++(*calls);
		return Tracked(__a.v + __b.v);
	}
};

/* 结果规范化摘要：对当前区间排序后取摘要（不污染已记录的计数） */
static unsigned long ttc_sorted_checksum(const Tracked *__p, int __n)
{
	for (int __i = 0; __i < __n; ++__i)
		g_scratch[__i] = __p[__i];
	ALG::sort(g_scratch, g_scratch + __n, TTRawLess());
	return tt_checksum(g_scratch, __n);
}

/* ---------------- 排序族（历史复杂度退化重灾区） ---------------- */
static void scen_sort_random(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_SORT, 12345u);
	tt_reset_counts();
	ALG::sort(g_work, g_work + TTC_N_SORT);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_SORT);
}

static void scen_sort_sorted(long *p, long *a, unsigned long *ck)
{
	tt_fill_sorted(g_work, TTC_N_SORT);
	tt_reset_counts();
	ALG::sort(g_work, g_work + TTC_N_SORT);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_SORT);
}

static void scen_sort_reverse(long *p, long *a, unsigned long *ck)
{
	tt_fill_reverse(g_work, TTC_N_SORT);
	tt_reset_counts();
	ALG::sort(g_work, g_work + TTC_N_SORT);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_SORT);
}

static void scen_sort_same(long *p, long *a, unsigned long *ck)
{
	tt_fill_same(g_work, TTC_N_SORT);
	tt_reset_counts();
	ALG::sort(g_work, g_work + TTC_N_SORT);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_SORT);
}

static void scen_sort_organic(long *p, long *a, unsigned long *ck)
{
	/* 少量不同键 + 大量重复（真实业务形态） */
	for (int __i = 0; __i < TTC_N_SORT; ++__i)
		g_work[__i] = Tracked((__i * 37) % 100);
	tt_reset_counts();
	ALG::sort(g_work, g_work + TTC_N_SORT);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_SORT);
}

static void scen_sort_compare(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_SORT, 777u);
	tt_reset_counts();
	ALG::sort(g_work, g_work + TTC_N_SORT, TTC_LessPred(p));
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_SORT);
}

static void scen_stable_sort_random(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_STABLE, 999u);
	tt_reset_counts();
	ALG::stable_sort(g_work, g_work + TTC_N_STABLE);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_STABLE);
}

static void scen_partial_sort(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_SORT, 321u);
	tt_reset_counts();
	ALG::partial_sort(g_work, g_work + TTC_N_SORT / 2, g_work + TTC_N_SORT);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = ttc_sorted_checksum(g_work, TTC_N_SORT);
}

static void scen_partial_sort_copy(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_SORT, 654u);
	tt_reset_counts();
	ALG::partial_sort_copy(g_work, g_work + TTC_N_SORT, g_work2,
	                       g_work2 + TTC_N_SORT / 2);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work2, TTC_N_SORT / 2);
}

static void scen_nth_element(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_SORT, 111u);
	tt_reset_counts();
	ALG::nth_element(g_work, g_work + TTC_N_SORT / 2, g_work + TTC_N_SORT);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = ttc_sorted_checksum(g_work, TTC_N_SORT);
}

/* ---------------- 堆族 ---------------- */
static void scen_make_heap(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_HEAP, 2024u);
	tt_reset_counts();
	ALG::make_heap(g_work, g_work + TTC_N_HEAP);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, 1); /* 仅堆顶（内部布局未指定） */
}

static void scen_pop_heap(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_HEAP, 2024u);
	ALG::make_heap(g_work, g_work + TTC_N_HEAP);
	tt_reset_counts();
	ALG::pop_heap(g_work, g_work + TTC_N_HEAP);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work + TTC_N_HEAP - 1, 1); /* 被弹出的最大元素 */
}

static void scen_push_heap(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_HEAP, 2025u);
	ALG::make_heap(g_work, g_work + TTC_N_HEAP);
	g_work[TTC_N_HEAP - 1] = Tracked(999999);
	tt_reset_counts();
	ALG::push_heap(g_work, g_work + TTC_N_HEAP);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, 1); /* 新元素上浮后堆顶 */
}

static void scen_sort_heap(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_HEAP, 2026u);
	ALG::make_heap(g_work, g_work + TTC_N_HEAP);
	tt_reset_counts();
	ALG::sort_heap(g_work, g_work + TTC_N_HEAP);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_HEAP);
}

static void scen_is_heap(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_HEAP, 2027u);
	ALG::make_heap(g_work, g_work + TTC_N_HEAP);
	tt_reset_counts();
	const bool __ok = ALG::is_heap(g_work, g_work + TTC_N_HEAP);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)__ok;
}

static void scen_is_sorted(long *p, long *a, unsigned long *ck)
{
	tt_fill_sorted(g_work, TTC_N_FIND);
	tt_reset_counts();
	const bool __ok = ALG::is_sorted(g_work, g_work + TTC_N_FIND);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)__ok;
}

/* ---------------- 极值 / 二分 ---------------- */
static void scen_minmax_element(long *p, long *a, unsigned long *ck)
{
	tt_fill_random(g_work, TTC_N_FIND, 1357u);
	tt_reset_counts();
	ALG::pair<Tracked *, Tracked *> __r =
	    ALG::minmax_element(g_work, g_work + TTC_N_FIND);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)(__r.first->v + __r.second->v + 100000);
}

static void scen_binary_search(long *p, long *a, unsigned long *ck)
{
	tt_fill_sorted(g_work, TTC_N_FIND);
	tt_reset_counts();
	Tracked __key(TTC_N_FIND / 2);
	const bool __ok = ALG::binary_search(g_work, g_work + TTC_N_FIND, __key);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)__ok;
}

/* ---------------- 归并 / 集合 / 字典序 ---------------- */
static void scen_merge(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_MERGE; ++__i)
	{
		g_work[__i] = Tracked(__i * 2);
		g_work2[__i] = Tracked(__i * 2 + 1);
	}
	tt_reset_counts();
	ALG::merge(g_work, g_work + TTC_N_MERGE, g_work2, g_work2 + TTC_N_MERGE,
	           g_scratch);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_scratch, TTC_N_MERGE * 2);
}

static void scen_inplace_merge(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_MERGE; ++__i)
	{
		g_work[__i] = Tracked(__i * 2);
		g_work[TTC_N_MERGE + __i] = Tracked(__i * 2 + 1);
	}
	tt_reset_counts();
	ALG::inplace_merge(g_work, g_work + TTC_N_MERGE, g_work + TTC_N_MERGE * 2);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_MERGE * 2);
}

static void scen_set_operations(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_SET; ++__i)
	{
		g_work[__i] = Tracked(__i * 2);
		g_work2[__i] = Tracked(__i * 2 + 1);
	}
	tt_reset_counts();
	ALG::set_union(g_work, g_work + TTC_N_SET, g_work2, g_work2 + TTC_N_SET,
	               g_scratch);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_scratch, TTC_N_SET * 2);
}

static void scen_includes(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_SET; ++__i)
	{
		g_work[__i] = Tracked(__i * 2);
		g_work2[__i] = Tracked(__i * 4);
	}
	tt_reset_counts();
	const bool __ok =
	    ALG::includes(g_work, g_work + TTC_N_SET, g_work2, g_work2 + TTC_N_SET / 2);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)__ok;
}

static void scen_lexicographical_compare(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
	{
		g_work[__i] = Tracked(__i);
		g_work2[__i] = Tracked(__i + 1);
	}
	tt_reset_counts();
	const bool __ok = ALG::lexicographical_compare(
	    g_work, g_work + TTC_N_FIND, g_work2, g_work2 + TTC_N_FIND);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)__ok;
}

/* ---------------- 查找 / 相等 / 搜索 ---------------- */
static void scen_find(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	Tracked *__it = ALG::find(g_work, g_work + TTC_N_FIND,
	                          Tracked(TTC_N_FIND - 1));
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)(__it - g_work);
}

static void scen_find_if(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	Tracked *__it = ALG::find_if(g_work, g_work + TTC_N_FIND,
	                             TTC_EvenPred(p));
	*a = tt_write_count();
	*ck = (unsigned long)(__it - g_work);
}

static void scen_equal(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
	{
		g_work[__i] = Tracked(__i);
		g_work2[__i] = Tracked(__i);
	}
	tt_reset_counts();
	const bool __ok = ALG::equal(g_work, g_work + TTC_N_FIND, g_work2);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)__ok;
}

static void scen_search(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	for (int __i = 0; __i < 8; ++__i)
		g_work2[__i] = Tracked(TTC_N_FIND - 8 + __i);
	tt_reset_counts();
	Tracked *__it =
	    ALG::search(g_work, g_work + TTC_N_FIND, g_work2, g_work2 + 8);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)(__it - g_work);
}

/* ---------------- 划分 / 反转 / 旋转 / 去重 / 删除 ---------------- */
static void scen_partition(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	ALG::partition(g_work, g_work + TTC_N_FIND, TTC_EvenPred(p));
	*a = tt_write_count();
	*ck = ttc_sorted_checksum(g_work, TTC_N_FIND);
}

static void scen_stable_partition(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	ALG::stable_partition(g_work, g_work + TTC_N_FIND, TTC_EvenPred(p));
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_FIND);
}

static void scen_reverse(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	ALG::reverse(g_work, g_work + TTC_N_FIND);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_FIND);
}

static void scen_rotate(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	ALG::rotate(g_work, g_work + TTC_N_FIND / 3, g_work + TTC_N_FIND);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_FIND);
}

static void scen_unique(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i / 4);
	tt_reset_counts();
	Tracked *__end = ALG::unique(g_work, g_work + TTC_N_FIND);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)(__end - g_work) * 100000u +
	      (unsigned long)(g_work[0].v + 100000);
}

static void scen_remove(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i % 100);
	tt_reset_counts();
	Tracked *__end = ALG::remove(g_work, g_work + TTC_N_FIND, Tracked(7));
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)(__end - g_work);
}

/* ---------------- 复制 / 填充 / 变换 ---------------- */
static void scen_copy(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	ALG::copy(g_work, g_work + TTC_N_FIND, g_work2);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work2, TTC_N_FIND);
}

static void scen_fill(long *p, long *a, unsigned long *ck)
{
	tt_reset_counts();
	ALG::fill(g_work, g_work + TTC_N_FIND, Tracked(5));
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, 1);
}

static void scen_transform(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	ALG::transform(g_work, g_work + TTC_N_FIND, g_work2, TTC_DoubleOp(p));
	*a = tt_write_count();
	*ck = tt_checksum(g_work2, TTC_N_FIND);
}

/* ---------------- 数值族 ---------------- */
static void scen_accumulate(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	const int __sum = ALG::accumulate(g_work, g_work + TTC_N_FIND, 0, TTC_AddOp(p));
	*a = tt_write_count();
	*ck = (unsigned long)(__sum + 100000);
}

static void scen_inner_product(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_SET; ++__i)
	{
		g_work[__i] = Tracked(__i);
		g_work2[__i] = Tracked(__i);
	}
	tt_reset_counts();
	const int __r = ALG::inner_product(g_work, g_work + TTC_N_SET, g_work2, 0,
	                                   TTC_IntAdd2(p), TTC_IntMul2(p));
	*a = tt_write_count();
	*ck = (unsigned long)(__r + 100000);
}

static void scen_partial_sum(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	ALG::partial_sum(g_work, g_work + TTC_N_FIND, g_work2, TTC_TrackedAdd(p));
	*a = tt_write_count();
	*ck = tt_checksum(g_work2, TTC_N_FIND);
}

static void scen_adjacent_difference(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i);
	tt_reset_counts();
	ALG::adjacent_difference(g_work, g_work + TTC_N_FIND, g_work2,
	                         TTC_TrackedAdd(p));
	*a = tt_write_count();
	*ck = tt_checksum(g_work2, TTC_N_FIND);
}

static void scen_replace(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_FIND; ++__i)
		g_work[__i] = Tracked(__i % 100);
	tt_reset_counts();
	ALG::replace(g_work, g_work + TTC_N_FIND, Tracked(7), Tracked(8));
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = tt_checksum(g_work, TTC_N_FIND);
}

/* ---------------- 排列判定（O(n²) 量级对照） ---------------- */
static void scen_is_permutation(long *p, long *a, unsigned long *ck)
{
	for (int __i = 0; __i < TTC_N_PERM; ++__i)
	{
		g_work[__i] = Tracked(__i);
		g_work2[__i] = Tracked((__i + TTC_N_PERM / 2) % TTC_N_PERM);
	}
	tt_reset_counts();
	const bool __ok = ALG::is_permutation(g_work, g_work + TTC_N_PERM, g_work2);
	*p = tt_cmp_count();
	*a = tt_write_count();
	*ck = (unsigned long)__ok;
}
