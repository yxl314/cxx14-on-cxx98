// ===========================================================================
// std_interop_test.cpp —— 共存性测试 A：宿主标准库头在 cxx14 伞头**之前**
//
// 目的（深度扫描 T1）：证明本库不再定义 GNU libstdc++ 专有全局宏
// （_GLIBCXX_* / __GTHREAD_*），因此先包含宿主头（含其内部头）再包含
// cxx14 伞头，不产生宏重定义/语义劫持，且两套设施可同时使用。
//
// 宿主内部头（<bits/gthr.h>/<ext/atomicity.h>/<tr1/memory>）只在宿主是
// GNU libstdc++ 时存在；libc++/MSVC STL 等标准库没有这些头，本测试自动
// 跳过对应片段（标准头与 cxx14 的共存仍照常验证）。
// ===========================================================================

#if defined(__has_include)
# if __has_include(<bits/gthr.h>)
#  define CXX14_TEST_HOST_LIBSTDCXX 1
#  include <bits/gthr.h>
# endif
#endif

#include <gtest/gtest.h>
#include <bitset>
#include <string>
#include <vector>

#ifdef CXX14_TEST_HOST_LIBSTDCXX
# include <ext/atomicity.h>
# include <tr1/memory>
#endif

#include <cxx14/cxx14.hpp>


TEST(StdInterop, main_cases)
{
  // cxx14 侧
  cxx14::bitset<8> __cb;
  __cb.set(3);
  ASSERT_TRUE(__cb.count() == 1);

  cxx14::mutex __m;
  __m.lock();
  __m.unlock();

  // 宿主标准库侧
  std::bitset<8> __sb;
  __sb.set(1);
  ASSERT_TRUE(__sb.count() == 1);

  std::string __s("cxx14");
  ASSERT_TRUE(__s.size() == 5);

  std::vector<int> __v;
  __v.push_back(7);
  ASSERT_TRUE(__v[0] == 7);

#ifdef CXX14_TEST_HOST_LIBSTDCXX
  // 宿主 libstdc++ 的 TR1 智能指针与原子字，与本库同名设施并存
  std::tr1::shared_ptr<int> __sp(new int(9));
  ASSERT_TRUE(*__sp == 9);

  _Atomic_word __w = 0;
  ASSERT_TRUE(__exchange_and_add(&__w, 1) == 0);
  ASSERT_TRUE(__w == 1);
#endif
}
