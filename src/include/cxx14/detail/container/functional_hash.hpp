#ifndef _CXX14_CONTAINER_FUNCTIONAL_HASH_HPP
#define _CXX14_CONTAINER_FUNCTIONAL_HASH_HPP 1

// ===========================================================================
// cxx14/detail/container/functional_hash.hpp —— 容器支撑层：hash
//
// 来源（GCC 6.4 libstdc++，third_party 只读参考）：
//   - bits/functional_hash.h （hash 主模板 / __hash_base / 整型、浮点特化）
//   - src/c++11/hash_bytes.cc（_Hash_bytes 的实现；**参考树只有声明**，
//     本头用等价的 FNV-1a 字节哈希重写，见文档 §3）
//
// 与 smart_ptr 的冲突（lead 整合时决策，本轮只在文档记录）：
//   - smart_ptr/unique_ptr.hpp 在 cxx14 命名空间**声明**了主模板
//     `template<typename _Tp> struct hash;` 并定义了 `hash<_Tp*>` 偏特化；
//   - 本头也提供 cxx14::hash 主模板**定义**与整型/浮点/枚举特化，
//     但**不提供指针偏特化**（否则与 unique_ptr.hpp 重复定义）。
//     因此：包含伞头时指针 hash<T*> 由 unique_ptr.hpp 提供；只包含容器
//     聚合头时没有指针 hash（文档 §6 记录，等待 lead 统一整合）。
//   - include 顺序：伞头把容器聚合头放在 smart_ptr **之前**，保证主模板定义
//     先出现、unique_ptr 的偏特化后出现（合法顺序）。
//
// C++98 改造约定：
//   - namespace std → cxx14；__hash_base 放 detail::container（顶层
//     cxx14::__hash_base 已被 smart_ptr 兼容层占用）。
//   - C++11 的 noexcept → 去掉；long long/char16_t/char32_t/__int128 特化
//     不提供（C++98 -pedantic 下会告警，且非容器必需）。
//   - FNV-1a 字节哈希对应 GCC 的 _Hash_bytes（GCC 用 Murmur2，跨编译器数值
//     不承诺一致；容器只要求同进程内稳定，doc 说明）。
// ===========================================================================

#include <cstddef>

namespace cxx14
{
namespace detail
{
namespace container
{

// GCC: std::__hash_base
template <typename _Result, typename _Arg>
struct __hash_base
{
	typedef _Result result_type;
	typedef _Arg argument_type;
};

// GCC: std::_Hash_impl / _Hash_bytes（FNV-1a 等价实现）
struct _Hash_impl
{
	static std::size_t
	hash(const void *__ptr, std::size_t __clength,
		 std::size_t __seed = static_cast<std::size_t>(0xc70f6907UL))
	{
		const unsigned char *__p = static_cast<const unsigned char *>(__ptr);
		std::size_t __h = __seed;
		for (std::size_t __i = 0; __i < __clength; ++__i)
		{
			__h ^= static_cast<std::size_t>(__p[__i]);
			__h *= static_cast<std::size_t>(1099511628211UL);
		}
		return __h;
	}

	template <typename _Tp>
	static std::size_t
	hash(const _Tp &__val)
	{
		return hash(&__val, sizeof(__val));
	}
};

inline std::size_t
_hash_bytes(const void *__ptr, std::size_t __clength)
{
	return _Hash_impl::hash(__ptr, __clength);
}

} // namespace container
} // namespace detail

// ---------------------------------------------------------------------------
// hash 主模板（GCC: primary `hash : __hash_enum<_Tp>` 的 C++98 简化）
//   支持枚举（直接整型转换）与整型（下面另有显式特化）；
//   类类型在实例化 operator() 时编译失败，与 std::hash 主模板“不支持类型”
//   语义一致。
// ---------------------------------------------------------------------------
template <typename _Tp>
struct hash : public detail::container::__hash_base<std::size_t, _Tp>
{
	std::size_t
	operator()(_Tp __val) const
	{
		return static_cast<std::size_t>(__val);
	}
};

// GCC: _Cxx_hashtable_define_trivial_hash 一族（整型直接转型）
#define CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(_Tp)                     \
	template <>                                                       \
	struct hash<_Tp> : public detail::container::__hash_base<         \
						  std::size_t, _Tp>                          \
	{                                                                 \
		std::size_t                                                   \
		operator()(_Tp __val) const                                   \
		{                                                             \
			return static_cast<std::size_t>(__val);                   \
		}                                                             \
	};

CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(bool)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(signed char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned char)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(wchar_t)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(short)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned short)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(int)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned int)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(long)
CXX14_DETAIL_CONTAINER_TRIVIAL_HASH(unsigned long)

#undef CXX14_DETAIL_CONTAINER_TRIVIAL_HASH

// GCC: hash<float>/hash<double>/hash<long double>（0 恒映射到 0，其余字节哈希）
template <>
struct hash<float> : public detail::container::__hash_base<std::size_t, float>
{
	std::size_t
	operator()(float __val) const
	{
		return __val != 0.0f ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

template <>
struct hash<double>
	: public detail::container::__hash_base<std::size_t, double>
{
	std::size_t
	operator()(double __val) const
	{
		return __val != 0.0 ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

template <>
struct hash<long double>
	: public detail::container::__hash_base<std::size_t, long double>
{
	std::size_t
	operator()(long double __val) const
	{
		return __val != 0.0L ? detail::container::_Hash_impl::hash(__val) : 0;
	}
};

} // namespace cxx14

#endif // _CXX14_CONTAINER_FUNCTIONAL_HASH_HPP
