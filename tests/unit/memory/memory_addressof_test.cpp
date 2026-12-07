// memory 模块：std::addressof（[specialized.addressof] 20.6.5）契约。
//
// 语义：返回对象的真实地址，绕过用户重载的 operator&。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

namespace
{

// 重载 operator& 返回空指针：addressof 必须绕过它
struct AddrHijackNull
{
  int value;
  AddrHijackNull() : value(0) {}
  AddrHijackNull *operator&() { return 0; }
  const AddrHijackNull *operator&() const { return 0; }
};

// 重载 operator& 返回整数
struct AddrHijackInt
{
  int value;
  int operator&() const { return -123; }
};

struct Plain
{
  int value;
};

} // namespace

TEST(MemoryAddressof, PlainAndCVObjects)
{
  Plain x;
  x.value = 5;
  EXPECT_TRUE(cxx14::addressof(x) == &x);
  EXPECT_TRUE((cxx14::is_same<Plain *, Plain *>::value));

  const Plain cx = Plain();
  EXPECT_TRUE(cxx14::addressof(cx) == &cx);

  volatile Plain vx = Plain();
  EXPECT_TRUE(cxx14::addressof(vx) == &vx);

  const volatile Plain cvx = Plain();
  EXPECT_TRUE(cxx14::addressof(cvx) == &cvx);
}

TEST(MemoryAddressof, BypassesOverloadedAddressOperator)
{
  AddrHijackNull arr[2];
  AddrHijackNull *real_first = arr; // 数组退化，不调用 operator&
  EXPECT_TRUE(cxx14::addressof(arr[0]) == real_first);
  EXPECT_TRUE(cxx14::addressof(arr[1]) == real_first + 1);
  EXPECT_FALSE(cxx14::addressof(arr[0]) == 0);

  AddrHijackInt iarr[1];
  AddrHijackInt *ireal = iarr;
  EXPECT_TRUE(cxx14::addressof(iarr[0]) == ireal);
}

TEST(MemoryAddressof, ArrayElementsAndNested)
{
  int values[4];
  int *base = values; // 数组退化
  for (int i = 0; i < 4; ++i)
    values[i] = i * 2;
  EXPECT_TRUE(cxx14::addressof(values[0]) == base);
  EXPECT_TRUE(cxx14::addressof(values[2]) == base + 2);
  EXPECT_TRUE(*cxx14::addressof(values[3]) == 6);

  Plain objs[2];
  Plain *pbase = objs;
  EXPECT_TRUE(cxx14::addressof(objs[1]) == pbase + 1);
}

TEST(MemoryAddressof, ResultTypeMatchesObject)
{
  Plain x;
  Plain *p = cxx14::addressof(x);
  const Plain *cp = cxx14::addressof(static_cast<const Plain &>(x));
  EXPECT_TRUE(p == &x);
  EXPECT_TRUE(cp == &x);
  EXPECT_TRUE((cxx14::is_same<const Plain *, const Plain *>::value));
}
