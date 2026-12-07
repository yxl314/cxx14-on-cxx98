#ifndef CXX14_TESTS_SEQUENCE_ORACLE_CASES_HPP
#define CXX14_TESTS_SEQUENCE_ORACLE_CASES_HPP 1

/* ===========================================================================
 * sequence_oracle_cases.hpp —— 序列容器 oracle 双标准差分共享用例表。
 *
 * 机制（docs/test-spec.md §3）：
 *   - 被测侧：sequence_oracle_test.cpp（-std=c++98，cxx14:: 容器）
 *   - 参考侧：oracle/sequence_oracle_stdref.cpp（-std=c++14，std:: 容器）
 *   - 两侧各自求值同一张用例表（宏 SEQ_ORACLE_CASE_LIST(NS)，NS 为命名空间），
 *     运行期逐项比较 {name, value}。
 *
 * 本文件必须是 **C++98 可编译**语法；辅助函数模板对两侧容器通用
 * （只用 C++14 标准公开成员函数，不依赖 tag/移动等 C++98 独有扩展）。
 *
 * 期望值 100% 一致（A 类等价）；B 类边界（tag 移动、emplace 定长上限、
 * initializer_list）不进入 oracle，由 gtest 契约用例单独覆盖。
 * =========================================================================== */

struct SEQ_ORACLE_CASE
{
	const char *name;
	int value;
};

extern "C" const SEQ_ORACLE_CASE *seq_oracle_std_cases(void);
extern "C" int seq_oracle_std_count(void);

/* ----------------------------------------------------------------------------
 * 通用辅助：所有函数模板只用两侧都提供的 C++14 公开接口。
 * ------------------------------------------------------------------------- */
struct SeqIsEven
{
	bool operator()(int __x) const { return (__x % 2) == 0; }
};

template <typename _Iter>
int seq_sum(_Iter __first, _Iter __last)
{
	int __s = 0;
	for (; __first != __last; ++__first)
		__s += (int)(*__first);
	return __s;
}

template <typename _Container>
int seq_size(const _Container &__c)
{
	return (int)__c.size();
}

/* ---- vector / deque 共用：push_back 序列 ---- */
template <typename _Vec>
int seq_push_back_sum()
{
	_Vec __v;
	for (int __i = 1; __i <= 5; ++__i)
		__v.push_back(__i);
	return seq_sum(__v.begin(), __v.end());
}

template <typename _Vec>
int seq_front_back()
{
	_Vec __v;
	for (int __i = 1; __i <= 4; ++__i)
		__v.push_back(__i * 10);
	return (int)__v.front() * 100 + (int)__v.back();
}

template <typename _Vec>
int seq_insert_erase_mid()
{
	_Vec __v;
	for (int __i = 1; __i <= 5; ++__i)
		__v.push_back(__i);
	__v.insert(__v.begin() + 2, 99); /* 1 2 99 3 4 5 */
	__v.erase(__v.begin() + 1);      /* 1 99 3 4 5 */
	__v.erase(__v.begin() + 2, __v.begin() + 4); /* 1 99 5 */
	return seq_sum(__v.begin(), __v.end()) * 10 + (int)__v.size();
}

template <typename _Vec>
int seq_resize()
{
	_Vec __v;
	__v.resize(4, 2);
	__v.resize(6);      /* 默认插入 0 */
	__v.resize(3);
	return seq_sum(__v.begin(), __v.end()) * 10 + (int)__v.size();
}

template <typename _Vec>
int seq_assign_fill()
{
	_Vec __v(2, 1);
	__v.assign(5u, 3);
	__v.assign(2u, 7);
	return seq_sum(__v.begin(), __v.end()) * 10 + (int)__v.size();
}

template <typename _Vec>
int seq_assign_range()
{
	int __a[3] = {4, 5, 6};
	_Vec __v(1, 0);
	__v.assign(__a, __a + 3);
	return seq_sum(__v.begin(), __v.end()) * 10 + (int)__v.size();
}

template <typename _Vec>
int seq_reverse_sum()
{
	_Vec __v;
	for (int __i = 1; __i <= 4; ++__i)
		__v.push_back(__i);
	return seq_sum(__v.rbegin(), __v.rend());
}

template <typename _Vec>
int seq_compare_mask()
{
	_Vec __a(3, 1);
	_Vec __b(3, 1);
	_Vec __c(2, 1);
	return ((__a == __b) ? 1 : 0) | ((__a != __b) ? 2 : 0) |
	       ((__c < __a) ? 4 : 0) | ((__a >= __b) ? 8 : 0) |
	       ((__a > __c) ? 16 : 0) | ((__c <= __a) ? 32 : 0);
}

template <typename _Vec>
int seq_swap_and_shrink()
{
	_Vec __a(3, 1);
	_Vec __b(2, 9);
	__a.swap(__b);
	__b.shrink_to_fit();
	return seq_sum(__a.begin(), __a.end()) * 100 +
	       seq_sum(__b.begin(), __b.end()) * 10 + (int)__b.size();
}

template <typename _Vec>
int seq_iter_diff()
{
	_Vec __v(7, 5);
	return (int)(__v.end() - __v.begin()) * 10 +
	       (int)(__v.cend() - __v.cbegin());
}

/* ---- deque 专属 ---- */
template <typename _Deq>
int seq_deq_two_ends()
{
	_Deq __d;
	for (int __i = 1; __i <= 3; ++__i)
		__d.push_back(__i);
	for (int __i = 1; __i <= 2; ++__i)
		__d.push_front(-__i);
	/* -2 -1 1 2 3 */
	__d.pop_front();
	__d.pop_back(); /* -1 1 2 */
	return seq_sum(__d.begin(), __d.end()) * 10 + (int)__d.front() * 100 +
	       (int)__d.back();
}

template <typename _Deq>
int seq_deq_index()
{
	_Deq __d;
	for (int __i = 0; __i < 10; ++__i)
		__d.push_back(__i * __i);
	return (int)__d[3] * 1000 + (int)__d[9] * 10 + (int)__d.size();
}

/* ---- list（双向链表）---- */
template <typename _List>
int seq_list_modifiers()
{
	_List __l;
	for (int __i = 1; __i <= 4; ++__i)
		__l.push_back(__i);
	__l.push_front(0);                 /* 0 1 2 3 4 */
	__l.insert(++__l.begin(), 9);      /* 0 9 1 2 3 4 */
	__l.erase(++ ++__l.begin());       /* 0 9 2 3 4 */
	__l.pop_front();                   /* 9 2 3 4 */
	__l.pop_back();                    /* 9 2 3 */
	return seq_sum(__l.begin(), __l.end()) * 10 + (int)__l.front() * 100 +
	       (int)__l.back();
}

template <typename _List>
int seq_list_splice()
{
	int __a[3] = {1, 2, 3};
	int __b[2] = {4, 5};
	_List __x(__a, __a + 3), __y(__b, __b + 2);
	__x.splice(__x.begin(), __y);            /* 4 5 1 2 3 */
	_List __z(__b, __b + 2);
	__x.splice(__x.end(), __z, __z.begin()); /* 尾部 +4 */
	_List __w(__b, __b + 2);
	__x.splice(__x.begin(), __w, __w.begin(), __w.end()); /* 首部 +4 5 */
	return seq_sum(__x.begin(), __x.end()) * 10 + (int)__x.size() +
	       (int)__y.size() * 1000 + (int)__z.size() * 10000 +
	       (int)__w.size() * 100000;
}

template <typename _List>
int seq_list_ops()
{
	int __a[6] = {3, 1, 2, 2, 4, 1};
	_List __l(__a, __a + 6);
	__l.sort();      /* 1 1 2 2 3 4 */
	__l.unique();    /* 1 2 3 4 */
	__l.reverse();   /* 4 3 2 1 */
	__l.remove(2);   /* 4 3 1 */
	__l.remove_if(SeqIsEven());
	return seq_sum(__l.begin(), __l.end()) * 10 + (int)__l.size();
}

template <typename _List>
int seq_list_merge()
{
	int __a[3] = {1, 4, 7};
	int __b[3] = {2, 5, 8};
	_List __x(__a, __a + 3), __y(__b, __b + 3);
	__x.merge(__y);
	return seq_sum(__x.begin(), __x.end()) * 10 + (int)__x.size() +
	       (int)__y.size() * 1000;
}

/* ---- forward_list（单向链表）---- */
template <typename _Flist>
int seq_fl_count(const _Flist &__l)
{
	int __n = 0;
	for (typename _Flist::const_iterator __it = __l.begin(); __it != __l.end(); ++__it)
		++__n;
	return __n;
}

template <typename _Flist>
int seq_flist_modifiers()
{
	_Flist __l;
	for (int __i = 1; __i <= 3; ++__i)
		__l.push_front(__i); /* 3 2 1 */
	__l.insert_after(__l.before_begin(), 9); /* 9 3 2 1 */
	__l.erase_after(__l.begin());            /* 9 2 1 */
	__l.pop_front();                         /* 2 1 */
	return seq_sum(__l.begin(), __l.end()) * 10 + (int)__l.front();
}

template <typename _Flist>
int seq_flist_splice()
{
	int __a[3] = {1, 2, 3};
	int __b[2] = {4, 5};
	_Flist __x(__a, __a + 3), __y(__b, __b + 2);
	__x.splice_after(__x.before_begin(), __y);          /* 4 5 1 2 3 */
	_Flist __z(__b, __b + 2);
	__x.splice_after(__x.begin(), __z, __z.begin());    /* 4 5 1 5 2 3 */
	return seq_sum(__x.begin(), __x.end()) * 10 + seq_fl_count(__x) +
	       seq_fl_count(__y) * 1000 + seq_fl_count(__z) * 10000;
}

template <typename _Flist>
int seq_flist_ops()
{
	int __a[6] = {3, 1, 2, 2, 4, 1};
	_Flist __l(__a, __a + 6);
	__l.sort();      /* 1 1 2 2 3 4 */
	__l.unique();    /* 1 2 3 4 */
	__l.reverse();   /* 4 3 2 1 */
	__l.remove(2);   /* 4 3 1 */
	__l.remove_if(SeqIsEven());
	return seq_sum(__l.begin(), __l.end()) * 10 + seq_fl_count(__l);
}

template <typename _Flist>
int seq_flist_merge()
{
	int __a[3] = {1, 4, 7};
	int __b[3] = {2, 5, 8};
	_Flist __x(__a, __a + 3), __y(__b, __b + 3);
	__x.merge(__y);
	return seq_sum(__x.begin(), __x.end()) * 10 + seq_fl_count(__x) * 1000 +
	       (int)__y.empty() * 10000;
}

template <typename _Flist>
int seq_flist_assign()
{
	int __a[5] = {1, 2, 3, 4, 5};
	_Flist __l;
	__l.assign(__a, __a + 5);
	__l.assign(__a, __a + 2);
	__l.assign(3u, 8);
	return seq_sum(__l.begin(), __l.end()) * 10 + seq_fl_count(__l);
}

/* ---- array（定长聚合）---- */
template <typename _Arr>
int seq_arr_surface()
{
	_Arr __a = {{1, 2, 3}};
	__a.fill(4);
	__a[1] = 7;
	return (int)__a.size() * 1000 + (int)__a.front() * 100 +
	       (int)__a.back() * 10 + (int)__a[1] +
	       (int)(__a.data() - &__a[0]) + (int)__a.empty();
}

template <typename _Arr>
int seq_arr_compare_mask()
{
	_Arr __a = {{1, 2, 3}};
	_Arr __b = {{1, 2, 3}};
	_Arr __c = {{1, 2, 4}};
	return ((__a == __b) ? 1 : 0) | ((__a != __c) ? 2 : 0) |
	       ((__c > __a) ? 4 : 0) | ((__a < __c) ? 8 : 0) |
	       ((__a <= __b) ? 16 : 0) | ((__c >= __a) ? 32 : 0);
}

/* ---- vector<bool> 代理 ---- */
template <typename _BVec>
int seq_bvec_surface()
{
	_BVec __v;
	for (int __i = 0; __i < 6; ++__i)
		__v.push_back((__i % 2) == 0);
	__v[1] = true;
	__v[2].flip();
	__v.flip();
	__v.insert(__v.begin() + 1, 2u, true);
	return seq_sum(__v.begin(), __v.end()) * 10 + (int)__v.size();
}

template <typename _BVec>
int seq_bvec_resize_assign()
{
	_BVec __v(3, false);
	__v.resize(6, true);
	__v.assign(4u, true);
	__v.assign(2u, false);
	return seq_sum(__v.begin(), __v.end()) * 10 + (int)__v.size();
}


/* ----------------------------------------------------------------------------
 * 用例清单：两侧用同一份清单，仅命名空间前缀不同。
 * 每个表达式外层括号是宏参数逗号保护（array<int, 3> 的逗号）。
 * ------------------------------------------------------------------------- */
#define SEQ_ORACLE_CASE_LIST(NS) \
	SEQ_ORACLE_CASE(vec_pushback_sum, (seq_push_back_sum<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_front_back, (seq_front_back<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_insert_erase_mid, (seq_insert_erase_mid<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_resize, (seq_resize<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_assign_fill, (seq_assign_fill<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_assign_range, (seq_assign_range<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_reverse_sum, (seq_reverse_sum<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_compare_mask, (seq_compare_mask<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_swap_shrink, (seq_swap_and_shrink<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(vec_iter_diff, (seq_iter_diff<NS::vector<int> >())) \
	SEQ_ORACLE_CASE(deq_pushback_sum, (seq_push_back_sum<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_front_back, (seq_front_back<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_insert_erase_mid, (seq_insert_erase_mid<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_resize, (seq_resize<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_assign_fill, (seq_assign_fill<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_assign_range, (seq_assign_range<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_reverse_sum, (seq_reverse_sum<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_compare_mask, (seq_compare_mask<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_swap_shrink, (seq_swap_and_shrink<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_iter_diff, (seq_iter_diff<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_two_ends, (seq_deq_two_ends<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(deq_index, (seq_deq_index<NS::deque<int> >())) \
	SEQ_ORACLE_CASE(list_modifiers, (seq_list_modifiers<NS::list<int> >())) \
	SEQ_ORACLE_CASE(list_splice, (seq_list_splice<NS::list<int> >())) \
	SEQ_ORACLE_CASE(list_ops, (seq_list_ops<NS::list<int> >())) \
	SEQ_ORACLE_CASE(list_merge, (seq_list_merge<NS::list<int> >())) \
	SEQ_ORACLE_CASE(list_compare_mask, (seq_compare_mask<NS::list<int> >())) \
	SEQ_ORACLE_CASE(flist_modifiers, (seq_flist_modifiers<NS::forward_list<int> >())) \
	SEQ_ORACLE_CASE(flist_splice, (seq_flist_splice<NS::forward_list<int> >())) \
	SEQ_ORACLE_CASE(flist_ops, (seq_flist_ops<NS::forward_list<int> >())) \
	SEQ_ORACLE_CASE(flist_merge, (seq_flist_merge<NS::forward_list<int> >())) \
	SEQ_ORACLE_CASE(flist_assign, (seq_flist_assign<NS::forward_list<int> >())) \
	SEQ_ORACLE_CASE(arr_surface, (seq_arr_surface<NS::array<int, 3> >())) \
	SEQ_ORACLE_CASE(arr_compare_mask, (seq_arr_compare_mask<NS::array<int, 3> >())) \
	SEQ_ORACLE_CASE(bvec_surface, (seq_bvec_surface<NS::vector<bool> >())) \
	SEQ_ORACLE_CASE(bvec_resize_assign, (seq_bvec_resize_assign<NS::vector<bool> >()))

#endif /* CXX14_TESTS_SEQUENCE_ORACLE_CASES_HPP */
