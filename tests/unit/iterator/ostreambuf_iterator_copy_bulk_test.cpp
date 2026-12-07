/* ===========================================================================
 * ostreambuf_iterator 批量复制（public 语义）测试（task-209 修正）。
 *
 * 背景：task-202 曾以私有访问宏直取私有 `_M_put`（sputn 短写路径）——
 * 该宏改变类定义 token 序列（ODR 风险），且 `_M_put` 在 cxx14 中只有定义、
 * 无公开调用点（GCC 6.4 的 `__copy_move_a2` char* → ostreambuf_iterator 的
 * bulk-sputn 特化未移植），属死代码/私有实现细节。
 *
 * 本 TU 改为**只用公开 API** 覆盖可观察语义：
 *   - `cxx14::copy(char*, char*, ostreambuf_iterator)` 写出全部字符（正常流）；
 *   - 空区间不写；
 *   - 上限 streambuf（实现公开虚函数 `overflow`）写满后 `sputc` 失败 →
 *     `failed()` 置位且不再写（C++14 [ostream.iterator] 公开语义）；
 *   - 空 streambuf 指针构造即失败态，批量复制安全短路；
 *   - 与宿主 `std::copy` + `std::ostreambuf_iterator` 的**可观察结果**对拍
 *     （正常流：逐字符 sputc，两侧一致）。
 *
 * 不包含私有成员访问、不 include detail、不定义访问说明符宏。
 * C 类差异（libstdc++ 的 bulk sputn 优化未移植）见
 * git 历史归档（r3-fix-f-d11-gaps.md） §"C 类实现差异登记"，不在测试中硬断言实现细节。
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
const ::std::size_t kLen = sizeof(kSrc) - 1; /* 5 */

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

/* 正常 ostream：批量复制逐字符写出，failed() 保持 false */
TEST(OstreambufIteratorCopyBulk, CopyCharRangeToOstringstream)
{
	::std::ostringstream oss;
	cxx14::ostreambuf_iterator<char> out(oss);
	cxx14::ostreambuf_iterator<char> ret = cxx14::copy(kSrc, kSrc + kLen, out);

	EXPECT_EQ(::std::string("abcde"), oss.str());
	EXPECT_FALSE(out.failed());
	EXPECT_FALSE(ret.failed());
}

/* 空区间：不写任何字符，也不置失败 */
TEST(OstreambufIteratorCopyBulk, EmptyRangeWritesNothing)
{
	::std::ostringstream oss;
	cxx14::ostreambuf_iterator<char> out(oss);
	cxx14::copy(kSrc, kSrc, out);

	EXPECT_EQ(::std::string(), oss.str());
	EXPECT_FALSE(out.failed());
}

/* 上限 streambuf：写满后 sputc 失败 → failed() 置位并停止写出（公开语义） */
TEST(OstreambufIteratorCopyBulk, CopyStopsAtWriteLimit)
{
	LimitedBuf buf(3);
	cxx14::ostreambuf_iterator<char> out(&buf);
	out = cxx14::copy(kSrc, kSrc + kLen, out); /* copy 按值返回：取回带失败态的副本 */

	EXPECT_EQ(::std::string("abc"), buf.data());
	EXPECT_EQ(3, buf.written());
	EXPECT_TRUE(out.failed());
}

/* 空 streambuf 指针：构造即失败态，批量复制安全短路（不解引用空指针） */
TEST(OstreambufIteratorCopyBulk, NullStreambufIsSafe)
{
	::std::streambuf *sb = 0;
	cxx14::ostreambuf_iterator<char> out(sb);
	ASSERT_TRUE(out.failed());

	out = cxx14::copy(kSrc, kSrc + kLen, out); /* 必须安全：不写、不崩 */
	EXPECT_TRUE(out.failed());
}

/* 与宿主 std 的可观察结果对拍（正常流：逐字符写出，结果一致） */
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
