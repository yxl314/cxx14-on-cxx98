// ===========================================================================
// neg_move_const_moveonly_consume.cpp —— move-only 类型的 const 对象：
// move 合法（降级为 const T&），但消费端既走不了移动入口也走不了拷贝构造，
// 必须在编译期失败。
//
// 规格来源：C++14 `std::move(const mo&)` 对 move-only 类型返回 `const mo&&`，
// 消费它需要 `mo(const mo&&)`（通常不存在）或拷贝构造（move-only 私有）→
// 编译失败。本库 move(const T&) 返回 const T&，同样无法构造 tag（tag 只收
// 非 const T&），拷贝构造私有 → 编译失败。失败面与 std 一致。
// ===========================================================================
// NEG-EXPECT: private|no matching function|no viable conversion|deleted

#include <cxx14/move/move.hpp>

class MoveOnly
{
public:
	explicit MoveOnly(int v) : _M_p(new int(v)) { }
	~MoveOnly() { delete _M_p; }

	// 移动入口（tag 形参）
	MoveOnly(const cxx14::tag<MoveOnly>& o) : _M_p(o.get()._M_p)
	{
		o.get()._M_p = 0;
	}
	MoveOnly& operator=(const cxx14::tag<MoveOnly>& o)
	{
		if (this != &o.get())
		{
			delete _M_p;
			_M_p = o.get()._M_p;
			o.get()._M_p = 0;
		}
		return *this;
	}

private:
	// 纯 C++98 的“不可拷贝”
	MoveOnly(const MoveOnly&);
	MoveOnly& operator=(const MoveOnly&);
	int* _M_p;
};

int main()
{
	MoveOnly src(7);
	const MoveOnly& cref = src;
	MoveOnly dst(cxx14::move(cref)); // NEG-LINE: const move-only 无法被消费
	(void)dst;
	return 0;
}
