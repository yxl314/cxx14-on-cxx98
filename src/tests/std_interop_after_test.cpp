// ===========================================================================
// std_interop_after_test.cpp —— 共存性测试 B：cxx14 伞头在宿主标准库头**之前**
//
// 与 std_interop_test.cpp 对称：先包含 cxx14 伞头，再包含宿主头（含其内部
// 头），验证反向顺序同样不触发宏重定义/语义劫持。
//
// 宿主内部头只在 GNU libstdc++ 下存在；其它标准库（libc++/MSVC STL）
// 自动跳过对应片段。
// ===========================================================================

#include <cxx14/cxx14.hpp>

#if defined(__has_include)
# if __has_include(<bits/gthr.h>)
#  define CXX14_TEST_HOST_LIBSTDCXX 1
#  include <bits/gthr.h>
# endif
#endif

#include <bitset>
#include <string>
#include <vector>

#ifdef CXX14_TEST_HOST_LIBSTDCXX
# include <ext/atomicity.h>
# include <tr1/memory>
#endif

int
main()
{
  // cxx14 侧
  cxx14::bitset<8> __cb;
  __cb.set(3);
  if (__cb.count() != 1)
    return 1;

  cxx14::mutex __m;
  __m.lock();
  __m.unlock();

  // 宿主标准库侧
  std::bitset<8> __sb;
  __sb.set(1);
  if (__sb.count() != 1)
    return 2;

  std::string __s("cxx14");
  if (__s.size() != 5)
    return 3;

  std::vector<int> __v;
  __v.push_back(7);
  if (__v[0] != 7)
    return 4;

#ifdef CXX14_TEST_HOST_LIBSTDCXX
  std::tr1::shared_ptr<int> __sp(new int(9));
  if (*__sp != 9)
    return 5;

  _Atomic_word __w = 0;
  if (__exchange_and_add(&__w, 1) != 0 || __w != 1)
    return 6;
#endif

  return 0;
}
