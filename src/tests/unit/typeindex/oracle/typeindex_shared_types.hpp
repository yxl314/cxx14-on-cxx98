#ifndef CXX14_TESTS_UNIT_TYPEINDEX_SHARED_TYPES_HPP
#define CXX14_TESTS_UNIT_TYPEINDEX_SHARED_TYPES_HPP 1

/* ===========================================================================
 * typeindex 模块测试 · 共享类型表（纯 C++98 语法）
 *
 * 用途：oracle 双标准差分两侧、跨 TU 测试两侧共用同一组**外部链接**类型，
 * 保证 `typeid(T)` 在两侧 TU 指向同一类型身份（宿主 ABI 决定）。
 * 本文件禁止 C++11 及以上语法（被测 TU 是 C++98；参考侧同时也能编译）。
 * =========================================================================== */

#include <exception>

namespace ti_shared
{

/* 普通可拷贝类型：跨 TU 类型身份必须相等（A 类契约）。 */
struct alpha
{
	int value;
	alpha() : value(0) { }
	explicit alpha(int v) : value(v) { }
};

struct beta
{
	double value;
	beta() : value(0.0) { }
};

/* 派生类型：与基类型不同 => type_index 必须不相等。 */
struct gamma : alpha
{
	int extra;
	gamma() : alpha(), extra(0) { }
};

struct empty { };

class abstract_base
{
 public:
	virtual ~abstract_base() { }
	virtual void run() = 0;
};

class concrete : public abstract_base
{
 public:
	virtual void run() { }
};

class noncopyable
{
 public:
	noncopyable() { }
 private:
	noncopyable(const noncopyable &);
	noncopyable &operator=(const noncopyable &);
};

union number_union
{
	int i;
	double d;
};

enum color
{
	color_red,
	color_green,
	color_blue
};

/* 异常类型：验证"捕获基类后取真实异常对象类型"的契约。 */
struct exception_base : public ::std::exception
{
};

struct exception_derived : public exception_base
{
};

} // namespace ti_shared

#endif /* CXX14_TESTS_UNIT_TYPEINDEX_SHARED_TYPES_HPP */
