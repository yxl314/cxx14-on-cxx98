#ifndef CXX14_TESTS_UMBRELLA_ORDER_CONTRACT_HPP
#define CXX14_TESTS_UMBRELLA_ORDER_CONTRACT_HPP 1

/* ===========================================================================
 * 伞头「包含顺序无关」共享断言（cxx14 伞头模块 task-63）。
 *
 * 三个不同 include 顺序的 TU（order_canonical / order_reverse / order_umbrella）
 * 各自调用本函数：返回位掩码，0 = 全部跨模块不变量成立。任一位非 0 说明
 * 「先 include A 再 B」与「先 B 再 A」在宏/命名空间层面产生了差异。
 *
 * 本文件为纯 C++98 语法资产（oracle/ 路径白名单），只被测试 TU include；
 * 调用方必须已经把 17 个聚合头（或伞头）include 完毕。
 * =========================================================================== */

namespace cxx14_order_contract
{

/* bit 0: type_traits */
inline int check_type_traits()
{
	int bad = 0;
	if (!cxx14::is_same<int, int>::value) bad |= 1;
	if (cxx14::is_same<int, long>::value) bad |= 2;
	if (!cxx14::is_same<cxx14::remove_const<const int>::type, int>::value) bad |= 4;
	return bad;
}

/* bit 1: move + utility（tag 载体 / pair / tuple 接口） */
inline int check_move_utility()
{
	int bad = 0;
	int i = 5;
	if (cxx14::move(i) != 5) bad |= 1;
	cxx14::pair<int, long> p = cxx14::make_pair(1, 2L);
	if (p.first != 1 || p.second != 2L) bad |= 2;
	if (cxx14::get<0>(p) != 1 || cxx14::get<1>(p) != 2L) bad |= 4;
	if ((std::size_t)cxx14::tuple_size<cxx14::pair<int, long> >::value != 2) bad |= 8;
	if ((std::size_t)cxx14::tuple_size<cxx14::make_index_sequence<3>::type>::value != 3) bad |= 16;
	return bad;
}

/* bit 2: variadic + tuple（类型表 / 构造 / tuple 取值） */
inline int check_variadic_tuple()
{
	int bad = 0;
	typedef CXX14_TYPELIST_2(int, char) tl;
	if ((std::size_t)cxx14::tuple_size<tl>::value != 2) bad |= 1;
	if (!cxx14::contains<tl, char>::value) bad |= 2;
	cxx14::tuple<int, char> t(1, 'a');
	if (cxx14::get<0>(t) != 1 || cxx14::get<1>(t) != 'a') bad |= 4;
	return bad;
}

/* bit 3: functional + container（函数对象 / 哈希 / 容器） */
inline int check_functional_container()
{
	int bad = 0;
	if (!cxx14::less<int>()(1, 2)) bad |= 1;
	cxx14::vector<int> v;
	v.push_back(2);
	v.push_back(1);
	if (v.size() != 2) bad |= 2;
	cxx14::map<int, int> m;
	m.insert(cxx14::make_pair(1, 10));
	if (m.find(1) == m.end() || m.find(1)->second != 10) bad |= 4;
	/* 指针 hash：BUG-CXX14-003（单头自足）回归面，顺序无关时也必须可用 */
	int x = 0;
	if (cxx14::hash<int *>()(&x) != cxx14::hash<int *>()(&x)) bad |= 8;
	return bad;
}

/* bit 4: smart_ptr + memory */
inline int check_smart_memory()
{
	int bad = 0;
	cxx14::shared_ptr<int> sp = cxx14::make_shared<int>(3);
	if (!sp || *sp != 3) bad |= 1;
	if (sp.use_count() != 1) bad |= 2;
	cxx14::unique_ptr<int> up(new int(4));
	if (!up || *up != 4) bad |= 4;
	int v = 9;
	if (cxx14::addressof(v) != &v) bad |= 8;
	return bad;
}

/* bit 5: algorithm + iterator */
inline int check_algorithm_iterator()
{
	int bad = 0;
	int a[3] = { 3, 1, 2 };
	cxx14::sort(a, a + 3);
	if (a[0] != 1 || a[1] != 2 || a[2] != 3) bad |= 1;
	if (cxx14::count(a, a + 3, 2) != 1) bad |= 2;
	if ((std::size_t)cxx14::distance(a, a + 3) != 3) bad |= 4;
	if (*cxx14::next(a, 1) != 2) bad |= 8;
	return bad;
}

/* bit 6: bitset + typeindex + error */
inline int check_bitset_typeindex_error()
{
	int bad = 0;
	cxx14::bitset<8> bs(3);
	if (bs.count() != 2) bad |= 1;
	cxx14::type_index ti1(typeid(int));
	cxx14::type_index ti2(typeid(int));
	if (!(ti1 == ti2)) bad |= 2;
	cxx14::error_code ec;
	if (ec) bad |= 4;
	return bad;
}

/* bit 7: chrono + atomic */
inline int check_chrono_atomic()
{
	int bad = 0;
	cxx14::chrono::milliseconds ms(1500);
	if (cxx14::chrono::duration_cast<cxx14::chrono::seconds>(ms).count() != 1) bad |= 1;
	cxx14::atomic<int> a(1);
	a.fetch_add(2);
	if (a.load() != 3) bad |= 2;
	return bad;
}

/* bit 8: concurrency（线程设施名字可达；只做确定性断言，不创建线程） */
inline int check_concurrency()
{
	int bad = 0;
	cxx14::thread::id id;
	(void)id;
	cxx14::mutex m;
	cxx14::lock_guard<cxx14::mutex> g(m);
	if (cxx14::this_thread::get_id() != cxx14::this_thread::get_id()) bad |= 1;
	return bad;
}

/* 汇总：0 = 全部通过。 */
inline int umbrella_order_contract_mask()
{
	return check_type_traits()               /* bit 0-2 */
	       | (check_move_utility() << 3)         /* bit 3-7 */
	       | (check_variadic_tuple() << 8)       /* bit 8-10 */
	       | (check_functional_container() << 11) /* bit 11-14 */
	       | (check_smart_memory() << 15)        /* bit 15-18 */
	       | (check_algorithm_iterator() << 19)  /* bit 19-22 */
	       | (check_bitset_typeindex_error() << 23) /* bit 23-25 */
	       | (check_chrono_atomic() << 26)       /* bit 26-27 */
	       | (check_concurrency() << 28);        /* bit 28 */
}

} // namespace cxx14_order_contract

#endif /* CXX14_TESTS_UMBRELLA_ORDER_CONTRACT_HPP */
