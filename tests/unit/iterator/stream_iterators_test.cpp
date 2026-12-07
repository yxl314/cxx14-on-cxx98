/* ===========================================================================
 * 流迭代器（[stream.iterators] 24.5.3）契约：
 *   - istream_iterator：读入/EOF/相等语义/++/自增与解引用（DR 2188 回归）；
 *   - ostream_iterator：写出/分隔符/不推进语义；
 *   - istreambuf_iterator / ostreambuf_iterator：原始字符读写（含空白）；
 *   - 宽字符实例化（CharT=wchar_t）；
 *   - 失败位/空流边界。
 * =========================================================================== */

#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <sstream>
#include <string>

#include "iterator_util.hpp"

TEST(IteratorStream, IstreamIteratorReads)
{
	std::istringstream iss("10 20 30");
	cxx14::istream_iterator<int> it(iss), end;
	EXPECT_TRUE(it != end);
	EXPECT_EQ(*it, 10);
	EXPECT_EQ(it.operator->(), &*it); /* DR 2188：返回元素真实地址 */
	++it;
	EXPECT_EQ(*it, 20);
	it++;
	EXPECT_EQ(*it, 30);
	++it;
	EXPECT_TRUE(it == end);

	/* 空流：构造即 end */
	std::istringstream empty("");
	cxx14::istream_iterator<int> e1(empty), e2;
	EXPECT_TRUE(e1 == e2);

	/* 相同位置的迭代器相等（相等语义：同一 stream 且均有效） */
	std::istringstream iss2("7 8");
	cxx14::istream_iterator<int> a(iss2), b(iss2);
	EXPECT_TRUE(a == b);
	++a;
	EXPECT_TRUE(a != b);
}

TEST(IteratorStream, IstreamIteratorOperatorArrowAddressof)
{
	/* 形态 1：operator& 返回代理对象地址 */
	{
		std::istringstream iss("11 22");
		cxx14::istream_iterator<itest::AddrProxy> it(iss);
		EXPECT_EQ(it->v, 11);
		++it;
		EXPECT_EQ(it->v, 22);
	}
	/* 形态 2：operator& 返回 0（裸 & 会段错误） */
	{
		std::istringstream iss("31 41");
		cxx14::istream_iterator<itest::NullAddr> it(iss);
		EXPECT_TRUE(it.operator->() != 0);
		EXPECT_EQ(it->v, 31);
	}
	/* 形态 3：仅 const 版 operator& */
	{
		std::istringstream iss("51");
		cxx14::istream_iterator<itest::ConstAddr> it(iss);
		EXPECT_EQ(it->v, 51);
	}
}

TEST(IteratorStream, OstreamIteratorWrites)
{
	std::ostringstream oss;
	cxx14::ostream_iterator<int> out(oss);
	*out = 1;
	++out;
	*out = 2;
	out++;
	*out = 3;
	EXPECT_EQ(oss.str(), "123");

	std::ostringstream oss2;
	cxx14::ostream_iterator<int> out2(oss2, ",");
	*out2++ = 1;
	*out2++ = 2;
	*out2++ = 3;
	EXPECT_EQ(oss2.str(), "1,2,3,");
}

TEST(IteratorStream, StreambufIterators)
{
	std::istringstream iss("a b\tc\nd");
	cxx14::istreambuf_iterator<char> it(iss), end;
	std::string got;
	for (; it != end; ++it)
		got += *it;
	EXPECT_EQ(got, "a b\tc\nd");

	/* 从 streambuf* 构造 + 空流 */
	std::istringstream iss2("");
	cxx14::istreambuf_iterator<char> empty_it(iss2.rdbuf());
	cxx14::istreambuf_iterator<char> empty_end;
	EXPECT_TRUE(empty_it == empty_end);
	EXPECT_TRUE(empty_end == cxx14::istreambuf_iterator<char>());

	/* ostreambuf_iterator 原始写出（无格式/分隔符） */
	std::ostringstream oss;
	cxx14::ostreambuf_iterator<char> out(oss);
	*out = 'x';
	*out = 'y';
	*out = ' ';
	*out = 'z';
	EXPECT_EQ(oss.str(), "xy z");

	/* 宽字符 */
	std::wistringstream wiss(L"AB");
	cxx14::istreambuf_iterator<wchar_t> wit(wiss), wend;
	EXPECT_EQ(*wit, L'A');
	++wit;
	EXPECT_EQ(*wit, L'B');
	++wit;
	EXPECT_TRUE(wit == wend);

	std::wostringstream woss;
	cxx14::ostreambuf_iterator<wchar_t> wout(woss);
	*wout = L'W';
	EXPECT_EQ(woss.str(), L"W");
}

TEST(IteratorStream, WideIstreamOstream)
{
	std::wistringstream wiss(L"5 6");
	cxx14::istream_iterator<int, wchar_t, std::char_traits<wchar_t> > it(wiss), end;
	EXPECT_EQ(*it, 5);
	++it;
	EXPECT_EQ(*it, 6);
	++it;
	EXPECT_TRUE(it == end);

	std::wostringstream woss;
	cxx14::ostream_iterator<int, wchar_t, std::char_traits<wchar_t> > out(woss, L"|");
	*out = 1;
	EXPECT_EQ(woss.str(), L"1|");
}

TEST(IteratorStream, FailBitBoundary)
{
	/* 读到非法输入后迭代器变为 end，且不崩溃 */
	std::istringstream iss("1 x 3");
	cxx14::istream_iterator<int> it(iss), end;
	EXPECT_EQ(*it, 1);
	++it; /* "x" 读取失败 → end */
	EXPECT_TRUE(it == end);

	/* 流迭代器与宿主 std::istream_iterator 并存（不同命名空间、同一 iostream） */
	std::istringstream iss2("9");
	std::istream_iterator<int> host(iss2);
	EXPECT_EQ(*host, 9);
}

/* ------------------------------------------------------------------------- */
/* 流迭代器边界/失败路径（覆盖率补强）                                       */
/* ------------------------------------------------------------------------- */
/* 写出失败的自定义 streambuf：overflow 返回 eof → sputc 返回 eof */
struct FailingBuf : std::streambuf
{
	int overflow(int) { return std::char_traits<char>::eof(); }
};

TEST(IteratorStream, OstreambufFailurePath)
{
	FailingBuf fb;
	cxx14::ostreambuf_iterator<char> out(&fb);
	*out = 'x'; /* sputc → eof → _M_failed = true */
	*out = 'y'; /* 已失败后不再写 */
	EXPECT_EQ(fb.in_avail(), (std::streamsize)0);

	/* 空 streambuf 指针：构造即失败态，写入/自增安全 */
	cxx14::ostreambuf_iterator<char> null_out((std::streambuf *)0);
	*null_out = 'z';
	null_out = 'w';
	(void)null_out;
}

TEST(IteratorStream, IstreamIteratorFailurePaths)
{
	/* 构造时流已处于失败态 → 迭代器立即为 end */
	std::istringstream bad("1");
	bad.setstate(std::ios::failbit);
	cxx14::istream_iterator<int> it(bad), end;
	EXPECT_TRUE(it == end);

	/* 默认构造的迭代器自增：_M_stream==0 路径 */
	cxx14::istream_iterator<int> def;
	EXPECT_TRUE(def == end);
	++def;
	EXPECT_TRUE(def == end);

	/* 相等语义：两个有效但不同 stream → 不相等；同 stream 同位置 → 相等 */
	std::istringstream s1("7 8"), s2("9 10");
	cxx14::istream_iterator<int> a(s1), b(s2);
	EXPECT_FALSE(a == b); /* _M_ok 均为 true，比较 stream 指针 */
	cxx14::istream_iterator<int> a2(s1);
	EXPECT_TRUE(a2 == a); /* 同 stream（位置相同） */
	/* 后缀自增返回旧值（拷贝构造/ok 状态） */
	std::istringstream s3("9 10");
	cxx14::istream_iterator<int> inc(s3);
	cxx14::istream_iterator<int> old = inc++;
	EXPECT_EQ(*old, 9);
	EXPECT_EQ(*inc, 10);
}

TEST(IteratorStream, IstreambufEdgePaths)
{
	/* 默认构造（end）迭代器自增：_M_sbuf == 0 路径 */
	cxx14::istreambuf_iterator<char> end;
	cxx14::istreambuf_iterator<char> end2;
	EXPECT_TRUE(end == end2);
	++end;      /* 前置：no-op */
	end++;      /* 后置：no-op */
	EXPECT_TRUE(end == end2);

	/* 重复解引用使用缓存字符（不推进 streambuf） */
	std::istringstream iss("xy");
	cxx14::istreambuf_iterator<char> it(iss);
	EXPECT_EQ(*it, 'x');
	EXPECT_EQ(*it, 'x'); /* 缓存路径（_M_c 非 eof） */
	++it;
	EXPECT_EQ(*it, 'y');

	/* 有效 streambuf 上的后置自增（operator++(int)：先缓存字符再推进） */
	std::istringstream iss3("pq");
	cxx14::istreambuf_iterator<char> pit(iss3);
	cxx14::istreambuf_iterator<char> pold = pit++;
	EXPECT_EQ(*pold, 'p');
	EXPECT_EQ(*pit, 'q');

	/* 从宿主 std::streambuf* 构造（另一 ctor 形态） */
	std::istringstream iss2("z");
	cxx14::istreambuf_iterator<char> from_buf(iss2.rdbuf());
	EXPECT_EQ(*from_buf, 'z');

	/* 自定义 streambuf（无缓冲） */
	struct RawBuf : std::streambuf
	{
		std::string data;
		int pos;
		RawBuf() : data("hi"), pos(0) {}
		int_type underflow()
		{
			if (pos >= (int)data.size())
				return std::char_traits<char>::eof();
			return std::char_traits<char>::to_int_type(data[(std::size_t)pos]);
		}
		int_type uflow()
		{
			int_type c = underflow();
			if (!std::char_traits<char>::eq_int_type(c, std::char_traits<char>::eof()))
				++pos;
			return c;
		}
	} raw;
	cxx14::istreambuf_iterator<char> rit(&raw), rend;
	EXPECT_EQ(*rit, 'h');
	++rit;
	EXPECT_EQ(*rit, 'i');
	++rit;
	EXPECT_TRUE(rit == rend);
}
