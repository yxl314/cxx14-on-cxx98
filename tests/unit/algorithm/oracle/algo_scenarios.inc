/* ===========================================================================
 * algorithm 双标准 oracle 差分「值级」场景表（被两侧 TU 以不同 ALG 宏 include）。
 *
 * 使用约定（见 oracle_diff_cases.hpp）：
 *   - 被测侧：#define ALG cxx14  后 include 本文件；
 *   - 参考侧：#define ALG std    后 include 本文件；
 *   - 本文件内只用纯 C++98 语法 + ALG:: 前缀，因此两种方言都能编译；
 *   - 场景函数签名 static int scen_xxx()，返回 int 摘要值；
 *   - `TT_SCENARIOS(X)` 给出全部场景的宏列表（两侧顺序一致）。
 *
 * 覆盖重点：排序族/堆族/二分/归并/集合/极值/字典序/排列/查找族/复制族/
 * 划分族/数值族的关键公开语义（与标准 C++14 逐值一致）。
 * =========================================================================== */

#define TT_SCENARIOS(X)                                                        \
	X(scen_sort_basic)                                                    \
	X(scen_sort_pred)                                                     \
	X(scen_stable_sort_stable)                                            \
	X(scen_partial_sort)                                                  \
	X(scen_partial_sort_copy)                                             \
	X(scen_nth_element)                                                   \
	X(scen_heap_sequence)                                                 \
	X(scen_heap_pred)                                                     \
	X(scen_binary_search_family)                                          \
	X(scen_merge)                                                         \
	X(scen_inplace_merge)                                                 \
	X(scen_set_operations)                                                \
	X(scen_includes)                                                      \
	X(scen_minmax_family)                                                 \
	X(scen_minmax_element)                                                \
	X(scen_lexicographical_compare)                                       \
	X(scen_permutations)                                                  \
	X(scen_search_family)                                                 \
	X(scen_find_family)                                                   \
	X(scen_copy_family)                                                   \
	X(scen_transform_fill_generate)                                       \
	X(scen_remove_family)                                                 \
	X(scen_unique_family)                                                 \
	X(scen_reverse_rotate)                                                \
	X(scen_partition_family)                                              \
	X(scen_is_sorted_heap)                                                \
	X(scen_equal_mismatch_4iter)                                          \
	X(scen_is_permutation)                                                \
	X(scen_numeric_family)

/* 有序/降序比较器（两侧共用） */
struct TTDescCmp
{
	bool operator()(int __a, int __b) const { return __a > __b; }
};

struct TTAbsCmp
{
	bool operator()(int __a, int __b) const
	{
		int __x = __a < 0 ? -__a : __a;
		int __y = __b < 0 ? -__b : __b;
		return __x < __y;
	}
};

struct TTAbsEq
{
	bool operator()(int __a, int __b) const
	{
		int __x = __a < 0 ? -__a : __a;
		int __y = __b < 0 ? -__b : __b;
		return __x == __y;
	}
};

struct TTEqMod
{
	bool operator()(int __a, int __b) const { return (__a % 5) == (__b % 5); }
};

struct TTIsEven
{
	bool operator()(int __v) const { return (__v % 2) == 0; }
};

struct TTAddOp
{
	int operator()(int __a, int __b) const { return __a + __b; }
};

struct TTMulOp
{
	int operator()(int __a, int __b) const { return __a * __b; }
};

struct TTDoubleOp
{
	int operator()(int __v) const { return __v * 2; }
};

struct TTNextGen
{
	int *state;
	explicit TTNextGen(int *__s) : state(__s) {}
	int operator()() { return ++(*state); }
};

/* 稳定性探针：key 相同则保持原 seq 次序 */
struct TTStableItem
{
	int key;
	int seq;
};

struct TTStableLess
{
	bool operator()(const TTStableItem &__a, const TTStableItem &__b) const
	{
		return __a.key < __b.key;
	}
};

/* ------------------------------------------------------------------------- */
static int scen_sort_basic()
{
	int a[8] = {5, 2, 8, 1, 9, 3, 7, 4};
	ALG::sort(a, a + 8);
	return tt_digest(a, 8);
}

static int scen_sort_pred()
{
	int a[6] = {3, 1, 4, 1, 5, 9};
	ALG::sort(a, a + 6, TTDescCmp());
	return tt_digest(a, 6);
}

static int scen_stable_sort_stable()
{
	TTStableItem a[6] = {{2, 0}, {1, 1}, {2, 2}, {1, 3}, {2, 4}, {1, 5}};
	ALG::stable_sort(a, a + 6, TTStableLess());
	int out[12];
	for (int i = 0; i < 6; ++i)
	{
		out[2 * i] = a[i].key;
		out[2 * i + 1] = a[i].seq;
	}
	return tt_digest(out, 12);
}

static int scen_partial_sort()
{
	int a[7] = {5, 2, 8, 1, 9, 3, 7};
	ALG::partial_sort(a, a + 3, a + 7);
	return tt_digest(a, 7);
}

static int scen_partial_sort_copy()
{
	int src[6] = {3, 1, 4, 1, 5, 9};
	int dst[3] = {0, 0, 0};
	int *end = ALG::partial_sort_copy(src, src + 6, dst, dst + 3);
	return tt_digest(dst, (int)(end - dst));
}

static int scen_nth_element()
{
	int a[7] = {5, 2, 8, 1, 9, 3, 7};
	ALG::nth_element(a, a + 3, a + 7);
	/* nth_element 左侧/右侧内部顺序未指定 → 只摘要 nth 值与左右集合计数 */
	int left_less = 0;
	int right_greater = 0;
	for (int i = 0; i < 3; ++i)
		if (a[i] <= a[3])
			++left_less;
	for (int i = 4; i < 7; ++i)
		if (a[3] <= a[i])
			++right_greater;
	return a[3] * 100 + left_less * 10 + right_greater;
}

static int scen_heap_sequence()
{
	int a[6] = {5, 2, 8, 1, 9, 3};
	ALG::make_heap(a, a + 6);
	int out[10];
	out[0] = a[0];
	out[1] = (int)ALG::is_heap(a, a + 6);
	ALG::pop_heap(a, a + 6);
	out[2] = a[5];
	ALG::push_heap(a, a + 6); /* 恢复 */
	out[3] = a[0];
	ALG::sort_heap(a, a + 6);
	for (int i = 0; i < 6; ++i)
		out[4 + i] = a[i];
	return tt_digest(out, 10);
}

static int scen_heap_pred()
{
	int a[6] = {5, 2, 8, 1, 9, 3};
	ALG::make_heap(a, a + 6, TTDescCmp());
	int out[7];
	out[0] = a[0];
	out[1] = (int)ALG::is_heap(a, a + 6, TTDescCmp());
	ALG::pop_heap(a, a + 6, TTDescCmp());
	out[2] = a[5];
	ALG::push_heap(a, a + 6, TTDescCmp()); /* SD-04b：恢复堆，满足 sort_heap 前置条件 */
	out[3] = a[0];
	ALG::sort_heap(a, a + 6, TTDescCmp());
	for (int i = 0; i < 3; ++i)
		out[4 + i] = a[i];
	return tt_digest(out, 7);
}

static int scen_binary_search_family()
{
	int a[7] = {1, 2, 2, 2, 4, 5, 5};
	int out[8];
	out[0] = (int)(ALG::lower_bound(a, a + 7, 2) - a);
	out[1] = (int)(ALG::upper_bound(a, a + 7, 2) - a);
	out[2] = (int)(ALG::equal_range(a, a + 7, 5).first - a);
	out[3] = (int)(ALG::equal_range(a, a + 7, 5).second - a);
	out[4] = (int)ALG::binary_search(a, a + 7, 4);
	out[5] = (int)ALG::binary_search(a, a + 7, 3);
	out[6] = (int)(ALG::lower_bound(a, a + 7, 9) - a);
	out[7] = (int)(ALG::upper_bound(a, a + 7, 0) - a);
	return tt_digest(out, 8);
}

static int scen_merge()
{
	int a[4] = {1, 3, 5, 7};
	int b[3] = {2, 4, 6};
	int out[7];
	ALG::merge(a, a + 4, b, b + 3, out);
	return tt_digest(out, 7);
}

static int scen_inplace_merge()
{
	int a[6] = {1, 4, 2, 3, 5, 6};
	ALG::inplace_merge(a, a + 2, a + 6);
	return tt_digest(a, 6);
}

static int scen_set_operations()
{
	int a[5] = {1, 2, 2, 3, 5};
	int b[4] = {2, 2, 4, 5};
	int out[20];
	int n = 0;
	n += (int)(ALG::set_union(a, a + 5, b, b + 4, out + n) - (out + n));
	n += (int)(ALG::set_intersection(a, a + 5, b, b + 4, out + n) - (out + n));
	n += (int)(ALG::set_difference(a, a + 5, b, b + 4, out + n) - (out + n));
	n += (int)(ALG::set_symmetric_difference(a, a + 5, b, b + 4, out + n) -
	           (out + n));
	return tt_digest(out, n);
}

static int scen_includes()
{
	int a[5] = {1, 2, 2, 3, 5};
	int b[3] = {2, 2, 5};
	int out[4];
	out[0] = (int)ALG::includes(a, a + 5, b, b + 3);
	// SD-04b（同类）：includes(comp) 的 [first,last) 必须按 comp 有序；TTDescCmp
	// 是降序比较器，用升序数组会违反前置条件（_GLIBCXX_DEBUG 直接中止）。
	// 换一组降序有序数组，覆盖“带比较器重载”的意图不变。
	int da[5] = {5, 3, 2, 2, 1};
	int db[3] = {5, 2, 2};
	out[1] = (int)ALG::includes(da, da + 5, db, db + 3, TTDescCmp());
	int c[2] = {2, 4};
	out[2] = (int)ALG::includes(a, a + 5, c, c + 2);
	out[3] = (int)ALG::includes(a, a + 5, a, a);
	return tt_digest(out, 4);
}

static int scen_minmax_family()
{
	int out[6];
	out[0] = ALG::min(3, 5);
	out[1] = ALG::max(3, 5);
	out[2] = ALG::min(3, 5, TTDescCmp());
	out[3] = ALG::max(3, 5, TTDescCmp());
	ALG::pair<int, int> r = ALG::minmax(3, 5);
	out[4] = r.first * 10 + r.second;
	ALG::pair<int, int> r2 = ALG::minmax(5, 3, TTDescCmp());
	out[5] = r2.first * 10 + r2.second;
	return tt_digest(out, 6);
}

static int scen_minmax_element()
{
	int a[7] = {3, 1, 9, 1, 5, 9, 2};
	int out[10];
	out[0] = (int)(ALG::min_element(a, a + 7) - a);
	out[1] = (int)(ALG::max_element(a, a + 7) - a);
	ALG::pair<int *, int *> r = ALG::minmax_element(a, a + 7);
	out[2] = (int)(r.first - a);
	out[3] = (int)(r.second - a);
	out[4] = *ALG::min_element(a, a + 7, TTDescCmp());
	out[5] = *ALG::max_element(a, a + 7, TTDescCmp());
	ALG::pair<int *, int *> r2 = ALG::minmax_element(a, a + 7, TTDescCmp());
	out[6] = (int)(r2.first - a);
	out[7] = (int)(r2.second - a);
	out[8] = (int)(ALG::min_element(a, a) - a);
	out[9] = (int)(ALG::max_element(a, a) - a);
	return tt_digest(out, 10);
}

static int scen_lexicographical_compare()
{
	int a[3] = {1, 2, 3};
	int b[3] = {1, 2, 4};
	int c[2] = {1, 2};
	int out[6];
	out[0] = (int)ALG::lexicographical_compare(a, a + 3, b, b + 3);
	out[1] = (int)ALG::lexicographical_compare(b, b + 3, a, a + 3);
	out[2] = (int)ALG::lexicographical_compare(c, c + 2, a, a + 3);
	out[3] = (int)ALG::lexicographical_compare(a, a + 3, c, c + 2);
	out[4] = (int)ALG::lexicographical_compare(a, a + 3, a, a + 3);
	out[5] = (int)ALG::lexicographical_compare(c, c, a, a + 3);
	return tt_digest(out, 6);
}

static int scen_permutations()
{
	int a[4] = {1, 2, 3, 4};
	int out[16];
	int n = 0;
	for (int i = 0; i < 5; ++i)
	{
		out[n++] = (int)ALG::next_permutation(a, a + 4);
		out[n++] = a[0] * 1000 + a[1] * 100 + a[2] * 10 + a[3];
	}
	out[n++] = (int)ALG::next_permutation(a, a + 4); /* 回绕 */
	out[n++] = a[0] * 1000 + a[1] * 100 + a[2] * 10 + a[3];
	return tt_digest(out, n);
}

static int scen_search_family()
{
	int hay[8] = {1, 2, 3, 1, 2, 3, 1, 2};
	int needle[3] = {1, 2, 3};
	int out[10];
	out[0] = (int)(ALG::search(hay, hay + 8, needle, needle + 3) - hay);
	out[1] = (int)(ALG::search(hay, hay + 8, needle, needle + 3, TTEqMod()) - hay);
	out[2] = (int)(ALG::find_end(hay, hay + 8, needle, needle + 3) - hay);
	out[3] = (int)(ALG::find_end(hay, hay + 8, needle, needle + 3, TTEqMod()) -
	               hay);
	out[4] = (int)(ALG::search_n(hay, hay + 8, 2, 1) - hay);
	out[5] = (int)(ALG::search_n(hay, hay + 8, 2, 1, TTEqMod()) - hay);
	int set2[3] = {8, 9, 10};
	out[6] = (int)(ALG::find_first_of(hay, hay + 8, set2, set2 + 3) - hay);
	int dup[5] = {1, 2, 2, 3, 3};
	out[7] = (int)(ALG::adjacent_find(dup, dup + 5) - dup);
	out[8] = (int)(ALG::adjacent_find(dup, dup + 5, TTEqMod()) - dup);
	out[9] = (int)(ALG::find_if_not(dup, dup + 5, TTIsEven()) - dup);
	return tt_digest(out, 10);
}

static int scen_find_family()
{
	int a[6] = {1, 2, 3, 4, 5, 6};
	int out[8];
	out[0] = (int)(ALG::find(a, a + 6, 4) - a);
	out[1] = (int)(ALG::find(a, a + 6, 9) - a);
	out[2] = (int)(ALG::find_if(a, a + 6, TTIsEven()) - a);
	out[3] = (int)(ALG::count(a, a + 6, 2));
	out[4] = (int)(ALG::count_if(a, a + 6, TTIsEven()));
	int b[3] = {1, 2, 9};
	ALG::pair<int *, int *> m = ALG::mismatch(a, a + 6, b);
	out[5] = (int)(m.first - a) * 10 + (int)(m.second - b);
	out[6] = (int)ALG::equal(a, a + 3, b);
	out[7] = (int)ALG::equal(a, a + 6, b, b + 3);
	return tt_digest(out, 8);
}

static int scen_copy_family()
{
	int a[5] = {1, 2, 3, 4, 5};
	int b[5] = {0, 0, 0, 0, 0};
	ALG::copy(a, a + 5, b);
	int c[6] = {9, 9, 9, 9, 9, 9};
	ALG::copy_backward(a, a + 4, c + 6);
	int d[6] = {0, 0, 0, 0, 0, 0};
	ALG::copy_if(a, a + 5, d, TTIsEven());
	int e[5] = {0, 0, 0, 0, 0};
	ALG::copy_n(a, 3, e);
	int f[2] = {7, 8};
	ALG::move(a + 2, a + 4, f);
	int out[25];
	int n = 0;
	for (int i = 0; i < 5; ++i)
		out[n++] = b[i];
	for (int i = 0; i < 6; ++i)
		out[n++] = c[i];
	for (int i = 0; i < 3; ++i)
		out[n++] = d[i];
	for (int i = 0; i < 3; ++i)
		out[n++] = e[i];
	for (int i = 0; i < 2; ++i)
		out[n++] = f[i];
	return tt_digest(out, n);
}

static int scen_transform_fill_generate()
{
	int a[4] = {1, 2, 3, 4};
	int b[4] = {0, 0, 0, 0};
	ALG::transform(a, a + 4, b, TTDoubleOp());
	int c[4] = {10, 20, 30, 40};
	int d[4] = {0, 0, 0, 0};
	ALG::transform(a, a + 4, c, d, TTAddOp());
	int e[4] = {0, 0, 0, 0};
	ALG::fill(e, e + 4, 7);
	ALG::fill_n(e + 1, 2, 8);
	int f[4] = {0, 0, 0, 0};
	int state = 0;
	TTNextGen gen(&state);
	ALG::generate(f, f + 4, gen);
	int g[4] = {0, 0, 0, 0};
	int state2 = 10;
	TTNextGen gen2(&state2);
	ALG::generate_n(g, 3, gen2);
	int out[24];
	int n = 0;
	for (int i = 0; i < 4; ++i)
		out[n++] = b[i];
	for (int i = 0; i < 4; ++i)
		out[n++] = d[i];
	for (int i = 0; i < 4; ++i)
		out[n++] = e[i];
	for (int i = 0; i < 4; ++i)
		out[n++] = f[i];
	for (int i = 0; i < 4; ++i)
		out[n++] = g[i];
	return tt_digest(out, n);
}

static int scen_remove_family()
{
	int a[6] = {1, 2, 1, 3, 1, 4};
	int *end = ALG::remove(a, a + 6, 1);
	int b[6] = {0, 0, 0, 0, 0, 0};
	int *end2 = ALG::remove_copy(a, end, b, 99);
	int c[6] = {1, 2, 1, 3, 1, 4};
	int *end3 = ALG::remove_if(c, c + 6, TTIsEven());
	int out[12];
	int n = 0;
	for (int *it = a; it != end; ++it)
		out[n++] = *it;
	for (int *it = b; it != end2; ++it)
		out[n++] = *it;
	for (int *it = c; it != end3; ++it)
		out[n++] = *it;
	return tt_digest(out, n);
}

static int scen_unique_family()
{
	int a[8] = {1, 1, 2, 2, 2, 3, 1, 1};
	int *end = ALG::unique(a, a + 8);
	int b[8] = {0, 0, 0, 0, 0, 0, 0, 0};
	int *end2 = ALG::unique_copy(a, end, b);
	int c[5] = {1, 3, 2, 4, 5};
	int d[5] = {0, 0, 0, 0, 0};
	int *end3 = ALG::unique_copy(c, c + 5, d, TTEqMod());
	int out[16];
	int n = 0;
	for (int *it = a; it != end; ++it)
		out[n++] = *it;
	for (int *it = b; it != end2; ++it)
		out[n++] = *it;
	for (int *it = d; it != end3; ++it)
		out[n++] = *it;
	return tt_digest(out, n);
}

static int scen_reverse_rotate()
{
	int a[5] = {1, 2, 3, 4, 5};
	ALG::reverse(a, a + 5);
	int b[5] = {0, 0, 0, 0, 0};
	ALG::reverse_copy(a, a + 5, b);
	int c[5] = {1, 2, 3, 4, 5};
	ALG::rotate(c, c + 2, c + 5);
	int d[5] = {0, 0, 0, 0, 0};
	ALG::rotate_copy(c, c + 3, c + 5, d);
	int out[20];
	int n = 0;
	for (int i = 0; i < 5; ++i)
		out[n++] = a[i];
	for (int i = 0; i < 5; ++i)
		out[n++] = b[i];
	for (int i = 0; i < 5; ++i)
		out[n++] = c[i];
	for (int i = 0; i < 5; ++i)
		out[n++] = d[i];
	return tt_digest(out, n);
}

static int scen_partition_family()
{
	int a[6] = {1, 2, 3, 4, 5, 6};
	int *p = ALG::partition(a, a + 6, TTIsEven());
	int out[16];
	int n = 0;
	out[n++] = (int)(p - a);
	out[n++] = (int)ALG::is_partitioned(a, a + 6, TTIsEven());
	out[n++] = (int)(ALG::partition_point(a, a + 6, TTIsEven()) - a);
	int even[6] = {0, 0, 0, 0, 0, 0};
	int odd[6] = {0, 0, 0, 0, 0, 0};
	ALG::pair<int *, int *> ends =
	    ALG::partition_copy(a, a + 6, even, odd, TTIsEven());
	out[n++] = (int)(ends.first - even);
	out[n++] = (int)(ends.second - odd);
	int b[6] = {1, 2, 3, 4, 5, 6};
	int *sp = ALG::stable_partition(b, b + 6, TTIsEven());
	out[n++] = (int)(sp - b);
	for (int i = 0; i < 6; ++i)
		out[n++] = b[i];
	return tt_digest(out, n);
}

static int scen_is_sorted_heap()
{
	int a[5] = {1, 2, 3, 4, 5};
	int b[5] = {1, 3, 2, 4, 5};
	int h[5] = {9, 8, 7, 6, 5};
	int out[8];
	out[0] = (int)ALG::is_sorted(a, a + 5);
	out[1] = (int)ALG::is_sorted(b, b + 5);
	out[2] = (int)(ALG::is_sorted_until(b, b + 5) - b);
	out[3] = (int)ALG::is_heap(h, h + 5);
	out[4] = (int)(ALG::is_heap_until(b, b + 5) - b);
	int hp[5] = {9, 8, 7, 10, 6};
	out[5] = (int)(ALG::is_heap_until(hp, hp + 5) - hp);
	out[6] = (int)ALG::is_sorted(a, a + 5, TTDescCmp());
	out[7] = (int)ALG::is_heap(h, h + 5, TTDescCmp());
	return tt_digest(out, 8);
}

static int scen_equal_mismatch_4iter()
{
	int a[4] = {1, 2, 3, 4};
	int b[4] = {1, 2, 9, 4};
	int c[2] = {1, 2};
	int out[6];
	ALG::pair<int *, int *> m = ALG::mismatch(a, a + 4, c, c + 2);
	out[0] = (int)(m.first - a) * 10 + (int)(m.second - c);
	ALG::pair<int *, int *> m2 = ALG::mismatch(a, a + 4, b, b + 4, TTEqMod());
	out[1] = (int)(m2.first - a);
	out[2] = (int)ALG::equal(a, a + 4, b, b + 4);
	out[3] = (int)ALG::equal(a, a + 4, c, c + 2);
	out[4] = (int)ALG::equal(a, a + 4, b, b + 4, TTEqMod());
	out[5] = (int)ALG::equal(a, a + 4, a, a + 4);
	return tt_digest(out, 6);
}

static int scen_is_permutation()
{
	int a[4] = {1, 2, 3, 4};
	int perm[4] = {3, 1, 4, 2};
	int other[4] = {1, 2, 3, 5};
	int dup[4] = {1, 1, 2, 3};
	int out[6];
	out[0] = (int)ALG::is_permutation(a, a + 4, perm);
	out[1] = (int)ALG::is_permutation(a, a + 4, other);
	out[2] = (int)ALG::is_permutation(a, a + 4, perm, perm + 4);
	out[3] = (int)ALG::is_permutation(a, a + 4, other, other + 4);
	out[4] = (int)ALG::is_permutation(dup, dup + 4, dup, dup + 4);
	int neg[4] = {-1, -2, -3, -4};
	out[5] = (int)ALG::is_permutation(a, a + 4, neg, neg + 4, TTAbsEq());
	return tt_digest(out, 6);
}

static int scen_numeric_family()
{
	int a[5] = {1, 2, 3, 4, 5};
	int out[32];
	int n = 0;
	out[n++] = ALG::accumulate(a, a + 5, 0);
	out[n++] = ALG::accumulate(a, a + 5, 1, TTMulOp());
	out[n++] = ALG::inner_product(a, a + 5, a, 0);
	out[n++] = ALG::inner_product(a, a + 5, a, 0, TTAddOp(), TTMulOp());
	int ps[5] = {0, 0, 0, 0, 0};
	ALG::partial_sum(a, a + 5, ps);
	for (int i = 0; i < 5; ++i)
		out[n++] = ps[i];
	int ps2[4] = {0, 0, 0, 0};
	ALG::partial_sum(a, a + 4, ps2, TTMulOp());
	for (int i = 0; i < 4; ++i)
		out[n++] = ps2[i];
	int ad[5] = {0, 0, 0, 0, 0};
	ALG::adjacent_difference(a, a + 5, ad);
	for (int i = 0; i < 5; ++i)
		out[n++] = ad[i];
	int iota_buf[4] = {0, 0, 0, 0};
	ALG::iota(iota_buf, iota_buf + 4, 7);
	for (int i = 0; i < 4; ++i)
		out[n++] = iota_buf[i];
	return tt_digest(out, n);
}
