/* ===========================================================================
 * ostreambuf_iterator 批量复制（public 语义）测试。
 *
 * 只用公开 API 覆盖可观察语义：copy 写出全部字符、空区间不写、上限 streambuf
 * 写满后 failed() 置位并停止、空 streambuf 指针构造即失败态、与宿主 std::copy
 * 的可观察结果对拍。不包含私有成员访问、不 include detail、不定义访问说明符宏。
 * C 类差异（libstdc++ 的 bulk sputn 优化未移植）不在测试中硬断言实现细节。
 * =========================================================================== */

#include <cxx14/algorithm/algorithm.hpp>
#include <cxx14/iterator/iterator.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <sstream>
#include <streambuf>
#include <string>

namespace
{

const char kSrc[] = "abcde";
const ::std::size_t kLen = sizeof(kSrc) - 1;

/* 只实现公开虚函数 overflow 的上限输出 streambuf：
 * sputc → overflow 返回 eof 表示写失败（标准公开路径）。 */
class LimitedBuf : public ::std::streambuf
{
public:
	explicit LimitedBuf(::std::streamsize __limit)
	: _M_limit(__limit), _M_written(0) { }

	const ::std::string &data() const { return _M_data; }
	::std::streamsize written() const { return _M_written; }

protected:
	virtual int_type overflow(int_type __c)
	{
		if (traits_type::eq_int_type(__c, traits_type::eof()))
			return traits_type::not_eof(__c);
		if (_M_written >= _M_limit)
			return traits_type::eof();
		_M_data.append(1, traits_type::to_char_type(__c));
		++_M_written;
		return __c;
	}

private:
	::std::streamsize _M_limit;
	::std::streamsize _M_written;
	::std::string _M_data;
};

TEST(OstreambufIteratorCopyBulk, CopyCharRangeToOstringstream)
{
	::std::ostringstream oss;
	cxx14::ostreambuf_iterator<char> out(oss);
	cxx14::ostreambuf_iterator<char> ret = cxx14::copy(kSrc, kSrc + kLen, out);

	EXPECT_EQ(::std::string("abcde"), oss.str());
	EXPECT_FALSE(out.failed());
	EXPECT_FALSE(ret.failed());
}

TEST(OstreambufIteratorCopyBulk, EmptyRangeWritesNothing)
{
	::std::ostringstream oss;
	cxx14::ostreambuf_iterator<char> out(oss);
	cxx14::copy(kSrc, kSrc, out);

	EXPECT_EQ(::std::string(), oss.str());
	EXPECT_FALSE(out.failed());
}

TEST(OstreambufIteratorCopyBulk, CopyStopsAtWriteLimit)
{
	LimitedBuf buf(3);
	cxx14::ostreambuf_iterator<char> out(&buf);
	out = cxx14::copy(kSrc, kSrc + kLen, out); /* copy 按值返回：取回带失败态的副本 */

	EXPECT_EQ(::std::string("abc"), buf.data());
	EXPECT_EQ(3, buf.written());
	EXPECT_TRUE(out.failed());
}

TEST(OstreambufIteratorCopyBulk, NullStreambufIsSafe)
{
	::std::streambuf *sb = 0;
	cxx14::ostreambuf_iterator<char> out(sb);
	ASSERT_TRUE(out.failed());

	out = cxx14::copy(kSrc, kSrc + kLen, out);
	EXPECT_TRUE(out.failed());
}

TEST(OstreambufIteratorCopyBulk, HostStdCopyParity)
{
	::std::ostringstream oss_cxx;
	::std::ostringstream oss_std;

	cxx14::copy(kSrc, kSrc + kLen, cxx14::ostreambuf_iterator<char>(oss_cxx));
	::std::copy(kSrc, kSrc + kLen, ::std::ostreambuf_iterator<char>(oss_std));

	EXPECT_EQ(oss_std.str(), oss_cxx.str());
	EXPECT_EQ(::std::string("abcde"), oss_cxx.str());
}

} // namespace
