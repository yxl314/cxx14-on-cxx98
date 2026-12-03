/* ===========================================================================
 * Phase 2 集成测试 · 日常调用线 2：tuple + 容器 + 算法
 *
 * 真实场景：用户记录表——vector<tuple<id, name, score>> 按字段排序/查找、
 * tie 解构、make_tuple/tuple_cat 组合复合键、以 tuple 为 map 键建立索引。
 * 调用链跨 4 个模块：
 *   tuple（get<>/tie/make_tuple/tuple_cat/比较/元素类型） + container（vector/
 *   map/insert/operator[]） + algorithm（sort/find_if/for_each/stable_sort） +
 *   utility（make_pair/pair 互操作）
 * 黑盒：只 include 伞头。
 * =========================================================================== */

#include <cxx14/cxx14.hpp>

#include <gtest/gtest.h>

#include <string>

namespace
{

typedef cxx14::tuple<int, std::string, double> Record;

struct ById
{
	bool operator()(const Record &a, const Record &b) const
	{
		return cxx14::get<0>(a) < cxx14::get<0>(b);
	}
};

struct ByScoreDesc
{
	bool operator()(const Record &a, const Record &b) const
	{
		return cxx14::get<2>(a) > cxx14::get<2>(b);
	}
};

struct NameEquals
{
	std::string name;
	explicit NameEquals(const char *n) : name(n) {}
	bool operator()(const Record &r) const { return cxx14::get<1>(r) == name; }
};

struct ScoreAbove
{
	double threshold;
	explicit ScoreAbove(double t) : threshold(t) {}
	bool operator()(const Record &r) const { return cxx14::get<2>(r) > threshold; }
};

struct AccumulateScore
{
	double total;
	AccumulateScore() : total(0.0) {}
	void operator()(const Record &r) { total += cxx14::get<2>(r); }
};

} // namespace

TEST(IntegrationTupleContainerAlgo, SortByFieldsAndFind)
{
	cxx14::vector<Record> rows;
	rows.push_back(Record(3, std::string("carol"), 88.5));
	rows.push_back(Record(1, std::string("alice"), 92.0));
	rows.push_back(Record(2, std::string("bob"), 75.0));
	rows.push_back(Record(4, std::string("dave"), 60.5));
	ASSERT_EQ(4u, rows.size());

	/* get<> 取字段 + algorithm 排序。 */
	cxx14::sort(rows.begin(), rows.end(), ById());
	EXPECT_EQ(1, cxx14::get<0>(rows[0]));
	EXPECT_EQ("alice", cxx14::get<1>(rows[0]));
	EXPECT_EQ(4, cxx14::get<0>(rows[3]));

	/* 按分数降序（stable_sort 保留同分顺序）。 */
	cxx14::stable_sort(rows.begin(), rows.end(), ByScoreDesc());
	EXPECT_EQ(92.0, cxx14::get<2>(rows[0]));
	EXPECT_EQ(60.5, cxx14::get<2>(rows[3]));

	/* find_if：按元组字段匹配。 */
	cxx14::vector<Record>::iterator it =
		cxx14::find_if(rows.begin(), rows.end(), NameEquals("bob"));
	ASSERT_TRUE(it != rows.end());
	EXPECT_EQ(2, cxx14::get<0>(*it));
	EXPECT_EQ(75.0, cxx14::get<2>(*it));

	EXPECT_EQ(2u, cxx14::count_if(rows.begin(), rows.end(), ScoreAbove(80.0)));
	AccumulateScore acc = cxx14::for_each(rows.begin(), rows.end(), AccumulateScore());
	EXPECT_EQ(92.0 + 88.5 + 75.0 + 60.5, acc.total);
}

TEST(IntegrationTupleContainerAlgo, TieUnpackAndMakeTuple)
{
	int id = 0;
	std::string name;
	double score = 0.0;
	cxx14::tie(id, name, score) = cxx14::make_tuple(7, std::string("eve"), 66.5);
	EXPECT_EQ(7, id);
	EXPECT_EQ("eve", name);
	EXPECT_EQ(66.5, score);

	/* make_tuple 推导元素类型 + get<> 读回。 */
	cxx14::tuple<int, const char *, int> t = cxx14::make_tuple(1, "x", 2);
	EXPECT_EQ(1, cxx14::get<0>(t));
	EXPECT_EQ('x', cxx14::get<1>(t)[0]);
	EXPECT_EQ(2, cxx14::get<2>(t));

	/* 元素类型保持（数组/字面量 decay 与 std 一致：const char*）。 */
	EXPECT_TRUE(!!(cxx14::is_same<cxx14::tuple_element<1, cxx14::tuple<int, const char *, int> >::type,
								   const char *>::value));
}

TEST(IntegrationTupleContainerAlgo, TupleCatCompositeKey)
{
	/* tuple_cat 组合复合键（分区 + 序号），并以 tuple 为 map 键。 */
	cxx14::tuple<int, int> key =
		cxx14::tuple_cat(cxx14::make_tuple(2), cxx14::make_tuple(10));
	EXPECT_EQ(2, cxx14::get<0>(key));
	EXPECT_EQ(10, cxx14::get<1>(key));

	cxx14::map<cxx14::tuple<int, int>, std::string> index;
	index.insert(cxx14::make_pair(key, std::string("k2-10")));
	index.insert(cxx14::make_pair(cxx14::tuple_cat(cxx14::make_tuple(2), cxx14::make_tuple(9)),
								  std::string("k2-9")));
	index.insert(cxx14::make_pair(cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(10)),
								  std::string("k1-10")));
	ASSERT_EQ(3u, index.size());

	cxx14::map<cxx14::tuple<int, int>, std::string>::iterator hit = index.find(key);
	ASSERT_TRUE(hit != index.end());
	EXPECT_EQ("k2-10", hit->second);

	/* map 迭代顺序由 tuple 的字典序比较决定：先比 get<0> 再比 get<1>。 */
	cxx14::map<cxx14::tuple<int, int>, std::string>::iterator it = index.begin();
	EXPECT_EQ(1, cxx14::get<0>(it->first));
	++it;
	EXPECT_EQ(2, cxx14::get<0>(it->first));
	EXPECT_EQ(9, cxx14::get<1>(it->first));
	++it;
	EXPECT_EQ(10, cxx14::get<1>(it->first));
	EXPECT_TRUE(++it == index.end());

	/* tuple 相等/比较：用于检索。 */
	EXPECT_TRUE(key == cxx14::make_tuple(2, 10));
	EXPECT_TRUE(key < cxx14::make_tuple(2, 11));
}
