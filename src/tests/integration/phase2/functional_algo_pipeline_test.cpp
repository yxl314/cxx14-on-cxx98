/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 3：functional + 算法
 *
 * 真实场景：书目处理流水线——function 抽象策略、bind 生成谓词、mem_fn 取
 * 成员、reference_wrapper 排序索引、transform 抽取字段。调用链跨 5 个模块：
 *   functional（function/bind/mem_fn/placeholders/ref/reference_wrapper） +
 *   algorithm（sort/find_if/count_if/transform/for_each） + container（vector）
 *   + smart_ptr（shared_ptr 所有权池） + utility（make_pair/pair 计数表）
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <string>

namespace
{

struct Book
{
	std::string title;
	double price;
	int year;

	Book(const char *t, double p, int y) : title(t), price(p), year(y) {}
};

double add_values(double a, double b) { return a + b; }
double scale_value(double x, double k) { return x * k; }
bool year_before(int y, int limit) { return y < limit; }

struct PriceLessRef
{
	bool operator()(const cxx14::reference_wrapper<Book> &a,
					const cxx14::reference_wrapper<Book> &b) const
	{
		return a.get().price < b.get().price;
	}
};

/* 老书判定：mem_fn 取成员 + 阈值。 */
struct OldBook
{
	int limit;
	explicit OldBook(int l) : limit(l) {}
	bool operator()(const Book &b) const
	{
		return cxx14::mem_fn(&Book::year)(b) < limit;
	}
};

struct TitleEquals
{
	std::string title;
	explicit TitleEquals(const char *t) : title(t) {}
	bool operator()(const Book &b) const { return b.title == title; }
};

struct PriceOfOwner
{
	double operator()(const cxx14::shared_ptr<Book> &p) const { return p->price; }
};

struct SumDouble
{
	double total;
	SumDouble() : total(0.0) {}
	void operator()(double v) { total += v; }
};

} // namespace

TEST(IntegrationFunctionalAlgo, FunctionWrapsCallables)
{
	/* function 包装自由函数/绑定表达式/mem_fn 结果。 */
	cxx14::function<double(double, double)> f = add_values;
	EXPECT_EQ(7.0, f(3.0, 4.0));

	f = cxx14::bind(scale_value, cxx14::placeholders::_1, 2.5);
	EXPECT_EQ(5.0, f(2.0, 0.0)); /* 多余实参由 bind 忽略 */

	Book b("b1", 12.5, 2003);
	cxx14::function<double(const Book &)> price_of = cxx14::mem_fn(&Book::price);
	EXPECT_EQ(12.5, price_of(b));

	/* bind 直接取成员（成员指针 + 非常量对象实参）。
	   注：const 对象的同一写法当前不可用（见报告 F2：bind 成员数据 + const 对象
	   的返回类型按 R& 声明而 INVOKE 得到 const R&）；const 取成员用 mem_fn。 */
	Book mut("m", 3.0, 2003);
	cxx14::function<int(Book &)> year_of =
		cxx14::bind(&Book::year, cxx14::placeholders::_1);
	EXPECT_EQ(2003, year_of(mut));
	EXPECT_EQ(2003, cxx14::mem_fn(&Book::year)(static_cast<const Book &>(mut)));

	/* bind 组合 free function 与绑定实参：老书判定（year < 2000）。 */
	cxx14::function<bool(const Book &)> is_old = OldBook(2000);
	EXPECT_TRUE(is_old(Book("old", 1.0, 1995)));
	EXPECT_FALSE(is_old(Book("new", 1.0, 2010)));

	cxx14::function<bool(int, int)> before =
		cxx14::bind(year_before, cxx14::placeholders::_1, cxx14::placeholders::_2);
	EXPECT_TRUE(before(1995, 2000));
	EXPECT_FALSE(before(2010, 2000));
}

TEST(IntegrationFunctionalAlgo, AlgorithmsWithFunctionPredicates)
{
	cxx14::vector<Book> shelf;
	shelf.push_back(Book("alpha", 30.0, 1990));
	shelf.push_back(Book("beta", 10.0, 2015));
	shelf.push_back(Book("gamma", 20.0, 1999));
	shelf.push_back(Book("delta", 25.0, 2005));

	cxx14::function<bool(const Book &)> is_old = OldBook(2000);
	EXPECT_EQ(2u, cxx14::count_if(shelf.begin(), shelf.end(), is_old));
	EXPECT_TRUE(cxx14::any_of(shelf.begin(), shelf.end(), is_old));
	EXPECT_FALSE(cxx14::all_of(shelf.begin(), shelf.end(), is_old));

	cxx14::vector<Book>::iterator hit = cxx14::find_if(shelf.begin(), shelf.end(), TitleEquals("gamma"));
	ASSERT_TRUE(hit != shelf.end());
	EXPECT_EQ(20.0, hit->price);
	EXPECT_EQ(1999, hit->year);

	/* transform + mem_fn：抽取价格列。 */
	cxx14::vector<double> prices(shelf.size(), 0.0);
	cxx14::transform(shelf.begin(), shelf.end(), prices.begin(), cxx14::mem_fn(&Book::price));
	EXPECT_EQ(4u, prices.size());
	EXPECT_EQ(30.0, prices[0]);
	EXPECT_EQ(25.0, prices[3]);
	SumDouble sum = cxx14::for_each(prices.begin(), prices.end(), SumDouble());
	EXPECT_EQ(85.0, sum.total);
}

TEST(IntegrationFunctionalAlgo, ReferenceWrapperIndexSort)
{
	/* reference_wrapper 建立“排序索引”，不改变原容器顺序。 */
	cxx14::vector<Book> shelf;
	shelf.push_back(Book("alpha", 30.0, 1990));
	shelf.push_back(Book("beta", 10.0, 2015));
	shelf.push_back(Book("gamma", 20.0, 1999));

	cxx14::vector<cxx14::reference_wrapper<Book> > index;
	for (cxx14::vector<Book>::size_type i = 0; i < shelf.size(); ++i)
	{
		index.push_back(cxx14::ref(shelf[i]));
	}
	cxx14::sort(index.begin(), index.end(), PriceLessRef());
	EXPECT_EQ("beta", index[0].get().title);
	EXPECT_EQ("gamma", index[1].get().title);
	EXPECT_EQ("alpha", index[2].get().title);

	/* 原容器顺序不变；引用可隐式转回 Book&。 */
	EXPECT_EQ("alpha", shelf[0].title);
	Book &top = index[2];
	top.price = 31.0;
	EXPECT_EQ(31.0, shelf[0].price);
}

TEST(IntegrationFunctionalAlgo, SharedPtrPoolWithTransform)
{
	/* smart_ptr 所有权池 + transform 取字段 + function 统计。 */
	cxx14::vector<cxx14::shared_ptr<Book> > pool;
	pool.push_back(cxx14::shared_ptr<Book>(new Book("p1", 5.0, 2001)));
	pool.push_back(cxx14::shared_ptr<Book>(new Book("p2", 7.5, 2002)));
	pool.push_back(cxx14::shared_ptr<Book>(new Book("p3", 2.5, 2003)));
	EXPECT_EQ(3u, pool.size());

	cxx14::vector<double> prices(pool.size(), 0.0);
	cxx14::transform(pool.begin(), pool.end(), prices.begin(), PriceOfOwner());
	cxx14::sort(prices.begin(), prices.end());
	EXPECT_EQ(2.5, prices[0]);
	EXPECT_EQ(7.5, prices[2]);

	/* 共享所有权：拷贝一份池，use_count 增加；清空原池后新池仍有效。 */
	cxx14::vector<cxx14::shared_ptr<Book> > backup = pool;
	EXPECT_EQ(2, pool[0].use_count());
	pool.clear();
	EXPECT_EQ(3u, backup.size());
	EXPECT_EQ(1, backup[0].use_count());
	EXPECT_EQ("p2", backup[1]->title);

	/* utility::make_pair 组装 (title, price) 视图。 */
	cxx14::pair<std::string, double> view(backup[1]->title, backup[1]->price);
	EXPECT_EQ("p2", view.first);
	EXPECT_EQ(7.5, view.second);
}
