// ===========================================================================
// src/tests/integration/container/container_vector_array_cxx14_diff_test.cpp
//
// C++14 行为差分测试：宿主 libstdc++ 的 std::vector / std::vector<bool> /
// std::array 与 cxx14::vector / cxx14::vector<bool> / cxx14::array 对同一组
// 操作的可观察语义逐项对照。
//
// 布局：src/tests/integration/container/；CMake 对路径含 `_cxx14_diff` 的
// 目标设置 CXX_STANDARD 14，在 C++14 构建里注册为 CTest（C++98 门禁不编译）。
//
// 编译运行（开发机 C++14；CMake 构建亦可直接跑该 CTest）：
//   g++ -std=c++14 -O2 -Wall -Wextra -pedantic -Werror -I src/include
//       src/tests/integration/container/container_vector_array_cxx14_diff_test.cpp
//       -o /tmp/container_diff && /tmp/container_diff
//
// 差分口径：
//   * 只比较标准可观察语义（size/content/front/back/迭代器距离/元素值/
//     异常行为）；**capacity() 不作为硬约束**（标准只要求 >= size，增长策略
//     是实现细节；本实现与 GCC 6.4 同源，但仍允许差异，仅打印统计）；
//   * vector<bool> 比位值、位引用代理、flip、迭代器算术；
//   * array 比聚合初始化、元素访问、迭代器、比较、tuple 接口。
// ===========================================================================

#include <gtest/gtest.h>
#include <array>
#include <cstddef>
#include <cstdio>
#include <stdexcept>
#include <vector>

#include <cxx14/container/container.hpp>

#if __cplusplus < 201402L
#error "本差分 TU 需 -std=c++14 或更高（不进 C++98 构建）"
#endif

namespace
{

// capacity() 增长策略是实现细节（标准只要求 >= size），差异只统计不判失败。
int g_cap_diffs = 0;


// 简单确定性伪随机（不依赖 <random> 的实现细节）。
struct lcg
{
	unsigned long long s;
	explicit lcg(unsigned long long __seed) : s(__seed) {}
	unsigned long long next()
	{
		s = s * 6364136223846793005ULL + 1442695040888963407ULL;
		return s >> 33;
	}
	unsigned int below(unsigned int __n) { return static_cast<unsigned int>(next() % __n); }
};

// 对 std/cxx14 两套容器施加同一操作序列，逐步比较状态。
// 返回 false 表示本步出现差分（具体失败项已由 gtest 记录）。
template <typename StdV, typename CxxV>
bool compare_state(const StdV &__std, const CxxV &__cxx, int __step)
{
	if (__std.size() != __cxx.size())
	{
		EXPECT_TRUE(__std.size() == __cxx.size())
			<< "size mismatch at step " << __step;
		return false;
	}
	if (__std.capacity() != __cxx.capacity())
		++g_cap_diffs; // 只统计，不判失败
	for (std::size_t i = 0; i < __std.size(); ++i)
	{
		if (!(__std[i] == __cxx[i]))
		{
			EXPECT_TRUE(__std[i] == __cxx[i])
				<< "element[" << i << "] mismatch at step " << __step;
			return false;
		}
	}
	if (!__std.empty())
	{
		EXPECT_TRUE(__std.front() == __cxx.front())
			<< "front mismatch at step " << __step;
		EXPECT_TRUE(__std.back() == __cxx.back())
			<< "back mismatch at step " << __step;
	}
	EXPECT_TRUE(__std.end() - __std.begin() == __cxx.end() - __cxx.begin())
		<< "iterator distance mismatch at step " << __step;
	return true;
}

// 对两套容器施加同一组操作；差分由 gtest 断言给出，出现即中止本轮。
template <typename StdV, typename CxxV>
void run_vector_diff(unsigned long long __seed, int __steps, const char *__name)
{
	StdV s;
	CxxV c;
	lcg rng(__seed);

	for (int step = 0; step < __steps; ++step)
	{
		unsigned int op = rng.below(14);
		switch (op)
		{
		case 0: // push_back
		{
			int v = static_cast<int>(rng.below(1000));
			s.push_back(v);
			c.push_back(v);
			break;
		}
		case 1: // emplace_back
		{
			int v = static_cast<int>(rng.below(1000));
			s.emplace_back(v);
			c.emplace_back(v);
			break;
		}
		case 2: // pop_back
			if (!s.empty())
			{
				s.pop_back();
				c.pop_back();
			}
			break;
		case 3: // insert 中间
		{
			int v = static_cast<int>(rng.below(1000));
			std::size_t pos = s.empty() ? 0 : rng.below(static_cast<unsigned int>(s.size()));
			s.insert(s.begin() + static_cast<std::ptrdiff_t>(pos), v);
			c.insert(c.begin() + static_cast<std::ptrdiff_t>(pos), v);
			break;
		}
		case 4: // insert 填充
		{
			std::size_t n = rng.below(5);
			int v = static_cast<int>(rng.below(1000));
			s.insert(s.begin(), n, v);
			c.insert(c.begin(), n, v);
			break;
		}
		case 5: // erase 单点
			if (!s.empty())
			{
				std::size_t pos = rng.below(static_cast<unsigned int>(s.size()));
				s.erase(s.begin() + static_cast<std::ptrdiff_t>(pos));
				c.erase(c.begin() + static_cast<std::ptrdiff_t>(pos));
			}
			break;
		case 6: // erase 区间
			if (!s.empty())
			{
				std::size_t a = rng.below(static_cast<unsigned int>(s.size()));
				std::size_t b = a + rng.below(static_cast<unsigned int>(s.size() - a + 1));
				s.erase(s.begin() + static_cast<std::ptrdiff_t>(a),
						s.begin() + static_cast<std::ptrdiff_t>(b));
				c.erase(c.begin() + static_cast<std::ptrdiff_t>(a),
						c.begin() + static_cast<std::ptrdiff_t>(b));
			}
			break;
		case 7: // resize
		{
			std::size_t n = rng.below(30);
			s.resize(n);
			c.resize(n);
			break;
		}
		case 8: // resize + value
		{
			std::size_t n = rng.below(30);
			int v = static_cast<int>(rng.below(1000));
			s.resize(n, v);
			c.resize(n, v);
			break;
		}
		case 9: // reserve
		{
			std::size_t n = rng.below(64);
			s.reserve(n);
			c.reserve(n);
			break;
		}
		case 10: // assign fill
		{
			std::size_t n = rng.below(20);
			int v = static_cast<int>(rng.below(1000));
			s.assign(n, v);
			c.assign(n, v);
			break;
		}
		case 11: // assign range（从当前自身取子区间，先拷贝一份避免别名退化）
		{
			std::vector<int> tmp(s.begin(), s.end());
			std::size_t a = tmp.empty() ? 0 : rng.below(static_cast<unsigned int>(tmp.size()));
			std::size_t b = a + rng.below(static_cast<unsigned int>(tmp.size() - a + 1));
			s.assign(tmp.begin() + static_cast<std::ptrdiff_t>(a),
					 tmp.begin() + static_cast<std::ptrdiff_t>(b));
			c.assign(c.begin() + static_cast<std::ptrdiff_t>(a),
					 c.begin() + static_cast<std::ptrdiff_t>(b));
			break;
		}
		case 12: // clear
			s.clear();
			c.clear();
			break;
		case 13: // swap（同类临时对象；std/cxx14 各自互换，语义对照）
		{
			StdV e1;
			CxxV e2;
			s.swap(e1);
			c.swap(e2);
			s.swap(e1);
			c.swap(e2);
			break;
		}
		default:
			break;
		}
		if (!compare_state(s, c, step))
		{
			std::printf("  [%s] 差分在第 %d 步失败\n", __name, step);
			return;
		}
	}
	std::printf("  [%s] %d 步操作一致\n", __name, __steps);
}

// vector<bool> 差分：位值 + 位引用 + flip。
void run_bvector_diff()
{
	std::vector<bool> s;
	cxx14::vector<bool> c;
	lcg rng(0xB00B5ULL);
	for (int step = 0; step < 400; ++step)
	{
		unsigned int op = rng.below(8);
		switch (op)
		{
		case 0:
			s.push_back(rng.below(2) != 0);
			c.push_back(s.back());
			break;
		case 1:
			s.emplace_back(rng.below(2) != 0);
			c.emplace_back(s.back());
			break;
		case 2:
			if (!s.empty())
			{
				s.pop_back();
				c.pop_back();
			}
			break;
		case 3:
		{
			std::size_t pos = s.empty() ? 0 : rng.below(static_cast<unsigned int>(s.size()));
			bool v = rng.below(2) != 0;
			s.insert(s.begin() + static_cast<std::ptrdiff_t>(pos), v);
			c.insert(c.begin() + static_cast<std::ptrdiff_t>(pos), v);
			break;
		}
		case 4:
			if (!s.empty())
			{
				std::size_t pos = rng.below(static_cast<unsigned int>(s.size()));
				s.erase(s.begin() + static_cast<std::ptrdiff_t>(pos));
				c.erase(c.begin() + static_cast<std::ptrdiff_t>(pos));
			}
			break;
		case 5:
		{
			std::size_t n = rng.below(40);
			s.resize(n);
			c.resize(n);
			break;
		}
		case 6:
		{
			std::size_t n = rng.below(40);
			bool v = rng.below(2) != 0;
			s.resize(n, v);
			c.resize(n, v);
			break;
		}
		case 7:
			s.flip();
			c.flip();
			break;
		default:
			break;
		}
		EXPECT_TRUE(s.size() == c.size());
		bool step_ok = true;
		std::size_t n = s.size() < c.size() ? s.size() : c.size();
		for (std::size_t i = 0; i < n; ++i)
		{
			if (static_cast<bool>(s[i]) != static_cast<bool>(c[i]))
			{
				EXPECT_TRUE(static_cast<bool>(s[i]) == static_cast<bool>(c[i]))
					<< "bvector mismatch at step " << step << " bit " << i;
				step_ok = false;
				break;
			}
		}
		if (!step_ok)
		{
			std::printf("  [vector<bool>] 差分在第 %d 步失败\n", step);
			return;
		}
	}
	// 位引用代理与迭代器算术对照
	cxx14::vector<bool> c2(10, true);
	std::vector<bool> s2(10, true);
	EXPECT_TRUE(c2.size() == s2.size());
	EXPECT_TRUE(c2.end() - c2.begin() == s2.end() - s2.begin());
	for (std::size_t i = 0; i < s2.size(); ++i)
		EXPECT_TRUE(static_cast<bool>(c2[i]) == static_cast<bool>(s2[i]));
	EXPECT_TRUE(static_cast<bool>(*(c2.rbegin())) == static_cast<bool>(*(s2.rbegin())));
	std::printf("  [vector<bool>] 400 步操作一致\n");
}

// array 差分：聚合初始化/访问/迭代器/比较/tuple。
void run_array_diff()
{
	std::array<int, 5> s = {{1, 2, 3, 4, 5}};
	cxx14::array<int, 5> c = {{1, 2, 3, 4, 5}};

	EXPECT_TRUE(s.size() == c.size());
	EXPECT_TRUE(s.max_size() == c.max_size());
	EXPECT_TRUE(s.empty() == c.empty());
	for (std::size_t i = 0; i < 5; ++i)
	{
		EXPECT_TRUE(s[i] == c[i]);
		EXPECT_TRUE(s.at(i) == c.at(i));
	}
	EXPECT_TRUE(s.front() == c.front() && s.back() == c.back());

	std::array<int, 5>::iterator si = s.begin();
	cxx14::array<int, 5>::iterator ci = c.begin();
	for (; si != s.end(); ++si, ++ci)
		EXPECT_TRUE(*si == *ci);
	EXPECT_TRUE(s.rend() - s.rbegin() == c.rend() - c.rbegin());

	s.fill(7);
	c.fill(7);
	for (std::size_t i = 0; i < 5; ++i)
		EXPECT_TRUE(s[i] == c[i]);

	std::array<int, 5> s2 = {{9, 9, 9, 9, 9}};
	cxx14::array<int, 5> c2 = {{9, 9, 9, 9, 9}};
	s.swap(s2);
	c.swap(c2);
	for (std::size_t i = 0; i < 5; ++i)
	{
		EXPECT_TRUE(s[i] == c[i]);
		EXPECT_TRUE(s2[i] == c2[i]);
	}
	EXPECT_TRUE((s == s2) == (c == c2));
	EXPECT_TRUE((s < s2) == (c < c2));

	// tuple 接口
	EXPECT_TRUE((std::tuple_size<std::array<int, 5> >::value ==
				cxx14::tuple_size<cxx14::array<int, 5> >::value));
	EXPECT_TRUE(std::get<2>(s) == cxx14::get<2>(c));
	const std::array<int, 5> &cs = s;
	const cxx14::array<int, 5> &cc = c;
	EXPECT_TRUE(std::get<3>(cs) == cxx14::get<3>(cc));

	// 越界异常类型
	bool s_threw = false, c_threw = false;
	try
	{
		(void)s.at(5);
	}
	catch (const std::out_of_range &)
	{
		s_threw = true;
	}
	try
	{
		(void)c.at(5);
	}
	catch (const std::out_of_range &)
	{
		c_threw = true;
	}
	EXPECT_TRUE(s_threw == c_threw && c_threw);
	std::printf("  [array] 访问/迭代器/fill/swap/比较/tuple 一致\n");
}

} // namespace


TEST(ContainerVectorArrayDiff, vector_int_random_ops)
{
	std::printf("== container C++14 差分（std vs cxx14）==\n");
	std::printf("vector<int> 随机操作差分：\n");
	run_vector_diff<std::vector<int>, cxx14::vector<int> >(0x5EED1ULL, 2000, "vector<int>");
	run_vector_diff<std::vector<int>, cxx14::vector<int> >(0x5EED2ULL, 2000, "vector<int>#2");
}

TEST(ContainerVectorArrayDiff, vector_bool_diff)
{
	std::printf("vector<bool> 差分：\n");
	run_bvector_diff();
}

TEST(ContainerVectorArrayDiff, array_diff)
{
	std::printf("array 差分：\n");
	run_array_diff();
	// 诊断信息：capacity 差异仅供参考，不作为失败条件。
	std::printf("== capacity 差异 %d 处（仅统计）==\n", g_cap_diffs);
}
