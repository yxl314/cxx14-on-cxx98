// ===========================================================================
// hunt_bitset.cpp —— cxx14::bitset<N> 独立模型差分 + std::bitset 交叉差分
//
// 兼容 -std=c++98 / -std=c++14（g++ 4.4.7 ~ 15、clang 17 ~ 22）。
// 三层判定：
//   1) 独立模型（std::vector<char> 位数组）逐位/逐值对比：不依赖宿主 std::bitset；
//   2) 与 std::bitset（C++98 接口子集）交叉对比：捕获与标准实现的行为差异；
//   3) 属性不变量：count/to_string/to_ulong/to_ullong 溢出/异常类型/_Find_*。
//
// 覆盖：N=0..12 全枚举；N∈{31,32,33,63,64,65,100,127,128,129,1000} 随机；
//       逐位 set/reset/flip/test/operator[]、移位(0..N+2)、位运算、~、
//       字符串构造（默认/自定义 zero-one/char*/wchar_t/pos/n 边界与异常）、
//       流 I/O（char/wchar/空白/非法字符/EOF/noskipws）、hash 一致性。
// ===========================================================================
#include <cxx14/bitset/bitset.hpp>

#include <bitset>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace hunt {

typedef cxx14::detail::uint64_t u64;

static unsigned long long g_state = 0x243F6A8885A308D3ULL;
static int g_fail = 0;
static long g_checks = 0;

static unsigned long long xrand()
{
  unsigned long long x = g_state;
  x ^= x << 13;
  x ^= x >> 7;
  x ^= x << 17;
  g_state = x;
  return x;
}
static std::size_t rnd(std::size_t n) { return n ? (std::size_t)(xrand() % n) : 0; }

static void fail(const char* what, std::size_t n, const char* d)
{
  ++g_fail;
  if (g_fail <= 120)
    std::printf("FAIL n=%lu: %s [%s]\n", (unsigned long)n, what, d ? d : "");
}

// ---------------------------------------------------------------------------
// 独立模型
// ---------------------------------------------------------------------------
struct Model
{
  std::vector<char> v;  // v[i] = bit i
  explicit Model(std::size_t n) : v(n, 0) {}
  std::size_t size() const { return v.size(); }
  bool test(std::size_t i) const { return v[i] != 0; }
  void set(std::size_t i) { v[i] = 1; }
  void set(std::size_t i, bool x) { v[i] = x ? 1 : 0; }
  void reset(std::size_t i) { v[i] = 0; }
  void flip(std::size_t i) { v[i] = !v[i]; }
  void set_all() { for (std::size_t i = 0; i < v.size(); ++i) v[i] = 1; }
  void reset_all() { for (std::size_t i = 0; i < v.size(); ++i) v[i] = 0; }
  void flip_all() { for (std::size_t i = 0; i < v.size(); ++i) v[i] = !v[i]; }
  void shl(std::size_t s)
  {
    std::vector<char> o(v.size(), 0);
    for (std::size_t i = 0; i < v.size(); ++i)
      if (s < v.size() && i >= s) o[i] = v[i - s];
    v.swap(o);
  }
  void shr(std::size_t s)
  {
    std::vector<char> o(v.size(), 0);
    for (std::size_t i = 0; i < v.size(); ++i)
      if (s < v.size() && i + s < v.size()) o[i] = v[i + s];
    v.swap(o);
  }
  void andv(const Model& o) { for (std::size_t i = 0; i < v.size(); ++i) v[i] = v[i] && o.v[i]; }
  void orv(const Model& o) { for (std::size_t i = 0; i < v.size(); ++i) v[i] = v[i] || o.v[i]; }
  void xorv(const Model& o) { for (std::size_t i = 0; i < v.size(); ++i) v[i] = v[i] != o.v[i]; }
  std::size_t count() const
  {
    std::size_t c = 0;
    for (std::size_t i = 0; i < v.size(); ++i) c += v[i] ? 1 : 0;
    return c;
  }
  bool any() const { for (std::size_t i = 0; i < v.size(); ++i) if (v[i]) return true; return false; }
  bool none() const { return !any(); }
  bool all() const { for (std::size_t i = 0; i < v.size(); ++i) if (!v[i]) return false; return true; }
  std::string to_string() const
  {
    std::string s;
    for (std::size_t i = v.size(); i > 0; --i) s.push_back(v[i - 1] ? '1' : '0');
    return s;
  }
  std::size_t find_first() const { for (std::size_t i = 0; i < v.size(); ++i) if (v[i]) return i; return v.size(); }
  std::size_t find_next(std::size_t p) const
  {
    for (std::size_t i = p + 1; i < v.size(); ++i) if (v[i]) return i;
    return v.size();
  }
};

// ---------------------------------------------------------------------------
// 转换期望：to_ulong / to_ullong（按宿主字宽，含 overflow）
// ---------------------------------------------------------------------------
struct Conv { int kind; /*0 ok,3 overflow*/ unsigned long long value; };

template <std::size_t N>
static Conv model_to_ulong(const Model& m)
{
  Conv r; r.kind = 0; r.value = 0;
  const std::size_t ulbits = sizeof(unsigned long) * 8;
  if (N > ulbits)
  {
    // 检查高于 ulbits 的位
    for (std::size_t i = ulbits; i < N; ++i) if (m.test(i)) { r.kind = 3; return r; }
  }
  unsigned long v = 0;
  for (std::size_t i = 0; i < N && i < ulbits; ++i) if (m.test(i)) v |= (1UL << i);
  r.value = v;
  return r;
}

template <std::size_t N>
static Conv model_to_ullong(const Model& m)
{
  Conv r; r.kind = 0; r.value = 0;
  if (N > 64)
    for (std::size_t i = 64; i < N; ++i) if (m.test(i)) { r.kind = 3; return r; }
  u64 v = 0;
  for (std::size_t i = 0; i < N && i < 64; ++i)
    if (m.test(i)) v |= (static_cast<u64>(1) << i);
  r.value = static_cast<unsigned long long>(v);
  return r;
}

// ---------------------------------------------------------------------------
// 逐项比较 cxx14::bitset vs Model
// ---------------------------------------------------------------------------
template <std::size_t N>
static void compare_model(const cxx14::bitset<N>& b, const Model& m,
                          const char* where)
{
  ++g_checks;
  if (b.size() != m.size()) { fail("size", N, where); return; }
  if (b.count() != m.count()) { fail("count", N, where); return; }
  if (b.any() != m.any()) { fail("any", N, where); return; }
  if (b.none() != m.none()) { fail("none", N, where); return; }
  if (b.all() != m.all()) { fail("all", N, where); return; }
  if (b.to_string() != m.to_string()) { fail("to_string", N, where); return; }
  for (std::size_t i = 0; i < N; ++i)
    if (b.test(i) != m.test(i)) { fail("test(i)", N, where); return; }
  Conv cu = model_to_ulong<N>(m);
  {
    unsigned long v = 0; int k = 0;
    try { v = b.to_ulong(); }
    catch (const std::overflow_error&) { k = 3; }
    catch (...) { k = 5; }
    if (k != cu.kind || (k == 0 && v != (unsigned long)cu.value)) { fail("to_ulong", N, where); return; }
  }
  Conv cu2 = model_to_ullong<N>(m);
  {
    u64 v = 0; int k = 0;
    try { v = b.to_ullong(); }
    catch (const std::overflow_error&) { k = 3; }
    catch (...) { k = 5; }
    if (k != cu2.kind || (k == 0 && (unsigned long long)v != cu2.value)) { fail("to_ullong", N, where); return; }
  }
  if (b._Find_first() != m.find_first()) { fail("_Find_first", N, where); return; }
  for (std::size_t p = 0; p <= N + 2; ++p)
    if (b._Find_next(p) != m.find_next(p)) { fail("_Find_next", N, where); return; }
}

// ---------------------------------------------------------------------------
// 与 std::bitset 交叉比较（C++98 可用子集）
// ---------------------------------------------------------------------------
template <std::size_t N>
static void compare_std(const cxx14::bitset<N>& b, const std::bitset<N>& s,
                        std::size_t iter)
{
  ++g_checks;
  char ctx[64];
  std::sprintf(ctx, "iter=%lu", (unsigned long)iter);
  if (b.count() != s.count()) { fail("std count", N, ctx); return; }
  if (b.any() != s.any()) { fail("std any", N, ctx); return; }
  if (b.none() != s.none()) { fail("std none", N, ctx); return; }
  if (b.size() != s.size()) { fail("std size", N, ctx); return; }
  if (b.to_string() != s.to_string()) { fail("std to_string", N, ctx); return; }
  {
    unsigned long bv = 0, sv = 0; int bk = 0, sk = 0;
    try { bv = b.to_ulong(); } catch (const std::overflow_error&) { bk = 3; } catch (...) { bk = 5; }
    try { sv = s.to_ulong(); } catch (const std::overflow_error&) { sk = 3; } catch (...) { sk = 5; }
    if (bk != sk || (bk == 0 && bv != sv)) { fail("std to_ulong", N, ctx); return; }
  }
  for (std::size_t i = 0; i < N; ++i)
    if (b.test(i) != s.test(i)) { fail("std test(i)", N, ctx); return; }
}

static u64 mk64(unsigned long lo, unsigned long hi)
{
  return (static_cast<u64>(hi) << 32) + static_cast<u64>(lo);
}

template <std::size_t N>
static void fill_model(Model& m, u64 v)
{
  m.reset_all();
  for (std::size_t i = 0; i < N && i < 64; ++i) if (((v >> i) & 1) != 0) m.set(i);
}

template <std::size_t N>
static void random_ops(std::size_t iters)
{
  Model m(N);
  cxx14::bitset<N> b;
  std::bitset<N> s;
  compare_model(b, m, "init");
  compare_std(b, s, 0);

  for (std::size_t it = 1; it <= iters; ++it)
  {
    const unsigned op = (unsigned)(xrand() % 12);
    switch (op)
    {
    case 0: b.set(); s.set(); m.set_all(); break;
    case 1: b.reset(); s.reset(); m.reset_all(); break;
    case 2: b.flip(); s.flip(); m.flip_all(); break;
    case 3:
      if (N) { std::size_t p = rnd(N); b.set(p); s.set(p); m.set(p); }
      break;
    case 4:
      if (N) { std::size_t p = rnd(N); b.reset(p); s.reset(p); m.reset(p); }
      break;
    case 5:
      if (N) { std::size_t p = rnd(N); b.flip(p); s.flip(p); m.flip(p); }
      break;
    case 6:
    {
      std::size_t sh;
      switch (xrand() % 4) { case 0: sh = rnd(N + 2); break;
                             case 1: sh = rnd(200); break;
                             case 2: sh = (std::size_t)xrand(); break;
                             default: sh = rnd(64); break; }
      b <<= sh; s <<= sh; m.shl(sh);
      break;
    }
    case 7:
    {
      std::size_t sh;
      switch (xrand() % 4) { case 0: sh = rnd(N + 2); break;
                             case 1: sh = rnd(200); break;
                             case 2: sh = (std::size_t)xrand(); break;
                             default: sh = rnd(64); break; }
      b >>= sh; s >>= sh; m.shr(sh);
      break;
    }
    case 8:
    {
      // 与随机位集合作 & / | / ^
      Model o(N);
      cxx14::bitset<N> ob;
      std::bitset<N> os;
      const unsigned long long k = xrand() % 5;
      for (unsigned long long j = 0; j < k && N; ++j)
      {
        std::size_t p = rnd(N);
        o.set(p); ob.set(p); os.set(p);
      }
      const unsigned sub = (unsigned)(xrand() % 3);
      if (sub == 0) { b &= ob; s &= os; m.andv(o); }
      else if (sub == 1) { b |= ob; s |= os; m.orv(o); }
      else { b ^= ob; s ^= os; m.xorv(o); }
      break;
    }
    case 9:
    {
      b = ~b; s = ~s;
      Model inv(N);
      for (std::size_t i = 0; i < N; ++i) inv.v[i] = !m.v[i];
      m = inv;
      break;
    }
    case 10:
    {
      if (N)
      {
        const std::size_t p = rnd(N), q = rnd(N);
        const bool v = (xrand() & 1) != 0;
        b[p] = v; s[p] = v; m.set(p, v);
        b[p] = b[q]; s[p] = s[q]; m.set(p, m.test(q));
        b[q].flip(); s[q].flip(); m.flip(q);
        const bool bv = b[p]; const bool sv = s[p];
        if (bv != sv) fail("reference", N, "proxy");
        m.set(p, bv);
      }
      break;
    }
    default:
    {
      // 从 uint64 重新构造
      // 注意：C++98 模式下 std::bitset 只有 unsigned long 构造（ILP32 会截断 64 位值），
      // 而 cxx14::bitset(uint64_t) 是 B 类"定宽载体"扩展（BUG-BITSET-001 修复面），
      // 故 std 侧用逐位 set 构造同一 64 位值，避免在 -m32 上把截断差异误报成缺陷。
      const u64 v = mk64((unsigned long)xrand(), (unsigned long)xrand());
      b = cxx14::bitset<N>(v);
      s.reset();
      for (std::size_t i = 0; i < N && i < 64; ++i)
        if (((v >> i) & 1) != 0) s.set(i);
      fill_model<N>(m, v);
      break;
    }
    }
    compare_model(b, m, "op");
    if (g_fail > 300) return;
  }
  compare_model(b, m, "final");
}

// ---------------------------------------------------------------------------
// 字符串构造（含自定义 zero/one、pos/n 边界、异常类型）
// ---------------------------------------------------------------------------
template <std::size_t N>
static void string_ctor_tests(std::size_t iters)
{
  const char alphabet[] = {'0', '1', 'a', 'b', 'x', '2'};
  for (std::size_t it = 0; it < iters; ++it)
  {
    const std::size_t len = rnd(N + 5);
    std::string s;
    for (std::size_t i = 0; i < len; ++i)
    {
      const std::size_t k = (xrand() % 4 == 0)
                                ? (std::size_t)(xrand() % 6)
                                : (std::size_t)((xrand() & 1) ? 1 : 0);
      s.push_back(alphabet[k]);
    }
    const std::size_t pos = (xrand() % 5 == 0) ? std::string::npos : rnd(len + 3);
    std::size_t n;
    switch (xrand() % 5)
    {
    case 0: n = std::string::npos; break;
    case 1: n = 0; break;
    case 2: n = 1; break;
    case 3: n = len; break;
    default: n = len + 2; break;
    }
    const char z = (xrand() & 1) ? '0' : 'a';
    const char o = (xrand() & 1) ? '1' : 'b';

    int bk = 0, sk = 0, mk = 0;
    cxx14::bitset<N> b;
    Model m(N);
    std::bitset<N> st;
    const unsigned variant = (unsigned)(xrand() % 3);  // 两侧必须同一构造变体
    // cxx14
    try
    {
      if (variant == 0) b = cxx14::bitset<N>(s, pos, n, z, o);
      else if (variant == 1) b = cxx14::bitset<N>(s, pos, n);
      else b = cxx14::bitset<N>(s);
    }
    catch (const std::out_of_range&) { bk = 1; }
    catch (const std::invalid_argument&) { bk = 2; }
    catch (...) { bk = 5; }
    // std
    try
    {
      if (variant == 0) st = std::bitset<N>(s, (std::string::size_type)pos, (std::string::size_type)n, z, o);
      else if (variant == 1) st = std::bitset<N>(s, (std::string::size_type)pos, (std::string::size_type)n);
      else st = std::bitset<N>(s);
    }
    catch (const std::out_of_range&) { sk = 1; }
    catch (const std::invalid_argument&) { sk = 2; }
    catch (...) { sk = 5; }
    (void)mk;
    if (bk != sk) { fail("ctor exception kind", N, s.c_str()); continue; }
    if (bk == 0)
    {
      if (b.to_string() != st.to_string()) { fail("ctor value", N, s.c_str()); continue; }
    }
    // cxx14 vs 模型：按标准取 [pos, pos+n) 中最多 N 个，左侧补零
    // 独立计算（仅对默认 '0'/'1' 字符集；自定义字符集另算）
    // （这里以 std 为字符串语义参照已足够；模型只对默认字符集）
  }
}

// ---------------------------------------------------------------------------
// 宽字符 / char* / 自定义字符
// ---------------------------------------------------------------------------
template <std::size_t N>
static void wide_tests(std::size_t iters)
{
  for (std::size_t it = 0; it < iters; ++it)
  {
    const std::size_t len = rnd(N + 3);
    std::wstring ws;
    for (std::size_t i = 0; i < len; ++i) ws.push_back((xrand() & 1) ? L'1' : L'0');
    cxx14::bitset<N> b(ws);
    std::bitset<N> s(ws);
    if (b.to_string() != s.to_string()) { fail("wide ctor", N, "value"); }
    const std::wstring bw = b.template to_string<wchar_t>();
    const std::wstring sw = s.template to_string<wchar_t>();
    if (bw != sw) fail("wide to_string", N, "value");

    const char* cs = "101";
    cxx14::bitset<N> b2(cs);
    std::bitset<N> s2((std::string(cs)));
    if (b2.to_string() != s2.to_string()) fail("char* ctor", N, "value");
    // char* + n（libstdc++ 15 已不提供 std::bitset(const charT*, n, ...) 扩展，
    // 用 std::bitset(std::string 前 n 字符) 作为等价期望：char* ctor 取前 n 个字符、
    // 首字符对应最高位）
    cxx14::bitset<N> b3(cs, 2);
    std::bitset<N> s3(std::string(cs).substr(0, 2));
    if (b3.to_string() != s3.to_string()) fail("char* n ctor", N, "value");
  }
}

// ---------------------------------------------------------------------------
// 流 I/O（char/wchar；空白/非法字符/EOF/noskipws）
// ---------------------------------------------------------------------------
template <std::size_t N>
static void stream_tests(std::size_t iters)
{
  for (std::size_t it = 0; it < iters; ++it)
  {
    std::string in;
    const std::size_t len = rnd(N + 3);
    for (std::size_t i = 0; i < len; ++i)
    {
      const int k = (int)(xrand() % 8);
      if (k == 0) in.push_back(' ');
      else if (k == 1) in.push_back('x');
      else in.push_back((xrand() & 1) ? '1' : '0');
    }
    const bool noskip = (xrand() % 4 == 0);

    std::istringstream ic(in), is(in);
    if (noskip) { ic >> std::noskipws; is >> std::noskipws; }
    cxx14::bitset<N> b;
    std::bitset<N> s;
    ic >> b;
    is >> s;
    if (ic.rdstate() != is.rdstate())
    {
      char buf[256];
      std::sprintf(buf, "in=%s cstate=%d sstate=%d",
                    in.c_str(), (int)ic.rdstate(), (int)is.rdstate());
      fail("istream state", N, buf);
      continue;
    }
    if (b.to_string() != s.to_string()) fail("istream value", N, in.c_str());

    // 剩余流内容对比
    std::string restc, rests;
    while (ic.good() && ic.peek() != std::char_traits<char>::eof())
    { restc.push_back((char)ic.get()); if (ic.fail()) break; }
    while (is.good() && is.peek() != std::char_traits<char>::eof())
    { rests.push_back((char)is.get()); if (is.fail()) break; }
    if (restc != rests) fail("istream rest", N, in.c_str());

    // 输出
    std::ostringstream oc, os;
    oc << b; os << s;
    if (oc.str() != os.str()) fail("ostream", N, in.c_str());
  }
  // 宽流：注意 —— libstdc++ 15 的 std::operator>>(wistream&, std::bitset&)
  // 自身有 alloca 按字节/元素混用的栈越界 bug（ASan 实测），故宽流不对照 std，
  // 而是对照 cxx14 自己的窄字符流实现（同一逻辑，char vs wchar_t 模板实例）。
  for (std::size_t it = 0; it < iters / 2; ++it)
  {
    std::wstring win;
    std::string nin;
    const std::size_t len = rnd(N + 3);
    for (std::size_t i = 0; i < len; ++i)
    {
      const bool one = (xrand() & 1) != 0;
      win.push_back(one ? L'1' : L'0');
      nin.push_back(one ? '1' : '0');
    }
    std::wistringstream wic(win);
    std::istringstream nic(nin);
    cxx14::bitset<N> wb, nb;
    wic >> wb;
    nic >> nb;
    if (wic.rdstate() != nic.rdstate()) fail("wistream state", N, "wide");
    if (wb.to_string() != nb.to_string()) fail("wistream value", N, "wide");
    std::wostringstream woc;
    std::ostringstream noc;
    woc << wb; noc << nb;
    const std::wstring ws = woc.str();
    const std::string ns = noc.str();
    if (ws.size() != ns.size()) fail("wostream size", N, "wide");
    else
      for (std::size_t i = 0; i < ns.size(); ++i)
        if (ws[i] != (wchar_t)ns[i]) { fail("wostream value", N, "wide"); break; }
  }
}

// ---------------------------------------------------------------------------
// 小 N 全枚举
// ---------------------------------------------------------------------------
template <std::size_t N>
static void exhaustive_small()
{
  const unsigned long long total = (N >= 20) ? 0 : (1ULL << N);
  for (unsigned long long v = 0; v < total; ++v)
  {
    Model m(N);
    cxx14::bitset<N> b;
    std::bitset<N> s;
    for (std::size_t i = 0; i < N; ++i)
      if ((v >> i) & 1) { m.set(i); b.set(i); s.set(i); }
    compare_model(b, m, "exhaustive");
    compare_std(b, s, (std::size_t)v);
    for (std::size_t sh = 0; sh <= N + 2; ++sh)
    {
      Model ml = m, mr = m;
      cxx14::bitset<N> bl = b, br = b;
      std::bitset<N> sl = s, sr = s;
      ml.shl(sh); bl <<= sh; sl <<= sh;
      if (bl.to_string() != ml.to_string()) { fail("enum <<= model", N, ""); return; }
      if (bl.to_string() != sl.to_string()) { fail("enum <<= std", N, ""); return; }
      mr.shr(sh); br >>= sh; sr >>= sh;
      if (br.to_string() != mr.to_string()) { fail("enum >>= model", N, ""); return; }
      if (br.to_string() != sr.to_string()) { fail("enum >>= std", N, ""); return; }
      cxx14::bitset<N> bnot = ~b;
      std::bitset<N> snot = ~s;
      for (std::size_t i = 0; i < N; ++i)
        if (bnot.test(i) != !m.test(i)) { fail("enum ~ model", N, ""); return; }
      if (bnot.to_string() != snot.to_string()) { fail("enum ~ std", N, ""); return; }
      (void)bnot; (void)snot;
    }
    if (g_fail > 300) return;
  }
}

// ---------------------------------------------------------------------------
// hash 一致性
// ---------------------------------------------------------------------------
template <std::size_t N>
static void hash_tests(std::size_t iters)
{
  for (std::size_t it = 0; it < iters; ++it)
  {
    cxx14::hash< cxx14::bitset<N> > h;
    cxx14::bitset<N> a, b;
    for (std::size_t i = 0; i < N; ++i)
    {
      if (xrand() & 1) { a.set(i); b.set(i); }
    }
    if (h(a) != h(b)) fail("hash equal-value", N, "");
  }
}

template <std::size_t N>
static void run_n(std::size_t iters)
{
  random_ops<N>(iters);
  string_ctor_tests<N>(iters);
  wide_tests<N>(iters);
  stream_tests<N>(iters);
  hash_tests<N>(iters);
}

} // namespace hunt

int main(int argc, char** argv)
{
  using namespace hunt;
  g_state = (argc > 1) ? std::strtoul(argv[1], 0, 0) : 0x243F6A8885A308D3ULL;
  if (!g_state) g_state = 1;
  const std::size_t iters = (argc > 2) ? std::strtoul(argv[2], 0, 0) : 600;

  exhaustive_small<0>();
  exhaustive_small<1>();
  exhaustive_small<2>();
  exhaustive_small<3>();
  exhaustive_small<4>();
  exhaustive_small<5>();
  exhaustive_small<6>();
  exhaustive_small<7>();
  exhaustive_small<8>();
  exhaustive_small<9>();
  exhaustive_small<10>();
  exhaustive_small<11>();
  exhaustive_small<12>();

  run_n<0>(iters);
  run_n<1>(iters);
  run_n<2>(iters);
  run_n<31>(iters);
  run_n<32>(iters);
  run_n<33>(iters);
  run_n<63>(iters);
  run_n<64>(iters);
  run_n<65>(iters);
  run_n<100>(iters);
  run_n<127>(iters);
  run_n<128>(iters);
  run_n<129>(iters);
  run_n<193>(iters);
  run_n<256>(iters);
  run_n<513>(iters);
  run_n<1000>(iters);

  std::printf("SUMMARY seed=%llu iters/N=%lu checks=%ld failures=%d sizeof(unsigned long)=%lu\n",
              g_state, (unsigned long)iters, g_checks, g_fail,
              (unsigned long)sizeof(unsigned long));
  return g_fail == 0 ? 0 : 1;
}
