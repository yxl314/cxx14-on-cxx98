// 边界/异常/流/宽字符/32 位字长 定向测试（C++98；与 std 对照 + 契约断言）
#include <cxx14/bitset/bitset.hpp>
#include <bitset>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>

static int g_fails = 0;
static void ck(bool ok, const char* what)
{
  if (!ok) { ++g_fails; std::printf("FAIL %s\n", what); }
}

int main()
{
  // 1) char* 空指针 → logic_error（契约 #7）
  {
    int k = 0;
    try { cxx14::bitset<8> b((const char*)0); (void)b; }
    catch (const std::logic_error&) { k = 4; }
    catch (...) { k = 5; }
    ck(k == 4, "char* null -> logic_error");
  }
  // 2) char* + n=0 → 全零、不抛
  {
    int k = 0; cxx14::bitset<8> b;
    try { b = cxx14::bitset<8>("101", 0); } catch (...) { k = 5; }
    ck(k == 0 && b.none(), "char* n=0 all-zero");
  }
  // 3) string 带内嵌 NUL + 显式 size：与 std 一致
  {
    const char raw[] = { '1', '\0', '0', '1' };
    std::string s(raw, 4);
    cxx14::bitset<8> b;
    std::bitset<8> st;
    int bk = 0, sk = 0;
    try { b = cxx14::bitset<8>(s); } catch (const std::invalid_argument&) { bk = 2; } catch (...) { bk = 5; }
    try { st = std::bitset<8>(s); } catch (const std::invalid_argument&) { sk = 2; } catch (...) { sk = 5; }
    ck(bk == sk, "embedded NUL exception kind");
    if (bk == 0 && sk == 0) ck(b.to_string() == st.to_string(), "embedded NUL value");
  }
  // 4) pos = npos → out_of_range（与 std 一致）
  {
    std::string s = "101";
    int bk = 0, sk = 0;
    try { cxx14::bitset<8> b(s, std::string::npos); (void)b; } catch (const std::out_of_range&) { bk = 1; } catch (...) { bk = 5; }
    try { std::bitset<8> st(s, std::string::npos); (void)st; } catch (const std::out_of_range&) { sk = 1; } catch (...) { sk = 5; }
    ck(bk == sk, "string pos=npos exception kind");
  }
  // 5) 自定义 zero==one 的构造与 to_string
  {
    std::string s = "abab";
    cxx14::bitset<4> b;
    std::bitset<4> st;
    int bk = 0, sk = 0;
    try { b = cxx14::bitset<4>(s, 0, std::string::npos, 'a', 'a'); } catch (...) { bk = 5; }
    try { st = std::bitset<4>(s, 0, std::string::npos, 'a', 'a'); } catch (...) { sk = 5; }
    ck(bk == sk, "zero==one exception kind");
    if (bk == 0 && sk == 0) ck(b.to_string() == st.to_string(), "zero==one value");
  }
  // 6) wstring 构造 + pos 边界（0..size+1）
  {
    std::wstring ws(L"1011");
    for (std::size_t pos = 0; pos <= 5; ++pos)
    {
      cxx14::bitset<8> b;
      std::bitset<8> st;
      int bk = 0, sk = 0;
      try { b = cxx14::bitset<8>(ws, pos); } catch (const std::out_of_range&) { bk = 1; } catch (...) { bk = 5; }
      try { st = std::bitset<8>(ws, pos); } catch (const std::out_of_range&) { sk = 1; } catch (...) { sk = 5; }
      ck(bk == sk, "wstring pos exception kind");
      if (bk == 0 && sk == 0) ck(b.to_string() == st.to_string(), "wstring pos value");
    }
  }
  // 7) _Find_next 极端 prev（与 std 同实现对照）
  {
    cxx14::bitset<8> b;
    b.set(0);
    std::bitset<8> st;
    st.set(0);
    const std::size_t huge = (std::size_t)-1;
    ck(b._Find_next(huge) == st._Find_next(huge), "_Find_next(SIZE_MAX) 与 std 一致");
  }
  // 8) to_ulong/to_ullong 字宽阈值（32/64 位平台都说真断言）
  {
    const std::size_t ulbits = sizeof(unsigned long) * 8;
    if (ulbits == 64)
    {
      cxx14::bitset<64> b; b.set();
      bool ok = true;
      try { unsigned long v = b.to_ulong(); ok = (v == ~0UL); } catch (...) { ok = false; }
      ck(ok, "LP64 N=64 全1 to_ulong");
      cxx14::bitset<65> b65; b65.set();
      int k = 0;
      try { (void)b65.to_ulong(); } catch (const std::overflow_error&) { k = 3; } catch (...) { k = 5; }
      ck(k == 3, "LP64 N=65 全1 to_ulong overflow");
    }
    else
    {
      cxx14::bitset<32> b; b.set();
      bool ok = true;
      try { unsigned long v = b.to_ulong(); ok = (v == ~0UL); } catch (...) { ok = false; }
      ck(ok, "ILP32/LLP64 N=32 全1 to_ulong");
      cxx14::bitset<33> b33; b33.set();
      int k = 0;
      try { (void)b33.to_ulong(); } catch (const std::overflow_error&) { k = 3; } catch (...) { k = 5; }
      ck(k == 3, "ILP32/LLP64 N=33 全1 to_ulong overflow");
    }
    cxx14::bitset<65> b65; b65.set();
    int k = 0;
    try { (void)b65.to_ullong(); } catch (const std::overflow_error&) { k = 3; } catch (...) { k = 5; }
    ck(k == 3, "N=65 全1 to_ullong overflow");
  }
  // 9) 流输入非法字符/空白（与 std 对照）
  {
    const char* inputs[] = { "10x11", "x", "", "101", "101 11", "  101", "0" };
    for (unsigned i = 0; i < sizeof(inputs) / sizeof(inputs[0]); ++i)
    {
      std::istringstream ic(inputs[i]), is(inputs[i]);
      cxx14::bitset<8> b;
      std::bitset<8> st;
      ic >> b; is >> st;
      char buf[128];
      std::sprintf(buf, "stream in=\"%s\" state c=%d s=%d", inputs[i], (int)ic.rdstate(), (int)is.rdstate());
      ck(ic.rdstate() == is.rdstate(), buf);
      ck(b.to_string() == st.to_string(), "stream value");
    }
  }
  // 10) 32 位字长专项：64 位值构造（bit32/bit63）在 N=33/64/65 上逐位保留
  {
    cxx14::detail::uint64_t v = (static_cast<cxx14::detail::uint64_t>(1) << 63)
                              | (static_cast<cxx14::detail::uint64_t>(1) << 32)
                              | static_cast<cxx14::detail::uint64_t>(0xA5A5A5A5UL);
    {
      cxx14::bitset<33> b(v);
      bool ok = true;
      for (std::size_t i = 0; i < 33; ++i)
        if (b.test(i) != (((v >> i) & 1) != 0)) ok = false;
      ck(ok, "N=33 64位值低33位保留");
      ck(b.to_string().size() == 33, "N=33 to_string 长度（高位清零）");
    }
    {
      cxx14::bitset<64> b(v);
      ck(b.test(63) && b.test(32) && b.test(0), "N=64 64位值 bit63/32 保留");
      ck(b.to_ullong() == v, "N=64 to_ullong 往返");
    }
    {
      cxx14::bitset<65> b(v);
      ck(b.test(64) == false && b.test(63) && b.test(32), "N=65 64位值 bit64=0");
    }
  }
  // 11) N=0 全 API
  {
    cxx14::bitset<0> b;
    ck(b.size() == 0 && b.count() == 0 && b.none() && b.all() && !b.any(), "N=0 查询");
    ck(b.to_string().empty(), "N=0 to_string");
    ck(b.to_ulong() == 0, "N=0 to_ulong");
    ck(b.to_ullong() == 0, "N=0 to_ullong");
    b.set(); b.reset(); b.flip();
    ck(b.none(), "N=0 变更后仍空");
  }
  std::printf("SUMMARY edge failures=%d sizeof(ulong)=%lu\n", g_fails, (unsigned long)sizeof(unsigned long));
  return g_fails ? 1 : 0;
}
