// ===========================================================================
// neg_factory_copy_init_noncopyable.cpp —— 工厂载体 copy-init 到 move-only 类型
// 必须失败（C++98 8.5/14 的固有限制）
//
// 情形：Buffer 提供了 tag 移动构造（由 rvalue<Buffer> 隐式转换而来），但拷贝
// 构造私有。`Buffer d = make_buf();` 触发一次用户定义转换（tag 构造）后，C++98
// 仍要求 Buffer 的拷贝构造可访问，因此必须编译失败。
// 正确写法：Buffer d(make_buf()); 或 rvalue<Buffer> w = make_buf();
// ===========================================================================
// NEG-EXPECT: private|deleted|cannot convert|invalid initialization

#include <cxx14/move/move.hpp>

class Buffer
{
public:
	Buffer() : _M_handle(0) { }
	explicit Buffer(int h) : _M_handle(h) { }

	// tag 移动构造（非 explicit：允许从 rvalue<Buffer> 隐式转换）
	Buffer(const cxx14::tag<Buffer>& __o) : _M_handle(__o.get()._M_handle)
	{
		__o.get()._M_handle = 0;
	}

private:
	Buffer(const Buffer&);             // move-only
	Buffer& operator=(const Buffer&);  // move-only

	int _M_handle;
};

cxx14::rvalue<Buffer> make_buf()
{
	Buffer b(7);
	return cxx14::rvalue<Buffer>(b);
}

int main()
{
	Buffer d = make_buf(); // NEG-LINE: 需要可访问的拷贝构造
	(void)d;
	return 0;
}
