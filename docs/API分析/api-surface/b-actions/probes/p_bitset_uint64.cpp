// bitset B 边界独立复核：uint64 载体构造 / to_ullong 返回载体 / hash 语义。
#include <cxx14/bitset/bitset.hpp>
#include <cxx14/detail/platform/platform.hpp>
#include <cstdio>
#include <stdexcept>

#define C(x) std::printf("%-62s = %d\n", #x, (int)(x))

int main()
{
  typedef cxx14::detail::uint64_t u64;
  // C++98 无 unsigned long long 拼写：用 32 位字移位拼装 64 位值。
  const u64 v = ((u64)0x89ABCDEFUL) | (((u64)0x01234567UL) << 32);
  // #3: 构造取低 N 位（N=64 全保留；N=32 截断；N=65 高位补零）
  cxx14::bitset<64> b64(v);
  cxx14::bitset<32> b32(v);
  cxx14::bitset<65> b65(v);
  C((b64.to_ullong() == v));
  C((b32.to_ullong() == (u64)0x89ABCDEFUL));
  C((b65.to_ullong() == v));
  C((b65.test(64) == false));
  // #29: to_ullong 返回 detail::uint64_t（64 位载体），超 64 位抛 overflow_error
  cxx14::bitset<65> over;
  over.set(64);
  bool threw = false;
  try { (void)over.to_ullong(); } catch (const std::overflow_error&) { threw = true; }
  C(threw);
  C((sizeof(b64.to_ullong()) * 8 == 64));
  // 0 位/边界位宽
  C((cxx14::bitset<0>().to_ullong() == 0));
  return 0;
}
