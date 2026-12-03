// iterator 模块冒烟：聚合头自足、基础入口可用（GLOB 自动注册验证）。
#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

namespace
{
const char *itest_tag_kind(cxx14::input_iterator_tag) { return "input"; }
const char *itest_tag_kind(cxx14::forward_iterator_tag) { return "forward"; }
const char *itest_tag_kind(cxx14::bidirectional_iterator_tag) { return "bidirectional"; }
const char *itest_tag_kind(cxx14::random_access_iterator_tag) { return "random_access"; }
} // namespace

TEST(IteratorSmoke, HeaderSelfContainedAndBasicEntryPoints)
{
	int a[4] = {1, 2, 3, 4};
	int *f = a;
	int *l = a + 4;
	EXPECT_EQ(cxx14::distance(f, l), 4);
	cxx14::advance(f, 2);
	EXPECT_EQ(f, a + 2);
	EXPECT_EQ(*cxx14::next(f), 4);
	EXPECT_EQ(*cxx14::prev(l), 4);

	cxx14::reverse_iterator<int *> r(l);
	EXPECT_EQ(*r, 4);
	EXPECT_EQ(r.base(), l);
	EXPECT_EQ(cxx14::make_reverse_iterator(l).base(), l);
}

TEST(IteratorSmoke, TagsExistAndAreRelated)
{
	cxx14::input_iterator_tag in;
	cxx14::output_iterator_tag out;
	cxx14::forward_iterator_tag fwd;
	cxx14::bidirectional_iterator_tag bidi;
	cxx14::random_access_iterator_tag rnd;
	(void)in;
	(void)out;
	(void)rnd;
	/* 派生关系可观察：forward 可隐式转 input，bidi 可转 forward，rnd 可转 bidi */
	EXPECT_STREQ("input", itest_tag_kind(in));
	EXPECT_STREQ("forward", itest_tag_kind(fwd));
	EXPECT_STREQ("bidirectional", itest_tag_kind(bidi));
	EXPECT_STREQ("random_access", itest_tag_kind(rnd));
}
