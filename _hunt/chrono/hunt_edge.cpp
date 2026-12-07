// 边界补充：ratio<0,D> 归一化、0 值 duration_cast、极值 duration 比较
#include <ratio>
#include <chrono>
#include <cstdio>
#include <cstdint>
#include <cxx14/chrono/chrono.hpp>

static int fail = 0, cmp = 0;
#define EQ(a, b) do { ++cmp; if ((long long)(a) != (long long)(b)) { std::printf("FAIL %s:%d %lld != %lld\n", __FILE__, __LINE__, (long long)(a), (long long)(b)); ++fail; } } while (0)

/* ratio<0, D> 归一化为 0/1（与 std 一致） */
static_assert(cxx14::ratio<0, 5>::num == std::ratio<0, 5>::num, "r0 num");
static_assert(cxx14::ratio<0, 5>::den == std::ratio<0, 5>::den, "r0 den");
static_assert(cxx14::ratio<0, -7>::num == std::ratio<0, -7>::num, "r0neg num");
static_assert(cxx14::ratio<0, -7>::den == std::ratio<0, -7>::den, "r0neg den");
static_assert(cxx14::ratio_less<cxx14::ratio<0, 1>, cxx14::ratio<1, 1000000000> >::value
              == std::ratio_less<std::ratio<0, 1>, std::ratio<1, 1000000000> >::value, "r0less");
static_assert(cxx14::ratio_add<cxx14::ratio<0, 1>, cxx14::ratio<1, 3> >::num
              == std::ratio_add<std::ratio<0, 1>, std::ratio<1, 3> >::num, "r0add");

int main()
{
  using namespace cxx14::chrono;
  /* 0 值 duration_cast（全部 6 标准单位） */
  EQ(duration_cast<seconds>(nanoseconds(0)).count(), 0);
  EQ(duration_cast<hours>(microseconds(0)).count(), 0);
  EQ(duration_cast<nanoseconds>(hours(0)).count(), 0);
  /* INT64 极值的同周期 cast（num==1,den==1 路径） */
  EQ(duration_cast<duration<long long> >(duration<long long>(INT64_MIN)).count(),
     INT64_MIN);
  EQ(duration_cast<duration<long long> >(duration<long long>(INT64_MAX)).count(),
     INT64_MAX);
  /* 极值比较：common_type 不提升 */
  EQ(duration<long long>(INT64_MAX) == duration<long long>(INT64_MAX), true);
  EQ(duration<short>(32767) < duration<int>(32768), true);
  /* duration 默认构造 = 0（文档化差异：std 不初始化） */
  EQ(duration<long long>().count(), 0);
  EQ(duration<double>().count(), 0.0);
  std::printf("edge checks=%d failures=%d\n", cmp, fail);
  return fail ? 1 : 0;
}
