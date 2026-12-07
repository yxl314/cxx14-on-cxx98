#ifndef CXX14_TESTS_UMBRELLA_CASES_HPP
#define CXX14_TESTS_UMBRELLA_CASES_HPP 1

/* task-163（ODR 卫生）：**用例函数**改 static inline（TU 内链接）。两侧 TU 以不同
 * 侧别名（cxx14/std、ct:: 等）实例化同一头 → 用例函数同名不同体，全局 inline
 * 违反 ODR 且判定受链接顺序/内联影响（tuple_core 同模式）。**本文件内的共享
 * 计数/辅助设施保持 inline**（同名同体、函数内 static 跨 TU 共用是设计语义），
 * 不在此列；避免把「共用计数」误改成每 TU 一份。*/

/* ===========================================================================
 * 伞头聚合导出 · 双标准差分共享用例（cxx14 伞头模块 task-63）。
 *
 * 两侧同一份用例代码（本文件，纯 C++98 语法）：
 *   被测侧：umbrella_oracle_test.cpp  （-std=c++98，namespace UMB = cxx14）
 *   参考侧：oracle/umbrella_stdref.cpp（-std=c++14，namespace UMB = std）
 * 调用方在 include 本文件**之前**定义 `namespace UMB = ...;`（并为 std 侧
 * include 对应标准头）。两侧各自把用例表求值为 {name, int} 数组，运行期逐项
 * 比对 → 证明伞头聚合导出的公开面与 std 聚合头语义等价。
 *
 * 本文件禁止出现 C++11 及以上语法（被测侧 TU 是 C++98）。
 * =========================================================================== */

#include <typeinfo>

struct UMB_ORACLE_CASE
{
	const char *name;
	int value;
};

extern "C" const UMB_ORACLE_CASE *umb_oracle_std_cases(void);
extern "C" int umb_oracle_std_count(void);

/* ---- type_traits ---- */
static inline int umb_tt_is_same_int_int() { return (int)UMB::is_same<int, int>::value; }
static inline int umb_tt_is_same_int_long() { return (int)UMB::is_same<int, long>::value; }
static inline int umb_tt_remove_const()
{
	return (int)UMB::is_same<UMB::remove_const<const int>::type, int>::value;
}
static inline int umb_tt_decay_array()
{
	return (int)UMB::is_same<UMB::decay<int[3]>::type, int *>::value;
}
static inline int umb_tt_is_pointer_int() { return (int)UMB::is_pointer<int>::value; }
static inline int umb_tt_is_pointer_int_ptr() { return (int)UMB::is_pointer<int *>::value; }

/* ---- move（平凡值：C++14 std::move / cxx14::move 均返回可转换值） ---- */
static inline int umb_move_trivial()
{
	int x = 5;
	int y = (int)UMB::move(x);
	return y;
}

/* ---- utility：pair / make_pair / get / tuple_size ---- */
static inline int umb_utility_pair_first() { return UMB::make_pair(3, 4L).first; }
static inline int umb_utility_pair_second() { return (int)UMB::make_pair(3, 4L).second; }
static inline int umb_utility_pair_get0() { return (int)UMB::get<0>(UMB::make_pair(3, 4L)); }
static inline int umb_utility_pair_size()
{
	return (int)UMB::tuple_size<UMB::pair<int, long> >::value;
}
static inline int umb_utility_pair_eq()
{
	return (int)(UMB::make_pair(1, 2) == UMB::make_pair(1, 2));
}
static inline int umb_utility_pair_lt()
{
	return (int)(UMB::make_pair(1, 2) < UMB::make_pair(1, 3));
}
static inline int umb_utility_exchange()
{
	int x = 5;
	int old = (int)UMB::exchange(x, 9);
	return old * 10 + x;
}

/* ---- tuple ---- */
static inline int umb_tuple_get0()
{
	UMB::tuple<int, char, long> t(1, 'a', 2L);
	return (int)UMB::get<0>(t);
}
static inline int umb_tuple_size()
{
	return (int)UMB::tuple_size<UMB::tuple<int, char, long> >::value;
}
static inline int umb_tuple_tie_roundtrip()
{
	UMB::tuple<int, char> t = UMB::make_tuple(4, 'b');
	int x = 0;
	char c = 0;
	UMB::tie(x, c) = t;
	return x * 10 + c;
}
static inline int umb_tuple_cat_get0()
{
	UMB::tuple<int, char> t = UMB::tuple_cat(UMB::make_tuple(7), UMB::make_tuple('z'));
	return (int)UMB::get<0>(t);
}

/* ---- functional ---- */
static inline int umb_functional_less() { return (int)UMB::less<int>()(1, 2); }
static inline int umb_functional_plus() { return UMB::plus<int>()(2, 3); }
static inline int umb_functional_hash_stable()
{
	return (int)(UMB::hash<int>()(42) == UMB::hash<int>()(42));
}

/* functional：hash 稳定性差分（跨标准库语义）
 * C++ 标准不规定整型 hash 的**具体数值**（libstdc++ identity、MSVC 另行扰动），
 * 故双标准差分只能比较「std 与 cxx14 都应满足的语义」：同一值两次 hash 相等、
 * 等值输入 hash 相等；不能比较跨实现的数值本身（否则 MSVC oracle 必红）。 */
static inline int umb_functional_hash_long_7()
{
	return (int)(UMB::hash<long>()(7L) == UMB::hash<long>()(7L));
}
static inline int umb_functional_hash_int_42()
{
	return (int)(UMB::hash<int>()(42) == UMB::hash<int>()(42));
}
static inline int umb_functional_hash_long_0()
{
	return (int)(UMB::hash<long>()(0L) == UMB::hash<long>()(0L));
}

/* ---- container + algorithm + iterator ---- */
static inline int umb_container_vector_size()
{
	UMB::vector<int> v;
	v.push_back(1);
	v.push_back(2);
	return (int)v.size();
}
static inline int umb_container_map_find()
{
	UMB::map<int, int> m;
	m.insert(UMB::make_pair(1, 10));
	UMB::map<int, int>::const_iterator it = m.find(1);
	return it == m.end() ? -1 : it->second;
}
static inline int umb_algorithm_sort_first()
{
	int a[3] = { 3, 1, 2 };
	UMB::sort(a, a + 3);
	return a[0];
}
static inline int umb_algorithm_count()
{
	int a[3] = { 3, 1, 3 };
	return (int)UMB::count(a, a + 3, 3);
}
static inline int umb_iterator_distance()
{
	int a[3] = { 1, 2, 3 };
	return (int)UMB::distance(a, a + 3);
}
static inline int umb_iterator_next_value()
{
	int a[3] = { 1, 2, 3 };
	return *UMB::next(a, 1);
}

/* ---- bitset / typeindex / error ---- */
static inline int umb_bitset_count()
{
	UMB::bitset<8> bs(3);
	return (int)bs.count();
}
static inline int umb_bitset_to_ulong()
{
	UMB::bitset<8> bs(3);
	bs.set(2);
	return (int)bs.to_ulong();
}
static inline int umb_typeindex_eq()
{
	UMB::type_index a(typeid(int));
	UMB::type_index b(typeid(int));
	return (int)(a == b);
}
static inline int umb_typeindex_name_nonnull()
{
	UMB::type_index a(typeid(int));
	return a.name() == 0 ? 0 : 1;
}
static inline int umb_error_code_bool()
{
	UMB::error_code ec;
	return ec ? 1 : 0; /* explicit operator bool：上下文转换 */
}

/* ---- chrono / atomic / smart_ptr / memory ---- */
static inline int umb_chrono_seconds()
{
	UMB::chrono::milliseconds ms(1500);
	return (int)UMB::chrono::duration_cast<UMB::chrono::seconds>(ms).count();
}
static inline int umb_ratio_num() { return (int)UMB::ratio<2, 4>::num; }
static inline int umb_ratio_den() { return (int)UMB::ratio<2, 4>::den; }
static inline int umb_atomic_fetch_add()
{
	UMB::atomic<int> a(1);
	return a.fetch_add(2) + a.load();
}
static inline int umb_smart_shared_value()
{
	UMB::shared_ptr<int> p = UMB::make_shared<int>(3);
	return *p;
}
static inline int umb_memory_addressof()
{
	int x = 7;
	return UMB::addressof(x) == &x ? 1 : 0;
}

#endif /* CXX14_TESTS_UMBRELLA_CASES_HPP */
