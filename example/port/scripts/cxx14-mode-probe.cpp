/* ===========================================================================
 * cxx14 C++14 模式自证探针（port/infra task-3）
 *
 * 目的：证明「消费方继续用 -std=c++14 编译」时，本库公开面
 * （<cxx14/cxx14.hpp> 伞头 + 17 个公开模块的代表性典型用法）在
 *   g++/clang++ -std=c++14 -Wall -Wextra -pedantic
 * 下 0 warning、0 error，且运行期基本语义自洽。
 *
 * 覆盖 17 个公开模块（伞头聚合导出契约）：
 *   type_traits / move / variadic / atomic / error / tuple / utility /
 *   functional / bitset / typeindex / chrono / concurrency / iterator /
 *   container / smart_ptr / memory / algorithm
 * 外加 version.hpp 的编译期版本宏。
 *
 * 边界（有意为之，非缺失）：
 *   - 本库 T1 单序政策删除了 memory_order 类型与全部 *_explicit 接口，
 *     故 atomic 探针只用实际存在的 API（load/store/fetch_add/CAS/flag）；
 *     真实消费方（如 ConcurrentQueue 移植）同样按此口径适配。
 *   - container 探针只做「容器作为被测数据」的常规用法（与 README §2 一致）。
 *   - std::vector/string 等宿主容器保留（README §2「保留宿主」），不在本探针
 *     替换清单内。
 *
 * 编译（脚本 cxx14-mode-probe.sh 固化）：
 *   g++     -std=c++14 -Wall -Wextra -pedantic -I<repo>/include -pthread probe.cpp -o probe
 *   clang++ -std=c++14 -Wall -Wextra -pedantic -I<repo>/include -pthread probe.cpp -o probe
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <cstddef>
#include <cstdio>
#include <typeinfo>

namespace
{

int g_checks = 0;
int g_failures = 0;

#define CHECK(...)                                                           \
	do                                                                       \
	{                                                                        \
		++g_checks;                                                          \
		if (!(__VA_ARGS__))                                                  \
		{                                                                    \
			++g_failures;                                                    \
			(void)std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,          \
			                  #__VA_ARGS__);                                    \
		}                                                                    \
	} while (0)

/* ---------------- 02 version：编译期版本宏 ---------------- */
void probe_version()
{
	static_assert(CXX14_VERSION_ATLEAST(8, 0, 0), "version >= 8.0.0");
	static_assert(CXX14_VERSION >= 80300, "encoded version");
	CHECK(CXX14_VERSION_MAJOR == 8);
	CHECK(CXX14_VERSION_ENCODE(8, 3, 0) == CXX14_VERSION);
	CHECK(sizeof(CXX14_VERSION_STRING) > 1);
}

/* ---------------- 03 type_traits ---------------- */
struct tt_base
{
};
struct tt_derived : tt_base
{
};

void probe_type_traits()
{
	CHECK((cxx14::is_same<int, int>::value));
	CHECK(!(cxx14::is_same<int, long>::value));
	CHECK((cxx14::is_integral<int>::value));
	CHECK(!(cxx14::is_integral<double>::value));
	CHECK((cxx14::is_base_of<tt_base, tt_derived>::value));
	CHECK((cxx14::is_same<cxx14::remove_const<const int>::type, int>::value));
	CHECK((cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value));
	CHECK((cxx14::is_same<cxx14::make_signed<unsigned>::type, int>::value));
	CHECK((cxx14::alignment_of<double>::value >= 1));
	CHECK(cxx14::conditional<true, int, long>::type(7) == 7);
	CHECK(cxx14::true_type::value);
	CHECK(!cxx14::false_type::value);
	/* enable_if 以「能编译出类型」作为契约知识 */
	typedef cxx14::enable_if<true, int>::type int_type;
	CHECK(sizeof(int_type) == sizeof(int));
}

/* ---------------- 04 move / 05 utility ---------------- */
struct moved_from
{
	int value;
	moved_from() : value(0) {}
	explicit moved_from(int v) : value(v) {}
};

void probe_move()
{
	int i = 5;
	int j = cxx14::move(i);
	CHECK(j == 5);
	CHECK(cxx14::forward<int>(j) == 5);
	/* cxx14::swap 只对类/联合类型启用（B 类边界：避免与 std::swap 在标量
	 * 上二义，标量交换继续用宿主 std::swap）；这里用类类型验证交换语义。 */
	moved_from x(1);
	moved_from y(2);
	cxx14::swap(x, y);
	CHECK(x.value == 2 && y.value == 1);
	int a = 1;
	int b = 2;
	::std::swap(a, b);
	CHECK(a == 2 && b == 1);
	cxx14::tag<int> t(i);
	t.get() = 9;
	CHECK(i == 9);
	/* declval 只在 decltype 语境使用 */
	typedef decltype(cxx14::declval<moved_from>().value) value_type;
	CHECK((cxx14::is_same<value_type, int>::value));
}

void probe_utility()
{
	cxx14::pair<int, long> p = cxx14::make_pair(3, 4L);
	CHECK(p.first == 3 && p.second == 4L);
	CHECK(cxx14::get<0>(p) == 3);
	CHECK(cxx14::get<1>(p) == 4L);
	CHECK((cxx14::tuple_size<cxx14::pair<int, long> >::value == 2));
	/* pair 比较（C++11 piecewise 构造不在本库移植范围，见 README §2
	 * 「明确边界」；C++98 的 tag 构造是内部载体形态，不属于典型用法） */
	cxx14::pair<int, int> q(1, 2);
	CHECK(q < cxx14::make_pair(2, 0));
	CHECK(q != cxx14::make_pair(1, 3));
}

/* ---------------- 06 variadic ---------------- */
struct var_three
{
	int a;
	char b;
	long c;
	var_three(int a_, char b_, long c_) : a(a_), b(b_), c(c_) {}
};

void probe_variadic()
{
	typedef CXX14_TYPELIST_3(int, char, long) args;
	CHECK((cxx14::tuple_size<args>::value == 3));
	CHECK((cxx14::contains<args, char>::value));
	CHECK(!(cxx14::contains<args, double>::value));
	CHECK((cxx14::index_of<args, long>::value == 2));

	var_three *p = cxx14::variadic::construct<var_three, args>::apply(1, 'x', 2L);
	CHECK(p != 0);
	if (p != 0)
	{
		CHECK(p->a == 1 && p->b == 'x' && p->c == 2L);
		delete p;
	}
	CHECK(CXX14_PP_NARG(1, 2) == 2);
}

/* ---------------- 07 atomic（T1 单序政策：无 memory_order API） ---------------- */
cxx14::atomic<int> g_atomic_counter(0);

void atomic_worker()
{
	for (int k = 0; k < 1000; ++k)
	{
		g_atomic_counter.fetch_add(1);
	}
}

void probe_atomic()
{
	cxx14::atomic<int> a(1);
	a.fetch_add(2);
	CHECK(a.load() == 3);
	a.store(10);
	CHECK(a.load() == 10);
	int expected = 10;
	CHECK(a.compare_exchange_strong(expected, 11));
	CHECK(a.load() == 11);
	CHECK(!a.compare_exchange_strong(expected, 12) == (expected == 11));

	cxx14::atomic<bool> flag(false);
	flag.store(true);
	CHECK(flag.load());

	cxx14::atomic_flag guard; /* ATOMIC_FLAG_INIT 按 D 类删除，默认构造确定 */
	CHECK(!guard.test_and_set());
	CHECK(guard.test_and_set());
	guard.clear();
	CHECK(!guard.test_and_set());

	/* 多线程 seq_cst RMW：fetch_add 不丢更新 */
	g_atomic_counter.store(0);
	cxx14::thread t1(atomic_worker);
	cxx14::thread t2(atomic_worker);
	cxx14::thread t3(atomic_worker);
	cxx14::thread t4(atomic_worker);
	t1.join();
	t2.join();
	t3.join();
	t4.join();
	CHECK(g_atomic_counter.load() == 4000);
}

/* ---------------- 08 error ---------------- */
void probe_error()
{
	cxx14::error_code ec;
	CHECK(!ec);
	cxx14::error_condition cond;
	CHECK(!cond);
	cxx14::exception_ptr ep;
	CHECK(!ep);
	cxx14::system_error se(cxx14::error_code(1, cxx14::generic_category()),
	                       "probe");
	CHECK(se.code().value() == 1);
	CHECK(se.code().category() == cxx14::generic_category());
	CHECK(se.what() != 0);
}

/* ---------------- 09 tuple ---------------- */
void probe_tuple()
{
	cxx14::tuple<int, char, long> t(1, 'a', 2L);
	CHECK(cxx14::get<0>(t) == 1);
	CHECK(cxx14::get<1>(t) == 'a');
	CHECK(cxx14::get<2>(t) == 2L);
	CHECK((cxx14::tuple_size<cxx14::tuple<int, char, long> >::value == 3));
	CHECK((cxx14::is_same<cxx14::tuple_element<1,
	                      cxx14::tuple<int, char, long> >::type,
	                      char>::value));
	cxx14::tuple<int, char> t2 = cxx14::make_tuple(7, 'z');
	CHECK(cxx14::get<0>(t2) == 7);
	CHECK((t < cxx14::tuple<int, char, long>(2, 'a', 2L)));
}

/* ---------------- 10 functional ---------------- */
struct func_member
{
	int value;
	explicit func_member(int v) : value(v) {}
	int add(int x) const { return value + x; }
};

int unary_negate(int x) { return -x; }

void probe_functional()
{
	CHECK(cxx14::less<int>()(1, 2));
	CHECK(!cxx14::less<int>()(2, 1));
	CHECK(cxx14::greater<int>()(2, 1));
	CHECK(cxx14::plus<int>()(2, 3) == 5);
	CHECK(cxx14::equal_to<int>()(4, 4));
	/* 透明比较器：C++98 语法必须写 less<void>（C++14 的 less<> 默认模板
	 * 实参是 C++11 语法糖，B 类边界；is_transparent 标签已提供） */
	CHECK(cxx14::less<void>()(1, 2));
	CHECK(cxx14::greater<void>()(2L, 1));

	cxx14::hash<int> hi;
	cxx14::hash<int> hi2;
	CHECK(hi(42) == hi2(42));
	int x = 7;
	CHECK((cxx14::hash<int *>()(&x) == cxx14::hash<int *>()(&x)));

	cxx14::reference_wrapper<int> r = cxx14::ref(x);
	r.get() = 5;
	CHECK(x == 5);

	cxx14::function<int(int)> fn = unary_negate;
	CHECK(fn(5) == -5);
	CHECK(fn.target<int (*)(int)>() != 0);

	/* mem_fn（成员指针）/ invoke（非成员指针，C++98 形态要求左值形参） */
	func_member obj(10);
	CHECK(cxx14::mem_fn(&func_member::add)(obj, 5) == 15);
	int (*fp)(int) = unary_negate;
	int arg = 5;
	CHECK(cxx14::invoke(fp, arg) == -5);
}

/* ---------------- 11 bitset ---------------- */
void probe_bitset()
{
	cxx14::bitset<8> bs(3);
	CHECK(bs.size() == 8);
	CHECK(bs.count() == 2);
	CHECK(bs.test(0));
	CHECK(!bs.test(2));
	bs.set(2);
	CHECK(bs.test(2));
	bs.reset(2);
	CHECK(!bs.test(2));
	CHECK(bs.to_ulong() == 3UL);
	cxx14::bitset<8> other(3);
	CHECK(bs == other);
	CHECK((bs & other).count() == 2);
}

/* ---------------- 12 typeindex ---------------- */
void probe_typeindex()
{
	cxx14::type_index a(typeid(int));
	cxx14::type_index b(typeid(int));
	cxx14::type_index c(typeid(long));
	CHECK(a == b);
	CHECK(a != c);
	CHECK(a.name() != 0);
	CHECK(cxx14::hash<cxx14::type_index>()(a) ==
	      cxx14::hash<cxx14::type_index>()(b));
}

/* ---------------- 13 chrono ---------------- */
void probe_chrono()
{
	cxx14::chrono::milliseconds ms(1500);
	cxx14::chrono::seconds s =
	    cxx14::chrono::duration_cast<cxx14::chrono::seconds>(ms);
	CHECK(s.count() == 1);
	CHECK(cxx14::chrono::milliseconds::period::den == 1000);
	CHECK(cxx14::chrono::milliseconds(ms).count() == 1500);
	CHECK((cxx14::ratio<2, 4>::num == 1));
	CHECK((cxx14::ratio<2, 4>::den == 2));
	cxx14::chrono::nanoseconds ns =
	    cxx14::chrono::duration_cast<cxx14::chrono::nanoseconds>(s);
	CHECK(ns.count() == 1000000000LL);
	CHECK(ms > s);
	cxx14::chrono::duration<long, cxx14::ratio<1> > one_second(1);
	CHECK(one_second.count() == 1);

	/* 时钟：steady_clock 由平台能力宏诚实决定是否提供 */
	cxx14::chrono::system_clock::time_point tp =
	    cxx14::chrono::system_clock::now();
	CHECK(tp.time_since_epoch().count() != 0);
#if defined(CXX14_CHRONO_HAS_STEADY_CLOCK) && CXX14_CHRONO_HAS_STEADY_CLOCK
	cxx14::chrono::steady_clock::time_point st =
	    cxx14::chrono::steady_clock::now();
	CHECK(st.time_since_epoch().count() != 0);
#endif
}

/* ---------------- 14 concurrency ---------------- */
void probe_concurrency()
{
	CHECK(cxx14::thread::id() == cxx14::thread::id());
	CHECK(cxx14::this_thread::get_id() != cxx14::thread::id());

	int shared = 0;
	cxx14::mutex m;
	{
		cxx14::lock_guard<cxx14::mutex> g(m);
		shared = 1;
	}
	CHECK(shared == 1);

	cxx14::once_flag flag;
	cxx14::call_once(flag, []() {});

	/* condition_variable：worker 置位并 notify，main 谓词等待 */
	cxx14::mutex cv_mutex;
	cxx14::condition_variable cv;
	bool ready = false;
	cxx14::thread producer([&cv_mutex, &cv, &ready]() {
		cxx14::lock_guard<cxx14::mutex> lk(cv_mutex);
		ready = true;
		cv.notify_one();
	});
	{
		cxx14::unique_lock<cxx14::mutex> lk(cv_mutex);
		cv.wait(lk, [&ready]() { return ready; });
	}
	producer.join();
	CHECK(ready);

	/* thread 生命周期 + 传参 */
	int captured = 0;
	cxx14::thread worker([&captured](int v) { captured = v; }, 42);
	worker.join();
	CHECK(captured == 42);
	CHECK(!worker.joinable());

	cxx14::this_thread::yield();
}

/* ---------------- 15 iterator ---------------- */
void probe_iterator()
{
	int a[4] = {1, 2, 3, 4};
	CHECK(cxx14::distance(a, a + 4) == 4);
	CHECK(*cxx14::next(a, 1) == 2);
	CHECK(*cxx14::prev(a + 2) == 2);
	int *p = a;
	cxx14::advance(p, 2);
	CHECK(*p == 3);
	CHECK(cxx14::begin(a) == a);
	CHECK(cxx14::end(a) == a + 4);

	cxx14::reverse_iterator<int *> rit(a + 4);
	CHECK(*rit == 4);
	++rit;
	CHECK(*rit == 3);

	cxx14::move_iterator<int *> mit(a);
	CHECK(*mit == 1);

	typedef cxx14::iterator_traits<int *>::value_type iter_value;
	CHECK((cxx14::is_same<iter_value, int>::value));
	typedef cxx14::iterator_traits<int *>::difference_type iter_diff;
	CHECK((cxx14::is_same<iter_diff, std::ptrdiff_t>::value));
}

/* ---------------- 16 container ---------------- */
void probe_container()
{
	cxx14::vector<int> v;
	v.push_back(2);
	v.push_back(1);
	CHECK(v.size() == 2);
	CHECK(v[0] == 2);
	cxx14::sort(v.begin(), v.end());
	CHECK(v[0] == 1);

	cxx14::array<int, 3> arr = {{1, 2, 3}};
	CHECK(arr.size() == 3);
	CHECK(cxx14::get<0>(arr) == 1);
	CHECK(arr[2] == 3);

	cxx14::deque<int> dq;
	dq.push_back(1);
	dq.push_front(0);
	CHECK(dq.front() == 0 && dq.back() == 1);

	cxx14::list<int> lst;
	lst.push_back(1);
	lst.push_back(2);
	CHECK(lst.size() == 2);

	cxx14::map<int, int> m;
	m.insert(cxx14::make_pair(1, 10));
	m[2] = 20;
	CHECK(m.size() == 2);
	CHECK(m.find(1) != m.end());
	CHECK(m.find(1)->second == 10);

	cxx14::set<int> st;
	st.insert(3);
	st.insert(1);
	CHECK(*st.begin() == 1);

	cxx14::unordered_map<int, int> um;
	um[1] = 11;
	CHECK(um.find(1) != um.end());
	CHECK(um.find(1)->second == 11);

	cxx14::stack<int> sk;
	sk.push(1);
	sk.push(2);
	CHECK(sk.top() == 2);
	sk.pop();
	CHECK(sk.top() == 1);

	cxx14::queue<int> q;
	q.push(1);
	q.push(2);
	CHECK(q.front() == 1);
	q.pop();
	CHECK(q.front() == 2);
}

/* ---------------- 17 smart_ptr ---------------- */
void probe_smart_ptr()
{
	cxx14::unique_ptr<int> up(new int(1));
	CHECK(up.get() != 0);
	CHECK(*up == 1);
	cxx14::unique_ptr<int> up2(cxx14::move(up));
	CHECK(up.get() == 0);
	CHECK(*up2 == 1);

	cxx14::shared_ptr<int> sp(new int(2));
	cxx14::shared_ptr<int> sp2 = sp;
	CHECK(sp.use_count() == 2);
	CHECK(*sp2 == 2);

	cxx14::shared_ptr<int> ms = cxx14::make_shared<int>(3);
	CHECK(*ms == 3);
	cxx14::weak_ptr<int> wp = ms;
	CHECK(!wp.expired());
	{
		cxx14::shared_ptr<int> locked = wp.lock();
		CHECK(locked.get() == ms.get());
	}
	ms.reset();
	CHECK(wp.expired());
}

/* ---------------- 18 memory ---------------- */
void probe_memory()
{
	int x = 7;
	CHECK(cxx14::addressof(x) == &x);

	cxx14::allocator<int> al;
	int *p = al.allocate(1);
	al.construct(p, 5);
	CHECK(*p == 5);
	al.destroy(p);
	al.deallocate(p, 1);

	typedef cxx14::allocator_traits<cxx14::allocator<int> > traits;
	CHECK((cxx14::is_same<traits::value_type, int>::value));
	cxx14::allocator<int> rebound = traits::select_on_container_copy_construction(al);
	(void)rebound;
	int value = 3;
	CHECK(cxx14::pointer_traits<int *>::pointer_to(value) == &value);
	CHECK((cxx14::is_same<cxx14::pointer_traits<int *>::element_type,
	                      int>::value));
}

/* ---------------- 19 algorithm ---------------- */
struct algo_reverse_order
{
	bool operator()(int lhs, int rhs) const { return lhs > rhs; }
};

void probe_algorithm()
{
	int a[5] = {3, 1, 2, 5, 4};
	cxx14::sort(a, a + 5);
	for (int i = 0; i < 5; ++i)
	{
		CHECK(a[i] == i + 1);
	}
	CHECK(cxx14::min(3, 2) == 2);
	CHECK(cxx14::max(3, 2) == 3);
	CHECK(cxx14::count(a, a + 5, 3) == 1);
	CHECK(cxx14::equal(a, a + 2, a));
	CHECK(cxx14::binary_search(a, a + 5, 4));
	CHECK(cxx14::find(a, a + 5, 5) == a + 4);

	int b[5] = {3, 1, 2, 5, 4};
	cxx14::sort(b, b + 5, algo_reverse_order());
	CHECK(b[0] == 5 && b[4] == 1);

	int c[5] = {0, 0, 0, 0, 0};
	cxx14::copy(a, a + 5, c);
	CHECK(c[4] == 5);
	cxx14::fill(c, c + 5, 9);
	CHECK(c[0] == 9 && c[4] == 9);

	/* algorithm/numeric 模块 */
	CHECK(cxx14::accumulate(a, a + 5, 0) == 15);
	CHECK(cxx14::inner_product(a, a + 5, a, 0) == 55);

	cxx14::stable_sort(b, b + 5);
	CHECK(b[0] == 1 && b[4] == 5);
}

} // namespace

int main()
{
	probe_version();
	probe_type_traits();
	probe_move();
	probe_utility();
	probe_variadic();
	probe_atomic();
	probe_error();
	probe_tuple();
	probe_functional();
	probe_bitset();
	probe_typeindex();
	probe_chrono();
	probe_concurrency();
	probe_iterator();
	probe_container();
	probe_smart_ptr();
	probe_memory();
	probe_algorithm();

	(void)std::printf("cxx14 C++14 mode probe: %d checks, %d failures\n",
	                  g_checks, g_failures);
	return g_failures == 0 ? 0 : 1;
}
