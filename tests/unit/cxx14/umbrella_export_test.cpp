/* ===========================================================================
 * 伞头聚合导出契约（cxx14 伞头模块 task-63）
 *
 * 契约（README「公开面契约」）：<cxx14/cxx14.hpp> 必须一次性导出 17 个公开模块
 * 的代表性公开名字，使「只 include 伞头」的用户可直接使用全部模块。本 TU 只
 * include 伞头，逐模块验证聚合导出。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <typeinfo>

/* ---- type_traits ---- */
TEST(UmbrellaExport, TypeTraits)
{
	EXPECT_TRUE((cxx14::is_same<int, int>::value));
	EXPECT_FALSE((cxx14::is_same<int, long>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::remove_const<const int>::type, int>::value));
	EXPECT_TRUE((cxx14::is_same<cxx14::decay<int[3]>::type, int *>::value));
}

/* ---- move ---- */
TEST(UmbrellaExport, Move)
{
	int i = 5;
	EXPECT_EQ(5, cxx14::move(i));
	cxx14::tag<int> t(i);
	EXPECT_EQ(5, t.get());
	t.get() = 6;
	EXPECT_EQ(6, i);
}

/* ---- variadic ---- */
TEST(UmbrellaExport, Variadic)
{
	typedef CXX14_TYPELIST_2(int, char) tl;
	EXPECT_EQ(2, (int)(cxx14::tuple_size<tl>::value));
	EXPECT_TRUE((cxx14::contains<tl, char>::value == true));
}

/* ---- atomic ---- */
TEST(UmbrellaExport, Atomic)
{
	cxx14::atomic<int> a(1);
	a.fetch_add(2);
	EXPECT_EQ(3, a.load());
}

/* ---- error ---- */
TEST(UmbrellaExport, Error)
{
	cxx14::error_code ec;
	EXPECT_FALSE(ec);
	cxx14::exception_ptr ep;
	EXPECT_FALSE(ep);
}

/* ---- chrono ---- */
TEST(UmbrellaExport, Chrono)
{
	cxx14::chrono::milliseconds ms(1500);
	EXPECT_EQ(1, cxx14::chrono::duration_cast<cxx14::chrono::seconds>(ms).count());
	EXPECT_EQ(1000, (int)(cxx14::ratio<1, 1000>::den));
}

/* ---- tuple ---- */
TEST(UmbrellaExport, Tuple)
{
	cxx14::tuple<int, char> t(1, 'a');
	EXPECT_EQ(1, cxx14::get<0>(t));
	EXPECT_EQ('a', cxx14::get<1>(t));
	EXPECT_EQ(2, (int)(cxx14::tuple_size<cxx14::tuple<int, char> >::value));
}

/* ---- utility ---- */
TEST(UmbrellaExport, Utility)
{
	cxx14::pair<int, long> p = cxx14::make_pair(3, 4L);
	EXPECT_EQ(3, p.first);
	EXPECT_EQ(4L, p.second);
	EXPECT_EQ(3, cxx14::get<0>(p));
}

/* ---- functional ---- */
TEST(UmbrellaExport, Functional)
{
	EXPECT_TRUE(cxx14::less<int>()(1, 2));
	EXPECT_EQ(5, cxx14::plus<int>()(2, 3));
	int x = 0;
	EXPECT_TRUE(cxx14::hash<int *>()(&x) == cxx14::hash<int *>()(&x));
}

/* ---- bitset ---- */
TEST(UmbrellaExport, Bitset)
{
	cxx14::bitset<8> bs(3);
	EXPECT_EQ(2, (int)bs.count());
	EXPECT_TRUE(bs.test(0));
}

/* ---- typeindex ---- */
TEST(UmbrellaExport, TypeIndex)
{
	cxx14::type_index a(typeid(int));
	cxx14::type_index b(typeid(int));
	EXPECT_TRUE(a == b);
	EXPECT_TRUE(a.name() != 0);
}

/* ---- concurrency ---- */
TEST(UmbrellaExport, Concurrency)
{
	cxx14::mutex m;
	{
		cxx14::lock_guard<cxx14::mutex> g(m);
	}
	cxx14::thread::id id;
	(void)id;
}

/* ---- iterator ---- */
TEST(UmbrellaExport, Iterator)
{
	int a[3] = { 1, 2, 3 };
	EXPECT_EQ(3, (int)cxx14::distance(a, a + 3));
	EXPECT_EQ(2, *cxx14::next(a, 1));
}

/* ---- container ---- */
TEST(UmbrellaExport, Container)
{
	cxx14::vector<int> v;
	v.push_back(1);
	v.push_back(2);
	ASSERT_EQ(2, (int)v.size());
	EXPECT_EQ(1, v[0]);
	cxx14::map<int, int> m;
	m.insert(cxx14::make_pair(1, 10));
	EXPECT_EQ(10, m.find(1)->second);
}

/* ---- smart_ptr ---- */
TEST(UmbrellaExport, SmartPtr)
{
	cxx14::shared_ptr<int> sp = cxx14::make_shared<int>(2);
	EXPECT_EQ(2, *sp);
	cxx14::unique_ptr<int> up(new int(3));
	EXPECT_EQ(3, *up);
}

/* ---- memory ---- */
TEST(UmbrellaExport, Memory)
{
	int x = 7;
	EXPECT_EQ(&x, cxx14::addressof(x));
	cxx14::allocator<int> al;
	int *p = al.allocate(1);
	al.construct(p, 5);
	EXPECT_EQ(5, *p);
	al.destroy(p);
	al.deallocate(p, 1);
}

/* ---- algorithm ---- */
TEST(UmbrellaExport, Algorithm)
{
	int a[3] = { 3, 1, 2 };
	cxx14::sort(a, a + 3);
	EXPECT_EQ(1, a[0]);
	EXPECT_EQ(3, a[2]);
	EXPECT_EQ(1, (int)cxx14::count(a, a + 3, 2));
}

TEST(UmbrellaExport, VersionTuReferenced)
{
	/* 伞头包含 <cxx14/version.hpp>：版本标识函数在伞头下可达（链接 libs.cpp）；
	 * 运行期串由 CXX14_VERSION_STRING 拼接（单一事实源，断言与宏联动）。 */
	const char *v = cxx14::smart_ptr_module_version();
	ASSERT_TRUE(v != 0);
	EXPECT_STREQ("cxx14::smart_ptr " CXX14_VERSION_STRING
	             " (pure C++98, ported from GCC 6.4 libstdc++)",
	             v);
}

/* ---- 第三轮 Wave-3 回收：cxx14-r004 锁池 key 值域契约 ----
 * 经伞头可达的实现符号（不 include detail，保持黑盒 include 纪律）：
 * _Sp_impl::_Sp_lock_pool_t::_S_key(p) 必须落在 [0, _S_count)，否则
 * atomic shared_ptr 的 _Sp_locker 会越界访问 _S_locks[]。 */
TEST(UmbrellaExport, LockPoolKeyWithinPoolBounds)
{
	typedef cxx14::_Sp_impl::_Sp_lock_pool_t pool_type;
	int objects[4096];
	for (int i = 0; i < 4096; ++i)
	{
		unsigned char key = pool_type::_S_key(&objects[i]);
		ASSERT_LT(static_cast<unsigned>(key),
		          static_cast<unsigned>(pool_type::_S_count))
		    << "object #" << i;
		EXPECT_EQ(&pool_type::_S_lock(key), &pool_type::_S_locks[key]);
	}
	/* 空指针 / 静态对象边界 */
	EXPECT_LT(static_cast<unsigned>(pool_type::_S_key(static_cast<void *>(0))),
	          static_cast<unsigned>(pool_type::_S_count));
	static int static_object;
	EXPECT_LT(static_cast<unsigned>(pool_type::_S_key(&static_object)),
	          static_cast<unsigned>(pool_type::_S_count));
}

/* ---- 第三轮 Wave-3 回收：cxx14-r025 C++98 nullptr 替身对象转换契约 ----
 * C++98 模式：cxx14::null_ptr 可隐式转换到任意指针类型（转换结果必为空）；
 * C++11+ 模式走语言关键字 nullptr。注入 return 0→1 变异时本用例编译失败。 */
TEST(UmbrellaExport, NullptrShimConvertsToPointerTypes)
{
#if defined(_MSC_VER) || (defined(__cplusplus) && (__cplusplus >= 201103L))
	/* C++11+：nullptr 是语言关键字，null_ptr 替身不参与 */
	int *p = nullptr;
	const int *cp = nullptr;
	void *vp = nullptr;
	int (*fp)(int) = nullptr;
#else
	int *p = cxx14::null_ptr;
	const int *cp = cxx14::null_ptr;
	void *vp = cxx14::null_ptr;
	int (*fp)(int) = cxx14::null_ptr;
#endif
	EXPECT_EQ(static_cast<int *>(0), p);
	EXPECT_EQ(static_cast<const int *>(0), cp);
	EXPECT_EQ(static_cast<void *>(0), vp);
	EXPECT_TRUE(fp == 0);
}
