// 由 hunt_ratio_gen.py 生成：cxx14::ratio vs std::ratio 编译期差分
// 编译：g++ -std=c++14 -O1 -Wall -Wextra -pedantic -Werror -Iinclude hunt_ratio.cpp
#include <ratio>
#include <cxx14/chrono/ratio.hpp>

template<intmax_t N, intmax_t D> struct C14R { typedef cxx14::ratio<N, D> type; };
template<intmax_t N, intmax_t D> struct StdR { typedef std::ratio<N, D> type; };

#define RATIO_EQ(N1,D1,N2,D2) \
  static_assert(cxx14::ratio<N1,D1>::num == std::ratio<N1,D1>::num, "ratio num"); \
  static_assert(cxx14::ratio<N1,D1>::den == std::ratio<N1,D1>::den, "ratio den"); \
  static_assert(cxx14::ratio_less<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::value \
                == std::ratio_less<std::ratio<N1,D1>, std::ratio<N2,D2> >::value, "ratio_less"); \
  static_assert(cxx14::ratio_equal<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::value \
                == std::ratio_equal<std::ratio<N1,D1>, std::ratio<N2,D2> >::value, "ratio_equal");

#define RATIO_ARITH(N1,D1,N2,D2) \
  static_assert(cxx14::ratio_multiply<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::num \
                == std::ratio_multiply<std::ratio<N1,D1>, std::ratio<N2,D2> >::num, "mul num"); \
  static_assert(cxx14::ratio_multiply<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::den \
                == std::ratio_multiply<std::ratio<N1,D1>, std::ratio<N2,D2> >::den, "mul den"); \
  static_assert(cxx14::ratio_divide<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::num \
                == std::ratio_divide<std::ratio<N1,D1>, std::ratio<N2,D2> >::num, "div num"); \
  static_assert(cxx14::ratio_divide<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::den \
                == std::ratio_divide<std::ratio<N1,D1>, std::ratio<N2,D2> >::den, "div den"); \
  static_assert(cxx14::ratio_add<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::num \
                == std::ratio_add<std::ratio<N1,D1>, std::ratio<N2,D2> >::num, "add num"); \
  static_assert(cxx14::ratio_add<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::den \
                == std::ratio_add<std::ratio<N1,D1>, std::ratio<N2,D2> >::den, "add den"); \
  static_assert(cxx14::ratio_subtract<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::num \
                == std::ratio_subtract<std::ratio<N1,D1>, std::ratio<N2,D2> >::num, "sub num"); \
  static_assert(cxx14::ratio_subtract<cxx14::ratio<N1,D1>, cxx14::ratio<N2,D2> >::den \
                == std::ratio_subtract<std::ratio<N1,D1>, std::ratio<N2,D2> >::den, "sub den");

int main() { return 0; }

static_assert(cxx14::ratio<2305843009213693952, 1000>::num == std::ratio<2305843009213693952, 1000>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 1000>::den == std::ratio<2305843009213693952, 1000>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 4611686018427387903>::num == std::ratio<-3074457345618258602, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 4611686018427387903>::den == std::ratio<-3074457345618258602, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<43, 17>::num == std::ratio<43, 17>::num, "red num");
static_assert(cxx14::ratio<43, 17>::den == std::ratio<43, 17>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 100>::num == std::ratio<4611686018427387904, 100>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 100>::den == std::ratio<4611686018427387904, 100>::den, "red den");
static_assert(cxx14::ratio<1, 29>::num == std::ratio<1, 29>::num, "red num");
static_assert(cxx14::ratio<1, 29>::den == std::ratio<1, 29>::den, "red den");
static_assert(cxx14::ratio<5, -1000>::num == std::ratio<5, -1000>::num, "red num");
static_assert(cxx14::ratio<5, -1000>::den == std::ratio<5, -1000>::den, "red den");
static_assert(cxx14::ratio<13, -3>::num == std::ratio<13, -3>::num, "red num");
static_assert(cxx14::ratio<13, -3>::den == std::ratio<13, -3>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 31>::num == std::ratio<9223372036854775806, 31>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 31>::den == std::ratio<9223372036854775806, 31>::den, "red den");
static_assert(cxx14::ratio<17, 1024>::num == std::ratio<17, 1024>::num, "red num");
static_assert(cxx14::ratio<17, 1024>::den == std::ratio<17, 1024>::den, "red den");
static_assert(cxx14::ratio<3, 4611686018427387903>::num == std::ratio<3, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<3, 4611686018427387903>::den == std::ratio<3, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<7, 31>::num == std::ratio<7, 31>::num, "red num");
static_assert(cxx14::ratio<7, 31>::den == std::ratio<7, 31>::den, "red den");
static_assert(cxx14::ratio<5, -1>::num == std::ratio<5, -1>::num, "red num");
static_assert(cxx14::ratio<5, -1>::den == std::ratio<5, -1>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 1024>::num == std::ratio<-4611686018427387903, 1024>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 1024>::den == std::ratio<-4611686018427387903, 1024>::den, "red den");
static_assert(cxx14::ratio<37, 1000>::num == std::ratio<37, 1000>::num, "red num");
static_assert(cxx14::ratio<37, 1000>::den == std::ratio<37, 1000>::den, "red den");
static_assert(cxx14::ratio<3, 23>::num == std::ratio<3, 23>::num, "red num");
static_assert(cxx14::ratio<3, 23>::den == std::ratio<3, 23>::den, "red den");
static_assert(cxx14::ratio<1000, 11>::num == std::ratio<1000, 11>::num, "red num");
static_assert(cxx14::ratio<1000, 11>::den == std::ratio<1000, 11>::den, "red den");
static_assert(cxx14::ratio<1000000000, 9223372036854775807>::num == std::ratio<1000000000, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<1000000000, 9223372036854775807>::den == std::ratio<1000000000, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<47, 1000000000>::num == std::ratio<47, 1000000000>::num, "red num");
static_assert(cxx14::ratio<47, 1000000000>::den == std::ratio<47, 1000000000>::den, "red den");
static_assert(cxx14::ratio<19, 47>::num == std::ratio<19, 47>::num, "red num");
static_assert(cxx14::ratio<19, 47>::den == std::ratio<19, 47>::den, "red den");
static_assert(cxx14::ratio<3, 3600>::num == std::ratio<3, 3600>::num, "red num");
static_assert(cxx14::ratio<3, 3600>::den == std::ratio<3, 3600>::den, "red den");
static_assert(cxx14::ratio<11, 9223372036854775806>::num == std::ratio<11, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<11, 9223372036854775806>::den == std::ratio<11, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<13, 41>::num == std::ratio<13, 41>::num, "red num");
static_assert(cxx14::ratio<13, 41>::den == std::ratio<13, 41>::den, "red den");
static_assert(cxx14::ratio<3600, 7>::num == std::ratio<3600, 7>::num, "red num");
static_assert(cxx14::ratio<3600, 7>::den == std::ratio<3600, 7>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, -1000>::num == std::ratio<-3074457345618258602, -1000>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, -1000>::den == std::ratio<-3074457345618258602, -1000>::den, "red den");
static_assert(cxx14::ratio<1000000000, 999>::num == std::ratio<1000000000, 999>::num, "red num");
static_assert(cxx14::ratio<1000000000, 999>::den == std::ratio<1000000000, 999>::den, "red den");
static_assert(cxx14::ratio<5, 19>::num == std::ratio<5, 19>::num, "red num");
static_assert(cxx14::ratio<5, 19>::den == std::ratio<5, 19>::den, "red den");
static_assert(cxx14::ratio<2, 43>::num == std::ratio<2, 43>::num, "red num");
static_assert(cxx14::ratio<2, 43>::den == std::ratio<2, 43>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 3>::num == std::ratio<-3074457345618258602, 3>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 3>::den == std::ratio<-3074457345618258602, 3>::den, "red den");
static_assert(cxx14::ratio<13, 1000000000>::num == std::ratio<13, 1000000000>::num, "red num");
static_assert(cxx14::ratio<13, 1000000000>::den == std::ratio<13, 1000000000>::den, "red den");
static_assert(cxx14::ratio<43, 1000>::num == std::ratio<43, 1000>::num, "red num");
static_assert(cxx14::ratio<43, 1000>::den == std::ratio<43, 1000>::den, "red den");
static_assert(cxx14::ratio<37, 1000000000>::num == std::ratio<37, 1000000000>::num, "red num");
static_assert(cxx14::ratio<37, 1000000000>::den == std::ratio<37, 1000000000>::den, "red den");
static_assert(cxx14::ratio<100, 60>::num == std::ratio<100, 60>::num, "red num");
static_assert(cxx14::ratio<100, 60>::den == std::ratio<100, 60>::den, "red den");
static_assert(cxx14::ratio<3, 47>::num == std::ratio<3, 47>::num, "red num");
static_assert(cxx14::ratio<3, 47>::den == std::ratio<3, 47>::den, "red den");
static_assert(cxx14::ratio<43, 1000000>::num == std::ratio<43, 1000000>::num, "red num");
static_assert(cxx14::ratio<43, 1000000>::den == std::ratio<43, 1000000>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 100>::num == std::ratio<-4611686018427387903, 100>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 100>::den == std::ratio<-4611686018427387903, 100>::den, "red den");
static_assert(cxx14::ratio<1000000, 4611686018427387903>::num == std::ratio<1000000, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<1000000, 4611686018427387903>::den == std::ratio<1000000, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<1024, 43>::num == std::ratio<1024, 43>::num, "red num");
static_assert(cxx14::ratio<1024, 43>::den == std::ratio<1024, 43>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 2>::num == std::ratio<2305843009213693952, 2>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 2>::den == std::ratio<2305843009213693952, 2>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 2>::num == std::ratio<3074457345618258602, 2>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 2>::den == std::ratio<3074457345618258602, 2>::den, "red den");
static_assert(cxx14::ratio<1000000000, 5>::num == std::ratio<1000000000, 5>::num, "red num");
static_assert(cxx14::ratio<1000000000, 5>::den == std::ratio<1000000000, 5>::den, "red den");
static_assert(cxx14::ratio<1000000, 1>::num == std::ratio<1000000, 1>::num, "red num");
static_assert(cxx14::ratio<1000000, 1>::den == std::ratio<1000000, 1>::den, "red den");
static_assert(cxx14::ratio<5, 100>::num == std::ratio<5, 100>::num, "red num");
static_assert(cxx14::ratio<5, 100>::den == std::ratio<5, 100>::den, "red den");
static_assert(cxx14::ratio<999, 9223372036854775807>::num == std::ratio<999, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<999, 9223372036854775807>::den == std::ratio<999, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<17, 19>::num == std::ratio<17, 19>::num, "red num");
static_assert(cxx14::ratio<17, 19>::den == std::ratio<17, 19>::den, "red den");
static_assert(cxx14::ratio<60, 1000000>::num == std::ratio<60, 1000000>::num, "red num");
static_assert(cxx14::ratio<60, 1000000>::den == std::ratio<60, 1000000>::den, "red den");
static_assert(cxx14::ratio<43, 9223372036854775807>::num == std::ratio<43, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<43, 9223372036854775807>::den == std::ratio<43, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<47, 31>::num == std::ratio<47, 31>::num, "red num");
static_assert(cxx14::ratio<47, 31>::den == std::ratio<47, 31>::den, "red den");
static_assert(cxx14::ratio<43, 60>::num == std::ratio<43, 60>::num, "red num");
static_assert(cxx14::ratio<43, 60>::den == std::ratio<43, 60>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 29>::num == std::ratio<4611686018427387904, 29>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 29>::den == std::ratio<4611686018427387904, 29>::den, "red den");
static_assert(cxx14::ratio<47, 4611686018427387903>::num == std::ratio<47, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<47, 4611686018427387903>::den == std::ratio<47, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<41, 2>::num == std::ratio<41, 2>::num, "red num");
static_assert(cxx14::ratio<41, 2>::den == std::ratio<41, 2>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 23>::num == std::ratio<4611686018427387904, 23>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 23>::den == std::ratio<4611686018427387904, 23>::den, "red den");
static_assert(cxx14::ratio<23, 19>::num == std::ratio<23, 19>::num, "red num");
static_assert(cxx14::ratio<23, 19>::den == std::ratio<23, 19>::den, "red den");
static_assert(cxx14::ratio<29, 23>::num == std::ratio<29, 23>::num, "red num");
static_assert(cxx14::ratio<29, 23>::den == std::ratio<29, 23>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 1000000>::num == std::ratio<4611686018427387904, 1000000>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 1000000>::den == std::ratio<4611686018427387904, 1000000>::den, "red den");
static_assert(cxx14::ratio<19, 31>::num == std::ratio<19, 31>::num, "red num");
static_assert(cxx14::ratio<19, 31>::den == std::ratio<19, 31>::den, "red den");
static_assert(cxx14::ratio<13, 100>::num == std::ratio<13, 100>::num, "red num");
static_assert(cxx14::ratio<13, 100>::den == std::ratio<13, 100>::den, "red den");
static_assert(cxx14::ratio<2, 31>::num == std::ratio<2, 31>::num, "red num");
static_assert(cxx14::ratio<2, 31>::den == std::ratio<2, 31>::den, "red den");
static_assert(cxx14::ratio<31, 4611686018427387903>::num == std::ratio<31, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<31, 4611686018427387903>::den == std::ratio<31, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 31>::num == std::ratio<4611686018427387903, 31>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 31>::den == std::ratio<4611686018427387903, 31>::den, "red den");
static_assert(cxx14::ratio<7, 3600>::num == std::ratio<7, 3600>::num, "red num");
static_assert(cxx14::ratio<7, 3600>::den == std::ratio<7, 3600>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 60>::num == std::ratio<9223372036854775806, 60>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 60>::den == std::ratio<9223372036854775806, 60>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 13>::num == std::ratio<2305843009213693952, 13>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 13>::den == std::ratio<2305843009213693952, 13>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 1024>::num == std::ratio<4611686018427387903, 1024>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 1024>::den == std::ratio<4611686018427387903, 1024>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 999>::num == std::ratio<9223372036854775806, 999>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 999>::den == std::ratio<9223372036854775806, 999>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 37>::num == std::ratio<4611686018427387903, 37>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 37>::den == std::ratio<4611686018427387903, 37>::den, "red den");
static_assert(cxx14::ratio<3600, 1>::num == std::ratio<3600, 1>::num, "red num");
static_assert(cxx14::ratio<3600, 1>::den == std::ratio<3600, 1>::den, "red den");
static_assert(cxx14::ratio<37, 100>::num == std::ratio<37, 100>::num, "red num");
static_assert(cxx14::ratio<37, 100>::den == std::ratio<37, 100>::den, "red den");
static_assert(cxx14::ratio<43, -1000>::num == std::ratio<43, -1000>::num, "red num");
static_assert(cxx14::ratio<43, -1000>::den == std::ratio<43, -1000>::den, "red den");
static_assert(cxx14::ratio<60, 3>::num == std::ratio<60, 3>::num, "red num");
static_assert(cxx14::ratio<60, 3>::den == std::ratio<60, 3>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 1>::num == std::ratio<3074457345618258602, 1>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 1>::den == std::ratio<3074457345618258602, 1>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 4611686018427387903>::num == std::ratio<4611686018427387903, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 4611686018427387903>::den == std::ratio<4611686018427387903, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<19, 7>::num == std::ratio<19, 7>::num, "red num");
static_assert(cxx14::ratio<19, 7>::den == std::ratio<19, 7>::den, "red den");
static_assert(cxx14::ratio<7, 1000000000>::num == std::ratio<7, 1000000000>::num, "red num");
static_assert(cxx14::ratio<7, 1000000000>::den == std::ratio<7, 1000000000>::den, "red den");
static_assert(cxx14::ratio<3600, -3>::num == std::ratio<3600, -3>::num, "red num");
static_assert(cxx14::ratio<3600, -3>::den == std::ratio<3600, -3>::den, "red den");
static_assert(cxx14::ratio<43, 37>::num == std::ratio<43, 37>::num, "red num");
static_assert(cxx14::ratio<43, 37>::den == std::ratio<43, 37>::den, "red den");
static_assert(cxx14::ratio<3, 999>::num == std::ratio<3, 999>::num, "red num");
static_assert(cxx14::ratio<3, 999>::den == std::ratio<3, 999>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, -3>::num == std::ratio<-3074457345618258602, -3>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, -3>::den == std::ratio<-3074457345618258602, -3>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 43>::num == std::ratio<3074457345618258602, 43>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 43>::den == std::ratio<3074457345618258602, 43>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 47>::num == std::ratio<9223372036854775806, 47>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 47>::den == std::ratio<9223372036854775806, 47>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 2>::num == std::ratio<4611686018427387903, 2>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 2>::den == std::ratio<4611686018427387903, 2>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 13>::num == std::ratio<9223372036854775807, 13>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 13>::den == std::ratio<9223372036854775807, 13>::den, "red den");
static_assert(cxx14::ratio<31, 1000>::num == std::ratio<31, 1000>::num, "red num");
static_assert(cxx14::ratio<31, 1000>::den == std::ratio<31, 1000>::den, "red den");
static_assert(cxx14::ratio<23, 5>::num == std::ratio<23, 5>::num, "red num");
static_assert(cxx14::ratio<23, 5>::den == std::ratio<23, 5>::den, "red den");
static_assert(cxx14::ratio<13, 1000000>::num == std::ratio<13, 1000000>::num, "red num");
static_assert(cxx14::ratio<13, 1000000>::den == std::ratio<13, 1000000>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 1000000>::num == std::ratio<-3074457345618258602, 1000000>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 1000000>::den == std::ratio<-3074457345618258602, 1000000>::den, "red den");
static_assert(cxx14::ratio<5, 1>::num == std::ratio<5, 1>::num, "red num");
static_assert(cxx14::ratio<5, 1>::den == std::ratio<5, 1>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 1000>::num == std::ratio<9223372036854775807, 1000>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 1000>::den == std::ratio<9223372036854775807, 1000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 1000000000>::num == std::ratio<9223372036854775806, 1000000000>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 1000000000>::den == std::ratio<9223372036854775806, 1000000000>::den, "red den");
static_assert(cxx14::ratio<29, 3>::num == std::ratio<29, 3>::num, "red num");
static_assert(cxx14::ratio<29, 3>::den == std::ratio<29, 3>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 999>::num == std::ratio<3074457345618258602, 999>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 999>::den == std::ratio<3074457345618258602, 999>::den, "red den");
static_assert(cxx14::ratio<2, 2>::num == std::ratio<2, 2>::num, "red num");
static_assert(cxx14::ratio<2, 2>::den == std::ratio<2, 2>::den, "red den");
static_assert(cxx14::ratio<1, -1>::num == std::ratio<1, -1>::num, "red num");
static_assert(cxx14::ratio<1, -1>::den == std::ratio<1, -1>::den, "red den");
static_assert(cxx14::ratio<60, 100>::num == std::ratio<60, 100>::num, "red num");
static_assert(cxx14::ratio<60, 100>::den == std::ratio<60, 100>::den, "red den");
static_assert(cxx14::ratio<31, 31>::num == std::ratio<31, 31>::num, "red num");
static_assert(cxx14::ratio<31, 31>::den == std::ratio<31, 31>::den, "red den");
static_assert(cxx14::ratio<41, 7>::num == std::ratio<41, 7>::num, "red num");
static_assert(cxx14::ratio<41, 7>::den == std::ratio<41, 7>::den, "red den");
static_assert(cxx14::ratio<11, 29>::num == std::ratio<11, 29>::num, "red num");
static_assert(cxx14::ratio<11, 29>::den == std::ratio<11, 29>::den, "red den");
static_assert(cxx14::ratio<41, 23>::num == std::ratio<41, 23>::num, "red num");
static_assert(cxx14::ratio<41, 23>::den == std::ratio<41, 23>::den, "red den");
static_assert(cxx14::ratio<1000000000, 11>::num == std::ratio<1000000000, 11>::num, "red num");
static_assert(cxx14::ratio<1000000000, 11>::den == std::ratio<1000000000, 11>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 1>::num == std::ratio<-3074457345618258602, 1>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 1>::den == std::ratio<-3074457345618258602, 1>::den, "red den");
static_assert(cxx14::ratio<13, 43>::num == std::ratio<13, 43>::num, "red num");
static_assert(cxx14::ratio<13, 43>::den == std::ratio<13, 43>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 31>::num == std::ratio<-4611686018427387903, 31>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 31>::den == std::ratio<-4611686018427387903, 31>::den, "red den");
static_assert(cxx14::ratio<13, -1000>::num == std::ratio<13, -1000>::num, "red num");
static_assert(cxx14::ratio<13, -1000>::den == std::ratio<13, -1000>::den, "red den");
static_assert(cxx14::ratio<11, 43>::num == std::ratio<11, 43>::num, "red num");
static_assert(cxx14::ratio<11, 43>::den == std::ratio<11, 43>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 3>::num == std::ratio<9223372036854775807, 3>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 3>::den == std::ratio<9223372036854775807, 3>::den, "red den");
static_assert(cxx14::ratio<43, 47>::num == std::ratio<43, 47>::num, "red num");
static_assert(cxx14::ratio<43, 47>::den == std::ratio<43, 47>::den, "red den");
static_assert(cxx14::ratio<1000000000, 47>::num == std::ratio<1000000000, 47>::num, "red num");
static_assert(cxx14::ratio<1000000000, 47>::den == std::ratio<1000000000, 47>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 29>::num == std::ratio<4611686018427387903, 29>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 29>::den == std::ratio<4611686018427387903, 29>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 23>::num == std::ratio<4611686018427387903, 23>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 23>::den == std::ratio<4611686018427387903, 23>::den, "red den");
static_assert(cxx14::ratio<19, 2>::num == std::ratio<19, 2>::num, "red num");
static_assert(cxx14::ratio<19, 2>::den == std::ratio<19, 2>::den, "red den");
static_assert(cxx14::ratio<47, 29>::num == std::ratio<47, 29>::num, "red num");
static_assert(cxx14::ratio<47, 29>::den == std::ratio<47, 29>::den, "red den");
static_assert(cxx14::ratio<3, -3>::num == std::ratio<3, -3>::num, "red num");
static_assert(cxx14::ratio<3, -3>::den == std::ratio<3, -3>::den, "red den");
static_assert(cxx14::ratio<999, -1000>::num == std::ratio<999, -1000>::num, "red num");
static_assert(cxx14::ratio<999, -1000>::den == std::ratio<999, -1000>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, -3>::num == std::ratio<2305843009213693952, -3>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, -3>::den == std::ratio<2305843009213693952, -3>::den, "red den");
static_assert(cxx14::ratio<1024, 1000000>::num == std::ratio<1024, 1000000>::num, "red num");
static_assert(cxx14::ratio<1024, 1000000>::den == std::ratio<1024, 1000000>::den, "red den");
static_assert(cxx14::ratio<1000000, 1000>::num == std::ratio<1000000, 1000>::num, "red num");
static_assert(cxx14::ratio<1000000, 1000>::den == std::ratio<1000000, 1000>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 1000000>::num == std::ratio<-4611686018427387903, 1000000>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 1000000>::den == std::ratio<-4611686018427387903, 1000000>::den, "red den");
static_assert(cxx14::ratio<17, 37>::num == std::ratio<17, 37>::num, "red num");
static_assert(cxx14::ratio<17, 37>::den == std::ratio<17, 37>::den, "red den");
static_assert(cxx14::ratio<29, 19>::num == std::ratio<29, 19>::num, "red num");
static_assert(cxx14::ratio<29, 19>::den == std::ratio<29, 19>::den, "red den");
static_assert(cxx14::ratio<31, 11>::num == std::ratio<31, 11>::num, "red num");
static_assert(cxx14::ratio<31, 11>::den == std::ratio<31, 11>::den, "red den");
static_assert(cxx14::ratio<60, 9223372036854775807>::num == std::ratio<60, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<60, 9223372036854775807>::den == std::ratio<60, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<37, -1>::num == std::ratio<37, -1>::num, "red num");
static_assert(cxx14::ratio<37, -1>::den == std::ratio<37, -1>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 17>::num == std::ratio<3074457345618258602, 17>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 17>::den == std::ratio<3074457345618258602, 17>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, -1000>::num == std::ratio<4611686018427387904, -1000>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, -1000>::den == std::ratio<4611686018427387904, -1000>::den, "red den");
static_assert(cxx14::ratio<11, 4611686018427387903>::num == std::ratio<11, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<11, 4611686018427387903>::den == std::ratio<11, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, -1>::num == std::ratio<-4611686018427387903, -1>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, -1>::den == std::ratio<-4611686018427387903, -1>::den, "red den");
static_assert(cxx14::ratio<13, 9223372036854775806>::num == std::ratio<13, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<13, 9223372036854775806>::den == std::ratio<13, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<19, -1000>::num == std::ratio<19, -1000>::num, "red num");
static_assert(cxx14::ratio<19, -1000>::den == std::ratio<19, -1000>::den, "red den");
static_assert(cxx14::ratio<60, 1>::num == std::ratio<60, 1>::num, "red num");
static_assert(cxx14::ratio<60, 1>::den == std::ratio<60, 1>::den, "red den");
static_assert(cxx14::ratio<60, 37>::num == std::ratio<60, 37>::num, "red num");
static_assert(cxx14::ratio<60, 37>::den == std::ratio<60, 37>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 999>::num == std::ratio<-4611686018427387903, 999>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 999>::den == std::ratio<-4611686018427387903, 999>::den, "red den");
static_assert(cxx14::ratio<13, 23>::num == std::ratio<13, 23>::num, "red num");
static_assert(cxx14::ratio<13, 23>::den == std::ratio<13, 23>::den, "red den");
static_assert(cxx14::ratio<100, -1>::num == std::ratio<100, -1>::num, "red num");
static_assert(cxx14::ratio<100, -1>::den == std::ratio<100, -1>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, -1000>::num == std::ratio<3074457345618258602, -1000>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, -1000>::den == std::ratio<3074457345618258602, -1000>::den, "red den");
static_assert(cxx14::ratio<31, 19>::num == std::ratio<31, 19>::num, "red num");
static_assert(cxx14::ratio<31, 19>::den == std::ratio<31, 19>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 7>::num == std::ratio<2305843009213693952, 7>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 7>::den == std::ratio<2305843009213693952, 7>::den, "red den");
static_assert(cxx14::ratio<1000000, 5>::num == std::ratio<1000000, 5>::num, "red num");
static_assert(cxx14::ratio<1000000, 5>::den == std::ratio<1000000, 5>::den, "red den");
static_assert(cxx14::ratio<3600, 1000000000>::num == std::ratio<3600, 1000000000>::num, "red num");
static_assert(cxx14::ratio<3600, 1000000000>::den == std::ratio<3600, 1000000000>::den, "red den");
static_assert(cxx14::ratio<2, 1000000>::num == std::ratio<2, 1000000>::num, "red num");
static_assert(cxx14::ratio<2, 1000000>::den == std::ratio<2, 1000000>::den, "red den");
static_assert(cxx14::ratio<29, 4611686018427387903>::num == std::ratio<29, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<29, 4611686018427387903>::den == std::ratio<29, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<37, 31>::num == std::ratio<37, 31>::num, "red num");
static_assert(cxx14::ratio<37, 31>::den == std::ratio<37, 31>::den, "red den");
static_assert(cxx14::ratio<41, 9223372036854775806>::num == std::ratio<41, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<41, 9223372036854775806>::den == std::ratio<41, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<60, 4611686018427387903>::num == std::ratio<60, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<60, 4611686018427387903>::den == std::ratio<60, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<2, 999>::num == std::ratio<2, 999>::num, "red num");
static_assert(cxx14::ratio<2, 999>::den == std::ratio<2, 999>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 2>::num == std::ratio<-4611686018427387903, 2>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 2>::den == std::ratio<-4611686018427387903, 2>::den, "red den");
static_assert(cxx14::ratio<60, 3600>::num == std::ratio<60, 3600>::num, "red num");
static_assert(cxx14::ratio<60, 3600>::den == std::ratio<60, 3600>::den, "red den");
static_assert(cxx14::ratio<31, 23>::num == std::ratio<31, 23>::num, "red num");
static_assert(cxx14::ratio<31, 23>::den == std::ratio<31, 23>::den, "red den");
static_assert(cxx14::ratio<17, 2>::num == std::ratio<17, 2>::num, "red num");
static_assert(cxx14::ratio<17, 2>::den == std::ratio<17, 2>::den, "red den");
static_assert(cxx14::ratio<1000, 7>::num == std::ratio<1000, 7>::num, "red num");
static_assert(cxx14::ratio<1000, 7>::den == std::ratio<1000, 7>::den, "red den");
static_assert(cxx14::ratio<23, 9223372036854775807>::num == std::ratio<23, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<23, 9223372036854775807>::den == std::ratio<23, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<999, 47>::num == std::ratio<999, 47>::num, "red num");
static_assert(cxx14::ratio<999, 47>::den == std::ratio<999, 47>::den, "red den");
static_assert(cxx14::ratio<1, 41>::num == std::ratio<1, 41>::num, "red num");
static_assert(cxx14::ratio<1, 41>::den == std::ratio<1, 41>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 17>::num == std::ratio<9223372036854775807, 17>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 17>::den == std::ratio<9223372036854775807, 17>::den, "red den");
static_assert(cxx14::ratio<19, 3600>::num == std::ratio<19, 3600>::num, "red num");
static_assert(cxx14::ratio<19, 3600>::den == std::ratio<19, 3600>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 9223372036854775806>::num == std::ratio<9223372036854775806, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 9223372036854775806>::den == std::ratio<9223372036854775806, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 9223372036854775806>::num == std::ratio<3074457345618258602, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 9223372036854775806>::den == std::ratio<3074457345618258602, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<5, 1000>::num == std::ratio<5, 1000>::num, "red num");
static_assert(cxx14::ratio<5, 1000>::den == std::ratio<5, 1000>::den, "red den");
static_assert(cxx14::ratio<100, 2>::num == std::ratio<100, 2>::num, "red num");
static_assert(cxx14::ratio<100, 2>::den == std::ratio<100, 2>::den, "red den");
static_assert(cxx14::ratio<41, 37>::num == std::ratio<41, 37>::num, "red num");
static_assert(cxx14::ratio<41, 37>::den == std::ratio<41, 37>::den, "red den");
static_assert(cxx14::ratio<1000000000, 4611686018427387903>::num == std::ratio<1000000000, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<1000000000, 4611686018427387903>::den == std::ratio<1000000000, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 19>::num == std::ratio<4611686018427387903, 19>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 19>::den == std::ratio<4611686018427387903, 19>::den, "red den");
static_assert(cxx14::ratio<13, 19>::num == std::ratio<13, 19>::num, "red num");
static_assert(cxx14::ratio<13, 19>::den == std::ratio<13, 19>::den, "red den");
static_assert(cxx14::ratio<1, 60>::num == std::ratio<1, 60>::num, "red num");
static_assert(cxx14::ratio<1, 60>::den == std::ratio<1, 60>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 19>::num == std::ratio<4611686018427387904, 19>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 19>::den == std::ratio<4611686018427387904, 19>::den, "red den");
static_assert(cxx14::ratio<999, 999>::num == std::ratio<999, 999>::num, "red num");
static_assert(cxx14::ratio<999, 999>::den == std::ratio<999, 999>::den, "red den");
static_assert(cxx14::ratio<1000, 9223372036854775806>::num == std::ratio<1000, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<1000, 9223372036854775806>::den == std::ratio<1000, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<41, 3>::num == std::ratio<41, 3>::num, "red num");
static_assert(cxx14::ratio<41, 3>::den == std::ratio<41, 3>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 1000000000>::num == std::ratio<-4611686018427387903, 1000000000>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 1000000000>::den == std::ratio<-4611686018427387903, 1000000000>::den, "red den");
static_assert(cxx14::ratio<13, 5>::num == std::ratio<13, 5>::num, "red num");
static_assert(cxx14::ratio<13, 5>::den == std::ratio<13, 5>::den, "red den");
static_assert(cxx14::ratio<41, 1000000>::num == std::ratio<41, 1000000>::num, "red num");
static_assert(cxx14::ratio<41, 1000000>::den == std::ratio<41, 1000000>::den, "red den");
static_assert(cxx14::ratio<3600, 2>::num == std::ratio<3600, 2>::num, "red num");
static_assert(cxx14::ratio<3600, 2>::den == std::ratio<3600, 2>::den, "red den");
static_assert(cxx14::ratio<37, 13>::num == std::ratio<37, 13>::num, "red num");
static_assert(cxx14::ratio<37, 13>::den == std::ratio<37, 13>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 17>::num == std::ratio<-4611686018427387903, 17>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 17>::den == std::ratio<-4611686018427387903, 17>::den, "red den");
static_assert(cxx14::ratio<29, 2>::num == std::ratio<29, 2>::num, "red num");
static_assert(cxx14::ratio<29, 2>::den == std::ratio<29, 2>::den, "red den");
static_assert(cxx14::ratio<1000, 47>::num == std::ratio<1000, 47>::num, "red num");
static_assert(cxx14::ratio<1000, 47>::den == std::ratio<1000, 47>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 1>::num == std::ratio<2305843009213693952, 1>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 1>::den == std::ratio<2305843009213693952, 1>::den, "red den");
static_assert(cxx14::ratio<100, 31>::num == std::ratio<100, 31>::num, "red num");
static_assert(cxx14::ratio<100, 31>::den == std::ratio<100, 31>::den, "red den");
static_assert(cxx14::ratio<3600, 11>::num == std::ratio<3600, 11>::num, "red num");
static_assert(cxx14::ratio<3600, 11>::den == std::ratio<3600, 11>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 4611686018427387903>::num == std::ratio<9223372036854775807, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 4611686018427387903>::den == std::ratio<9223372036854775807, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 2>::num == std::ratio<4611686018427387904, 2>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 2>::den == std::ratio<4611686018427387904, 2>::den, "red den");
static_assert(cxx14::ratio<19, 17>::num == std::ratio<19, 17>::num, "red num");
static_assert(cxx14::ratio<19, 17>::den == std::ratio<19, 17>::den, "red den");
static_assert(cxx14::ratio<43, 2>::num == std::ratio<43, 2>::num, "red num");
static_assert(cxx14::ratio<43, 2>::den == std::ratio<43, 2>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 11>::num == std::ratio<9223372036854775807, 11>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 11>::den == std::ratio<9223372036854775807, 11>::den, "red den");
static_assert(cxx14::ratio<1024, 4611686018427387903>::num == std::ratio<1024, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<1024, 4611686018427387903>::den == std::ratio<1024, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<23, 17>::num == std::ratio<23, 17>::num, "red num");
static_assert(cxx14::ratio<23, 17>::den == std::ratio<23, 17>::den, "red den");
static_assert(cxx14::ratio<41, 1>::num == std::ratio<41, 1>::num, "red num");
static_assert(cxx14::ratio<41, 1>::den == std::ratio<41, 1>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 47>::num == std::ratio<4611686018427387904, 47>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 47>::den == std::ratio<4611686018427387904, 47>::den, "red den");
static_assert(cxx14::ratio<1, 13>::num == std::ratio<1, 13>::num, "red num");
static_assert(cxx14::ratio<1, 13>::den == std::ratio<1, 13>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 100>::num == std::ratio<4611686018427387903, 100>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 100>::den == std::ratio<4611686018427387903, 100>::den, "red den");
static_assert(cxx14::ratio<19, 1>::num == std::ratio<19, 1>::num, "red num");
static_assert(cxx14::ratio<19, 1>::den == std::ratio<19, 1>::den, "red den");
static_assert(cxx14::ratio<29, 9223372036854775806>::num == std::ratio<29, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<29, 9223372036854775806>::den == std::ratio<29, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 999>::num == std::ratio<-3074457345618258602, 999>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 999>::den == std::ratio<-3074457345618258602, 999>::den, "red den");
static_assert(cxx14::ratio<41, 5>::num == std::ratio<41, 5>::num, "red num");
static_assert(cxx14::ratio<41, 5>::den == std::ratio<41, 5>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 5>::num == std::ratio<4611686018427387903, 5>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 5>::den == std::ratio<4611686018427387903, 5>::den, "red den");
static_assert(cxx14::ratio<37, 11>::num == std::ratio<37, 11>::num, "red num");
static_assert(cxx14::ratio<37, 11>::den == std::ratio<37, 11>::den, "red den");
static_assert(cxx14::ratio<23, 9223372036854775806>::num == std::ratio<23, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<23, 9223372036854775806>::den == std::ratio<23, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<37, 19>::num == std::ratio<37, 19>::num, "red num");
static_assert(cxx14::ratio<37, 19>::den == std::ratio<37, 19>::den, "red den");
static_assert(cxx14::ratio<11, 31>::num == std::ratio<11, 31>::num, "red num");
static_assert(cxx14::ratio<11, 31>::den == std::ratio<11, 31>::den, "red den");
static_assert(cxx14::ratio<1024, -1000>::num == std::ratio<1024, -1000>::num, "red num");
static_assert(cxx14::ratio<1024, -1000>::den == std::ratio<1024, -1000>::den, "red den");
static_assert(cxx14::ratio<41, 9223372036854775807>::num == std::ratio<41, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<41, 9223372036854775807>::den == std::ratio<41, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<43, 3>::num == std::ratio<43, 3>::num, "red num");
static_assert(cxx14::ratio<43, 3>::den == std::ratio<43, 3>::den, "red den");
static_assert(cxx14::ratio<3, 17>::num == std::ratio<3, 17>::num, "red num");
static_assert(cxx14::ratio<3, 17>::den == std::ratio<3, 17>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, -1000>::num == std::ratio<-4611686018427387903, -1000>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, -1000>::den == std::ratio<-4611686018427387903, -1000>::den, "red den");
static_assert(cxx14::ratio<13, 31>::num == std::ratio<13, 31>::num, "red num");
static_assert(cxx14::ratio<13, 31>::den == std::ratio<13, 31>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 47>::num == std::ratio<3074457345618258602, 47>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 47>::den == std::ratio<3074457345618258602, 47>::den, "red den");
static_assert(cxx14::ratio<23, 11>::num == std::ratio<23, 11>::num, "red num");
static_assert(cxx14::ratio<23, 11>::den == std::ratio<23, 11>::den, "red den");
static_assert(cxx14::ratio<41, -1>::num == std::ratio<41, -1>::num, "red num");
static_assert(cxx14::ratio<41, -1>::den == std::ratio<41, -1>::den, "red den");
static_assert(cxx14::ratio<17, 11>::num == std::ratio<17, 11>::num, "red num");
static_assert(cxx14::ratio<17, 11>::den == std::ratio<17, 11>::den, "red den");
static_assert(cxx14::ratio<17, 7>::num == std::ratio<17, 7>::num, "red num");
static_assert(cxx14::ratio<17, 7>::den == std::ratio<17, 7>::den, "red den");
static_assert(cxx14::ratio<23, 100>::num == std::ratio<23, 100>::num, "red num");
static_assert(cxx14::ratio<23, 100>::den == std::ratio<23, 100>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 1>::num == std::ratio<-4611686018427387903, 1>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 1>::den == std::ratio<-4611686018427387903, 1>::den, "red den");
static_assert(cxx14::ratio<17, 4611686018427387903>::num == std::ratio<17, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<17, 4611686018427387903>::den == std::ratio<17, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<5, -3>::num == std::ratio<5, -3>::num, "red num");
static_assert(cxx14::ratio<5, -3>::den == std::ratio<5, -3>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 1000000000>::num == std::ratio<4611686018427387903, 1000000000>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 1000000000>::den == std::ratio<4611686018427387903, 1000000000>::den, "red den");
static_assert(cxx14::ratio<3600, 1024>::num == std::ratio<3600, 1024>::num, "red num");
static_assert(cxx14::ratio<3600, 1024>::den == std::ratio<3600, 1024>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 7>::num == std::ratio<-4611686018427387903, 7>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 7>::den == std::ratio<-4611686018427387903, 7>::den, "red den");
static_assert(cxx14::ratio<23, 1000000000>::num == std::ratio<23, 1000000000>::num, "red num");
static_assert(cxx14::ratio<23, 1000000000>::den == std::ratio<23, 1000000000>::den, "red den");
static_assert(cxx14::ratio<43, 1000000000>::num == std::ratio<43, 1000000000>::num, "red num");
static_assert(cxx14::ratio<43, 1000000000>::den == std::ratio<43, 1000000000>::den, "red den");
static_assert(cxx14::ratio<1000, 31>::num == std::ratio<1000, 31>::num, "red num");
static_assert(cxx14::ratio<1000, 31>::den == std::ratio<1000, 31>::den, "red den");
static_assert(cxx14::ratio<7, 2>::num == std::ratio<7, 2>::num, "red num");
static_assert(cxx14::ratio<7, 2>::den == std::ratio<7, 2>::den, "red den");
static_assert(cxx14::ratio<23, 1024>::num == std::ratio<23, 1024>::num, "red num");
static_assert(cxx14::ratio<23, 1024>::den == std::ratio<23, 1024>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 7>::num == std::ratio<9223372036854775806, 7>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 7>::den == std::ratio<9223372036854775806, 7>::den, "red den");
static_assert(cxx14::ratio<2, 3600>::num == std::ratio<2, 3600>::num, "red num");
static_assert(cxx14::ratio<2, 3600>::den == std::ratio<2, 3600>::den, "red den");
static_assert(cxx14::ratio<1000000, 1000000>::num == std::ratio<1000000, 1000000>::num, "red num");
static_assert(cxx14::ratio<1000000, 1000000>::den == std::ratio<1000000, 1000000>::den, "red den");
static_assert(cxx14::ratio<2, 1>::num == std::ratio<2, 1>::num, "red num");
static_assert(cxx14::ratio<2, 1>::den == std::ratio<2, 1>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 1000>::num == std::ratio<9223372036854775806, 1000>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 1000>::den == std::ratio<9223372036854775806, 1000>::den, "red den");
static_assert(cxx14::ratio<17, 100>::num == std::ratio<17, 100>::num, "red num");
static_assert(cxx14::ratio<17, 100>::den == std::ratio<17, 100>::den, "red den");
static_assert(cxx14::ratio<29, 43>::num == std::ratio<29, 43>::num, "red num");
static_assert(cxx14::ratio<29, 43>::den == std::ratio<29, 43>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 9223372036854775807>::num == std::ratio<9223372036854775806, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 9223372036854775807>::den == std::ratio<9223372036854775806, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<29, 1000000>::num == std::ratio<29, 1000000>::num, "red num");
static_assert(cxx14::ratio<29, 1000000>::den == std::ratio<29, 1000000>::den, "red den");
static_assert(cxx14::ratio<47, 999>::num == std::ratio<47, 999>::num, "red num");
static_assert(cxx14::ratio<47, 999>::den == std::ratio<47, 999>::den, "red den");
static_assert(cxx14::ratio<13, 2>::num == std::ratio<13, 2>::num, "red num");
static_assert(cxx14::ratio<13, 2>::den == std::ratio<13, 2>::den, "red den");
static_assert(cxx14::ratio<29, 5>::num == std::ratio<29, 5>::num, "red num");
static_assert(cxx14::ratio<29, 5>::den == std::ratio<29, 5>::den, "red den");
static_assert(cxx14::ratio<23, 31>::num == std::ratio<23, 31>::num, "red num");
static_assert(cxx14::ratio<23, 31>::den == std::ratio<23, 31>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 4611686018427387903>::num == std::ratio<9223372036854775806, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 4611686018427387903>::den == std::ratio<9223372036854775806, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 19>::num == std::ratio<9223372036854775806, 19>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 19>::den == std::ratio<9223372036854775806, 19>::den, "red den");
static_assert(cxx14::ratio<19, 19>::num == std::ratio<19, 19>::num, "red num");
static_assert(cxx14::ratio<19, 19>::den == std::ratio<19, 19>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 60>::num == std::ratio<4611686018427387903, 60>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 60>::den == std::ratio<4611686018427387903, 60>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 11>::num == std::ratio<3074457345618258602, 11>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 11>::den == std::ratio<3074457345618258602, 11>::den, "red den");
static_assert(cxx14::ratio<23, 1000>::num == std::ratio<23, 1000>::num, "red num");
static_assert(cxx14::ratio<23, 1000>::den == std::ratio<23, 1000>::den, "red den");
static_assert(cxx14::ratio<3600, 4611686018427387903>::num == std::ratio<3600, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<3600, 4611686018427387903>::den == std::ratio<3600, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<23, -3>::num == std::ratio<23, -3>::num, "red num");
static_assert(cxx14::ratio<23, -3>::den == std::ratio<23, -3>::den, "red den");
static_assert(cxx14::ratio<1000, 13>::num == std::ratio<1000, 13>::num, "red num");
static_assert(cxx14::ratio<1000, 13>::den == std::ratio<1000, 13>::den, "red den");
static_assert(cxx14::ratio<1, 5>::num == std::ratio<1, 5>::num, "red num");
static_assert(cxx14::ratio<1, 5>::den == std::ratio<1, 5>::den, "red den");
static_assert(cxx14::ratio<100, 11>::num == std::ratio<100, 11>::num, "red num");
static_assert(cxx14::ratio<100, 11>::den == std::ratio<100, 11>::den, "red den");
static_assert(cxx14::ratio<29, 7>::num == std::ratio<29, 7>::num, "red num");
static_assert(cxx14::ratio<29, 7>::den == std::ratio<29, 7>::den, "red den");
static_assert(cxx14::ratio<43, 1>::num == std::ratio<43, 1>::num, "red num");
static_assert(cxx14::ratio<43, 1>::den == std::ratio<43, 1>::den, "red den");
static_assert(cxx14::ratio<3, 100>::num == std::ratio<3, 100>::num, "red num");
static_assert(cxx14::ratio<3, 100>::den == std::ratio<3, 100>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 37>::num == std::ratio<9223372036854775806, 37>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 37>::den == std::ratio<9223372036854775806, 37>::den, "red den");
static_assert(cxx14::ratio<13, 29>::num == std::ratio<13, 29>::num, "red num");
static_assert(cxx14::ratio<13, 29>::den == std::ratio<13, 29>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 5>::num == std::ratio<2305843009213693952, 5>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 5>::den == std::ratio<2305843009213693952, 5>::den, "red den");
static_assert(cxx14::ratio<3, 11>::num == std::ratio<3, 11>::num, "red num");
static_assert(cxx14::ratio<3, 11>::den == std::ratio<3, 11>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 7>::num == std::ratio<4611686018427387903, 7>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 7>::den == std::ratio<4611686018427387903, 7>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 3>::num == std::ratio<2305843009213693952, 3>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 3>::den == std::ratio<2305843009213693952, 3>::den, "red den");
static_assert(cxx14::ratio<29, 60>::num == std::ratio<29, 60>::num, "red num");
static_assert(cxx14::ratio<29, 60>::den == std::ratio<29, 60>::den, "red den");
static_assert(cxx14::ratio<19, 1024>::num == std::ratio<19, 1024>::num, "red num");
static_assert(cxx14::ratio<19, 1024>::den == std::ratio<19, 1024>::den, "red den");
static_assert(cxx14::ratio<37, 1024>::num == std::ratio<37, 1024>::num, "red num");
static_assert(cxx14::ratio<37, 1024>::den == std::ratio<37, 1024>::den, "red den");
static_assert(cxx14::ratio<31, -1000>::num == std::ratio<31, -1000>::num, "red num");
static_assert(cxx14::ratio<31, -1000>::den == std::ratio<31, -1000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 41>::num == std::ratio<9223372036854775806, 41>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 41>::den == std::ratio<9223372036854775806, 41>::den, "red den");
static_assert(cxx14::ratio<1000000, 47>::num == std::ratio<1000000, 47>::num, "red num");
static_assert(cxx14::ratio<1000000, 47>::den == std::ratio<1000000, 47>::den, "red den");
static_assert(cxx14::ratio<2, 23>::num == std::ratio<2, 23>::num, "red num");
static_assert(cxx14::ratio<2, 23>::den == std::ratio<2, 23>::den, "red den");
static_assert(cxx14::ratio<31, 7>::num == std::ratio<31, 7>::num, "red num");
static_assert(cxx14::ratio<31, 7>::den == std::ratio<31, 7>::den, "red den");
static_assert(cxx14::ratio<19, 37>::num == std::ratio<19, 37>::num, "red num");
static_assert(cxx14::ratio<19, 37>::den == std::ratio<19, 37>::den, "red den");
static_assert(cxx14::ratio<31, 1000000000>::num == std::ratio<31, 1000000000>::num, "red num");
static_assert(cxx14::ratio<31, 1000000000>::den == std::ratio<31, 1000000000>::den, "red den");
static_assert(cxx14::ratio<1000000000, -1>::num == std::ratio<1000000000, -1>::num, "red num");
static_assert(cxx14::ratio<1000000000, -1>::den == std::ratio<1000000000, -1>::den, "red den");
static_assert(cxx14::ratio<41, -3>::num == std::ratio<41, -3>::num, "red num");
static_assert(cxx14::ratio<41, -3>::den == std::ratio<41, -3>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, -1>::num == std::ratio<4611686018427387904, -1>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, -1>::den == std::ratio<4611686018427387904, -1>::den, "red den");
static_assert(cxx14::ratio<41, -1000>::num == std::ratio<41, -1000>::num, "red num");
static_assert(cxx14::ratio<41, -1000>::den == std::ratio<41, -1000>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 43>::num == std::ratio<-3074457345618258602, 43>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 43>::den == std::ratio<-3074457345618258602, 43>::den, "red den");
static_assert(cxx14::ratio<7, 23>::num == std::ratio<7, 23>::num, "red num");
static_assert(cxx14::ratio<7, 23>::den == std::ratio<7, 23>::den, "red den");
static_assert(cxx14::ratio<19, 3>::num == std::ratio<19, 3>::num, "red num");
static_assert(cxx14::ratio<19, 3>::den == std::ratio<19, 3>::den, "red den");
static_assert(cxx14::ratio<2, 5>::num == std::ratio<2, 5>::num, "red num");
static_assert(cxx14::ratio<2, 5>::den == std::ratio<2, 5>::den, "red den");
static_assert(cxx14::ratio<1000, 9223372036854775807>::num == std::ratio<1000, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<1000, 9223372036854775807>::den == std::ratio<1000, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 1000000>::num == std::ratio<4611686018427387903, 1000000>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 1000000>::den == std::ratio<4611686018427387903, 1000000>::den, "red den");
static_assert(cxx14::ratio<47, 47>::num == std::ratio<47, 47>::num, "red num");
static_assert(cxx14::ratio<47, 47>::den == std::ratio<47, 47>::den, "red den");
static_assert(cxx14::ratio<31, 1>::num == std::ratio<31, 1>::num, "red num");
static_assert(cxx14::ratio<31, 1>::den == std::ratio<31, 1>::den, "red den");
static_assert(cxx14::ratio<2, 11>::num == std::ratio<2, 11>::num, "red num");
static_assert(cxx14::ratio<2, 11>::den == std::ratio<2, 11>::den, "red den");
static_assert(cxx14::ratio<17, 1000000000>::num == std::ratio<17, 1000000000>::num, "red num");
static_assert(cxx14::ratio<17, 1000000000>::den == std::ratio<17, 1000000000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 999>::num == std::ratio<9223372036854775807, 999>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 999>::den == std::ratio<9223372036854775807, 999>::den, "red den");
static_assert(cxx14::ratio<43, 4611686018427387903>::num == std::ratio<43, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<43, 4611686018427387903>::den == std::ratio<43, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<19, 29>::num == std::ratio<19, 29>::num, "red num");
static_assert(cxx14::ratio<19, 29>::den == std::ratio<19, 29>::den, "red den");
static_assert(cxx14::ratio<31, 37>::num == std::ratio<31, 37>::num, "red num");
static_assert(cxx14::ratio<31, 37>::den == std::ratio<31, 37>::den, "red den");
static_assert(cxx14::ratio<23, 3>::num == std::ratio<23, 3>::num, "red num");
static_assert(cxx14::ratio<23, 3>::den == std::ratio<23, 3>::den, "red den");
static_assert(cxx14::ratio<60, 19>::num == std::ratio<60, 19>::num, "red num");
static_assert(cxx14::ratio<60, 19>::den == std::ratio<60, 19>::den, "red den");
static_assert(cxx14::ratio<43, 5>::num == std::ratio<43, 5>::num, "red num");
static_assert(cxx14::ratio<43, 5>::den == std::ratio<43, 5>::den, "red den");
static_assert(cxx14::ratio<17, 3600>::num == std::ratio<17, 3600>::num, "red num");
static_assert(cxx14::ratio<17, 3600>::den == std::ratio<17, 3600>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 3>::num == std::ratio<-4611686018427387903, 3>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 3>::den == std::ratio<-4611686018427387903, 3>::den, "red den");
static_assert(cxx14::ratio<1024, 3600>::num == std::ratio<1024, 3600>::num, "red num");
static_assert(cxx14::ratio<1024, 3600>::den == std::ratio<1024, 3600>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 1000>::num == std::ratio<-4611686018427387903, 1000>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 1000>::den == std::ratio<-4611686018427387903, 1000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 1000000000>::num == std::ratio<9223372036854775807, 1000000000>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 1000000000>::den == std::ratio<9223372036854775807, 1000000000>::den, "red den");
static_assert(cxx14::ratio<1000000000, 1024>::num == std::ratio<1000000000, 1024>::num, "red num");
static_assert(cxx14::ratio<1000000000, 1024>::den == std::ratio<1000000000, 1024>::den, "red den");
static_assert(cxx14::ratio<1, 47>::num == std::ratio<1, 47>::num, "red num");
static_assert(cxx14::ratio<1, 47>::den == std::ratio<1, 47>::den, "red den");
static_assert(cxx14::ratio<29, 41>::num == std::ratio<29, 41>::num, "red num");
static_assert(cxx14::ratio<29, 41>::den == std::ratio<29, 41>::den, "red den");
static_assert(cxx14::ratio<37, 1000000>::num == std::ratio<37, 1000000>::num, "red num");
static_assert(cxx14::ratio<37, 1000000>::den == std::ratio<37, 1000000>::den, "red den");
static_assert(cxx14::ratio<1000, 41>::num == std::ratio<1000, 41>::num, "red num");
static_assert(cxx14::ratio<1000, 41>::den == std::ratio<1000, 41>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 41>::num == std::ratio<3074457345618258602, 41>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 41>::den == std::ratio<3074457345618258602, 41>::den, "red den");
static_assert(cxx14::ratio<29, 37>::num == std::ratio<29, 37>::num, "red num");
static_assert(cxx14::ratio<29, 37>::den == std::ratio<29, 37>::den, "red den");
static_assert(cxx14::ratio<19, 9223372036854775806>::num == std::ratio<19, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<19, 9223372036854775806>::den == std::ratio<19, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<37, 60>::num == std::ratio<37, 60>::num, "red num");
static_assert(cxx14::ratio<37, 60>::den == std::ratio<37, 60>::den, "red den");
static_assert(cxx14::ratio<29, 9223372036854775807>::num == std::ratio<29, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<29, 9223372036854775807>::den == std::ratio<29, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 47>::num == std::ratio<-3074457345618258602, 47>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 47>::den == std::ratio<-3074457345618258602, 47>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 1024>::num == std::ratio<3074457345618258602, 1024>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 1024>::den == std::ratio<3074457345618258602, 1024>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 60>::num == std::ratio<3074457345618258602, 60>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 60>::den == std::ratio<3074457345618258602, 60>::den, "red den");
static_assert(cxx14::ratio<100, 1000000>::num == std::ratio<100, 1000000>::num, "red num");
static_assert(cxx14::ratio<100, 1000000>::den == std::ratio<100, 1000000>::den, "red den");
static_assert(cxx14::ratio<7, -3>::num == std::ratio<7, -3>::num, "red num");
static_assert(cxx14::ratio<7, -3>::den == std::ratio<7, -3>::den, "red den");
static_assert(cxx14::ratio<47, 3600>::num == std::ratio<47, 3600>::num, "red num");
static_assert(cxx14::ratio<47, 3600>::den == std::ratio<47, 3600>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 17>::num == std::ratio<4611686018427387903, 17>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 17>::den == std::ratio<4611686018427387903, 17>::den, "red den");
static_assert(cxx14::ratio<100, 19>::num == std::ratio<100, 19>::num, "red num");
static_assert(cxx14::ratio<100, 19>::den == std::ratio<100, 19>::den, "red den");
static_assert(cxx14::ratio<1024, 23>::num == std::ratio<1024, 23>::num, "red num");
static_assert(cxx14::ratio<1024, 23>::den == std::ratio<1024, 23>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 23>::num == std::ratio<9223372036854775806, 23>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 23>::den == std::ratio<9223372036854775806, 23>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 41>::num == std::ratio<4611686018427387904, 41>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 41>::den == std::ratio<4611686018427387904, 41>::den, "red den");
static_assert(cxx14::ratio<23, 1>::num == std::ratio<23, 1>::num, "red num");
static_assert(cxx14::ratio<23, 1>::den == std::ratio<23, 1>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 7>::num == std::ratio<3074457345618258602, 7>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 7>::den == std::ratio<3074457345618258602, 7>::den, "red den");
static_assert(cxx14::ratio<1000000, 23>::num == std::ratio<1000000, 23>::num, "red num");
static_assert(cxx14::ratio<1000000, 23>::den == std::ratio<1000000, 23>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 29>::num == std::ratio<2305843009213693952, 29>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 29>::den == std::ratio<2305843009213693952, 29>::den, "red den");
static_assert(cxx14::ratio<1000, 100>::num == std::ratio<1000, 100>::num, "red num");
static_assert(cxx14::ratio<1000, 100>::den == std::ratio<1000, 100>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 37>::num == std::ratio<3074457345618258602, 37>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 37>::den == std::ratio<3074457345618258602, 37>::den, "red den");
static_assert(cxx14::ratio<1, 31>::num == std::ratio<1, 31>::num, "red num");
static_assert(cxx14::ratio<1, 31>::den == std::ratio<1, 31>::den, "red den");
static_assert(cxx14::ratio<37, 9223372036854775807>::num == std::ratio<37, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<37, 9223372036854775807>::den == std::ratio<37, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 100>::num == std::ratio<9223372036854775807, 100>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 100>::den == std::ratio<9223372036854775807, 100>::den, "red den");
static_assert(cxx14::ratio<29, 1>::num == std::ratio<29, 1>::num, "red num");
static_assert(cxx14::ratio<29, 1>::den == std::ratio<29, 1>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 43>::num == std::ratio<-4611686018427387903, 43>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 43>::den == std::ratio<-4611686018427387903, 43>::den, "red den");
static_assert(cxx14::ratio<3, 41>::num == std::ratio<3, 41>::num, "red num");
static_assert(cxx14::ratio<3, 41>::den == std::ratio<3, 41>::den, "red den");
static_assert(cxx14::ratio<60, 13>::num == std::ratio<60, 13>::num, "red num");
static_assert(cxx14::ratio<60, 13>::den == std::ratio<60, 13>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 43>::num == std::ratio<4611686018427387903, 43>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 43>::den == std::ratio<4611686018427387903, 43>::den, "red den");
static_assert(cxx14::ratio<2, 60>::num == std::ratio<2, 60>::num, "red num");
static_assert(cxx14::ratio<2, 60>::den == std::ratio<2, 60>::den, "red den");
static_assert(cxx14::ratio<1, 3>::num == std::ratio<1, 3>::num, "red num");
static_assert(cxx14::ratio<1, 3>::den == std::ratio<1, 3>::den, "red den");
static_assert(cxx14::ratio<100, 9223372036854775806>::num == std::ratio<100, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<100, 9223372036854775806>::den == std::ratio<100, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<7, 17>::num == std::ratio<7, 17>::num, "red num");
static_assert(cxx14::ratio<7, 17>::den == std::ratio<7, 17>::den, "red den");
static_assert(cxx14::ratio<5, 37>::num == std::ratio<5, 37>::num, "red num");
static_assert(cxx14::ratio<5, 37>::den == std::ratio<5, 37>::den, "red den");
static_assert(cxx14::ratio<1024, 13>::num == std::ratio<1024, 13>::num, "red num");
static_assert(cxx14::ratio<1024, 13>::den == std::ratio<1024, 13>::den, "red den");
static_assert(cxx14::ratio<999, 3>::num == std::ratio<999, 3>::num, "red num");
static_assert(cxx14::ratio<999, 3>::den == std::ratio<999, 3>::den, "red den");
static_assert(cxx14::ratio<3600, 31>::num == std::ratio<3600, 31>::num, "red num");
static_assert(cxx14::ratio<3600, 31>::den == std::ratio<3600, 31>::den, "red den");
static_assert(cxx14::ratio<43, -3>::num == std::ratio<43, -3>::num, "red num");
static_assert(cxx14::ratio<43, -3>::den == std::ratio<43, -3>::den, "red den");
static_assert(cxx14::ratio<1000, -1>::num == std::ratio<1000, -1>::num, "red num");
static_assert(cxx14::ratio<1000, -1>::den == std::ratio<1000, -1>::den, "red den");
static_assert(cxx14::ratio<1000000, -1000>::num == std::ratio<1000000, -1000>::num, "red num");
static_assert(cxx14::ratio<1000000, -1000>::den == std::ratio<1000000, -1000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 43>::num == std::ratio<9223372036854775807, 43>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 43>::den == std::ratio<9223372036854775807, 43>::den, "red den");
static_assert(cxx14::ratio<47, 7>::num == std::ratio<47, 7>::num, "red num");
static_assert(cxx14::ratio<47, 7>::den == std::ratio<47, 7>::den, "red den");
static_assert(cxx14::ratio<100, 1>::num == std::ratio<100, 1>::num, "red num");
static_assert(cxx14::ratio<100, 1>::den == std::ratio<100, 1>::den, "red den");
static_assert(cxx14::ratio<5, 3600>::num == std::ratio<5, 3600>::num, "red num");
static_assert(cxx14::ratio<5, 3600>::den == std::ratio<5, 3600>::den, "red den");
static_assert(cxx14::ratio<1000000000, 31>::num == std::ratio<1000000000, 31>::num, "red num");
static_assert(cxx14::ratio<1000000000, 31>::den == std::ratio<1000000000, 31>::den, "red den");
static_assert(cxx14::ratio<1, 100>::num == std::ratio<1, 100>::num, "red num");
static_assert(cxx14::ratio<1, 100>::den == std::ratio<1, 100>::den, "red den");
static_assert(cxx14::ratio<41, 13>::num == std::ratio<41, 13>::num, "red num");
static_assert(cxx14::ratio<41, 13>::den == std::ratio<41, 13>::den, "red den");
static_assert(cxx14::ratio<100, 13>::num == std::ratio<100, 13>::num, "red num");
static_assert(cxx14::ratio<100, 13>::den == std::ratio<100, 13>::den, "red den");
static_assert(cxx14::ratio<23, 29>::num == std::ratio<23, 29>::num, "red num");
static_assert(cxx14::ratio<23, 29>::den == std::ratio<23, 29>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 3600>::num == std::ratio<4611686018427387904, 3600>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 3600>::den == std::ratio<4611686018427387904, 3600>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 1024>::num == std::ratio<4611686018427387904, 1024>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 1024>::den == std::ratio<4611686018427387904, 1024>::den, "red den");
static_assert(cxx14::ratio<43, 7>::num == std::ratio<43, 7>::num, "red num");
static_assert(cxx14::ratio<43, 7>::den == std::ratio<43, 7>::den, "red den");
static_assert(cxx14::ratio<3600, 60>::num == std::ratio<3600, 60>::num, "red num");
static_assert(cxx14::ratio<3600, 60>::den == std::ratio<3600, 60>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 31>::num == std::ratio<3074457345618258602, 31>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 31>::den == std::ratio<3074457345618258602, 31>::den, "red den");
static_assert(cxx14::ratio<43, 41>::num == std::ratio<43, 41>::num, "red num");
static_assert(cxx14::ratio<43, 41>::den == std::ratio<43, 41>::den, "red den");
static_assert(cxx14::ratio<3, 1024>::num == std::ratio<3, 1024>::num, "red num");
static_assert(cxx14::ratio<3, 1024>::den == std::ratio<3, 1024>::den, "red den");
static_assert(cxx14::ratio<5, 7>::num == std::ratio<5, 7>::num, "red num");
static_assert(cxx14::ratio<5, 7>::den == std::ratio<5, 7>::den, "red den");
static_assert(cxx14::ratio<17, -3>::num == std::ratio<17, -3>::num, "red num");
static_assert(cxx14::ratio<17, -3>::den == std::ratio<17, -3>::den, "red den");
static_assert(cxx14::ratio<1000000000, 29>::num == std::ratio<1000000000, 29>::num, "red num");
static_assert(cxx14::ratio<1000000000, 29>::den == std::ratio<1000000000, 29>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 11>::num == std::ratio<9223372036854775806, 11>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 11>::den == std::ratio<9223372036854775806, 11>::den, "red den");
static_assert(cxx14::ratio<31, -1>::num == std::ratio<31, -1>::num, "red num");
static_assert(cxx14::ratio<31, -1>::den == std::ratio<31, -1>::den, "red den");
static_assert(cxx14::ratio<1024, 37>::num == std::ratio<1024, 37>::num, "red num");
static_assert(cxx14::ratio<1024, 37>::den == std::ratio<1024, 37>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 37>::num == std::ratio<2305843009213693952, 37>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 37>::den == std::ratio<2305843009213693952, 37>::den, "red den");
static_assert(cxx14::ratio<1000, 19>::num == std::ratio<1000, 19>::num, "red num");
static_assert(cxx14::ratio<1000, 19>::den == std::ratio<1000, 19>::den, "red den");
static_assert(cxx14::ratio<31, 41>::num == std::ratio<31, 41>::num, "red num");
static_assert(cxx14::ratio<31, 41>::den == std::ratio<31, 41>::den, "red den");
static_assert(cxx14::ratio<3600, 100>::num == std::ratio<3600, 100>::num, "red num");
static_assert(cxx14::ratio<3600, 100>::den == std::ratio<3600, 100>::den, "red den");
static_assert(cxx14::ratio<999, -3>::num == std::ratio<999, -3>::num, "red num");
static_assert(cxx14::ratio<999, -3>::den == std::ratio<999, -3>::den, "red den");
static_assert(cxx14::ratio<3600, 13>::num == std::ratio<3600, 13>::num, "red num");
static_assert(cxx14::ratio<3600, 13>::den == std::ratio<3600, 13>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, -1000>::num == std::ratio<2305843009213693952, -1000>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, -1000>::den == std::ratio<2305843009213693952, -1000>::den, "red den");
static_assert(cxx14::ratio<999, 1000>::num == std::ratio<999, 1000>::num, "red num");
static_assert(cxx14::ratio<999, 1000>::den == std::ratio<999, 1000>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 11>::num == std::ratio<2305843009213693952, 11>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 11>::den == std::ratio<2305843009213693952, 11>::den, "red den");
static_assert(cxx14::ratio<17, 29>::num == std::ratio<17, 29>::num, "red num");
static_assert(cxx14::ratio<17, 29>::den == std::ratio<17, 29>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 7>::num == std::ratio<9223372036854775807, 7>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 7>::den == std::ratio<9223372036854775807, 7>::den, "red den");
static_assert(cxx14::ratio<29, 1024>::num == std::ratio<29, 1024>::num, "red num");
static_assert(cxx14::ratio<29, 1024>::den == std::ratio<29, 1024>::den, "red den");
static_assert(cxx14::ratio<2, 13>::num == std::ratio<2, 13>::num, "red num");
static_assert(cxx14::ratio<2, 13>::den == std::ratio<2, 13>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 9223372036854775807>::num == std::ratio<-3074457345618258602, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 9223372036854775807>::den == std::ratio<-3074457345618258602, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<100, 3>::num == std::ratio<100, 3>::num, "red num");
static_assert(cxx14::ratio<100, 3>::den == std::ratio<100, 3>::den, "red den");
static_assert(cxx14::ratio<1000000000, 7>::num == std::ratio<1000000000, 7>::num, "red num");
static_assert(cxx14::ratio<1000000000, 7>::den == std::ratio<1000000000, 7>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 2>::num == std::ratio<9223372036854775806, 2>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 2>::den == std::ratio<9223372036854775806, 2>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, -1000>::num == std::ratio<4611686018427387903, -1000>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, -1000>::den == std::ratio<4611686018427387903, -1000>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 29>::num == std::ratio<-3074457345618258602, 29>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 29>::den == std::ratio<-3074457345618258602, 29>::den, "red den");
static_assert(cxx14::ratio<29, -3>::num == std::ratio<29, -3>::num, "red num");
static_assert(cxx14::ratio<29, -3>::den == std::ratio<29, -3>::den, "red den");
static_assert(cxx14::ratio<1000000000, 2>::num == std::ratio<1000000000, 2>::num, "red num");
static_assert(cxx14::ratio<1000000000, 2>::den == std::ratio<1000000000, 2>::den, "red den");
static_assert(cxx14::ratio<37, 2>::num == std::ratio<37, 2>::num, "red num");
static_assert(cxx14::ratio<37, 2>::den == std::ratio<37, 2>::den, "red den");
static_assert(cxx14::ratio<5, 31>::num == std::ratio<5, 31>::num, "red num");
static_assert(cxx14::ratio<5, 31>::den == std::ratio<5, 31>::den, "red den");
static_assert(cxx14::ratio<11, -3>::num == std::ratio<11, -3>::num, "red num");
static_assert(cxx14::ratio<11, -3>::den == std::ratio<11, -3>::den, "red den");
static_assert(cxx14::ratio<60, 17>::num == std::ratio<60, 17>::num, "red num");
static_assert(cxx14::ratio<60, 17>::den == std::ratio<60, 17>::den, "red den");
static_assert(cxx14::ratio<5, 1024>::num == std::ratio<5, 1024>::num, "red num");
static_assert(cxx14::ratio<5, 1024>::den == std::ratio<5, 1024>::den, "red den");
static_assert(cxx14::ratio<47, 11>::num == std::ratio<47, 11>::num, "red num");
static_assert(cxx14::ratio<47, 11>::den == std::ratio<47, 11>::den, "red den");
static_assert(cxx14::ratio<11, 17>::num == std::ratio<11, 17>::num, "red num");
static_assert(cxx14::ratio<11, 17>::den == std::ratio<11, 17>::den, "red den");
static_assert(cxx14::ratio<100, 47>::num == std::ratio<100, 47>::num, "red num");
static_assert(cxx14::ratio<100, 47>::den == std::ratio<100, 47>::den, "red den");
static_assert(cxx14::ratio<3600, 1000000>::num == std::ratio<3600, 1000000>::num, "red num");
static_assert(cxx14::ratio<3600, 1000000>::den == std::ratio<3600, 1000000>::den, "red den");
static_assert(cxx14::ratio<23, 23>::num == std::ratio<23, 23>::num, "red num");
static_assert(cxx14::ratio<23, 23>::den == std::ratio<23, 23>::den, "red den");
static_assert(cxx14::ratio<47, 37>::num == std::ratio<47, 37>::num, "red num");
static_assert(cxx14::ratio<47, 37>::den == std::ratio<47, 37>::den, "red den");
static_assert(cxx14::ratio<31, 13>::num == std::ratio<31, 13>::num, "red num");
static_assert(cxx14::ratio<31, 13>::den == std::ratio<31, 13>::den, "red den");
static_assert(cxx14::ratio<17, 31>::num == std::ratio<17, 31>::num, "red num");
static_assert(cxx14::ratio<17, 31>::den == std::ratio<17, 31>::den, "red den");
static_assert(cxx14::ratio<31, 3>::num == std::ratio<31, 3>::num, "red num");
static_assert(cxx14::ratio<31, 3>::den == std::ratio<31, 3>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 1000000000>::num == std::ratio<3074457345618258602, 1000000000>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 1000000000>::den == std::ratio<3074457345618258602, 1000000000>::den, "red den");
static_assert(cxx14::ratio<2, -1>::num == std::ratio<2, -1>::num, "red num");
static_assert(cxx14::ratio<2, -1>::den == std::ratio<2, -1>::den, "red den");
static_assert(cxx14::ratio<1000000, 3600>::num == std::ratio<1000000, 3600>::num, "red num");
static_assert(cxx14::ratio<1000000, 3600>::den == std::ratio<1000000, 3600>::den, "red den");
static_assert(cxx14::ratio<1000, 1000000>::num == std::ratio<1000, 1000000>::num, "red num");
static_assert(cxx14::ratio<1000, 1000000>::den == std::ratio<1000, 1000000>::den, "red den");
static_assert(cxx14::ratio<19, 5>::num == std::ratio<19, 5>::num, "red num");
static_assert(cxx14::ratio<19, 5>::den == std::ratio<19, 5>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 43>::num == std::ratio<2305843009213693952, 43>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 43>::den == std::ratio<2305843009213693952, 43>::den, "red den");
static_assert(cxx14::ratio<5, 17>::num == std::ratio<5, 17>::num, "red num");
static_assert(cxx14::ratio<5, 17>::den == std::ratio<5, 17>::den, "red den");
static_assert(cxx14::ratio<23, 37>::num == std::ratio<23, 37>::num, "red num");
static_assert(cxx14::ratio<23, 37>::den == std::ratio<23, 37>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 1>::num == std::ratio<9223372036854775807, 1>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 1>::den == std::ratio<9223372036854775807, 1>::den, "red den");
static_assert(cxx14::ratio<1000000, 9223372036854775807>::num == std::ratio<1000000, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<1000000, 9223372036854775807>::den == std::ratio<1000000, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<999, 29>::num == std::ratio<999, 29>::num, "red num");
static_assert(cxx14::ratio<999, 29>::den == std::ratio<999, 29>::den, "red den");
static_assert(cxx14::ratio<1, 17>::num == std::ratio<1, 17>::num, "red num");
static_assert(cxx14::ratio<1, 17>::den == std::ratio<1, 17>::den, "red den");
static_assert(cxx14::ratio<1, 999>::num == std::ratio<1, 999>::num, "red num");
static_assert(cxx14::ratio<1, 999>::den == std::ratio<1, 999>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 43>::num == std::ratio<9223372036854775806, 43>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 43>::den == std::ratio<9223372036854775806, 43>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, -1>::num == std::ratio<3074457345618258602, -1>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, -1>::den == std::ratio<3074457345618258602, -1>::den, "red den");
static_assert(cxx14::ratio<11, 9223372036854775807>::num == std::ratio<11, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<11, 9223372036854775807>::den == std::ratio<11, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<1000000000, 1000000>::num == std::ratio<1000000000, 1000000>::num, "red num");
static_assert(cxx14::ratio<1000000000, 1000000>::den == std::ratio<1000000000, 1000000>::den, "red den");
static_assert(cxx14::ratio<5, 2>::num == std::ratio<5, 2>::num, "red num");
static_assert(cxx14::ratio<5, 2>::den == std::ratio<5, 2>::den, "red den");
static_assert(cxx14::ratio<31, 43>::num == std::ratio<31, 43>::num, "red num");
static_assert(cxx14::ratio<31, 43>::den == std::ratio<31, 43>::den, "red den");
static_assert(cxx14::ratio<19, 60>::num == std::ratio<19, 60>::num, "red num");
static_assert(cxx14::ratio<19, 60>::den == std::ratio<19, 60>::den, "red den");
static_assert(cxx14::ratio<1000000, 999>::num == std::ratio<1000000, 999>::num, "red num");
static_assert(cxx14::ratio<1000000, 999>::den == std::ratio<1000000, 999>::den, "red den");
static_assert(cxx14::ratio<7, 9223372036854775806>::num == std::ratio<7, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<7, 9223372036854775806>::den == std::ratio<7, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<1024, 41>::num == std::ratio<1024, 41>::num, "red num");
static_assert(cxx14::ratio<1024, 41>::den == std::ratio<1024, 41>::den, "red den");
static_assert(cxx14::ratio<37, 9223372036854775806>::num == std::ratio<37, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<37, 9223372036854775806>::den == std::ratio<37, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<1000000000, 43>::num == std::ratio<1000000000, 43>::num, "red num");
static_assert(cxx14::ratio<1000000000, 43>::den == std::ratio<1000000000, 43>::den, "red den");
static_assert(cxx14::ratio<11, 13>::num == std::ratio<11, 13>::num, "red num");
static_assert(cxx14::ratio<11, 13>::den == std::ratio<11, 13>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 17>::num == std::ratio<4611686018427387904, 17>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 17>::den == std::ratio<4611686018427387904, 17>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 100>::num == std::ratio<3074457345618258602, 100>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 100>::den == std::ratio<3074457345618258602, 100>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 29>::num == std::ratio<9223372036854775807, 29>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 29>::den == std::ratio<9223372036854775807, 29>::den, "red den");
static_assert(cxx14::ratio<100, 41>::num == std::ratio<100, 41>::num, "red num");
static_assert(cxx14::ratio<100, 41>::den == std::ratio<100, 41>::den, "red den");
static_assert(cxx14::ratio<1, -3>::num == std::ratio<1, -3>::num, "red num");
static_assert(cxx14::ratio<1, -3>::den == std::ratio<1, -3>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 9223372036854775806>::num == std::ratio<-4611686018427387903, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 9223372036854775806>::den == std::ratio<-4611686018427387903, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<3600, 9223372036854775807>::num == std::ratio<3600, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<3600, 9223372036854775807>::den == std::ratio<3600, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<2, -1000>::num == std::ratio<2, -1000>::num, "red num");
static_assert(cxx14::ratio<2, -1000>::den == std::ratio<2, -1000>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 4611686018427387903>::num == std::ratio<-4611686018427387903, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 4611686018427387903>::den == std::ratio<-4611686018427387903, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 1000000000>::num == std::ratio<-3074457345618258602, 1000000000>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 1000000000>::den == std::ratio<-3074457345618258602, 1000000000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, -1>::num == std::ratio<9223372036854775806, -1>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, -1>::den == std::ratio<9223372036854775806, -1>::den, "red den");
static_assert(cxx14::ratio<1, 1000000>::num == std::ratio<1, 1000000>::num, "red num");
static_assert(cxx14::ratio<1, 1000000>::den == std::ratio<1, 1000000>::den, "red den");
static_assert(cxx14::ratio<47, -3>::num == std::ratio<47, -3>::num, "red num");
static_assert(cxx14::ratio<47, -3>::den == std::ratio<47, -3>::den, "red den");
static_assert(cxx14::ratio<29, 999>::num == std::ratio<29, 999>::num, "red num");
static_assert(cxx14::ratio<29, 999>::den == std::ratio<29, 999>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 3600>::num == std::ratio<9223372036854775807, 3600>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 3600>::den == std::ratio<9223372036854775807, 3600>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 1000000>::num == std::ratio<9223372036854775807, 1000000>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 1000000>::den == std::ratio<9223372036854775807, 1000000>::den, "red den");
static_assert(cxx14::ratio<60, 1000000000>::num == std::ratio<60, 1000000000>::num, "red num");
static_assert(cxx14::ratio<60, 1000000000>::den == std::ratio<60, 1000000000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 29>::num == std::ratio<9223372036854775806, 29>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 29>::den == std::ratio<9223372036854775806, 29>::den, "red den");
static_assert(cxx14::ratio<1, 11>::num == std::ratio<1, 11>::num, "red num");
static_assert(cxx14::ratio<1, 11>::den == std::ratio<1, 11>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 5>::num == std::ratio<-4611686018427387903, 5>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 5>::den == std::ratio<-4611686018427387903, 5>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 11>::num == std::ratio<-4611686018427387903, 11>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 11>::den == std::ratio<-4611686018427387903, 11>::den, "red den");
static_assert(cxx14::ratio<1000000, 11>::num == std::ratio<1000000, 11>::num, "red num");
static_assert(cxx14::ratio<1000000, 11>::den == std::ratio<1000000, 11>::den, "red den");
static_assert(cxx14::ratio<2, 7>::num == std::ratio<2, 7>::num, "red num");
static_assert(cxx14::ratio<2, 7>::den == std::ratio<2, 7>::den, "red den");
static_assert(cxx14::ratio<5, 1000000000>::num == std::ratio<5, 1000000000>::num, "red num");
static_assert(cxx14::ratio<5, 1000000000>::den == std::ratio<5, 1000000000>::den, "red den");
static_assert(cxx14::ratio<100, 1000000000>::num == std::ratio<100, 1000000000>::num, "red num");
static_assert(cxx14::ratio<100, 1000000000>::den == std::ratio<100, 1000000000>::den, "red den");
static_assert(cxx14::ratio<29, 31>::num == std::ratio<29, 31>::num, "red num");
static_assert(cxx14::ratio<29, 31>::den == std::ratio<29, 31>::den, "red den");
static_assert(cxx14::ratio<2, 37>::num == std::ratio<2, 37>::num, "red num");
static_assert(cxx14::ratio<2, 37>::den == std::ratio<2, 37>::den, "red den");
static_assert(cxx14::ratio<1000, 1000>::num == std::ratio<1000, 1000>::num, "red num");
static_assert(cxx14::ratio<1000, 1000>::den == std::ratio<1000, 1000>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 1>::num == std::ratio<4611686018427387903, 1>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 1>::den == std::ratio<4611686018427387903, 1>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 1000>::num == std::ratio<4611686018427387903, 1000>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 1000>::den == std::ratio<4611686018427387903, 1000>::den, "red den");
static_assert(cxx14::ratio<29, -1>::num == std::ratio<29, -1>::num, "red num");
static_assert(cxx14::ratio<29, -1>::den == std::ratio<29, -1>::den, "red den");
static_assert(cxx14::ratio<1, 19>::num == std::ratio<1, 19>::num, "red num");
static_assert(cxx14::ratio<1, 19>::den == std::ratio<1, 19>::den, "red den");
static_assert(cxx14::ratio<7, 100>::num == std::ratio<7, 100>::num, "red num");
static_assert(cxx14::ratio<7, 100>::den == std::ratio<7, 100>::den, "red den");
static_assert(cxx14::ratio<2, 17>::num == std::ratio<2, 17>::num, "red num");
static_assert(cxx14::ratio<2, 17>::den == std::ratio<2, 17>::den, "red den");
static_assert(cxx14::ratio<100, 3600>::num == std::ratio<100, 3600>::num, "red num");
static_assert(cxx14::ratio<100, 3600>::den == std::ratio<100, 3600>::den, "red den");
static_assert(cxx14::ratio<1000000000, 1>::num == std::ratio<1000000000, 1>::num, "red num");
static_assert(cxx14::ratio<1000000000, 1>::den == std::ratio<1000000000, 1>::den, "red den");
static_assert(cxx14::ratio<3600, 43>::num == std::ratio<3600, 43>::num, "red num");
static_assert(cxx14::ratio<3600, 43>::den == std::ratio<3600, 43>::den, "red den");
static_assert(cxx14::ratio<41, 1000>::num == std::ratio<41, 1000>::num, "red num");
static_assert(cxx14::ratio<41, 1000>::den == std::ratio<41, 1000>::den, "red den");
static_assert(cxx14::ratio<1000000, 19>::num == std::ratio<1000000, 19>::num, "red num");
static_assert(cxx14::ratio<1000000, 19>::den == std::ratio<1000000, 19>::den, "red den");
static_assert(cxx14::ratio<1024, 31>::num == std::ratio<1024, 31>::num, "red num");
static_assert(cxx14::ratio<1024, 31>::den == std::ratio<1024, 31>::den, "red den");
static_assert(cxx14::ratio<2, 47>::num == std::ratio<2, 47>::num, "red num");
static_assert(cxx14::ratio<2, 47>::den == std::ratio<2, 47>::den, "red den");
static_assert(cxx14::ratio<11, 100>::num == std::ratio<11, 100>::num, "red num");
static_assert(cxx14::ratio<11, 100>::den == std::ratio<11, 100>::den, "red den");
static_assert(cxx14::ratio<1024, 1024>::num == std::ratio<1024, 1024>::num, "red num");
static_assert(cxx14::ratio<1024, 1024>::den == std::ratio<1024, 1024>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 31>::num == std::ratio<9223372036854775807, 31>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 31>::den == std::ratio<9223372036854775807, 31>::den, "red den");
static_assert(cxx14::ratio<23, 1000000>::num == std::ratio<23, 1000000>::num, "red num");
static_assert(cxx14::ratio<23, 1000000>::den == std::ratio<23, 1000000>::den, "red den");
static_assert(cxx14::ratio<19, 1000000000>::num == std::ratio<19, 1000000000>::num, "red num");
static_assert(cxx14::ratio<19, 1000000000>::den == std::ratio<19, 1000000000>::den, "red den");
static_assert(cxx14::ratio<23, 7>::num == std::ratio<23, 7>::num, "red num");
static_assert(cxx14::ratio<23, 7>::den == std::ratio<23, 7>::den, "red den");
static_assert(cxx14::ratio<3, 60>::num == std::ratio<3, 60>::num, "red num");
static_assert(cxx14::ratio<3, 60>::den == std::ratio<3, 60>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 31>::num == std::ratio<4611686018427387904, 31>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 31>::den == std::ratio<4611686018427387904, 31>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 9223372036854775807>::num == std::ratio<4611686018427387903, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 9223372036854775807>::den == std::ratio<4611686018427387903, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, -1>::num == std::ratio<2305843009213693952, -1>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, -1>::den == std::ratio<2305843009213693952, -1>::den, "red den");
static_assert(cxx14::ratio<31, 60>::num == std::ratio<31, 60>::num, "red num");
static_assert(cxx14::ratio<31, 60>::den == std::ratio<31, 60>::den, "red den");
static_assert(cxx14::ratio<47, 60>::num == std::ratio<47, 60>::num, "red num");
static_assert(cxx14::ratio<47, 60>::den == std::ratio<47, 60>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 13>::num == std::ratio<-3074457345618258602, 13>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 13>::den == std::ratio<-3074457345618258602, 13>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 5>::num == std::ratio<4611686018427387904, 5>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 5>::den == std::ratio<4611686018427387904, 5>::den, "red den");
static_assert(cxx14::ratio<41, 4611686018427387903>::num == std::ratio<41, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<41, 4611686018427387903>::den == std::ratio<41, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 1000000>::num == std::ratio<3074457345618258602, 1000000>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 1000000>::den == std::ratio<3074457345618258602, 1000000>::den, "red den");
static_assert(cxx14::ratio<37, -1000>::num == std::ratio<37, -1000>::num, "red num");
static_assert(cxx14::ratio<37, -1000>::den == std::ratio<37, -1000>::den, "red den");
static_assert(cxx14::ratio<7, 999>::num == std::ratio<7, 999>::num, "red num");
static_assert(cxx14::ratio<7, 999>::den == std::ratio<7, 999>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 19>::num == std::ratio<-3074457345618258602, 19>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 19>::den == std::ratio<-3074457345618258602, 19>::den, "red den");
static_assert(cxx14::ratio<41, 19>::num == std::ratio<41, 19>::num, "red num");
static_assert(cxx14::ratio<41, 19>::den == std::ratio<41, 19>::den, "red den");
static_assert(cxx14::ratio<999, 31>::num == std::ratio<999, 31>::num, "red num");
static_assert(cxx14::ratio<999, 31>::den == std::ratio<999, 31>::den, "red den");
static_assert(cxx14::ratio<1, 1024>::num == std::ratio<1, 1024>::num, "red num");
static_assert(cxx14::ratio<1, 1024>::den == std::ratio<1, 1024>::den, "red den");
static_assert(cxx14::ratio<7, 1000>::num == std::ratio<7, 1000>::num, "red num");
static_assert(cxx14::ratio<7, 1000>::den == std::ratio<7, 1000>::den, "red den");
static_assert(cxx14::ratio<7, 47>::num == std::ratio<7, 47>::num, "red num");
static_assert(cxx14::ratio<7, 47>::den == std::ratio<7, 47>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 41>::num == std::ratio<4611686018427387903, 41>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 41>::den == std::ratio<4611686018427387903, 41>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 60>::num == std::ratio<9223372036854775807, 60>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 60>::den == std::ratio<9223372036854775807, 60>::den, "red den");
static_assert(cxx14::ratio<43, 9223372036854775806>::num == std::ratio<43, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<43, 9223372036854775806>::den == std::ratio<43, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<5, 9223372036854775807>::num == std::ratio<5, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<5, 9223372036854775807>::den == std::ratio<5, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 1>::num == std::ratio<9223372036854775806, 1>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 1>::den == std::ratio<9223372036854775806, 1>::den, "red den");
static_assert(cxx14::ratio<47, 1024>::num == std::ratio<47, 1024>::num, "red num");
static_assert(cxx14::ratio<47, 1024>::den == std::ratio<47, 1024>::den, "red den");
static_assert(cxx14::ratio<2, 9223372036854775807>::num == std::ratio<2, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<2, 9223372036854775807>::den == std::ratio<2, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<2, 3>::num == std::ratio<2, 3>::num, "red num");
static_assert(cxx14::ratio<2, 3>::den == std::ratio<2, 3>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 11>::num == std::ratio<4611686018427387904, 11>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 11>::den == std::ratio<4611686018427387904, 11>::den, "red den");
static_assert(cxx14::ratio<19, 1000000>::num == std::ratio<19, 1000000>::num, "red num");
static_assert(cxx14::ratio<19, 1000000>::den == std::ratio<19, 1000000>::den, "red den");
static_assert(cxx14::ratio<11, 2>::num == std::ratio<11, 2>::num, "red num");
static_assert(cxx14::ratio<11, 2>::den == std::ratio<11, 2>::den, "red den");
static_assert(cxx14::ratio<1000000000, 1000>::num == std::ratio<1000000000, 1000>::num, "red num");
static_assert(cxx14::ratio<1000000000, 1000>::den == std::ratio<1000000000, 1000>::den, "red den");
static_assert(cxx14::ratio<19, -1>::num == std::ratio<19, -1>::num, "red num");
static_assert(cxx14::ratio<19, -1>::den == std::ratio<19, -1>::den, "red den");
static_assert(cxx14::ratio<11, 1000>::num == std::ratio<11, 1000>::num, "red num");
static_assert(cxx14::ratio<11, 1000>::den == std::ratio<11, 1000>::den, "red den");
static_assert(cxx14::ratio<13, 60>::num == std::ratio<13, 60>::num, "red num");
static_assert(cxx14::ratio<13, 60>::den == std::ratio<13, 60>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 3>::num == std::ratio<3074457345618258602, 3>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 3>::den == std::ratio<3074457345618258602, 3>::den, "red den");
static_assert(cxx14::ratio<37, 1>::num == std::ratio<37, 1>::num, "red num");
static_assert(cxx14::ratio<37, 1>::den == std::ratio<37, 1>::den, "red den");
static_assert(cxx14::ratio<3600, -1000>::num == std::ratio<3600, -1000>::num, "red num");
static_assert(cxx14::ratio<3600, -1000>::den == std::ratio<3600, -1000>::den, "red den");
static_assert(cxx14::ratio<17, -1>::num == std::ratio<17, -1>::num, "red num");
static_assert(cxx14::ratio<17, -1>::den == std::ratio<17, -1>::den, "red den");
static_assert(cxx14::ratio<999, 37>::num == std::ratio<999, 37>::num, "red num");
static_assert(cxx14::ratio<999, 37>::den == std::ratio<999, 37>::den, "red den");
static_assert(cxx14::ratio<11, 1000000000>::num == std::ratio<11, 1000000000>::num, "red num");
static_assert(cxx14::ratio<11, 1000000000>::den == std::ratio<11, 1000000000>::den, "red den");
static_assert(cxx14::ratio<1, 23>::num == std::ratio<1, 23>::num, "red num");
static_assert(cxx14::ratio<1, 23>::den == std::ratio<1, 23>::den, "red den");
static_assert(cxx14::ratio<1000, 37>::num == std::ratio<1000, 37>::num, "red num");
static_assert(cxx14::ratio<1000, 37>::den == std::ratio<1000, 37>::den, "red den");
static_assert(cxx14::ratio<37, 23>::num == std::ratio<37, 23>::num, "red num");
static_assert(cxx14::ratio<37, 23>::den == std::ratio<37, 23>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 3600>::num == std::ratio<-4611686018427387903, 3600>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 3600>::den == std::ratio<-4611686018427387903, 3600>::den, "red den");
static_assert(cxx14::ratio<11, 41>::num == std::ratio<11, 41>::num, "red num");
static_assert(cxx14::ratio<11, 41>::den == std::ratio<11, 41>::den, "red den");
static_assert(cxx14::ratio<3600, 19>::num == std::ratio<3600, 19>::num, "red num");
static_assert(cxx14::ratio<3600, 19>::den == std::ratio<3600, 19>::den, "red den");
static_assert(cxx14::ratio<13, 1024>::num == std::ratio<13, 1024>::num, "red num");
static_assert(cxx14::ratio<13, 1024>::den == std::ratio<13, 1024>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 60>::num == std::ratio<4611686018427387904, 60>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 60>::den == std::ratio<4611686018427387904, 60>::den, "red den");
static_assert(cxx14::ratio<31, 100>::num == std::ratio<31, 100>::num, "red num");
static_assert(cxx14::ratio<31, 100>::den == std::ratio<31, 100>::den, "red den");
static_assert(cxx14::ratio<41, 1000000000>::num == std::ratio<41, 1000000000>::num, "red num");
static_assert(cxx14::ratio<41, 1000000000>::den == std::ratio<41, 1000000000>::den, "red den");
static_assert(cxx14::ratio<43, 3600>::num == std::ratio<43, 3600>::num, "red num");
static_assert(cxx14::ratio<43, 3600>::den == std::ratio<43, 3600>::den, "red den");
static_assert(cxx14::ratio<1000000000, 37>::num == std::ratio<1000000000, 37>::num, "red num");
static_assert(cxx14::ratio<1000000000, 37>::den == std::ratio<1000000000, 37>::den, "red den");
static_assert(cxx14::ratio<17, 1000>::num == std::ratio<17, 1000>::num, "red num");
static_assert(cxx14::ratio<17, 1000>::den == std::ratio<17, 1000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 1024>::num == std::ratio<9223372036854775807, 1024>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 1024>::den == std::ratio<9223372036854775807, 1024>::den, "red den");
static_assert(cxx14::ratio<60, 999>::num == std::ratio<60, 999>::num, "red num");
static_assert(cxx14::ratio<60, 999>::den == std::ratio<60, 999>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 3>::num == std::ratio<9223372036854775806, 3>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 3>::den == std::ratio<9223372036854775806, 3>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 3600>::num == std::ratio<-3074457345618258602, 3600>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 3600>::den == std::ratio<-3074457345618258602, 3600>::den, "red den");
static_assert(cxx14::ratio<17, 43>::num == std::ratio<17, 43>::num, "red num");
static_assert(cxx14::ratio<17, 43>::den == std::ratio<17, 43>::den, "red den");
static_assert(cxx14::ratio<47, 9223372036854775806>::num == std::ratio<47, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<47, 9223372036854775806>::den == std::ratio<47, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<999, 2>::num == std::ratio<999, 2>::num, "red num");
static_assert(cxx14::ratio<999, 2>::den == std::ratio<999, 2>::den, "red den");
static_assert(cxx14::ratio<19, 1000>::num == std::ratio<19, 1000>::num, "red num");
static_assert(cxx14::ratio<19, 1000>::den == std::ratio<19, 1000>::den, "red den");
static_assert(cxx14::ratio<7, -1000>::num == std::ratio<7, -1000>::num, "red num");
static_assert(cxx14::ratio<7, -1000>::den == std::ratio<7, -1000>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 1024>::num == std::ratio<-3074457345618258602, 1024>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 1024>::den == std::ratio<-3074457345618258602, 1024>::den, "red den");
static_assert(cxx14::ratio<11, 19>::num == std::ratio<11, 19>::num, "red num");
static_assert(cxx14::ratio<11, 19>::den == std::ratio<11, 19>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 19>::num == std::ratio<2305843009213693952, 19>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 19>::den == std::ratio<2305843009213693952, 19>::den, "red den");
static_assert(cxx14::ratio<29, 29>::num == std::ratio<29, 29>::num, "red num");
static_assert(cxx14::ratio<29, 29>::den == std::ratio<29, 29>::den, "red den");
static_assert(cxx14::ratio<1024, 11>::num == std::ratio<1024, 11>::num, "red num");
static_assert(cxx14::ratio<1024, 11>::den == std::ratio<1024, 11>::den, "red den");
static_assert(cxx14::ratio<1000000, 1000000000>::num == std::ratio<1000000, 1000000000>::num, "red num");
static_assert(cxx14::ratio<1000000, 1000000000>::den == std::ratio<1000000, 1000000000>::den, "red den");
static_assert(cxx14::ratio<43, 999>::num == std::ratio<43, 999>::num, "red num");
static_assert(cxx14::ratio<43, 999>::den == std::ratio<43, 999>::den, "red den");
static_assert(cxx14::ratio<1024, 3>::num == std::ratio<1024, 3>::num, "red num");
static_assert(cxx14::ratio<1024, 3>::den == std::ratio<1024, 3>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, -3>::num == std::ratio<4611686018427387904, -3>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, -3>::den == std::ratio<4611686018427387904, -3>::den, "red den");
static_assert(cxx14::ratio<29, 1000000000>::num == std::ratio<29, 1000000000>::num, "red num");
static_assert(cxx14::ratio<29, 1000000000>::den == std::ratio<29, 1000000000>::den, "red den");
static_assert(cxx14::ratio<47, 3>::num == std::ratio<47, 3>::num, "red num");
static_assert(cxx14::ratio<47, 3>::den == std::ratio<47, 3>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 5>::num == std::ratio<9223372036854775806, 5>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 5>::den == std::ratio<9223372036854775806, 5>::den, "red den");
static_assert(cxx14::ratio<7, 7>::num == std::ratio<7, 7>::num, "red num");
static_assert(cxx14::ratio<7, 7>::den == std::ratio<7, 7>::den, "red den");
static_assert(cxx14::ratio<43, 13>::num == std::ratio<43, 13>::num, "red num");
static_assert(cxx14::ratio<43, 13>::den == std::ratio<43, 13>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 999>::num == std::ratio<2305843009213693952, 999>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 999>::den == std::ratio<2305843009213693952, 999>::den, "red den");
static_assert(cxx14::ratio<47, 19>::num == std::ratio<47, 19>::num, "red num");
static_assert(cxx14::ratio<47, 19>::den == std::ratio<47, 19>::den, "red den");
static_assert(cxx14::ratio<13, 9223372036854775807>::num == std::ratio<13, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<13, 9223372036854775807>::den == std::ratio<13, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 47>::num == std::ratio<2305843009213693952, 47>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 47>::den == std::ratio<2305843009213693952, 47>::den, "red den");
static_assert(cxx14::ratio<100, -3>::num == std::ratio<100, -3>::num, "red num");
static_assert(cxx14::ratio<100, -3>::den == std::ratio<100, -3>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, -3>::num == std::ratio<4611686018427387903, -3>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, -3>::den == std::ratio<4611686018427387903, -3>::den, "red den");
static_assert(cxx14::ratio<1024, 100>::num == std::ratio<1024, 100>::num, "red num");
static_assert(cxx14::ratio<1024, 100>::den == std::ratio<1024, 100>::den, "red den");
static_assert(cxx14::ratio<3600, 999>::num == std::ratio<3600, 999>::num, "red num");
static_assert(cxx14::ratio<3600, 999>::den == std::ratio<3600, 999>::den, "red den");
static_assert(cxx14::ratio<999, 13>::num == std::ratio<999, 13>::num, "red num");
static_assert(cxx14::ratio<999, 13>::den == std::ratio<999, 13>::den, "red den");
static_assert(cxx14::ratio<100, 29>::num == std::ratio<100, 29>::num, "red num");
static_assert(cxx14::ratio<100, 29>::den == std::ratio<100, 29>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 4611686018427387903>::num == std::ratio<2305843009213693952, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 4611686018427387903>::den == std::ratio<2305843009213693952, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 17>::num == std::ratio<-3074457345618258602, 17>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 17>::den == std::ratio<-3074457345618258602, 17>::den, "red den");
static_assert(cxx14::ratio<3600, 29>::num == std::ratio<3600, 29>::num, "red num");
static_assert(cxx14::ratio<3600, 29>::den == std::ratio<3600, 29>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 1000000000>::num == std::ratio<4611686018427387904, 1000000000>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 1000000000>::den == std::ratio<4611686018427387904, 1000000000>::den, "red den");
static_assert(cxx14::ratio<100, 17>::num == std::ratio<100, 17>::num, "red num");
static_assert(cxx14::ratio<100, 17>::den == std::ratio<100, 17>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 29>::num == std::ratio<-4611686018427387903, 29>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 29>::den == std::ratio<-4611686018427387903, 29>::den, "red den");
static_assert(cxx14::ratio<47, 5>::num == std::ratio<47, 5>::num, "red num");
static_assert(cxx14::ratio<47, 5>::den == std::ratio<47, 5>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 9223372036854775807>::num == std::ratio<2305843009213693952, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 9223372036854775807>::den == std::ratio<2305843009213693952, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<1024, 17>::num == std::ratio<1024, 17>::num, "red num");
static_assert(cxx14::ratio<1024, 17>::den == std::ratio<1024, 17>::den, "red den");
static_assert(cxx14::ratio<47, 41>::num == std::ratio<47, 41>::num, "red num");
static_assert(cxx14::ratio<47, 41>::den == std::ratio<47, 41>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 60>::num == std::ratio<-3074457345618258602, 60>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 60>::den == std::ratio<-3074457345618258602, 60>::den, "red den");
static_assert(cxx14::ratio<5, 29>::num == std::ratio<5, 29>::num, "red num");
static_assert(cxx14::ratio<5, 29>::den == std::ratio<5, 29>::den, "red den");
static_assert(cxx14::ratio<2, 41>::num == std::ratio<2, 41>::num, "red num");
static_assert(cxx14::ratio<2, 41>::den == std::ratio<2, 41>::den, "red den");
static_assert(cxx14::ratio<23, 41>::num == std::ratio<23, 41>::num, "red num");
static_assert(cxx14::ratio<23, 41>::den == std::ratio<23, 41>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, -1>::num == std::ratio<9223372036854775807, -1>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, -1>::den == std::ratio<9223372036854775807, -1>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 31>::num == std::ratio<2305843009213693952, 31>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 31>::den == std::ratio<2305843009213693952, 31>::den, "red den");
static_assert(cxx14::ratio<2, 9223372036854775806>::num == std::ratio<2, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<2, 9223372036854775806>::den == std::ratio<2, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<5, 999>::num == std::ratio<5, 999>::num, "red num");
static_assert(cxx14::ratio<5, 999>::den == std::ratio<5, 999>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 2>::num == std::ratio<9223372036854775807, 2>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 2>::den == std::ratio<9223372036854775807, 2>::den, "red den");
static_assert(cxx14::ratio<999, 9223372036854775806>::num == std::ratio<999, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<999, 9223372036854775806>::den == std::ratio<999, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<999, 5>::num == std::ratio<999, 5>::num, "red num");
static_assert(cxx14::ratio<999, 5>::den == std::ratio<999, 5>::den, "red den");
static_assert(cxx14::ratio<1000000, 31>::num == std::ratio<1000000, 31>::num, "red num");
static_assert(cxx14::ratio<1000000, 31>::den == std::ratio<1000000, 31>::den, "red den");
static_assert(cxx14::ratio<1024, 2>::num == std::ratio<1024, 2>::num, "red num");
static_assert(cxx14::ratio<1024, 2>::den == std::ratio<1024, 2>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, -3>::num == std::ratio<9223372036854775807, -3>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, -3>::den == std::ratio<9223372036854775807, -3>::den, "red den");
static_assert(cxx14::ratio<999, 4611686018427387903>::num == std::ratio<999, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<999, 4611686018427387903>::den == std::ratio<999, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<7, 5>::num == std::ratio<7, 5>::num, "red num");
static_assert(cxx14::ratio<7, 5>::den == std::ratio<7, 5>::den, "red den");
static_assert(cxx14::ratio<60, 7>::num == std::ratio<60, 7>::num, "red num");
static_assert(cxx14::ratio<60, 7>::den == std::ratio<60, 7>::den, "red den");
static_assert(cxx14::ratio<7, -1>::num == std::ratio<7, -1>::num, "red num");
static_assert(cxx14::ratio<7, -1>::den == std::ratio<7, -1>::den, "red den");
static_assert(cxx14::ratio<11, -1000>::num == std::ratio<11, -1000>::num, "red num");
static_assert(cxx14::ratio<11, -1000>::den == std::ratio<11, -1000>::den, "red den");
static_assert(cxx14::ratio<11, 5>::num == std::ratio<11, 5>::num, "red num");
static_assert(cxx14::ratio<11, 5>::den == std::ratio<11, 5>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 1000000>::num == std::ratio<9223372036854775806, 1000000>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 1000000>::den == std::ratio<9223372036854775806, 1000000>::den, "red den");
static_assert(cxx14::ratio<13, 17>::num == std::ratio<13, 17>::num, "red num");
static_assert(cxx14::ratio<13, 17>::den == std::ratio<13, 17>::den, "red den");
static_assert(cxx14::ratio<47, 1>::num == std::ratio<47, 1>::num, "red num");
static_assert(cxx14::ratio<47, 1>::den == std::ratio<47, 1>::den, "red den");
static_assert(cxx14::ratio<1, 1000>::num == std::ratio<1, 1000>::num, "red num");
static_assert(cxx14::ratio<1, 1000>::den == std::ratio<1, 1000>::den, "red den");
static_assert(cxx14::ratio<100, 37>::num == std::ratio<100, 37>::num, "red num");
static_assert(cxx14::ratio<100, 37>::den == std::ratio<100, 37>::den, "red den");
static_assert(cxx14::ratio<100, -1000>::num == std::ratio<100, -1000>::num, "red num");
static_assert(cxx14::ratio<100, -1000>::den == std::ratio<100, -1000>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 999>::num == std::ratio<4611686018427387904, 999>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 999>::den == std::ratio<4611686018427387904, 999>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 1024>::num == std::ratio<2305843009213693952, 1024>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 1024>::den == std::ratio<2305843009213693952, 1024>::den, "red den");
static_assert(cxx14::ratio<7, 41>::num == std::ratio<7, 41>::num, "red num");
static_assert(cxx14::ratio<7, 41>::den == std::ratio<7, 41>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, -1000>::num == std::ratio<9223372036854775806, -1000>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, -1000>::den == std::ratio<9223372036854775806, -1000>::den, "red den");
static_assert(cxx14::ratio<43, 29>::num == std::ratio<43, 29>::num, "red num");
static_assert(cxx14::ratio<43, 29>::den == std::ratio<43, 29>::den, "red den");
static_assert(cxx14::ratio<100, 1000>::num == std::ratio<100, 1000>::num, "red num");
static_assert(cxx14::ratio<100, 1000>::den == std::ratio<100, 1000>::den, "red den");
static_assert(cxx14::ratio<47, 1000>::num == std::ratio<47, 1000>::num, "red num");
static_assert(cxx14::ratio<47, 1000>::den == std::ratio<47, 1000>::den, "red den");
static_assert(cxx14::ratio<37, 3>::num == std::ratio<37, 3>::num, "red num");
static_assert(cxx14::ratio<37, 3>::den == std::ratio<37, 3>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 3600>::num == std::ratio<3074457345618258602, 3600>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 3600>::den == std::ratio<3074457345618258602, 3600>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 1000>::num == std::ratio<3074457345618258602, 1000>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 1000>::den == std::ratio<3074457345618258602, 1000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 1024>::num == std::ratio<9223372036854775806, 1024>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 1024>::den == std::ratio<9223372036854775806, 1024>::den, "red den");
static_assert(cxx14::ratio<999, 100>::num == std::ratio<999, 100>::num, "red num");
static_assert(cxx14::ratio<999, 100>::den == std::ratio<999, 100>::den, "red den");
static_assert(cxx14::ratio<1000000, 7>::num == std::ratio<1000000, 7>::num, "red num");
static_assert(cxx14::ratio<1000000, 7>::den == std::ratio<1000000, 7>::den, "red den");
static_assert(cxx14::ratio<31, 5>::num == std::ratio<31, 5>::num, "red num");
static_assert(cxx14::ratio<31, 5>::den == std::ratio<31, 5>::den, "red den");
static_assert(cxx14::ratio<1024, 1>::num == std::ratio<1024, 1>::num, "red num");
static_assert(cxx14::ratio<1024, 1>::den == std::ratio<1024, 1>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 23>::num == std::ratio<-3074457345618258602, 23>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 23>::den == std::ratio<-3074457345618258602, 23>::den, "red den");
static_assert(cxx14::ratio<100, 5>::num == std::ratio<100, 5>::num, "red num");
static_assert(cxx14::ratio<100, 5>::den == std::ratio<100, 5>::den, "red den");
static_assert(cxx14::ratio<23, 4611686018427387903>::num == std::ratio<23, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<23, 4611686018427387903>::den == std::ratio<23, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<17, 17>::num == std::ratio<17, 17>::num, "red num");
static_assert(cxx14::ratio<17, 17>::den == std::ratio<17, 17>::den, "red den");
static_assert(cxx14::ratio<19, 100>::num == std::ratio<19, 100>::num, "red num");
static_assert(cxx14::ratio<19, 100>::den == std::ratio<19, 100>::den, "red den");
static_assert(cxx14::ratio<1000000, 100>::num == std::ratio<1000000, 100>::num, "red num");
static_assert(cxx14::ratio<1000000, 100>::den == std::ratio<1000000, 100>::den, "red den");
static_assert(cxx14::ratio<17, 13>::num == std::ratio<17, 13>::num, "red num");
static_assert(cxx14::ratio<17, 13>::den == std::ratio<17, 13>::den, "red den");
static_assert(cxx14::ratio<1000000, 60>::num == std::ratio<1000000, 60>::num, "red num");
static_assert(cxx14::ratio<1000000, 60>::den == std::ratio<1000000, 60>::den, "red den");
static_assert(cxx14::ratio<3600, 17>::num == std::ratio<3600, 17>::num, "red num");
static_assert(cxx14::ratio<3600, 17>::den == std::ratio<3600, 17>::den, "red den");
static_assert(cxx14::ratio<7, 1000000>::num == std::ratio<7, 1000000>::num, "red num");
static_assert(cxx14::ratio<7, 1000000>::den == std::ratio<7, 1000000>::den, "red den");
static_assert(cxx14::ratio<100, 4611686018427387903>::num == std::ratio<100, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<100, 4611686018427387903>::den == std::ratio<100, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 13>::num == std::ratio<-4611686018427387903, 13>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 13>::den == std::ratio<-4611686018427387903, 13>::den, "red den");
static_assert(cxx14::ratio<1, 43>::num == std::ratio<1, 43>::num, "red num");
static_assert(cxx14::ratio<1, 43>::den == std::ratio<1, 43>::den, "red den");
static_assert(cxx14::ratio<1, 3600>::num == std::ratio<1, 3600>::num, "red num");
static_assert(cxx14::ratio<1, 3600>::den == std::ratio<1, 3600>::den, "red den");
static_assert(cxx14::ratio<7, 43>::num == std::ratio<7, 43>::num, "red num");
static_assert(cxx14::ratio<7, 43>::den == std::ratio<7, 43>::den, "red den");
static_assert(cxx14::ratio<1024, 999>::num == std::ratio<1024, 999>::num, "red num");
static_assert(cxx14::ratio<1024, 999>::den == std::ratio<1024, 999>::den, "red den");
static_assert(cxx14::ratio<999, 3600>::num == std::ratio<999, 3600>::num, "red num");
static_assert(cxx14::ratio<999, 3600>::den == std::ratio<999, 3600>::den, "red den");
static_assert(cxx14::ratio<11, 23>::num == std::ratio<11, 23>::num, "red num");
static_assert(cxx14::ratio<11, 23>::den == std::ratio<11, 23>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 7>::num == std::ratio<4611686018427387904, 7>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 7>::den == std::ratio<4611686018427387904, 7>::den, "red den");
static_assert(cxx14::ratio<1000000000, -1000>::num == std::ratio<1000000000, -1000>::num, "red num");
static_assert(cxx14::ratio<1000000000, -1000>::den == std::ratio<1000000000, -1000>::den, "red den");
static_assert(cxx14::ratio<1024, 29>::num == std::ratio<1024, 29>::num, "red num");
static_assert(cxx14::ratio<1024, 29>::den == std::ratio<1024, 29>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 3600>::num == std::ratio<9223372036854775806, 3600>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 3600>::den == std::ratio<9223372036854775806, 3600>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 60>::num == std::ratio<2305843009213693952, 60>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 60>::den == std::ratio<2305843009213693952, 60>::den, "red den");
static_assert(cxx14::ratio<1024, 7>::num == std::ratio<1024, 7>::num, "red num");
static_assert(cxx14::ratio<1024, 7>::den == std::ratio<1024, 7>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 37>::num == std::ratio<9223372036854775807, 37>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 37>::den == std::ratio<9223372036854775807, 37>::den, "red den");
static_assert(cxx14::ratio<1000000, 17>::num == std::ratio<1000000, 17>::num, "red num");
static_assert(cxx14::ratio<1000000, 17>::den == std::ratio<1000000, 17>::den, "red den");
static_assert(cxx14::ratio<7, 29>::num == std::ratio<7, 29>::num, "red num");
static_assert(cxx14::ratio<7, 29>::den == std::ratio<7, 29>::den, "red den");
static_assert(cxx14::ratio<11, -1>::num == std::ratio<11, -1>::num, "red num");
static_assert(cxx14::ratio<11, -1>::den == std::ratio<11, -1>::den, "red den");
static_assert(cxx14::ratio<11, 37>::num == std::ratio<11, 37>::num, "red num");
static_assert(cxx14::ratio<11, 37>::den == std::ratio<11, 37>::den, "red den");
static_assert(cxx14::ratio<3600, 41>::num == std::ratio<3600, 41>::num, "red num");
static_assert(cxx14::ratio<3600, 41>::den == std::ratio<3600, 41>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 17>::num == std::ratio<2305843009213693952, 17>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 17>::den == std::ratio<2305843009213693952, 17>::den, "red den");
static_assert(cxx14::ratio<47, -1>::num == std::ratio<47, -1>::num, "red num");
static_assert(cxx14::ratio<47, -1>::den == std::ratio<47, -1>::den, "red den");
static_assert(cxx14::ratio<41, 47>::num == std::ratio<41, 47>::num, "red num");
static_assert(cxx14::ratio<41, 47>::den == std::ratio<41, 47>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 41>::num == std::ratio<-3074457345618258602, 41>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 41>::den == std::ratio<-3074457345618258602, 41>::den, "red den");
static_assert(cxx14::ratio<31, 29>::num == std::ratio<31, 29>::num, "red num");
static_assert(cxx14::ratio<31, 29>::den == std::ratio<31, 29>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 37>::num == std::ratio<-3074457345618258602, 37>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 37>::den == std::ratio<-3074457345618258602, 37>::den, "red den");
static_assert(cxx14::ratio<13, 3>::num == std::ratio<13, 3>::num, "red num");
static_assert(cxx14::ratio<13, 3>::den == std::ratio<13, 3>::den, "red den");
static_assert(cxx14::ratio<60, 23>::num == std::ratio<60, 23>::num, "red num");
static_assert(cxx14::ratio<60, 23>::den == std::ratio<60, 23>::den, "red den");
static_assert(cxx14::ratio<1000000, 37>::num == std::ratio<1000000, 37>::num, "red num");
static_assert(cxx14::ratio<1000000, 37>::den == std::ratio<1000000, 37>::den, "red den");
static_assert(cxx14::ratio<41, 17>::num == std::ratio<41, 17>::num, "red num");
static_assert(cxx14::ratio<41, 17>::den == std::ratio<41, 17>::den, "red den");
static_assert(cxx14::ratio<7, 3>::num == std::ratio<7, 3>::num, "red num");
static_assert(cxx14::ratio<7, 3>::den == std::ratio<7, 3>::den, "red den");
static_assert(cxx14::ratio<3, -1000>::num == std::ratio<3, -1000>::num, "red num");
static_assert(cxx14::ratio<3, -1000>::den == std::ratio<3, -1000>::den, "red den");
static_assert(cxx14::ratio<1000000, 2>::num == std::ratio<1000000, 2>::num, "red num");
static_assert(cxx14::ratio<1000000, 2>::den == std::ratio<1000000, 2>::den, "red den");
static_assert(cxx14::ratio<1000000000, 41>::num == std::ratio<1000000000, 41>::num, "red num");
static_assert(cxx14::ratio<1000000000, 41>::den == std::ratio<1000000000, 41>::den, "red den");
static_assert(cxx14::ratio<1, 2>::num == std::ratio<1, 2>::num, "red num");
static_assert(cxx14::ratio<1, 2>::den == std::ratio<1, 2>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 100>::num == std::ratio<9223372036854775806, 100>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 100>::den == std::ratio<9223372036854775806, 100>::den, "red den");
static_assert(cxx14::ratio<3600, 23>::num == std::ratio<3600, 23>::num, "red num");
static_assert(cxx14::ratio<3600, 23>::den == std::ratio<3600, 23>::den, "red den");
static_assert(cxx14::ratio<60, 43>::num == std::ratio<60, 43>::num, "red num");
static_assert(cxx14::ratio<60, 43>::den == std::ratio<60, 43>::den, "red den");
static_assert(cxx14::ratio<13, 4611686018427387903>::num == std::ratio<13, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<13, 4611686018427387903>::den == std::ratio<13, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<31, 47>::num == std::ratio<31, 47>::num, "red num");
static_assert(cxx14::ratio<31, 47>::den == std::ratio<31, 47>::den, "red den");
static_assert(cxx14::ratio<13, 3600>::num == std::ratio<13, 3600>::num, "red num");
static_assert(cxx14::ratio<13, 3600>::den == std::ratio<13, 3600>::den, "red den");
static_assert(cxx14::ratio<60, 2>::num == std::ratio<60, 2>::num, "red num");
static_assert(cxx14::ratio<60, 2>::den == std::ratio<60, 2>::den, "red den");
static_assert(cxx14::ratio<1000000, 41>::num == std::ratio<1000000, 41>::num, "red num");
static_assert(cxx14::ratio<1000000, 41>::den == std::ratio<1000000, 41>::den, "red den");
static_assert(cxx14::ratio<1000000000, 60>::num == std::ratio<1000000000, 60>::num, "red num");
static_assert(cxx14::ratio<1000000000, 60>::den == std::ratio<1000000000, 60>::den, "red den");
static_assert(cxx14::ratio<17, 47>::num == std::ratio<17, 47>::num, "red num");
static_assert(cxx14::ratio<17, 47>::den == std::ratio<17, 47>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 3600>::num == std::ratio<4611686018427387903, 3600>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 3600>::den == std::ratio<4611686018427387903, 3600>::den, "red den");
static_assert(cxx14::ratio<37, 41>::num == std::ratio<37, 41>::num, "red num");
static_assert(cxx14::ratio<37, 41>::den == std::ratio<37, 41>::den, "red den");
static_assert(cxx14::ratio<31, 9223372036854775807>::num == std::ratio<31, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<31, 9223372036854775807>::den == std::ratio<31, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<47, 17>::num == std::ratio<47, 17>::num, "red num");
static_assert(cxx14::ratio<47, 17>::den == std::ratio<47, 17>::den, "red den");
static_assert(cxx14::ratio<31, 1000000>::num == std::ratio<31, 1000000>::num, "red num");
static_assert(cxx14::ratio<31, 1000000>::den == std::ratio<31, 1000000>::den, "red den");
static_assert(cxx14::ratio<1024, 1000>::num == std::ratio<1024, 1000>::num, "red num");
static_assert(cxx14::ratio<1024, 1000>::den == std::ratio<1024, 1000>::den, "red den");
static_assert(cxx14::ratio<13, 999>::num == std::ratio<13, 999>::num, "red num");
static_assert(cxx14::ratio<13, 999>::den == std::ratio<13, 999>::den, "red den");
static_assert(cxx14::ratio<19, -3>::num == std::ratio<19, -3>::num, "red num");
static_assert(cxx14::ratio<19, -3>::den == std::ratio<19, -3>::den, "red den");
static_assert(cxx14::ratio<60, 5>::num == std::ratio<60, 5>::num, "red num");
static_assert(cxx14::ratio<60, 5>::den == std::ratio<60, 5>::den, "red den");
static_assert(cxx14::ratio<23, 60>::num == std::ratio<23, 60>::num, "red num");
static_assert(cxx14::ratio<23, 60>::den == std::ratio<23, 60>::den, "red den");
static_assert(cxx14::ratio<1, 9223372036854775806>::num == std::ratio<1, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<1, 9223372036854775806>::den == std::ratio<1, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<1, 4611686018427387903>::num == std::ratio<1, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<1, 4611686018427387903>::den == std::ratio<1, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<1000000, -3>::num == std::ratio<1000000, -3>::num, "red num");
static_assert(cxx14::ratio<1000000, -3>::den == std::ratio<1000000, -3>::den, "red den");
static_assert(cxx14::ratio<60, -1>::num == std::ratio<60, -1>::num, "red num");
static_assert(cxx14::ratio<60, -1>::den == std::ratio<60, -1>::den, "red den");
static_assert(cxx14::ratio<1000000, 9223372036854775806>::num == std::ratio<1000000, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<1000000, 9223372036854775806>::den == std::ratio<1000000, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<13, -1>::num == std::ratio<13, -1>::num, "red num");
static_assert(cxx14::ratio<13, -1>::den == std::ratio<13, -1>::den, "red den");
static_assert(cxx14::ratio<17, 1000000>::num == std::ratio<17, 1000000>::num, "red num");
static_assert(cxx14::ratio<17, 1000000>::den == std::ratio<17, 1000000>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 4611686018427387903>::num == std::ratio<4611686018427387904, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 4611686018427387903>::den == std::ratio<4611686018427387904, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<19, 11>::num == std::ratio<19, 11>::num, "red num");
static_assert(cxx14::ratio<19, 11>::den == std::ratio<19, 11>::den, "red den");
static_assert(cxx14::ratio<13, 1000>::num == std::ratio<13, 1000>::num, "red num");
static_assert(cxx14::ratio<13, 1000>::den == std::ratio<13, 1000>::den, "red den");
static_assert(cxx14::ratio<1024, 9223372036854775807>::num == std::ratio<1024, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<1024, 9223372036854775807>::den == std::ratio<1024, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 29>::num == std::ratio<3074457345618258602, 29>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 29>::den == std::ratio<3074457345618258602, 29>::den, "red den");
static_assert(cxx14::ratio<3600, 3600>::num == std::ratio<3600, 3600>::num, "red num");
static_assert(cxx14::ratio<3600, 3600>::den == std::ratio<3600, 3600>::den, "red den");
static_assert(cxx14::ratio<31, 17>::num == std::ratio<31, 17>::num, "red num");
static_assert(cxx14::ratio<31, 17>::den == std::ratio<31, 17>::den, "red den");
static_assert(cxx14::ratio<100, 7>::num == std::ratio<100, 7>::num, "red num");
static_assert(cxx14::ratio<100, 7>::den == std::ratio<100, 7>::den, "red den");
static_assert(cxx14::ratio<999, 43>::num == std::ratio<999, 43>::num, "red num");
static_assert(cxx14::ratio<999, 43>::den == std::ratio<999, 43>::den, "red den");
static_assert(cxx14::ratio<999, 11>::num == std::ratio<999, 11>::num, "red num");
static_assert(cxx14::ratio<999, 11>::den == std::ratio<999, 11>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 100>::num == std::ratio<-3074457345618258602, 100>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 100>::den == std::ratio<-3074457345618258602, 100>::den, "red den");
static_assert(cxx14::ratio<37, 7>::num == std::ratio<37, 7>::num, "red num");
static_assert(cxx14::ratio<37, 7>::den == std::ratio<37, 7>::den, "red den");
static_assert(cxx14::ratio<11, 3600>::num == std::ratio<11, 3600>::num, "red num");
static_assert(cxx14::ratio<11, 3600>::den == std::ratio<11, 3600>::den, "red den");
static_assert(cxx14::ratio<37, 47>::num == std::ratio<37, 47>::num, "red num");
static_assert(cxx14::ratio<37, 47>::den == std::ratio<37, 47>::den, "red den");
static_assert(cxx14::ratio<100, 1024>::num == std::ratio<100, 1024>::num, "red num");
static_assert(cxx14::ratio<100, 1024>::den == std::ratio<100, 1024>::den, "red den");
static_assert(cxx14::ratio<19, 9223372036854775807>::num == std::ratio<19, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<19, 9223372036854775807>::den == std::ratio<19, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<5, 5>::num == std::ratio<5, 5>::num, "red num");
static_assert(cxx14::ratio<5, 5>::den == std::ratio<5, 5>::den, "red den");
static_assert(cxx14::ratio<3600, 9223372036854775806>::num == std::ratio<3600, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<3600, 9223372036854775806>::den == std::ratio<3600, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<29, 11>::num == std::ratio<29, 11>::num, "red num");
static_assert(cxx14::ratio<29, 11>::den == std::ratio<29, 11>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 19>::num == std::ratio<-4611686018427387903, 19>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 19>::den == std::ratio<-4611686018427387903, 19>::den, "red den");
static_assert(cxx14::ratio<1, 9223372036854775807>::num == std::ratio<1, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<1, 9223372036854775807>::den == std::ratio<1, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<999, 60>::num == std::ratio<999, 60>::num, "red num");
static_assert(cxx14::ratio<999, 60>::den == std::ratio<999, 60>::den, "red den");
static_assert(cxx14::ratio<11, 1>::num == std::ratio<11, 1>::num, "red num");
static_assert(cxx14::ratio<11, 1>::den == std::ratio<11, 1>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 41>::num == std::ratio<2305843009213693952, 41>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 41>::den == std::ratio<2305843009213693952, 41>::den, "red den");
static_assert(cxx14::ratio<999, 1>::num == std::ratio<999, 1>::num, "red num");
static_assert(cxx14::ratio<999, 1>::den == std::ratio<999, 1>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 1000000000>::num == std::ratio<2305843009213693952, 1000000000>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 1000000000>::den == std::ratio<2305843009213693952, 1000000000>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 19>::num == std::ratio<3074457345618258602, 19>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 19>::den == std::ratio<3074457345618258602, 19>::den, "red den");
static_assert(cxx14::ratio<100, 999>::num == std::ratio<100, 999>::num, "red num");
static_assert(cxx14::ratio<100, 999>::den == std::ratio<100, 999>::den, "red den");
static_assert(cxx14::ratio<11, 47>::num == std::ratio<11, 47>::num, "red num");
static_assert(cxx14::ratio<11, 47>::den == std::ratio<11, 47>::den, "red den");
static_assert(cxx14::ratio<60, 29>::num == std::ratio<60, 29>::num, "red num");
static_assert(cxx14::ratio<60, 29>::den == std::ratio<60, 29>::den, "red den");
static_assert(cxx14::ratio<23, 2>::num == std::ratio<23, 2>::num, "red num");
static_assert(cxx14::ratio<23, 2>::den == std::ratio<23, 2>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 1000>::num == std::ratio<4611686018427387904, 1000>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 1000>::den == std::ratio<4611686018427387904, 1000>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 47>::num == std::ratio<9223372036854775807, 47>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 47>::den == std::ratio<9223372036854775807, 47>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 47>::num == std::ratio<-4611686018427387903, 47>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 47>::den == std::ratio<-4611686018427387903, 47>::den, "red den");
static_assert(cxx14::ratio<3, 9223372036854775807>::num == std::ratio<3, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<3, 9223372036854775807>::den == std::ratio<3, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<29, 1000>::num == std::ratio<29, 1000>::num, "red num");
static_assert(cxx14::ratio<29, 1000>::den == std::ratio<29, 1000>::den, "red den");
static_assert(cxx14::ratio<60, 47>::num == std::ratio<60, 47>::num, "red num");
static_assert(cxx14::ratio<60, 47>::den == std::ratio<60, 47>::den, "red den");
static_assert(cxx14::ratio<60, 31>::num == std::ratio<60, 31>::num, "red num");
static_assert(cxx14::ratio<60, 31>::den == std::ratio<60, 31>::den, "red den");
static_assert(cxx14::ratio<47, 9223372036854775807>::num == std::ratio<47, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<47, 9223372036854775807>::den == std::ratio<47, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<60, 1000>::num == std::ratio<60, 1000>::num, "red num");
static_assert(cxx14::ratio<60, 1000>::den == std::ratio<60, 1000>::den, "red den");
static_assert(cxx14::ratio<5, 9223372036854775806>::num == std::ratio<5, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<5, 9223372036854775806>::den == std::ratio<5, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<7, 11>::num == std::ratio<7, 11>::num, "red num");
static_assert(cxx14::ratio<7, 11>::den == std::ratio<7, 11>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 23>::num == std::ratio<-4611686018427387903, 23>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 23>::den == std::ratio<-4611686018427387903, 23>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 9223372036854775806>::num == std::ratio<2305843009213693952, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 9223372036854775806>::den == std::ratio<2305843009213693952, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<1024, 60>::num == std::ratio<1024, 60>::num, "red num");
static_assert(cxx14::ratio<1024, 60>::den == std::ratio<1024, 60>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 23>::num == std::ratio<3074457345618258602, 23>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 23>::den == std::ratio<3074457345618258602, 23>::den, "red den");
static_assert(cxx14::ratio<19, 999>::num == std::ratio<19, 999>::num, "red num");
static_assert(cxx14::ratio<19, 999>::den == std::ratio<19, 999>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 9223372036854775807>::num == std::ratio<9223372036854775807, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 9223372036854775807>::den == std::ratio<9223372036854775807, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<11, 3>::num == std::ratio<11, 3>::num, "red num");
static_assert(cxx14::ratio<11, 3>::den == std::ratio<11, 3>::den, "red den");
static_assert(cxx14::ratio<37, -3>::num == std::ratio<37, -3>::num, "red num");
static_assert(cxx14::ratio<37, -3>::den == std::ratio<37, -3>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 19>::num == std::ratio<9223372036854775807, 19>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 19>::den == std::ratio<9223372036854775807, 19>::den, "red den");
static_assert(cxx14::ratio<17, 3>::num == std::ratio<17, 3>::num, "red num");
static_assert(cxx14::ratio<17, 3>::den == std::ratio<17, 3>::den, "red den");
static_assert(cxx14::ratio<3, 37>::num == std::ratio<3, 37>::num, "red num");
static_assert(cxx14::ratio<3, 37>::den == std::ratio<3, 37>::den, "red den");
static_assert(cxx14::ratio<1, -1000>::num == std::ratio<1, -1000>::num, "red num");
static_assert(cxx14::ratio<1, -1000>::den == std::ratio<1, -1000>::den, "red den");
static_assert(cxx14::ratio<1024, 9223372036854775806>::num == std::ratio<1024, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<1024, 9223372036854775806>::den == std::ratio<1024, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<37, 37>::num == std::ratio<37, 37>::num, "red num");
static_assert(cxx14::ratio<37, 37>::den == std::ratio<37, 37>::den, "red den");
static_assert(cxx14::ratio<5, 41>::num == std::ratio<5, 41>::num, "red num");
static_assert(cxx14::ratio<5, 41>::den == std::ratio<5, 41>::den, "red den");
static_assert(cxx14::ratio<999, 23>::num == std::ratio<999, 23>::num, "red num");
static_assert(cxx14::ratio<999, 23>::den == std::ratio<999, 23>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 37>::num == std::ratio<4611686018427387904, 37>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 37>::den == std::ratio<4611686018427387904, 37>::den, "red den");
static_assert(cxx14::ratio<1000, 29>::num == std::ratio<1000, 29>::num, "red num");
static_assert(cxx14::ratio<1000, 29>::den == std::ratio<1000, 29>::den, "red den");
static_assert(cxx14::ratio<1, 1>::num == std::ratio<1, 1>::num, "red num");
static_assert(cxx14::ratio<1, 1>::den == std::ratio<1, 1>::den, "red den");
static_assert(cxx14::ratio<5, 43>::num == std::ratio<5, 43>::num, "red num");
static_assert(cxx14::ratio<5, 43>::den == std::ratio<5, 43>::den, "red den");
static_assert(cxx14::ratio<2, 1000000000>::num == std::ratio<2, 1000000000>::num, "red num");
static_assert(cxx14::ratio<2, 1000000000>::den == std::ratio<2, 1000000000>::den, "red den");
static_assert(cxx14::ratio<1024, 47>::num == std::ratio<1024, 47>::num, "red num");
static_assert(cxx14::ratio<1024, 47>::den == std::ratio<1024, 47>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 7>::num == std::ratio<-3074457345618258602, 7>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 7>::den == std::ratio<-3074457345618258602, 7>::den, "red den");
static_assert(cxx14::ratio<5, 1000000>::num == std::ratio<5, 1000000>::num, "red num");
static_assert(cxx14::ratio<5, 1000000>::den == std::ratio<5, 1000000>::den, "red den");
static_assert(cxx14::ratio<11, 60>::num == std::ratio<11, 60>::num, "red num");
static_assert(cxx14::ratio<11, 60>::den == std::ratio<11, 60>::den, "red den");
static_assert(cxx14::ratio<47, 2>::num == std::ratio<47, 2>::num, "red num");
static_assert(cxx14::ratio<47, 2>::den == std::ratio<47, 2>::den, "red den");
static_assert(cxx14::ratio<17, 5>::num == std::ratio<17, 5>::num, "red num");
static_assert(cxx14::ratio<17, 5>::den == std::ratio<17, 5>::den, "red den");
static_assert(cxx14::ratio<3, 19>::num == std::ratio<3, 19>::num, "red num");
static_assert(cxx14::ratio<3, 19>::den == std::ratio<3, 19>::den, "red den");
static_assert(cxx14::ratio<13, 47>::num == std::ratio<13, 47>::num, "red num");
static_assert(cxx14::ratio<13, 47>::den == std::ratio<13, 47>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 9223372036854775807>::num == std::ratio<-4611686018427387903, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 9223372036854775807>::den == std::ratio<-4611686018427387903, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<41, 1024>::num == std::ratio<41, 1024>::num, "red num");
static_assert(cxx14::ratio<41, 1024>::den == std::ratio<41, 1024>::den, "red den");
static_assert(cxx14::ratio<3600, 1000>::num == std::ratio<3600, 1000>::num, "red num");
static_assert(cxx14::ratio<3600, 1000>::den == std::ratio<3600, 1000>::den, "red den");
static_assert(cxx14::ratio<60, 41>::num == std::ratio<60, 41>::num, "red num");
static_assert(cxx14::ratio<60, 41>::den == std::ratio<60, 41>::den, "red den");
static_assert(cxx14::ratio<5, 60>::num == std::ratio<5, 60>::num, "red num");
static_assert(cxx14::ratio<5, 60>::den == std::ratio<5, 60>::den, "red den");
static_assert(cxx14::ratio<41, 41>::num == std::ratio<41, 41>::num, "red num");
static_assert(cxx14::ratio<41, 41>::den == std::ratio<41, 41>::den, "red den");
static_assert(cxx14::ratio<41, 999>::num == std::ratio<41, 999>::num, "red num");
static_assert(cxx14::ratio<41, 999>::den == std::ratio<41, 999>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, -1>::num == std::ratio<4611686018427387903, -1>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, -1>::den == std::ratio<4611686018427387903, -1>::den, "red den");
static_assert(cxx14::ratio<41, 31>::num == std::ratio<41, 31>::num, "red num");
static_assert(cxx14::ratio<41, 31>::den == std::ratio<41, 31>::den, "red den");
static_assert(cxx14::ratio<1000, 3>::num == std::ratio<1000, 3>::num, "red num");
static_assert(cxx14::ratio<1000, 3>::den == std::ratio<1000, 3>::den, "red den");
static_assert(cxx14::ratio<2305843009213693952, 3600>::num == std::ratio<2305843009213693952, 3600>::num, "red num");
static_assert(cxx14::ratio<2305843009213693952, 3600>::den == std::ratio<2305843009213693952, 3600>::den, "red den");
static_assert(cxx14::ratio<3074457345618258602, 4611686018427387903>::num == std::ratio<3074457345618258602, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<3074457345618258602, 4611686018427387903>::den == std::ratio<3074457345618258602, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<2, -3>::num == std::ratio<2, -3>::num, "red num");
static_assert(cxx14::ratio<2, -3>::den == std::ratio<2, -3>::den, "red den");
static_assert(cxx14::ratio<9223372036854775806, 17>::num == std::ratio<9223372036854775806, 17>::num, "red num");
static_assert(cxx14::ratio<9223372036854775806, 17>::den == std::ratio<9223372036854775806, 17>::den, "red den");
static_assert(cxx14::ratio<1000000000, 3>::num == std::ratio<1000000000, 3>::num, "red num");
static_assert(cxx14::ratio<1000000000, 3>::den == std::ratio<1000000000, 3>::den, "red den");
static_assert(cxx14::ratio<1000000, 29>::num == std::ratio<1000000, 29>::num, "red num");
static_assert(cxx14::ratio<1000000, 29>::den == std::ratio<1000000, 29>::den, "red den");
static_assert(cxx14::ratio<3600, 3>::num == std::ratio<3600, 3>::num, "red num");
static_assert(cxx14::ratio<3600, 3>::den == std::ratio<3600, 3>::den, "red den");
static_assert(cxx14::ratio<100, 100>::num == std::ratio<100, 100>::num, "red num");
static_assert(cxx14::ratio<100, 100>::den == std::ratio<100, 100>::den, "red den");
static_assert(cxx14::ratio<1000000000, 100>::num == std::ratio<1000000000, 100>::num, "red num");
static_assert(cxx14::ratio<1000000000, 100>::den == std::ratio<1000000000, 100>::den, "red den");
static_assert(cxx14::ratio<7, 19>::num == std::ratio<7, 19>::num, "red num");
static_assert(cxx14::ratio<7, 19>::den == std::ratio<7, 19>::den, "red den");
static_assert(cxx14::ratio<29, -1000>::num == std::ratio<29, -1000>::num, "red num");
static_assert(cxx14::ratio<29, -1000>::den == std::ratio<29, -1000>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 5>::num == std::ratio<-3074457345618258602, 5>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 5>::den == std::ratio<-3074457345618258602, 5>::den, "red den");
static_assert(cxx14::ratio<1024, -1>::num == std::ratio<1024, -1>::num, "red num");
static_assert(cxx14::ratio<1024, -1>::den == std::ratio<1024, -1>::den, "red den");
static_assert(cxx14::ratio<37, 999>::num == std::ratio<37, 999>::num, "red num");
static_assert(cxx14::ratio<37, 999>::den == std::ratio<37, 999>::den, "red den");
static_assert(cxx14::ratio<999, 17>::num == std::ratio<999, 17>::num, "red num");
static_assert(cxx14::ratio<999, 17>::den == std::ratio<999, 17>::den, "red den");
static_assert(cxx14::ratio<-4611686018427387903, 60>::num == std::ratio<-4611686018427387903, 60>::num, "red num");
static_assert(cxx14::ratio<-4611686018427387903, 60>::den == std::ratio<-4611686018427387903, 60>::den, "red den");
static_assert(cxx14::ratio<7, 4611686018427387903>::num == std::ratio<7, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<7, 4611686018427387903>::den == std::ratio<7, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<1, 7>::num == std::ratio<1, 7>::num, "red num");
static_assert(cxx14::ratio<1, 7>::den == std::ratio<1, 7>::den, "red den");
static_assert(cxx14::ratio<23, 999>::num == std::ratio<23, 999>::num, "red num");
static_assert(cxx14::ratio<23, 999>::den == std::ratio<23, 999>::den, "red den");
static_assert(cxx14::ratio<19, 4611686018427387903>::num == std::ratio<19, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<19, 4611686018427387903>::den == std::ratio<19, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<13, 13>::num == std::ratio<13, 13>::num, "red num");
static_assert(cxx14::ratio<13, 13>::den == std::ratio<13, 13>::den, "red den");
static_assert(cxx14::ratio<1024, 5>::num == std::ratio<1024, 5>::num, "red num");
static_assert(cxx14::ratio<1024, 5>::den == std::ratio<1024, 5>::den, "red den");
static_assert(cxx14::ratio<60, 60>::num == std::ratio<60, 60>::num, "red num");
static_assert(cxx14::ratio<60, 60>::den == std::ratio<60, 60>::den, "red den");
static_assert(cxx14::ratio<1, 37>::num == std::ratio<1, 37>::num, "red num");
static_assert(cxx14::ratio<1, 37>::den == std::ratio<1, 37>::den, "red den");
static_assert(cxx14::ratio<17, 9223372036854775806>::num == std::ratio<17, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<17, 9223372036854775806>::den == std::ratio<17, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<1000000, 43>::num == std::ratio<1000000, 43>::num, "red num");
static_assert(cxx14::ratio<1000000, 43>::den == std::ratio<1000000, 43>::den, "red den");
static_assert(cxx14::ratio<17, 9223372036854775807>::num == std::ratio<17, 9223372036854775807>::num, "red num");
static_assert(cxx14::ratio<17, 9223372036854775807>::den == std::ratio<17, 9223372036854775807>::den, "red den");
static_assert(cxx14::ratio<4611686018427387903, 11>::num == std::ratio<4611686018427387903, 11>::num, "red num");
static_assert(cxx14::ratio<4611686018427387903, 11>::den == std::ratio<4611686018427387903, 11>::den, "red den");
static_assert(cxx14::ratio<13, 1>::num == std::ratio<13, 1>::num, "red num");
static_assert(cxx14::ratio<13, 1>::den == std::ratio<13, 1>::den, "red den");
static_assert(cxx14::ratio<3, -1>::num == std::ratio<3, -1>::num, "red num");
static_assert(cxx14::ratio<3, -1>::den == std::ratio<3, -1>::den, "red den");
static_assert(cxx14::ratio<-3074457345618258602, 9223372036854775806>::num == std::ratio<-3074457345618258602, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<-3074457345618258602, 9223372036854775806>::den == std::ratio<-3074457345618258602, 9223372036854775806>::den, "red den");
static_assert(cxx14::ratio<17, -1000>::num == std::ratio<17, -1000>::num, "red num");
static_assert(cxx14::ratio<17, -1000>::den == std::ratio<17, -1000>::den, "red den");
static_assert(cxx14::ratio<37, 4611686018427387903>::num == std::ratio<37, 4611686018427387903>::num, "red num");
static_assert(cxx14::ratio<37, 4611686018427387903>::den == std::ratio<37, 4611686018427387903>::den, "red den");
static_assert(cxx14::ratio<1000000000, 23>::num == std::ratio<1000000000, 23>::num, "red num");
static_assert(cxx14::ratio<1000000000, 23>::den == std::ratio<1000000000, 23>::den, "red den");
static_assert(cxx14::ratio<37, 17>::num == std::ratio<37, 17>::num, "red num");
static_assert(cxx14::ratio<37, 17>::den == std::ratio<37, 17>::den, "red den");
static_assert(cxx14::ratio<43, 11>::num == std::ratio<43, 11>::num, "red num");
static_assert(cxx14::ratio<43, 11>::den == std::ratio<43, 11>::den, "red den");
static_assert(cxx14::ratio<9223372036854775807, 5>::num == std::ratio<9223372036854775807, 5>::num, "red num");
static_assert(cxx14::ratio<9223372036854775807, 5>::den == std::ratio<9223372036854775807, 5>::den, "red den");
static_assert(cxx14::ratio<23, 47>::num == std::ratio<23, 47>::num, "red num");
static_assert(cxx14::ratio<23, 47>::den == std::ratio<23, 47>::den, "red den");
static_assert(cxx14::ratio<999, 1000000000>::num == std::ratio<999, 1000000000>::num, "red num");
static_assert(cxx14::ratio<999, 1000000000>::den == std::ratio<999, 1000000000>::den, "red den");
static_assert(cxx14::ratio<43, 1024>::num == std::ratio<43, 1024>::num, "red num");
static_assert(cxx14::ratio<43, 1024>::den == std::ratio<43, 1024>::den, "red den");
static_assert(cxx14::ratio<7, 1024>::num == std::ratio<7, 1024>::num, "red num");
static_assert(cxx14::ratio<7, 1024>::den == std::ratio<7, 1024>::den, "red den");
static_assert(cxx14::ratio<23, 43>::num == std::ratio<23, 43>::num, "red num");
static_assert(cxx14::ratio<23, 43>::den == std::ratio<23, 43>::den, "red den");
static_assert(cxx14::ratio<999, 1000000>::num == std::ratio<999, 1000000>::num, "red num");
static_assert(cxx14::ratio<999, 1000000>::den == std::ratio<999, 1000000>::den, "red den");
static_assert(cxx14::ratio<41, 3600>::num == std::ratio<41, 3600>::num, "red num");
static_assert(cxx14::ratio<41, 3600>::den == std::ratio<41, 3600>::den, "red den");
static_assert(cxx14::ratio<4611686018427387904, 9223372036854775806>::num == std::ratio<4611686018427387904, 9223372036854775806>::num, "red num");
static_assert(cxx14::ratio<4611686018427387904, 9223372036854775806>::den == std::ratio<4611686018427387904, 9223372036854775806>::den, "red den");
RATIO_ARITH(2305843009213693952, 19, 1024, 1024)
RATIO_ARITH(47, 47, 47, 100)
RATIO_ARITH(1000, 2, 2, 13)
RATIO_ARITH(43, 47, 3, 1000000)
RATIO_ARITH(1000, 13, 43, 43)
RATIO_ARITH(43, 19, 999, 5)
RATIO_ARITH(23, 37, 5, 13)
RATIO_ARITH(2, 1000, 23, 41)
RATIO_ARITH(5, 1000000, 5, 11)
RATIO_ARITH(17, 3, 29, 29)
RATIO_ARITH(3600, 43, 29, 5)
RATIO_ARITH(1, 3, 100, 3)
RATIO_ARITH(1000000, 41, 17, 100)
RATIO_ARITH(41, 37, 1000000, 23)
RATIO_ARITH(37, 1000000000, 7, 1000)
RATIO_ARITH(3600, 31, 100, 29)
RATIO_ARITH(3, 19, 1024, 19)
RATIO_ARITH(1000, 1, 7, 1)
RATIO_ARITH(1, 1000000000, 1000, 1000000)
RATIO_ARITH(23, 1000, 47, 29)
RATIO_ARITH(1024, 43, 1000000000, 1000)
RATIO_ARITH(11, 60, 37, 37)
RATIO_ARITH(3, 47, 1024, 11)
RATIO_ARITH(11, 13, 13, 41)
RATIO_ARITH(47, 1000000000, 17, 23)
RATIO_ARITH(999, 19, 100, 31)
RATIO_ARITH(60, 1000000000, 60, 13)
RATIO_ARITH(47, 7, 999, 999)
RATIO_ARITH(37, 29, 7, 37)
RATIO_ARITH(60, 17, 43, 1024)
RATIO_ARITH(43, 5, 5, 13)
RATIO_ARITH(37, 3, 1000000000, 60)
RATIO_ARITH(31, 43, 60, 3600)
RATIO_ARITH(1, 5, 1000000, 13)
RATIO_ARITH(3, 31, 3600, 7)
RATIO_ARITH(3, 13, 60, 2)
RATIO_ARITH(41, 1, 1024, 41)
RATIO_ARITH(1000000000, 11, 1000, 3)
RATIO_ARITH(11, 1024, 29, 37)
RATIO_ARITH(100, 41, 999, 3600)
RATIO_ARITH(1000, 41, 5, 23)
RATIO_ARITH(1000000000, 1024, 37, 37)
RATIO_ARITH(29, 41, 17, 3)
RATIO_ARITH(29, 7, 1, 2)
RATIO_ARITH(1000000000, 1000000000, 29, 7)
RATIO_ARITH(1000000, 23, 29, 60)
RATIO_ARITH(29, 3, 13, 37)
RATIO_ARITH(3, 47, 1024, 2)
RATIO_ARITH(37, 47, 31, 999)
RATIO_ARITH(29, 37, 1000000, 5)
RATIO_ARITH(23, 17, 37, 2)
RATIO_ARITH(3, 3600, 1024, 5)
RATIO_ARITH(2, 1, -3074457345618258602, 43)
RATIO_ARITH(11, 43, 3, 2)
RATIO_ARITH(19, 3, 1024, 1000000000)
RATIO_ARITH(19, 1, 7, 1000)
RATIO_ARITH(17, 13, 19, 47)
RATIO_ARITH(999, 11, 43, 3)
RATIO_ARITH(1000000, 1000, 60, 11)
RATIO_ARITH(1024, 1000, 100, 43)
RATIO_ARITH(60, 1000, 47, 29)
RATIO_ARITH(1000000000, 2, 37, 11)
RATIO_ARITH(1024, 37, 29, 19)
RATIO_ARITH(17, 60, 5, 1024)
RATIO_ARITH(1000000000, 43, 13, 19)
RATIO_ARITH(31, 1000, 5, 23)
RATIO_ARITH(60, 23, 1024, 1000000000)
RATIO_ARITH(1, 1000000000, 3, 17)
RATIO_ARITH(23, 23, 3074457345618258602, 41)
RATIO_ARITH(1000000000, 2, 19, 47)
RATIO_ARITH(43, 1000, 3, 1)
RATIO_ARITH(5, 1, 1000000, 23)
RATIO_ARITH(13, 60, 1000000, 100)
RATIO_ARITH(43, 41, 1000, 999)
RATIO_ARITH(19, 13, 1000000000, 1000)
RATIO_ARITH(47, 1000000, 23, 43)
RATIO_ARITH(13, 3, 23, 3600)
RATIO_ARITH(100, 37, 60, 1)
RATIO_ARITH(5, 1024, 1000000, 1000)
RATIO_ARITH(29, 1, 3, 2)
RATIO_ARITH(2, 37, 31, 17)
RATIO_ARITH(29, 2, 13, 1)
RATIO_ARITH(1000, 3, 1000, 1024)
RATIO_ARITH(43, 5, 60, 17)
RATIO_ARITH(3, 5, 3600, 1000000000)
RATIO_ARITH(60, 1000000, 5, 19)
RATIO_ARITH(41, 3, 1, 11)
RATIO_ARITH(60, 17, 37, 11)
RATIO_ARITH(1, 1, 3074457345618258602, 1000000000)
RATIO_ARITH(43, 999, 1000, 13)
RATIO_ARITH(29, 7, 3, 1)
RATIO_ARITH(17, 5, 29, 31)
RATIO_ARITH(23, 1000000, 2, 1)
RATIO_ARITH(3, 7, 3, 1000000)
RATIO_ARITH(7, 1000000000, 3, 3)
RATIO_ARITH(1000000000, 13, 7, 1000000)
RATIO_ARITH(41, 5, 3, 2)
RATIO_ARITH(11, 1024, 999, 47)
RATIO_ARITH(13, 7, 13, 1024)
RATIO_ARITH(41, 23, 1024, 29)
RATIO_ARITH(60, 23, 5, 1000000)
RATIO_ARITH(2, 41, 2, 41)
RATIO_ARITH(5, 100, 41, 1000000)
RATIO_ARITH(11, 999, 999, 11)
RATIO_ARITH(5, 1, 1000000, 47)
RATIO_ARITH(13, 47, 31, 47)
RATIO_ARITH(1000000, 60, 60, 999)
RATIO_ARITH(29, 23, 41, 1000000)
RATIO_ARITH(43, 47, 29, 5)
RATIO_ARITH(11, 47, 13, 1024)
RATIO_ARITH(1024, 31, 13, 37)
RATIO_ARITH(2, 31, 41, 23)
RATIO_ARITH(60, 41, 29, 37)
RATIO_ARITH(43, 43, 19, 100)
RATIO_ARITH(3, 31, 1024, 60)
RATIO_ARITH(23, 43, 1024, 11)
RATIO_ARITH(43, 7, 3600, 43)
RATIO_ARITH(47, 60, 37, 19)
RATIO_ARITH(1000, 1000000, 23, 1000000000)
RATIO_ARITH(23, 17, 1024, 1000)
RATIO_ARITH(1000000, 11, 47, 29)
RATIO_ARITH(37, 19, 13, 11)
RATIO_ARITH(13, 13, 9223372036854775807, 7)
RATIO_ARITH(23, 23, 1000, 41)
RATIO_ARITH(100, 13, 13, 1024)
RATIO_ARITH(13, 19, 41, 37)
RATIO_ARITH(999, 43, 2, 7)
RATIO_ARITH(43, 3600, 31, 1024)
RATIO_ARITH(60, 1024, 13, 41)
RATIO_ARITH(47, 37, 29, 19)
RATIO_ARITH(13, 2, 60, 100)
RATIO_ARITH(41, 11, 37, 60)
RATIO_ARITH(2, 1024, 1000000000, 60)
RATIO_ARITH(31, 37, 17, 1000000000)
RATIO_ARITH(1000000, 1024, 5, 19)
RATIO_ARITH(1000000, 999, 60, 5)
RATIO_ARITH(29, 7, 7, 1024)
RATIO_ARITH(37, 47, 43, 7)
RATIO_ARITH(999, 100, 19, 47)
RATIO_ARITH(1000000, 17, 100, 1000000)
RATIO_ARITH(31, 47, 1, 1000000000)
RATIO_ARITH(100, 31, 47, 1024)
RATIO_ARITH(1000000000, 7, 1000, 37)
RATIO_ARITH(5, 3, 1024, 7)
RATIO_ARITH(1000000, 1024, 1, 3600)
RATIO_ARITH(1, 13, 7, 1024)
RATIO_ARITH(999, 19, 13, 999)
RATIO_ARITH(23, 17, 31, 43)
RATIO_ARITH(1000000, 7, 41, 37)
RATIO_ARITH(29, 1000, 11, 3600)
RATIO_ARITH(41, 60, 11, 1000000000)
RATIO_ARITH(4611686018427387904, 3600, 17, 100)
RATIO_ARITH(1, 11, 1024, 43)
RATIO_ARITH(7, 11, 1000000000, 1024)
RATIO_ARITH(2, 1, 3, 3600)
RATIO_ARITH(23, 2, 41, 1000000)
RATIO_ARITH(13, 3600, 1000000000, 29)
RATIO_ARITH(5, 23, 999, 31)
RATIO_ARITH(100, 60, 1000000, 13)
RATIO_ARITH(1024, 1000000, 1000, 7)
RATIO_ARITH(1000, 5, 1, 2)
RATIO_ARITH(37, 47, 5, 60)
RATIO_ARITH(11, 13, 3, 3600)
RATIO_ARITH(2305843009213693952, 1024, 31, 5)
RATIO_ARITH(1, 31, 19, 23)
RATIO_ARITH(60, 23, 31, 41)
RATIO_ARITH(3, 29, 2, 41)
RATIO_ARITH(5, 47, 3, 5)
RATIO_ARITH(23, 1024, 1, 41)
RATIO_ARITH(1, 1, 17, 3)
RATIO_ARITH(41, 5, 19, 47)
RATIO_ARITH(2, 19, 47, 43)
RATIO_ARITH(31, 2, 1000000000, 1000000000)
RATIO_ARITH(23, 1000000000, 11, 23)
RATIO_ARITH(3, 1, 5, 1)
RATIO_ARITH(11, 37, 1000, 23)
RATIO_ARITH(29, 47, 5, 29)
RATIO_ARITH(29, 7, 17, 31)
RATIO_ARITH(3600, 23, 100, 2)
RATIO_ARITH(3600, 1000, 1, 7)
RATIO_ARITH(43, 43, 999, 1000000)
RATIO_ARITH(1, 29, 60, 19)
RATIO_ARITH(23, 999, 23, 19)
RATIO_ARITH(43, 23, 5, 3600)
RATIO_ARITH(11, 100, 1000000, 3)
RATIO_ARITH(43, 37, 60, 60)
RATIO_ARITH(1024, 47, 37, 13)
RATIO_ARITH(41, 13, 11, 11)
RATIO_ARITH(999, 31, 1000000, 37)
RATIO_ARITH(23, 17, 3, 47)
RATIO_ARITH(1000000000, 5, 1000000000, 1024)
RATIO_ARITH(2, 31, 100, 60)
RATIO_ARITH(2, 5, 3, 13)
RATIO_ARITH(100, 41, 13, 43)
RATIO_ARITH(19, 19, 3, 29)
RATIO_ARITH(2, 2, 3, 100)
RATIO_ARITH(11, 19, 1024, 999)
RATIO_ARITH(43, 1024, 11, 3600)
RATIO_ARITH(1000000000, 17, 43, 11)
RATIO_ARITH(3, 19, 1000000, 2)
RATIO_ARITH(2, 2, 60, 60)
RATIO_ARITH(1024, 1, 37, 3600)
RATIO_ARITH(1000, 999, 4611686018427387904, 1024)
RATIO_ARITH(13, 47, 1024, 31)
RATIO_ARITH(60, 37, 17, 31)
RATIO_ARITH(47, 7, 1, 43)
RATIO_ARITH(37, 2, 29, 17)
RATIO_ARITH(7, 1000, 1000000000, 1000000000)
RATIO_ARITH(19, 43, 13, 37)
RATIO_ARITH(2, 1024, 7, 43)
RATIO_ARITH(3600, 29, 43, 47)
RATIO_ARITH(17, 1024, 1000000000, 7)
RATIO_ARITH(3600, 17, 5, 11)
RATIO_ARITH(47, 7, 2, 19)
RATIO_ARITH(999, 29, 29, 19)
RATIO_ARITH(5, 1024, 41, 100)
RATIO_ARITH(47, 17, 13, 37)
RATIO_ARITH(999, 41, 29, 2)
RATIO_ARITH(999, 7, 2, 43)
RATIO_ARITH(3600, 60, 19, 43)
RATIO_ARITH(1, 60, 999, 11)
RATIO_ARITH(1000000000, 41, 3, 41)
RATIO_ARITH(41, 19, 31, 7)
RATIO_ARITH(31, 60, 43, 1000000)
RATIO_ARITH(31, 13, 11, 3)
RATIO_ARITH(19, 1000, 37, 999)
RATIO_ARITH(1000, 13, 1, 3)
RATIO_ARITH(1000000, 29, 999, 1024)
RATIO_ARITH(31, 999, 1000000000, 2)
RATIO_ARITH(29, 1000000, 1000000000, 999)
RATIO_ARITH(7, 5, 1000000, 1000000)
RATIO_ARITH(5, 23, 13, 1000000000)
RATIO_ARITH(19, 1, 47, 3)
RATIO_ARITH(43, 1000, 31, 11)
RATIO_ARITH(13, 23, 60, 100)
RATIO_ARITH(2, 1, 13, 1000000)
RATIO_ARITH(37, 19, 2, 1000)
RATIO_ARITH(31, 2, 100, 5)
RATIO_ARITH(43, 17, 23, 3600)
RATIO_ARITH(5, 31, 3600, 37)
RATIO_ARITH(1024, 37, 5, 29)
RATIO_ARITH(23, 3600, 1000000, 17)
RATIO_ARITH(13, 60, 31, 3)
RATIO_ARITH(1024, 41, 37, 60)
RATIO_ARITH(2, 17, 19, 41)
RATIO_ARITH(3, 1024, 100, 3600)
RATIO_ARITH(100, 1024, 3, 1000)
RATIO_ARITH(13, 19, 17, 60)
RATIO_ARITH(1, 41, 47, 2)
RATIO_ARITH(999, 5, 1000, 31)
RATIO_ARITH(29, 5, 5, 1000)
RATIO_ARITH(23, 43, 17, 60)
RATIO_ARITH(999, 19, 47, 1000000000)
RATIO_ARITH(11, 1000000000, 999, 43)
RATIO_ARITH(1000000000, 43, 1000, 1000)
RATIO_ARITH(47, 29, 43, 13)
RATIO_ARITH(1000000, 11, 47, 29)
RATIO_ARITH(1024, 47, 100, 23)
RATIO_ARITH(41, 23, 5, 1)
RATIO_ARITH(29, 100, 7, 1000)
RATIO_ARITH(1000000, 43, 5, 60)
RATIO_ARITH(13, 60, 43, 3600)
RATIO_ARITH(23, 41, 3600, 3600)
RATIO_ARITH(1000000, 7, 37, 1000)
RATIO_ARITH(100, 60, 13, 1000000000)
RATIO_ARITH(23, 41, 100, 1000)
RATIO_ARITH(17, 37, 4611686018427387904, 1000000)
RATIO_ARITH(3600, 29, 47, 29)
RATIO_ARITH(41, 41, 1, 1)
RATIO_ARITH(1000, 100, 3074457345618258602, 60)
RATIO_ARITH(3, 1000, 1000000, 43)
RATIO_ARITH(1, 3600, 7, 60)
RATIO_ARITH(3600, 1000000, 11, 11)
RATIO_ARITH(1000000000, 29, 1000000000, 3)
RATIO_ARITH(1000, 60, 31, 5)
RATIO_ARITH(999, 1000000, 3600, 60)
RATIO_ARITH(999, 60, 41, 60)
RATIO_ARITH(37, 41, 31, 2)
RATIO_ARITH(13, 31, 3, 1000000)
RATIO_ARITH(1, 3600, 2, 13)
RATIO_ARITH(31, 47, 100, 1024)
RATIO_ARITH(23, 999, 37, 41)
RATIO_ARITH(17, 7, 29, 60)
RATIO_ARITH(13, 1, 13, 3)
RATIO_ARITH(1024, 7, 47, 31)
RATIO_ARITH(100, 11, 3, 19)
RATIO_ARITH(13, 999, 7, 31)
RATIO_ARITH(3, 43, 5, 1000)
RATIO_ARITH(47, 17, 43, 2)
RATIO_ARITH(29, 999, 31, 29)
RATIO_ARITH(1, 43, 1000, 41)
RATIO_ARITH(60, 47, 7, 17)
RATIO_ARITH(47, 3, 31, 11)
RATIO_ARITH(1000000, 37, 31, 1)
RATIO_ARITH(999, 37, 1000000000, 5)
RATIO_ARITH(37, 43, 999, 31)
RATIO_ARITH(47, 41, 3, 19)
RATIO_ARITH(2, 29, 23, 17)
RATIO_ARITH(19, 3, 37, 19)
RATIO_ARITH(47, 11, 1000000000, 31)
RATIO_ARITH(19, 1000000, 60, 1000)
RATIO_ARITH(47, 37, 41, 7)
RATIO_ARITH(17, 3600, 11, 100)
RATIO_ARITH(23, 23, 1, 37)
RATIO_ARITH(11, 1000000, 31, 17)
RATIO_ARITH(1024, 13, 13, 3)
RATIO_ARITH(1000000000, 60, 1000, 13)
RATIO_ARITH(7, 1000000, 1000, 3)
RATIO_ARITH(43, 23, 19, 1000000)
RATIO_ARITH(2305843009213693952, 1024, 19, 19)
RATIO_ARITH(31, 1, 1000000000, 3600)
RATIO_ARITH(1000000, 41, 2, 3600)
RATIO_ARITH(13, 11, 999, 5)
RATIO_ARITH(100, 1000, 43, 1000000)
RATIO_ARITH(3, 37, 3, 1000)
RATIO_ARITH(29, 41, 37, 23)
RATIO_ARITH(23, 37, 3, 100)
RATIO_ARITH(1000, 1024, 31, 999)
RATIO_ARITH(60, 41, 1000000, 1)
RATIO_ARITH(17, 1024, 999, 2)
RATIO_ARITH(5, 17, 17, 2)
RATIO_ARITH(1024, 13, 1000000, 1000000000)
RATIO_ARITH(43, 19, 11, 31)
RATIO_ARITH(41, 41, 19, 47)
RATIO_ARITH(37, 2, 60, 11)
RATIO_ARITH(29, 1024, 47, 100)
RATIO_ARITH(60, 17, 5, 11)
RATIO_ARITH(37, 1024, 1000, 7)
RATIO_ARITH(4611686018427387904, 7, 1000000, 1000000)
RATIO_ARITH(1000, 7, 23, 999)
RATIO_ARITH(47, 29, 17, 100)
RATIO_ARITH(999, 1, 1000000000, 47)
RATIO_ARITH(41, 2, 5, 19)
RATIO_ARITH(1000, 13, 17, 1000000)
RATIO_ARITH(1000, 43, 17, 11)
RATIO_ARITH(1000000000, 23, 29, 100)
RATIO_ARITH(7, 2, 1, 43)
RATIO_ARITH(1000000, 3, 999, 1024)
RATIO_ARITH(60, 1024, 47, 3)
RATIO_ARITH(19, 1000000000, 2, 1)
RATIO_ARITH(31, 1024, 29, 5)
RATIO_ARITH(1000, 1000000000, 1024, 37)
RATIO_ARITH(31, 1024, 1000000, 29)
RATIO_ARITH(43, 31, 19, 100)
RATIO_ARITH(1000000000, 19, 47, 2)
RATIO_ARITH(29, 23, 11, 7)
RATIO_ARITH(43, 11, 19, 43)
RATIO_ARITH(1000000000, 1, 3, 1000)
RATIO_ARITH(7, 43, 1, 3600)
RATIO_ARITH(31, 1000000000, 29, 37)
RATIO_ARITH(999, 1, 4611686018427387904, 999)
RATIO_ARITH(1000000, 999, 37, 47)
RATIO_ARITH(11, 100, 1024, 60)
RATIO_ARITH(11, 2, 3600, 1000)
RATIO_ARITH(3600, 60, 2, 13)
RATIO_ARITH(11, 7, 1000000000, 100)
RATIO_ARITH(43, 11, 37, 100)
RATIO_ARITH(17, 17, 60, 1024)
RATIO_ARITH(13, 13, 60, 1000000)
RATIO_ARITH(17, 1000000000, 11, 41)
RATIO_ARITH(7, 43, 19, 60)
RATIO_ARITH(17, 1024, 13, 43)
RATIO_ARITH(5, 37, 47, 2)
RATIO_ARITH(1000000000, 2, 1, 1000000)
RATIO_ARITH(41, 43, 1000, 5)
RATIO_ARITH(19, 41, 11, 1000)
RATIO_ARITH(37, 999, 17, 1000000000)
RATIO_ARITH(1000000, 11, 1000000000, 1000000000)
RATIO_ARITH(3600, 1000000000, 1, 19)
RATIO_ARITH(17, 17, 1000000000, 60)
RATIO_ARITH(1000000, 5, 1000000, 100)
RATIO_ARITH(1024, 1000, 17, 2)
RATIO_ARITH(47, 19, 1000000, 13)
RATIO_ARITH(2, 47, 17, 3)
RATIO_ARITH(60, 11, 23, 100)
RATIO_ARITH(60, 100, 100, 43)
RATIO_ARITH(1, 1, 3600, 7)
RATIO_ARITH(3, 3, 31, 1000)
RATIO_ARITH(7, 31, 3600, 60)
RATIO_ARITH(41, 23, 19, 999)
RATIO_ARITH(3, 13, 29, 31)
RATIO_ARITH(1000000, 29, 1, 29)
RATIO_ARITH(47, 43, 3, 1024)
RATIO_ARITH(23, 1000000000, 23, 19)
RATIO_ARITH(60, 31, 19, 1000000)
RATIO_ARITH(3, 100, 13, 13)
RATIO_ARITH(999, 17, 23, 3600)
RATIO_ARITH(7, 23, 3600, 1000000000)
RATIO_ARITH(1000000000, 60, 47, 31)
RATIO_ARITH(3600, 3600, 1024, 47)
RATIO_ARITH(1000000000, 17, 47, 31)
RATIO_ARITH(23, 7, 41, 1)
RATIO_ARITH(1000, 11, 7, 7)
RATIO_ARITH(1000, 1000000000, 1000, 19)
RATIO_ARITH(3600, 3, 37, 999)
RATIO_ARITH(11, 999, 31, 23)
RATIO_ARITH(1000000, 43, 1000000, 1000000)
RATIO_ARITH(1024, 11, 100, 19)
RATIO_ARITH(2, 11, 100, 17)
RATIO_ARITH(2, 13, 5, 37)
RATIO_ARITH(13, 13, 47, 1000000000)
RATIO_ARITH(5, 7, 5, 3)
RATIO_ARITH(7, 999, 3600, 1000000000)
RATIO_ARITH(19, 1, 37, 19)
RATIO_ARITH(1, 1024, 1024, 1)
RATIO_ARITH(41, 29, 1024, 1000000000)
RATIO_ARITH(3600, 11, 5, 41)
RATIO_ARITH(3, 3, 3600, 47)
RATIO_ARITH(2, 29, 1024, 2)
RATIO_ARITH(11, 1, 23, 13)
RATIO_ARITH(23, 60, 11, 31)
RATIO_ARITH(1000000000, 41, 1000000, 100)
RATIO_ARITH(23, 3600, 3600, 17)
RATIO_ARITH(100, 31, 100, 7)
RATIO_ARITH(1000000000, 7, 43, 37)
RATIO_ARITH(11, 1, 19, 5)
RATIO_ARITH(5, 100, 41, 100)
RATIO_ARITH(31, 19, 1000000000, 1000000000)
RATIO_ARITH(23, 11, 29, 60)
RATIO_ARITH(2, 31, 47, 43)
RATIO_ARITH(13, 3600, 1, 3)
RATIO_ARITH(60, 1, 60, 1000000)
RATIO_ARITH(29, 47, 100, 7)
RATIO_ARITH(1000, 23, 11, 29)
RATIO_ARITH(1, 47, 47, 11)
RATIO_ARITH(5, 13, 1000000000, 2)
RATIO_ARITH(1000, 3600, 2, 5)
RATIO_ARITH(23, 1, 19, 23)
RATIO_ARITH(23, 60, 1000000, 5)
RATIO_ARITH(3, 999, 47, 13)
RATIO_ARITH(1, 2, 19, 60)
RATIO_ARITH(13, 1000000000, 2, 2)
RATIO_ARITH(1024, 3, 17, 5)
RATIO_ARITH(31, 17, 23, 1024)
RATIO_ARITH(17, 60, 1000000, 47)
RATIO_ARITH(7, 31, 41, 17)
RATIO_ARITH(7, 19, 31, 1)
RATIO_ARITH(60, 19, 7, 2)
RATIO_ARITH(37, 60, 5, 41)
RATIO_ARITH(1000000000, 19, 1, 29)
RATIO_ARITH(999, 100, 3600, 1000000)
RATIO_ARITH(23, 1024, 1, 17)
RATIO_ARITH(37, 3600, 17, 3)
RATIO_ARITH(3, 1000000, 5, 37)
RATIO_ARITH(1024, 43, 1, 47)
RATIO_ARITH(7, 37, 100, 1000)
RATIO_ARITH(1024, 3, 43, 1000)
RATIO_ARITH(43, 7, 7, 60)
RATIO_ARITH(1000000000, 60, 41, 60)
RATIO_ARITH(29, 31, 47, 3600)
RATIO_ARITH(60, 37, 13, 31)
RATIO_ARITH(1000000, 3600, 1000, 43)
RATIO_ARITH(4611686018427387904, 1000000, 17, 43)
RATIO_ARITH(23, 1, 19, 31)
RATIO_ARITH(1000000000, 60, 3600, 37)
RATIO_ARITH(60, 1, 37, 1)
RATIO_ARITH(60, 2, 31, 23)
RATIO_ARITH(100, 29, 60, 17)
RATIO_ARITH(60, 43, 11, 60)
RATIO_ARITH(60, 31, 47, 37)
RATIO_ARITH(19, 1000, 37, 1000000)
RATIO_ARITH(1000000000, 3, 41, 29)
RATIO_ARITH(19, 60, 1, 3600)
RATIO_ARITH(43, 1000000000, 37, 37)
RATIO_ARITH(3, 3600, 999, 100)
RATIO_ARITH(11, 17, 7, 999)
RATIO_ARITH(37, 1000000, 3600, 47)
RATIO_ARITH(19, 41, 5, 1024)
RATIO_ARITH(23, 29, 3600, 13)
RATIO_ARITH(1, 11, 100, 60)
RATIO_ARITH(60, 3, 1024, 37)
RATIO_ARITH(60, 3600, 1000, 100)
RATIO_ARITH(5, 23, 1000, 17)
RATIO_ARITH(37, 7, 5, 13)
RATIO_ARITH(23, 31, 3600, 13)
RATIO_ARITH(1024, 1, 7, 41)
RATIO_ARITH(1024, 2, 100, 17)
RATIO_ARITH(31, 41, 17, 2)
RATIO_ARITH(1, 1000000000, 29, 47)
RATIO_ARITH(43, 3600, 999, 13)
RATIO_ARITH(29, 7, 41, 60)
RATIO_ARITH(13, 43, 13, 13)
RATIO_ARITH(19, 2, 29, 43)
RATIO_ARITH(999, 17, 1024, 1000000)
RATIO_ARITH(23, 23, 60, 29)
RATIO_ARITH(41, 7, 43, 37)
RATIO_ARITH(999, 17, 11, 13)
RATIO_ARITH(3, 31, 17, 3600)
RATIO_ARITH(41, 1024, 7, 23)
RATIO_ARITH(1000, 1000, 11, 13)
RATIO_ARITH(19, 47, 100, 17)
RATIO_ARITH(1000, 2, 13, 1)
RATIO_ARITH(1000000, 13, 23, 3600)
RATIO_ARITH(1000, 2, 31, 29)
RATIO_ARITH(3600, 1000000000, 1000000000, 11)
RATIO_ARITH(17, 23, 7, 1000000000)
RATIO_ARITH(3, 60, 13, 41)
RATIO_ARITH(19, 41, 1000000, 3)
RATIO_ARITH(1000000000, 1000000000, 29, 31)
RATIO_ARITH(29, 3600, 11, 29)
RATIO_ARITH(23, 19, 13, 5)
RATIO_ARITH(47, 5, 23, 47)
RATIO_ARITH(100, 100, 17, 29)
RATIO_ARITH(3, 60, 60, 31)
RATIO_ARITH(41, 7, 47, 1000000000)
RATIO_ARITH(47, 5, 1, 5)
RATIO_ARITH(5, 47, 41, 1000000)
RATIO_ARITH(43, 3, 29, 7)
RATIO_ARITH(17, 23, 17, 3)
RATIO_ARITH(41, 17, 47, 1000)
RATIO_ARITH(5, 17, 7, 1000)
RATIO_ARITH(3600, 5, 3, 13)
RATIO_ARITH(31, 23, 3600, 3)
RATIO_ARITH(11, 17, 23, 1000000000)
RATIO_ARITH(29, 7, 1000000, 7)
RATIO_ARITH(41, 13, 43, 3600)
RATIO_ARITH(3600, 1000000, 7, 1)
RATIO_ARITH(3600, 3, 7, 13)
RATIO_ARITH(1000000, 999, 29, 47)
RATIO_ARITH(1000, 2, 2305843009213693952, 3600)
RATIO_ARITH(1000, 1000000000, 17, 3)
RATIO_ARITH(60, 17, 47, 13)
RATIO_ARITH(2305843009213693952, 100, 47, 47)
RATIO_ARITH(43, 1024, 3600, 3600)
RATIO_ARITH(3074457345618258602, 23, 1, 23)
RATIO_ARITH(-3074457345618258602, 1000, 2, 5)
RATIO_ARITH(1000, 43, 23, 29)
RATIO_ARITH(41, 3, 1000000, 37)
RATIO_ARITH(2305843009213693952, 1000, 3, 23)
RATIO_ARITH(3600, 3, 100, 11)
RATIO_ARITH(41, 3600, 3, 37)
RATIO_ARITH(31, 37, 100, 29)
RATIO_ARITH(23, 31, 29, 17)
RATIO_ARITH(9223372036854775806, 60, 1, 1)
RATIO_ARITH(31, 5, 47, 43)
RATIO_ARITH(60, 1000000000, 1000000, 3600)
RATIO_ARITH(3600, 43, 100, 23)
RATIO_ARITH(1000000000, 1000000, 2, 2)
RATIO_ARITH(1000, 60, 23, 1000000000)
RATIO_ARITH(19, 1, 100, 7)
RATIO_ARITH(37, 999, 3, 37)
RATIO_ARITH(31, 1000000000, 100, 1024)
RATIO_ARITH(47, 23, 2, 41)
RATIO_ARITH(100, 29, 29, 999)
RATIO_ARITH(37, 60, 5, 11)
RATIO_ARITH(1000, 1000000000, 29, 3600)
RATIO_ARITH(1000, 2, 1000, 37)
RATIO_ARITH(1000000000, 1000000, 31, 19)
RATIO_ARITH(1000, 47, 37, 1000)
RATIO_ARITH(4611686018427387903, 1024, 29, 29)
RATIO_ARITH(3, 7, 100, 100)
RATIO_ARITH(100, 37, 1000000000, 1000000)
RATIO_ARITH(3, 100, 1000, 31)
RATIO_ARITH(1000000000, 19, 47, 3)
RATIO_ARITH(17, 23, 29, 1024)
RATIO_ARITH(31, 1000000000, 17, 37)
RATIO_ARITH(31, 1000000, 23, 100)
RATIO_ARITH(41, 29, 7, 41)
RATIO_ARITH(7, 60, 1, 999)
RATIO_ARITH(41, 999, 100, 3600)
RATIO_ARITH(19, 7, 43, 3600)
RATIO_ARITH(47, 60, 17, 23)
RATIO_ARITH(100, 1000000, 7, 1000)
RATIO_ARITH(100, 1000, 41, 17)
RATIO_ARITH(1000, 5, 1000000000, 3600)
RATIO_ARITH(11, 31, 2, 1000000)
RATIO_ARITH(7, 5, 1024, 13)
RATIO_ARITH(1, 43, 19, 43)
RATIO_ARITH(100, 60, 5, 43)
RATIO_ARITH(3, 2, 2305843009213693952, 5)
RATIO_ARITH(3600, 29, 43, 13)
RATIO_ARITH(41, 23, 2, 17)
RATIO_ARITH(31, 1, 100, 41)
RATIO_ARITH(1000000000, 3, 100, 1000000000)
RATIO_ARITH(11, 999, 17, 37)
RATIO_ARITH(5, 31, 3600, 3600)
RATIO_ARITH(19, 41, 2305843009213693952, 3600)
RATIO_ARITH(999, 13, 7, 1000000000)
RATIO_ARITH(2, 43, 37, 1000000)
RATIO_ARITH(37, 19, 37, 100)
RATIO_ARITH(999, 1000000000, 2, 1000000000)
RATIO_ARITH(2, 3, 1000000, 13)
RATIO_ARITH(1000000, 1024, 29, 999)
RATIO_ARITH(1024, 31, 1000, 5)
RATIO_ARITH(3, 1000000000, 31, 1000000)
RATIO_ARITH(1000000, 41, 2, 1000000)
RATIO_ARITH(11, 29, 1024, 47)
RATIO_ARITH(19, 5, 60, 60)
RATIO_ARITH(2, 13, 100, 60)
RATIO_ARITH(1, 3, 2305843009213693952, 2)
RATIO_ARITH(41, 999, 7, 29)
RATIO_ARITH(41, 1, 47, 13)
RATIO_ARITH(1000000, 37, 13, 5)
RATIO_ARITH(29, 37, 47, 1000000)
RATIO_ARITH(1, 37, 43, 1024)
RATIO_ARITH(3, 17, 13, 13)
RATIO_ARITH(1, 2, 2305843009213693952, 2)
RATIO_ARITH(23, 60, 29, 1000)
RATIO_ARITH(7, 1, 11, 60)
RATIO_ARITH(7, 1000000, 5, 3600)
RATIO_ARITH(1, 100, 41, 1)
RATIO_ARITH(17, 1000000, 41, 3600)
RATIO_ARITH(1000000, 3600, 13, 3)
RATIO_ARITH(47, 5, 11, 31)
RATIO_ARITH(100, 23, 1000, 23)
RATIO_ARITH(23, 47, 3600, 13)
RATIO_ARITH(1, 3, 7, 2)
RATIO_ARITH(17, 3600, 41, 60)
RATIO_ARITH(41, 1000000000, 11, 1)
RATIO_ARITH(5, 1000000, 2, 3600)
RATIO_ARITH(19, 41, 5, 11)
RATIO_ARITH(999, 43, 60, 1000000)
RATIO_ARITH(19, 19, 1000, 31)
RATIO_ARITH(29, 43, 29, 1024)
RATIO_ARITH(2, 29, 43, 100)
RATIO_ARITH(1000000, 29, 1, 17)
RATIO_ARITH(3600, 3, 29, 5)
RATIO_ARITH(3600, 31, 7, 100)
RATIO_ARITH(17, 43, 29, 13)
RATIO_ARITH(5, 1024, 47, 41)
RATIO_ARITH(11, 1024, 41, 13)
RATIO_ARITH(999, 1, 60, 41)
RATIO_ARITH(29, 1000000, 999, 37)
RATIO_ARITH(47, 29, 60, 1)
RATIO_ARITH(11, 1000000, 41, 1024)
RATIO_ARITH(60, 1000, 23, 1024)
RATIO_ARITH(7, 1000, 7, 1000000)
RATIO_ARITH(7, 100, 1, 3)
RATIO_ARITH(1000000000, 3, 23, 100)
RATIO_ARITH(100, 43, 31, 5)
RATIO_ARITH(31, 43, 13, 43)
RATIO_ARITH(3600, 29, 41, 1)
RATIO_ARITH(1000000, 3600, 3600, 19)
RATIO_ARITH(1, 13, 7, 3)
RATIO_ARITH(29, 3600, 1000, 3600)
RATIO_ARITH(60, 11, 3, 7)
RATIO_ARITH(60, 1024, 11, 999)
RATIO_ARITH(43, 2, 7, 23)
RATIO_ARITH(1, 19, 19, 31)
RATIO_ARITH(1000000000, 100, 31, 7)
RATIO_ARITH(1000000000, 1000000000, 60, 31)
RATIO_ARITH(1000000000, 11, 17, 17)
RATIO_ARITH(43, 1024, 37, 17)
RATIO_ARITH(47, 23, 2, 47)
RATIO_ARITH(5, 5, 37, 3)
RATIO_ARITH(47, 29, 5, 3)
RATIO_ARITH(43, 47, 41, 999)
RATIO_ARITH(5, 17, 29, 60)
RATIO_ARITH(1024, 13, 13, 3)
RATIO_ARITH(19, 3, 4611686018427387904, 1024)
RATIO_ARITH(1024, 5, 41, 19)
RATIO_ARITH(1000000000, 3, 17, 1000000)
RATIO_ARITH(1, 1024, 2, 1024)
RATIO_ARITH(-4611686018427387903, 3600, 3, 100)
RATIO_ARITH(43, 47, 19, 1024)
RATIO_ARITH(3, 31, 31, 1000000)
RATIO_ARITH(43, 1, 2305843009213693952, 1000000000)
RATIO_ARITH(11, 43, 41, 2)
RATIO_ARITH(999, 43, 19, 13)
RATIO_ARITH(1000, 1000000000, 1024, 999)
RATIO_ARITH(29, 1, 1000000000, 47)
RATIO_ARITH(1000, 43, 100, 17)
RATIO_ARITH(3600, 41, 2, 999)
RATIO_ARITH(1000000000, 11, 47, 1)
RATIO_ARITH(23, 1000, 60, 1000)
RATIO_ARITH(60, 17, 17, 19)
RATIO_ARITH(19, 999, 1024, 2)
RATIO_ARITH(60, 999, 43, 7)
RATIO_ARITH(5, 41, 13, 1)
RATIO_ARITH(999, 3, 999, 11)
RATIO_ARITH(19, 41, 7, 60)
RATIO_ARITH(47, 47, 1000000000, 60)
RATIO_ARITH(37, 41, 7, 999)
RATIO_ARITH(60, 1024, 47, 41)
RATIO_ARITH(1000000000, 60, 60, 3600)
RATIO_ARITH(7, 1000000, 5, 1000)
RATIO_ARITH(4611686018427387904, 47, 3600, 3600)
RATIO_ARITH(31, 43, 1024, 17)
RATIO_ARITH(43, 31, 1000000000, 37)
RATIO_ARITH(41, 19, 17, 2)
RATIO_ARITH(31, 47, 2, 3600)
RATIO_ARITH(29, 37, 1000000000, 5)
RATIO_ARITH(999, 100, 41, 1024)
RATIO_ARITH(47, 1000000, 37, 31)
RATIO_ARITH(1000, 1024, 60, 11)
RATIO_ARITH(7, 1000, 2305843009213693952, 3600)
RATIO_ARITH(3, 13, 1, 1000)
RATIO_ARITH(4611686018427387903, 1000000000, 100, 1)
RATIO_ARITH(7, 1, 31, 3)
RATIO_ARITH(47, 1, 31, 17)
RATIO_ARITH(31, 19, 47, 1)
RATIO_ARITH(2, 5, 11, 3)
RATIO_ARITH(7, 60, 1000000, 29)
RATIO_ARITH(3600, 2, 11, 19)
RATIO_ARITH(29, 19, 11, 3)
RATIO_ARITH(5, 1000000, 60, 7)
RATIO_ARITH(37, 1000, 5, 7)
RATIO_ARITH(2, 17, 1000, 3)
RATIO_ARITH(43, 1000, 11, 3600)
RATIO_ARITH(1, 13, 41, 5)
RATIO_ARITH(2305843009213693952, 17, 60, 60)
RATIO_ARITH(5, 1, 43, 1000000000)
RATIO_ARITH(2, 17, 999, 13)
RATIO_ARITH(41, 23, 60, 7)
RATIO_ARITH(29, 2, 43, 43)
RATIO_ARITH(3600, 1000000, 1000, 37)
RATIO_ARITH(1024, 60, 1000, 2)
RATIO_ARITH(1024, 3, 999, 2)
RATIO_ARITH(1024, 60, 47, 7)
RATIO_ARITH(31, 1024, 47, 43)
RATIO_ARITH(2, 13, 1024, 5)
RATIO_ARITH(1000, 3, 13, 3600)
RATIO_ARITH(43, 43, 1024, 47)
RATIO_ARITH(4611686018427387904, 1000000000, 1024, 1000)
RATIO_ARITH(5, 5, 2305843009213693952, 3)
RATIO_ARITH(100, 7, 3, 100)
RATIO_ARITH(19, 3, 2305843009213693952, 3600)
RATIO_ARITH(3, 23, 7, 3600)
RATIO_ARITH(3600, 41, 11, 7)
RATIO_ARITH(5, 2, 999, 3600)
RATIO_ARITH(19, 60, 13, 1000000)
RATIO_ARITH(7, 29, 29, 100)
RATIO_ARITH(17, 17, 2305843009213693952, 100)
RATIO_ARITH(17, 3, 60, 1000000000)
RATIO_ARITH(37, 1000000000, 19, 1000000000)
RATIO_ARITH(37, 47, 13, 60)
RATIO_ARITH(3600, 17, 2, 19)
RATIO_ARITH(1024, 29, 31, 1000000000)
RATIO_ARITH(3600, 3600, 37, 3600)
RATIO_ARITH(1000000, 1, 60, 1000)
RATIO_ARITH(3, 2, 1024, 17)
RATIO_ARITH(1024, 19, 1000000000, 23)
RATIO_ARITH(1000000000, 1000, 1000000, 37)
RATIO_ARITH(47, 1024, 5, 1000000000)
RATIO_ARITH(29, 7, 1000, 19)
RATIO_ARITH(19, 17, 3600, 3600)
RATIO_ARITH(5, 31, 31, 29)
RATIO_ARITH(19, 1000000000, 5, 100)
RATIO_ARITH(41, 1000000000, 3600, 31)
RATIO_ARITH(47, 3, 13, 5)
RATIO_ARITH(1024, 1, 2, 17)
RATIO_ARITH(1000000000, 3, 7, 47)
RATIO_ARITH(5, 13, 2305843009213693952, 1024)
RATIO_ARITH(1000000, 1000000000, 1000, 1000000000)
RATIO_ARITH(1000000, 999, 13, 1000)
RATIO_ARITH(1, 3600, 43, 13)
RATIO_ARITH(41, 31, 1000000000, 3600)
RATIO_ARITH(17, 1024, 3, 43)
RATIO_ARITH(11, 11, 999, 60)
RATIO_ARITH(1000000, 5, 43, 1000000000)
RATIO_ARITH(5, 17, 1000000000, 1000000000)
RATIO_ARITH(7, 41, 37, 29)
RATIO_ARITH(1000, 29, 31, 47)
RATIO_ARITH(1, 3600, 23, 1000)
RATIO_ARITH(2, 1024, 17, 999)
RATIO_ARITH(1000000000, 2, 5, 13)
RATIO_ARITH(2, 60, 41, 60)
RATIO_ARITH(3600, 1000000, 29, 1000000000)
RATIO_ARITH(47, 100, 60, 17)
RATIO_ARITH(31, 17, 31, 13)
RATIO_ARITH(5, 47, 1, 43)
RATIO_ARITH(1024, 43, 29, 1024)
RATIO_ARITH(41, 100, 3600, 41)
RATIO_ARITH(47, 13, 43, 11)
RATIO_ARITH(1000, 11, 41, 43)
RATIO_ARITH(11, 7, 37, 999)
RATIO_ARITH(1024, 5, 999, 11)
RATIO_ARITH(37, 47, 23, 60)
RATIO_ARITH(29, 17, 7, 31)
RATIO_ARITH(1000000, 1000000, 9223372036854775806, 1024)
RATIO_ARITH(23, 43, 1, 2)
RATIO_ARITH(1000, 11, 1, 3600)
RATIO_ARITH(23, 1024, 1000000000, 3600)
RATIO_ARITH(31, 23, 17, 7)
RATIO_ARITH(2, 1000, 1024, 47)
RATIO_ARITH(2, 31, 1024, 1024)
RATIO_ARITH(1000000000, 37, 7, 31)
RATIO_ARITH(1, 19, 3600, 23)
RATIO_ARITH(7, 13, 41, 2)
RATIO_ARITH(19, 7, 1000, 17)
RATIO_ARITH(17, 1000000000, 13, 7)
RATIO_ARITH(3, 1000000000, -3074457345618258602, 1000000000)
RATIO_ARITH(31, 1000, 19, 23)
RATIO_ARITH(3, 3, 5, 11)
RATIO_ARITH(17, 2, 2, 29)
RATIO_ARITH(13, 11, 37, 1000)
RATIO_ARITH(1000000, 3600, 37, 31)
RATIO_ARITH(17, 41, 1024, 37)
RATIO_ARITH(31, 7, 1000000, 1024)
RATIO_ARITH(5, 43, 3, 43)
RATIO_ARITH(3600, 3600, 9223372036854775806, 60)
RATIO_ARITH(23, 2, 23, 47)
RATIO_ARITH(1, 60, 1, 31)
RATIO_ARITH(-4611686018427387903, 999, 29, 29)
RATIO_ARITH(1, 999, 1024, 29)
RATIO_ARITH(60, 1000, 3600, 11)
RATIO_ARITH(1, 3, 19, 5)
RATIO_ARITH(3, 47, 1000, 13)
RATIO_ARITH(7, 1024, 60, 19)
RATIO_ARITH(100, 43, 1024, 37)
RATIO_ARITH(23, 3600, 999, 2)
RATIO_ARITH(60, 60, 3, 43)
RATIO_ARITH(3, 13, 2305843009213693952, 1000)
RATIO_ARITH(999, 29, 31, 7)
RATIO_ARITH(17, 1024, 31, 60)
RATIO_ARITH(60, 29, 29, 11)
RATIO_ARITH(43, 47, 43, 19)
RATIO_ARITH(60, 2, 43, 11)
RATIO_ARITH(37, 19, 29, 60)
RATIO_ARITH(17, 100, 1024, 37)
RATIO_ARITH(3600, 5, 1000000000, 37)
RATIO_ARITH(31, 29, 2, 29)
RATIO_ARITH(41, 43, 17, 23)
RATIO_ARITH(1000000000, 47, 37, 100)
RATIO_ARITH(31, 31, 37, 1000)
RATIO_ARITH(37, 23, 999, 1000000)
RATIO_ARITH(47, 1000000, 7, 41)
RATIO_ARITH(1, 13, 7, 13)
RATIO_ARITH(17, 17, 17, 3600)
RATIO_ARITH(999, 5, 37, 3600)
RATIO_ARITH(1, 19, 5, 41)
RATIO_ARITH(11, 19, 1024, 999)
RATIO_ARITH(31, 1, 37, 11)
RATIO_ARITH(43, 5, 41, 5)
RATIO_ARITH(100, 999, 1024, 3600)
RATIO_ARITH(23, 41, 1000000000, 3600)
RATIO_ARITH(2, 1, 5, 41)
RATIO_ARITH(1000000000, 100, 19, 31)
RATIO_ARITH(1000000000, 19, 23, 11)
RATIO_ARITH(29, 7, 23, 5)
RATIO_ARITH(17, 11, 1000, 60)
RATIO_ARITH(47, 1, 47, 31)
RATIO_ARITH(3, 17, 5, 43)
RATIO_ARITH(47, 2, 31, 13)
RATIO_ARITH(7, 19, 11, 29)
RATIO_ARITH(11, 29, 11, 41)
RATIO_ARITH(23, 11, 1000, 41)
RATIO_ARITH(3, 47, 17, 1000000000)
RATIO_ARITH(29, 1024, 5, 23)
RATIO_ARITH(3, 29, 5, 5)
RATIO_ARITH(43, 3600, 41, 41)
RATIO_ARITH(47, 43, 1, 1000000)
RATIO_ARITH(37, 41, 11, 100)
RATIO_ARITH(999, 31, 3600, 17)
RATIO_ARITH(100, 3600, 3600, 17)
RATIO_ARITH(7, 2, 37, 19)
RATIO_ARITH(2, 1000000, 31, 999)
RATIO_ARITH(3, 1000000, 7, 5)
RATIO_ARITH(1024, 17, 5, 17)
RATIO_ARITH(100, 31, 29, 1000000)
RATIO_ARITH(1000000000, 41, 100, 11)
RATIO_ARITH(23, 3600, 60, 1000000)
RATIO_ARITH(43, 1, 23, 2)
RATIO_ARITH(1000000, 3, 1000, 999)
RATIO_ARITH(37, 23, 41, 47)
RATIO_ARITH(3600, 7, 1000000000, 31)
RATIO_ARITH(43, 1000, 100, 3600)
RATIO_ARITH(19, 60, 2, 41)
RATIO_ARITH(999, 19, 17, 1024)
RATIO_ARITH(1000000000, 3, 1000000000, 1000000000)
RATIO_ARITH(60, 1024, 1000000000, 1000000)
RATIO_ARITH(2, 19, 5, 29)
RATIO_ARITH(1000000000, 41, 3, 41)
RATIO_ARITH(1000, 17, 3600, 29)
RATIO_ARITH(13, 31, 37, 19)
RATIO_ARITH(23, 29, 23, 1024)
RATIO_ARITH(31, 1000000, 29, 31)
RATIO_ARITH(100, 2, 47, 29)
RATIO_ARITH(3, 11, 5, 41)
RATIO_ARITH(17, 5, 100, 43)
RATIO_ARITH(1, 1000000000, 1000000000, 5)
RATIO_ARITH(1024, 29, 19, 3600)
RATIO_ARITH(3, 1000, 37, 13)
RATIO_ARITH(2, 999, 43, 23)
RATIO_ARITH(13, 13, 47, 17)
RATIO_ARITH(3, 999, 1024, 60)
RATIO_ARITH(47, 37, 3, 60)
RATIO_ARITH(41, 1000000, 1, 3)
RATIO_ARITH(11, 3, 31, 31)
RATIO_ARITH(1000000000, 1000000, 29, 5)
RATIO_ARITH(3600, 1000, 100, 23)
RATIO_ARITH(11, 1000, 1000000000, 5)
RATIO_ARITH(1000000000, 3600, 1024, 7)
RATIO_ARITH(3600, 3600, 17, 29)
RATIO_ARITH(29, 41, 2, 31)
RATIO_ARITH(43, 37, 1, 11)
RATIO_ARITH(2305843009213693952, 11, 1000000000, 1000000000)
RATIO_ARITH(31, 3, 31, 1000000)
RATIO_ARITH(31, 19, 19, 1000000)
RATIO_ARITH(29, 3600, 1024, 23)
RATIO_ARITH(17, 7, 100, 23)
RATIO_ARITH(1000, 3600, 37, 100)
RATIO_ARITH(43, 3600, 4611686018427387904, 1000000000)
RATIO_ARITH(1024, 999, 19, 31)
RATIO_ARITH(13, 3, 3, 999)
RATIO_ARITH(23, 19, 7, 11)
RATIO_ARITH(2, 1, 43, 43)
RATIO_ARITH(47, 11, 37, 29)
RATIO_ARITH(3600, 1000, 2, 7)
RATIO_ARITH(3600, 31, 7, 3)
RATIO_ARITH(2, 1000, 17, 2)
RATIO_ARITH(29, 1000000, 999, 3600)
RATIO_ARITH(100, 23, 11, 13)
RATIO_ARITH(4611686018427387904, 1000, 100, 100)
RATIO_ARITH(1, 2, 999, 17)
RATIO_ARITH(100, 1000000000, 47, 7)
RATIO_ARITH(1000, 37, 3, 17)
RATIO_ARITH(13, 13, 4611686018427387904, 31)
RATIO_ARITH(41, 11, 1000000, 47)
RATIO_ARITH(31, 47, 41, 13)
RATIO_ARITH(47, 31, 13, 19)
RATIO_ARITH(100, 31, 17, 47)
RATIO_ARITH(999, 37, 41, 29)
RATIO_ARITH(19, 100, 19, 1000000)
RATIO_ARITH(29, 23, 13, 3600)
RATIO_ARITH(100, 7, 13, 11)
RATIO_ARITH(1000, 1024, 43, 999)
RATIO_ARITH(31, 1024, 1000000, 31)
RATIO_ARITH(13, 47, 7, 1024)
RATIO_ARITH(29, 1000000, 1000, 7)
RATIO_ARITH(60, 100, 13, 2)
RATIO_ARITH(5, 13, 47, 13)
RATIO_ARITH(11, 19, 60, 3)
RATIO_ARITH(60, 47, 31, 19)
RATIO_ARITH(43, 1, 17, 29)
RATIO_ARITH(43, 13, 1000000, 2)
RATIO_ARITH(5, 100, 41, 43)
RATIO_ARITH(47, 100, 17, 3)
RATIO_ARITH(1000000000, 41, 1, 1)
RATIO_ARITH(1000, 41, 41, 7)
RATIO_ARITH(9223372036854775806, 3600, 1, 3600)
RATIO_ARITH(1024, 60, 43, 29)
RATIO_ARITH(7, 7, 5, 3600)
RATIO_ARITH(11, 23, 3, 23)
RATIO_ARITH(1000, 100, 29, 5)
RATIO_ARITH(11, 1000000000, 7, 23)
RATIO_ARITH(2, 1000000000, 1000000000, 1000000)
RATIO_ARITH(100, 31, 23, 1000)
RATIO_ARITH(29, 41, 23, 19)
RATIO_ARITH(47, 5, 2, 41)
RATIO_ARITH(11, 2, 4611686018427387904, 3600)
RATIO_ARITH(7, 5, 13, 37)
RATIO_ARITH(1000, 60, 2, 37)
RATIO_ARITH(2, 1, 23, 60)
RATIO_ARITH(43, 1024, 11, 3)
RATIO_ARITH(37, 1000, 7, 7)
RATIO_ARITH(47, 29, 5, 999)
RATIO_ARITH(5, 5, 13, 41)
RATIO_ARITH(7, 999, 41, 999)
RATIO_ARITH(999, 43, 1024, 23)
RATIO_ARITH(100, 1024, 11, 5)
RATIO_ARITH(17, 29, 999, 1000000000)
RATIO_ARITH(1000, 31, 47, 41)
RATIO_ARITH(100, 1000, 47, 41)
RATIO_ARITH(19, 100, 1, 3)
RATIO_ARITH(60, 1000000, 31, 31)
RATIO_ARITH(60, 1000000, 37, 37)
RATIO_ARITH(4611686018427387903, 2, 37, 37)
RATIO_ARITH(1000000000, 3600, 999, 37)
RATIO_ARITH(7, 1000000, 31, 31)
RATIO_ARITH(1000, 1000, 1000000000, 11)
RATIO_ARITH(31, 11, 11, 7)
RATIO_ARITH(41, 47, 3600, 5)
RATIO_ARITH(23, 7, 43, 29)
RATIO_ARITH(999, 23, 11, 19)
RATIO_ARITH(41, 37, 1, 41)
RATIO_ARITH(47, 1, 13, 43)
RATIO_ARITH(1000000000, 999, 3, 5)
RATIO_ARITH(23, 37, 23, 100)
RATIO_ARITH(29, 13, 11, 1000000)
RATIO_ARITH(999, 999, 1024, 2)
RATIO_ARITH(1000000000, 60, 13, 2)
RATIO_ARITH(3600, 19, 60, 3600)
RATIO_ARITH(31, 5, 47, 1000000000)
RATIO_ARITH(19, 13, 19, 13)
RATIO_ARITH(3, 1024, 31, 2)
RATIO_ARITH(31, 43, 7, 3)
RATIO_ARITH(43, 7, 5, 999)
RATIO_ARITH(1, 29, 3, 1000)
RATIO_ARITH(1, 1, 13, 2)
RATIO_ARITH(60, 41, 7, 47)
RATIO_ARITH(3074457345618258602, 60, 2, 5)
RATIO_ARITH(4611686018427387903, 3600, 100, 3600)
RATIO_ARITH(1, 47, 47, 31)
RATIO_ARITH(5, 29, 1000, 100)
RATIO_ARITH(3, 1000000, 999, 3600)
RATIO_ARITH(1, 7, 1024, 1000000)
RATIO_ARITH(5, 17, 2, 1024)
RATIO_ARITH(29, 19, 47, 1000000000)
RATIO_ARITH(23, 5, 47, 43)
RATIO_ARITH(31, 100, 999, 31)
RATIO_ARITH(2, 60, 100, 47)
RATIO_ARITH(5, 5, 29, 1)
RATIO_ARITH(3600, 3, 23, 37)
RATIO_ARITH(19, 23, 3, 999)
RATIO_ARITH(17, 43, 23, 47)
RATIO_ARITH(17, 13, 23, 23)
RATIO_ARITH(43, 1, 5, 19)
RATIO_ARITH(13, 11, 4611686018427387904, 1024)
RATIO_ARITH(1024, 7, 31, 29)
RATIO_ARITH(31, 7, 1000000000, 7)
RATIO_ARITH(47, 1000000, 2, 3600)
RATIO_ARITH(17, 13, 1000, 1)
RATIO_ARITH(1000, 29, 13, 1000000000)
RATIO_ARITH(29, 43, 13, 3)
RATIO_ARITH(1000000, 37, 31, 11)
RATIO_ARITH(41, 3, 1, 3)
RATIO_ARITH(2305843009213693952, 3600, 5, 41)
RATIO_ARITH(3600, 13, 47, 999)
RATIO_ARITH(1000000000, 1000000, 19, 37)
RATIO_ARITH(999, 1000000000, 17, 13)
RATIO_ARITH(60, 47, 60, 37)
RATIO_ARITH(13, 17, 29, 60)
RATIO_ARITH(17, 100, 11, 37)
RATIO_ARITH(23, 23, 4611686018427387903, 60)
RATIO_ARITH(19, 23, 1024, 43)
RATIO_ARITH(19, 11, 60, 1024)
RATIO_ARITH(2, 41, 2, 19)
RATIO_ARITH(-3074457345618258602, 31, 41, 41)
RATIO_ARITH(37, 1000000, 11, 3)
RATIO_ARITH(43, 3, 1000, 60)
RATIO_ARITH(60, 37, 1024, 47)
RATIO_ARITH(41, 3600, 5, 11)
RATIO_ARITH(5, 31, 1000, 3)
RATIO_ARITH(7, 2, 7, 11)
RATIO_ARITH(41, 1000000, 11, 37)
RATIO_ARITH(23, 60, 1000, 31)
RATIO_ARITH(7, 7, 1024, 1024)
RATIO_ARITH(3074457345618258602, 17, 17, 2)
RATIO_ARITH(11, 47, 1024, 2)
RATIO_ARITH(7, 13, 1000, 31)
RATIO_ARITH(100, 100, 47, 1024)
RATIO_ARITH(13, 100, 3600, 37)
RATIO_ARITH(43, 1000, 1024, 1)
RATIO_ARITH(43, 23, 41, 1000000000)
RATIO_ARITH(1, 999, 2, 999)
RATIO_ARITH(41, 41, 41, 47)
RATIO_ARITH(3, 47, 41, 29)
RATIO_ARITH(31, 1000000000, 37, 23)
RATIO_ARITH(999, 31, 37, 999)
RATIO_ARITH(999, 5, 1000000000, 999)
RATIO_ARITH(23, 5, 1000, 19)
RATIO_ARITH(3600, 19, 1, 17)
RATIO_ARITH(3600, 17, 1024, 13)
RATIO_ARITH(1000, 23, 1, 60)
RATIO_ARITH(100, 7, 41, 31)
RATIO_ARITH(17, 1024, 1000000000, 29)
RATIO_ARITH(17, 60, 31, 41)
RATIO_ARITH(1000, 31, 3, 29)
RATIO_ARITH(19, 17, 60, 1000)
RATIO_ARITH(13, 17, 47, 17)
RATIO_ARITH(3, 13, 47, 7)
RATIO_ARITH(5, 13, 43, 41)
RATIO_ARITH(3600, 2, 11, 19)
RATIO_ARITH(31, 1024, 13, 60)
RATIO_ARITH(23, 37, 19, 23)
RATIO_ARITH(41, 999, 3600, 47)
RATIO_ARITH(11, 47, 3600, 37)
RATIO_ARITH(41, 31, 2, 47)
RATIO_ARITH(17, 1000000, 2305843009213693952, 1000000000)
RATIO_ARITH(43, 1000, 13, 29)
RATIO_ARITH(23, 5, 37, 100)
RATIO_ARITH(1024, 31, 11, 41)
RATIO_ARITH(13, 100, 3, 23)
RATIO_ARITH(3600, 23, 2, 13)
RATIO_ARITH(7, 3600, 11, 60)
RATIO_ARITH(3, 1000, 19, 1)
RATIO_ARITH(2, 41, 100, 60)
RATIO_ARITH(3, 19, 19, 43)
RATIO_ARITH(41, 1000000000, 41, 17)
RATIO_ARITH(23, 1, 100, 7)
RATIO_ARITH(13, 47, 3, 37)
RATIO_ARITH(47, 5, 2305843009213693952, 1024)
RATIO_ARITH(1000000000, 999, 13, 60)
RATIO_ARITH(31, 60, 41, 7)
RATIO_ARITH(2, 3, 3600, 17)
RATIO_ARITH(1024, 17, 17, 2)
RATIO_ARITH(4611686018427387903, 11, 3, 3)
RATIO_ARITH(-4611686018427387903, 47, 41, 41)
RATIO_ARITH(1000, 1000000000, 41, 7)
RATIO_ARITH(1000000, 100, 41, 29)
RATIO_ARITH(17, 1000000000, 41, 43)
RATIO_ARITH(13, 5, 3600, 1024)
RATIO_ARITH(23, 3600, 5, 1024)
RATIO_ARITH(100, 999, 1, 47)
RATIO_ARITH(1000000000, 23, 11, 43)
RATIO_ARITH(2, 29, 17, 37)
RATIO_ARITH(17, 31, 3, 17)
RATIO_ARITH(1, 7, 5, 1000000)
RATIO_ARITH(999, 43, 1024, 2)
RATIO_ARITH(47, 3600, 47, 43)
RATIO_ARITH(1000000000, 5, 1000000, 999)
RATIO_ARITH(17, 999, 43, 43)
RATIO_ARITH(3600, 13, 1024, 3)
RATIO_ARITH(3600, 1000000000, 7, 29)
RATIO_ARITH(2, 5, 60, 41)
RATIO_ARITH(31, 1024, 3600, 2)
RATIO_ARITH(41, 11, 1000, 100)
RATIO_ARITH(23, 60, 100, 19)
RATIO_ARITH(100, 43, 23, 23)
RATIO_ARITH(29, 999, 37, 43)
RATIO_ARITH(19, 13, 3600, 11)
RATIO_ARITH(3600, 3600, 41, 37)
RATIO_ARITH(100, 7, 19, 31)
RATIO_ARITH(31, 1024, 3600, 3600)
RATIO_ARITH(7, 19, 11, 13)
RATIO_ARITH(47, 23, 100, 31)
RATIO_ARITH(5, 1000000, 17, 999)
RATIO_ARITH(3, 1, 29, 999)
RATIO_ARITH(60, 60, 11, 1024)
RATIO_ARITH(3074457345618258602, 13, 47, 47)
RATIO_ARITH(3600, 43, 3, 23)
RATIO_ARITH(1000000, 100, 1000, 1000000)
RATIO_ARITH(13, 1000000000, 37, 1000)
RATIO_ARITH(1024, 23, 100, 19)
RATIO_ARITH(11, 17, 3, 3)
RATIO_ARITH(29, 1024, 999, 11)
RATIO_ARITH(17, 100, 31, 1)
RATIO_ARITH(3, 31, 11, 1)
RATIO_ARITH(1024, 7, 2, 1000)
RATIO_ARITH(5, 11, 19, 23)
RATIO_ARITH(999, 1000000, 13, 60)
RATIO_ARITH(29, 41, 23, 100)
RATIO_ARITH(999, 29, 31, 7)
RATIO_ARITH(31, 7, 1000, 37)
RATIO_ARITH(19, 100, 1024, 100)
RATIO_ARITH(47, 37, 1000000000, 3)
RATIO_ARITH(3600, 1000, 2305843009213693952, 1000000000)
RATIO_ARITH(13, 100, 17, 999)
RATIO_ARITH(60, 1000, 13, 7)
RATIO_ARITH(13, 5, 31, 1000000)
RATIO_ARITH(23, 1000000000, 100, 1000000)
RATIO_ARITH(17, 31, 1000000, 29)
RATIO_ARITH(23, 43, 2305843009213693952, 1024)
RATIO_ARITH(3, 29, 1000, 29)
RATIO_ARITH(13, 1000000000, 1024, 2)
RATIO_ARITH(1000000, 1000000, 9223372036854775806, 3600)
RATIO_ARITH(1000000, 100, 1000000000, 43)
RATIO_ARITH(100, 7, 7, 23)
RATIO_ARITH(11, 1000000, 37, 3600)
RATIO_ARITH(999, 100, 31, 41)
RATIO_ARITH(11, 7, 47, 5)
RATIO_ARITH(1, 17, 5, 17)
RATIO_ARITH(1, 1000000000, 47, 7)
RATIO_ARITH(43, 3600, 1024, 23)
RATIO_ARITH(3600, 1024, 1, 1000000)
RATIO_ARITH(17, 47, 7, 3)
RATIO_ARITH(4611686018427387904, 1024, 11, 43)
RATIO_ARITH(1000000, 47, 41, 41)
RATIO_ARITH(7, 41, 17, 60)
RATIO_ARITH(1000000, 1000000, 19, 100)
RATIO_ARITH(43, 17, 43, 29)
RATIO_ARITH(2, 37, 100, 23)
RATIO_ARITH(999, 37, 3, 5)
RATIO_ARITH(43, 19, 1000000000, 1000000000)
RATIO_ARITH(17, 29, 1, 999)
RATIO_ARITH(17, 29, 3600, 1000000)
RATIO_ARITH(3600, 23, 23, 11)
RATIO_ARITH(2, 999, 7, 43)
RATIO_ARITH(1024, 17, 13, 1)
RATIO_ARITH(60, 29, 60, 100)
RATIO_ARITH(2, 3, 60, 1000000)
RATIO_ARITH(60, 1, 1000000, 41)
RATIO_ARITH(2, 23, 60, 1)
RATIO_ARITH(1000000000, 2, 5, 17)
RATIO_ARITH(60, 31, 13, 7)
RATIO_ARITH(47, 11, 100, 60)
RATIO_ARITH(60, 41, 37, 3)
RATIO_ARITH(2, 100, 5, 7)
RATIO_ARITH(37, 1, 11, 1000000)
RATIO_ARITH(19, 7, 60, 43)
RATIO_ARITH(31, 1000000, 1, 1)
RATIO_ARITH(1000000000, 29, 2, 2)
RATIO_ARITH(13, 43, 41, 3)
RATIO_ARITH(43, 5, 43, 17)
RATIO_ARITH(13, 43, 17, 29)
RATIO_ARITH(13, 3600, 13, 43)
RATIO_ARITH(47, 3600, 1000000000, 7)
RATIO_ARITH(999, 100, 13, 1000)
RATIO_ARITH(29, 29, 1000000000, 17)
RATIO_ARITH(47, 17, 4611686018427387904, 1000000)
RATIO_ARITH(23, 13, 43, 31)
RATIO_ARITH(3600, 3, 7, 23)
RATIO_ARITH(17, 47, 31, 1000000000)
RATIO_ARITH(19, 13, 1000000, 41)
RATIO_ARITH(1024, 13, 1000000, 1024)
RATIO_ARITH(37, 100, 60, 13)
RATIO_ARITH(1, 17, 1024, 1000000000)
RATIO_ARITH(5, 2, 1000, 1)
RATIO_ARITH(100, 100, 2305843009213693952, 1)
RATIO_ARITH(999, 29, 1000000, 1)
RATIO_ARITH(17, 19, 1, 37)
RATIO_ARITH(11, 100, 47, 37)
RATIO_ARITH(43, 5, 1024, 1000)
RATIO_ARITH(1, 1000000, 4611686018427387903, 1000000)
RATIO_ARITH(29, 60, 1, 3)
RATIO_ARITH(31, 17, 43, 11)
RATIO_ARITH(1000000, 41, 19, 60)
RATIO_ARITH(1, 13, 3600, 41)
RATIO_ARITH(43, 23, 3, 29)
RATIO_ARITH(13, 23, 17, 47)
RATIO_ARITH(5, 1000000, 11, 1000000000)
RATIO_ARITH(3, 13, 3, 1000000000)
RATIO_ARITH(19, 1000, 43, 1000)
RATIO_ARITH(1000000, 7, 3600, 1024)
RATIO_ARITH(43, 47, 1000, 999)
RATIO_ARITH(1000000000, 1024, 1, 1000000000)
RATIO_ARITH(19, 3, 17, 17)
RATIO_ARITH(19, 1, 29, 47)
RATIO_ARITH(29, 1, 60, 31)
RATIO_ARITH(60, 3600, 47, 29)
RATIO_ARITH(19, 41, 60, 31)
RATIO_ARITH(1024, 29, 23, 1)
RATIO_ARITH(1, 1024, 43, 3)
RATIO_ARITH(17, 1, 1024, 11)
RATIO_ARITH(7, 3600, 2, 13)
RATIO_ARITH(1000, 3, 17, 11)
RATIO_ARITH(31, 11, 19, 19)
RATIO_ARITH(23, 1024, 23, 60)
RATIO_ARITH(41, 47, 29, 13)
RATIO_ARITH(47, 11, 23, 37)
RATIO_ARITH(7, 47, 1000000, 1000000)
RATIO_ARITH(1024, 1024, 11, 17)
RATIO_ARITH(7, 999, 2, 1)
RATIO_ARITH(13, 999, 11, 5)
RATIO_ARITH(3, 23, 41, 13)
RATIO_ARITH(100, 1000000000, 1000, 41)
RATIO_ARITH(60, 1000000, -3074457345618258602, 1000000)
RATIO_ARITH(1000, 23, 13, 47)
RATIO_ARITH(100, 60, 3600, 37)
RATIO_ARITH(19, 43, 2, 1024)
RATIO_ARITH(11, 31, 999, 7)
RATIO_ARITH(1000000, 29, 1024, 1000000000)
RATIO_ARITH(19, 13, 1000000000, 17)
RATIO_ARITH(47, 29, 3, 1000000000)
RATIO_ARITH(23, 100, 7, 1000000000)
RATIO_ARITH(1000000000, 13, 100, 60)
RATIO_ARITH(31, 47, 17, 13)
RATIO_ARITH(60, 3, 17, 5)
RATIO_ARITH(1000000, 47, 43, 47)
RATIO_ARITH(11, 47, 1000000000, 19)
RATIO_ARITH(23, 47, 19, 2)
RATIO_ARITH(29, 1000000, 37, 999)
RATIO_ARITH(13, 37, 60, 1000000000)
RATIO_ARITH(47, 60, 999, 5)
RATIO_ARITH(999, 1000, 5, 19)
RATIO_ARITH(29, 17, 19, 1000)
RATIO_ARITH(23, 13, 1000000, 23)
RATIO_ARITH(999, 2, 1024, 43)
RATIO_ARITH(17, 7, 47, 60)
RATIO_ARITH(41, 43, 29, 5)
RATIO_ARITH(1024, 43, 1024, 60)
RATIO_ARITH(100, 37, 1, 1000)
RATIO_ARITH(13, 17, 47, 2)
RATIO_ARITH(1024, 3, 7, 37)
RATIO_ARITH(1000000, 5, 3, 60)
RATIO_ARITH(19, 100, 13, 47)
RATIO_ARITH(3600, 2, 47, 19)
RATIO_ARITH(5, 29, 1000000, 5)
RATIO_ARITH(41, 13, 19, 1)
RATIO_ARITH(19, 1000, 1, 1)
RATIO_ARITH(7, 11, 60, 999)
RATIO_ARITH(60, 13, 17, 5)
RATIO_ARITH(3600, 17, 1, 11)
RATIO_ARITH(3, 5, 13, 17)
RATIO_ARITH(31, 1024, 5, 3)
RATIO_ARITH(13, 23, 60, 1000000000)
RATIO_ARITH(23, 1, 60, 29)
RATIO_ARITH(17, 19, 19, 60)
RATIO_ARITH(2, 100, 43, 37)
RATIO_ARITH(60, 7, 1000, 3600)
RATIO_ARITH(1000000000, 17, 1000, 3)
RATIO_ARITH(2, 1, 1000, 29)
RATIO_ARITH(41, 60, 60, 2)
RATIO_ARITH(1000000, 23, 3, 43)
RATIO_ARITH(1024, 31, 37, 3)
RATIO_ARITH(47, 11, 11, 37)
RATIO_ARITH(13, 1024, 3, 2)
RATIO_ARITH(23, 2, 1000000, 5)
RATIO_ARITH(11, 100, 29, 13)
RATIO_ARITH(3600, 3600, 23, 11)
RATIO_ARITH(1000000, 1, 17, 3)
RATIO_ARITH(3600, 7, 2305843009213693952, 1000000)
RATIO_ARITH(3, 3600, 41, 7)
RATIO_ARITH(31, 100, 23, 47)
RATIO_ARITH(1024, 19, 1000, 1000000)
RATIO_ARITH(43, 43, 100, 41)
RATIO_ARITH(1000, 1000000, 43, 11)
RATIO_ARITH(5, 19, 1000, 5)
RATIO_ARITH(41, 60, 31, 3)
RATIO_ARITH(19, 37, 2, 3600)
RATIO_ARITH(1000000, 37, 3, 19)
RATIO_ARITH(7, 1024, 1000000000, 11)
RATIO_ARITH(17, 1024, 29, 1000)
RATIO_ARITH(100, 23, 43, 19)
RATIO_ARITH(1, 41, 1000000000, 31)
RATIO_ARITH(7, 999, 100, 47)
RATIO_ARITH(5, 31, 7, 3600)
RATIO_ARITH(23, 100, 5, 47)
RATIO_ARITH(60, 17, 5, 29)
RATIO_ARITH(2, 1000, 3600, 19)
RATIO_ARITH(37, 5, 13, 31)
RATIO_ARITH(999, 3, 17, 43)
RATIO_ARITH(47, 31, 100, 2)
RATIO_ARITH(47, 3, 41, 37)
RATIO_ARITH(1000000000, 100, 1024, 13)
RATIO_ARITH(1, 100, 7, 47)
RATIO_ARITH(7, 13, 1000000000, 60)
RATIO_ARITH(41, 2, 1024, 100)
RATIO_ARITH(29, 7, 1000000000, 7)
RATIO_ARITH(1000000, 1000000, 37, 100)
RATIO_ARITH(2305843009213693952, 1024, 31, 29)
RATIO_ARITH(5, 2, 5, 43)
RATIO_ARITH(1024, 1000000000, 7, 999)
RATIO_ARITH(7, 100, 41, 1024)
RATIO_ARITH(41, 7, 11, 37)
RATIO_ARITH(19, 1000000, 3, 1024)
RATIO_ARITH(9223372036854775806, 60, 100, 2)
RATIO_ARITH(37, 1000000, 19, 100)
RATIO_ARITH(1000000, 13, 1000000, 2)
RATIO_ARITH(1000000, 3600, 1000000000, 11)
RATIO_ARITH(1000, 41, 41, 29)
RATIO_ARITH(3600, 23, 43, 43)
RATIO_ARITH(1000000, 1000000, 3074457345618258602, 41)
RATIO_ARITH(11, 23, 17, 47)
RATIO_ARITH(23, 31, 31, 1000)
RATIO_ARITH(31, 3600, 3600, 17)
RATIO_ARITH(43, 17, 31, 43)
RATIO_ARITH(23, 1000000, 60, 3)
RATIO_ARITH(4611686018427387904, 1000000000, 11, 31)
RATIO_ARITH(1000000000, 23, 1000000000, 60)
RATIO_ARITH(60, 1, 41, 7)
RATIO_ARITH(7, 3600, 47, 31)
RATIO_ARITH(19, 13, 1000000000, 23)
RATIO_ARITH(100, 1000, 1024, 41)
RATIO_ARITH(19, 41, 23, 3600)
RATIO_ARITH(100, 41, 999, 999)
RATIO_ARITH(100, 2, 7, 13)
RATIO_ARITH(23, 100, 1024, 2)
RATIO_ARITH(41, 37, 31, 60)
RATIO_ARITH(1000, 13, 5, 17)
RATIO_ARITH(41, 1024, 19, 2)
RATIO_ARITH(3, 37, 1000000, 2)
RATIO_ARITH(5, 100, 37, 100)
RATIO_ARITH(3, 7, 29, 999)
RATIO_ARITH(2, 37, 2, 11)
RATIO_ARITH(43, 1024, 17, 100)
RATIO_ARITH(999, 43, 3, 37)
RATIO_ARITH(1000000000, 60, 47, 19)
RATIO_ARITH(3600, 60, 1, 3600)
RATIO_ARITH(999, 41, 41, 2)
RATIO_ARITH(1, 17, 2305843009213693952, 1000)
RATIO_ARITH(13, 60, 19, 3)
RATIO_ARITH(3, 999, 43, 3)
RATIO_ARITH(2, 100, 1000000000, 1000000000)
RATIO_ARITH(31, 41, 31, 1000000)
RATIO_ARITH(1000000000, 5, 11, 60)
RATIO_ARITH(31, 31, 2305843009213693952, 13)
RATIO_ARITH(41, 29, 47, 43)
RATIO_ARITH(999, 100, 999, 11)
RATIO_ARITH(41, 3, 11, 13)
RATIO_ARITH(1000000, 7, 11, 60)
RATIO_ARITH(23, 2, 100, 60)
RATIO_ARITH(1024, 11, 1000, 13)
RATIO_ARITH(17, 5, 1, 1024)
RATIO_ARITH(31, 1000, 31, 41)
RATIO_ARITH(31, 3, 23, 3)
RATIO_ARITH(2, 60, 100, 3)
RATIO_ARITH(1, 29, 1000000000, 100)
RATIO_ARITH(3, 7, 37, 3)
RATIO_ARITH(3, 1000000, 5, 11)
RATIO_ARITH(37, 19, 1, 1000000)
RATIO_ARITH(17, 13, 1000000, 29)
RATIO_ARITH(1000000, 43, 17, 47)
RATIO_ARITH(47, 999, 29, 11)
RATIO_ARITH(41, 29, 17, 17)
RATIO_ARITH(37, 29, 2, 29)
RATIO_ARITH(7, 31, 1000000000, 3)
RATIO_ARITH(1000000000, 23, 1000000, 1024)
RATIO_ARITH(60, 7, 43, 23)
RATIO_ARITH(2, 7, 100, 1000000)
RATIO_ARITH(11, 29, 1, 47)
RATIO_ARITH(23, 19, 60, 47)
RATIO_ARITH(41, 11, 43, 43)
RATIO_ARITH(1000000000, 1000000000, 1, 1000000000)
RATIO_ARITH(100, 19, 1, 1000000000)
RATIO_ARITH(29, 47, 19, 23)
RATIO_ARITH(60, 1000000, 17, 37)
RATIO_ARITH(2, 3, 60, 17)
RATIO_ARITH(3, 100, 37, 43)
RATIO_ARITH(3600, 1000000, 100, 1000000)
RATIO_ARITH(7, 60, 31, 3600)
RATIO_ARITH(1, 43, 999, 41)
RATIO_ARITH(7, 23, 60, 43)
RATIO_ARITH(23, 2, 1000, 1000)
RATIO_ARITH(4611686018427387903, 7, 60, 60)
RATIO_ARITH(1000000, 3600, 1, 5)
RATIO_ARITH(11, 1, 60, 41)
RATIO_ARITH(13, 3, 47, 100)
RATIO_ARITH(37, 1000000, 1024, 60)
RATIO_ARITH(7, 1000000000, 3, 3)
RATIO_ARITH(47, 1000000, 3600, 17)
RATIO_ARITH(31, 7, 11, 17)
RATIO_ARITH(3, 5, 4611686018427387904, 3600)
RATIO_ARITH(19, 19, 19, 31)
RATIO_ARITH(1024, 100, 5, 1000)
RATIO_ARITH(17, 11, 13, 23)
RATIO_ARITH(1000000000, 1000000000, 1000000, 3600)
RATIO_ARITH(31, 1024, 17, 100)
RATIO_ARITH(2, 17, 19, 1000000)
RATIO_ARITH(1000000000, 1, 1024, 23)
RATIO_ARITH(1000, 47, 7, 17)
RATIO_ARITH(41, 60, 1, 1000)
RATIO_ARITH(60, 47, 23, 5)
RATIO_ARITH(3600, 3, 19, 5)
RATIO_ARITH(13, 1000, 3, 1000)
RATIO_ARITH(17, 31, 43, 7)
RATIO_ARITH(3, 999, 13, 41)
RATIO_ARITH(23, 3600, 999, 3600)
RATIO_ARITH(41, 37, 31, 2)
RATIO_ARITH(3600, 1000, 41, 999)
RATIO_ARITH(41, 60, 41, 43)
RATIO_ARITH(1, 37, 23, 13)
RATIO_ARITH(1, 2, 3074457345618258602, 5)
RATIO_ARITH(60, 41, 1024, 23)
RATIO_ARITH(1024, 11, 999, 37)
RATIO_ARITH(17, 29, 23, 47)
RATIO_ARITH(1000000000, 11, 1000000000, 7)
RATIO_ARITH(1, 2, 37, 29)
RATIO_ARITH(47, 29, 1, 29)
RATIO_ARITH(100, 1, 41, 1000000)
RATIO_ARITH(999, 19, 47, 1000000)
RATIO_ARITH(2, 100, 43, 2)
RATIO_ARITH(23, 1000, 7, 17)
RATIO_ARITH(29, 11, 47, 17)
RATIO_ARITH(7, 2, 11, 13)
RATIO_ARITH(37, 11, 3, 3)
RATIO_ARITH(999, 7, 7, 11)
RATIO_ARITH(1000, 5, 1, 100)
RATIO_ARITH(999, 29, 3, 2)
RATIO_ARITH(13, 100, 19, 60)
RATIO_ARITH(37, 37, 100, 1000000)
RATIO_ARITH(41, 1000000, 17, 7)
RATIO_ARITH(19, 1000000000, 3, 999)
RATIO_ARITH(2305843009213693952, 1000000000, 60, 11)
RATIO_ARITH(2, 13, 60, 2)
RATIO_ARITH(1000000000, 60, 19, 1024)
RATIO_ARITH(43, 23, 41, 3600)
RATIO_ARITH(41, 1000000000, 13, 37)
RATIO_ARITH(11, 31, 17, 1)
RATIO_ARITH(31, 37, 1000, 3600)
RATIO_ARITH(23, 100, 19, 7)
RATIO_ARITH(19, 13, 11, 19)
RATIO_ARITH(60, 47, 1000, 1024)
RATIO_ARITH(1, 1024, 1024, 100)
RATIO_ARITH(11, 3, 17, 1024)
RATIO_ARITH(3600, 60, 41, 7)
RATIO_ARITH(1000000, 100, 31, 37)
RATIO_ARITH(3074457345618258602, 1000000000, 1, 3)
RATIO_ARITH(19, 11, 17, 23)
RATIO_ARITH(1024, 60, 47, 1)
RATIO_ARITH(17, 13, 37, 37)
RATIO_ARITH(3, 3, -4611686018427387903, 1000000)
RATIO_ARITH(1000000000, 2, 31, 3)
RATIO_ARITH(7, 999, 2, 37)
RATIO_ARITH(17, 17, 1000000, 19)
RATIO_ARITH(13, 37, 100, 37)
RATIO_ARITH(1, 37, 5, 1000000)
RATIO_ARITH(37, 17, 43, 1)
RATIO_ARITH(37, 11, 1000, 31)
RATIO_ARITH(17, 1, 11, 5)
RATIO_ARITH(1000000, 1000, 7, 1000)
RATIO_ARITH(1024, 29, 23, 1)
RATIO_ARITH(60, 11, 3600, 3600)
RATIO_ARITH(17, 17, 7, 999)
RATIO_ARITH(47, 1, 1000, 13)
RATIO_ARITH(3, 37, 3600, 19)
RATIO_ARITH(1000000, 41, 23, 60)
RATIO_ARITH(3, 100, 41, 7)
RATIO_ARITH(2305843009213693952, 3600, 5, 3)
RATIO_ARITH(31, 37, 19, 41)
RATIO_ARITH(1000000000, 2, 60, 17)
RATIO_ARITH(41, 17, 1024, 1)
RATIO_ARITH(1, 1000000, 1000000, 41)
RATIO_ARITH(31, 17, 1024, 47)
RATIO_ARITH(1000000000, 47, 17, 41)
RATIO_ARITH(1000000, 60, 29, 1000)
RATIO_ARITH(3, 41, 37, 19)
RATIO_ARITH(100, 29, 3600, 1000)
RATIO_ARITH(3600, 1, 47, 3)
RATIO_ARITH(1000, 3600, 1024, 5)
RATIO_ARITH(37, 3600, 47, 2)
RATIO_ARITH(17, 43, 47, 41)
RATIO_ARITH(19, 5, 999, 7)
RATIO_ARITH(23, 43, 41, 1000000)
RATIO_ARITH(60, 13, 1000, 1024)
RATIO_ARITH(2305843009213693952, 1000, 37, 60)
RATIO_ARITH(5, 29, 1, 2)
RATIO_ARITH(31, 41, 2, 2)
RATIO_ARITH(1000000, 5, 100, 29)
static_assert(cxx14::ratio_less<cxx14::ratio<7,100>, cxx14::ratio<-41,2> >::value == std::ratio_less<std::ratio<7,100>, std::ratio<-41,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,1000000>, cxx14::ratio<-1,1000> >::value == std::ratio_less<std::ratio<-29,1000000>, std::ratio<-1,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,1000000000>, cxx14::ratio<5,1000> >::value == std::ratio_less<std::ratio<47,1000000000>, std::ratio<5,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,17>, cxx14::ratio<23,3> >::value == std::ratio_less<std::ratio<1000000,17>, std::ratio<23,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,1000000000>, cxx14::ratio<999,43> >::value == std::ratio_less<std::ratio<-7,1000000000>, std::ratio<999,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,5>, cxx14::ratio<1,100> >::value == std::ratio_less<std::ratio<-4611686018427387903,5>, std::ratio<1,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,19>, cxx14::ratio<4611686018427387904,19> >::value == std::ratio_less<std::ratio<17,19>, std::ratio<4611686018427387904,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,31>, cxx14::ratio<-17,3600> >::value == std::ratio_less<std::ratio<3600,31>, std::ratio<-17,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,100>, cxx14::ratio<3074457345618258602,19> >::value == std::ratio_less<std::ratio<-47,100>, std::ratio<3074457345618258602,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,1000000>, cxx14::ratio<3074457345618258602,17> >::value == std::ratio_less<std::ratio<4611686018427387904,1000000>, std::ratio<3074457345618258602,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,29>, cxx14::ratio<-100,2> >::value == std::ratio_less<std::ratio<1000000,29>, std::ratio<-100,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,23>, cxx14::ratio<-100,1000000> >::value == std::ratio_less<std::ratio<9223372036854775807,23>, std::ratio<-100,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,13>, cxx14::ratio<37,1> >::value == std::ratio_less<std::ratio<-29,13>, std::ratio<37,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,3600>, cxx14::ratio<100,7> >::value == std::ratio_less<std::ratio<31,3600>, std::ratio<100,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,43>, cxx14::ratio<7,1000000000> >::value == std::ratio_less<std::ratio<3600,43>, std::ratio<7,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,29>, cxx14::ratio<-23,1000000000> >::value == std::ratio_less<std::ratio<-41,29>, std::ratio<-23,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,7>, cxx14::ratio<-3074457345618258602,7> >::value == std::ratio_less<std::ratio<-1000000,7>, std::ratio<-3074457345618258602,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,19>, cxx14::ratio<-23,37> >::value == std::ratio_less<std::ratio<3074457345618258602,19>, std::ratio<-23,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,60>, cxx14::ratio<23,60> >::value == std::ratio_less<std::ratio<-29,60>, std::ratio<23,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,23>, cxx14::ratio<13,2> >::value == std::ratio_less<std::ratio<-2,23>, std::ratio<13,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,1024>, cxx14::ratio<-5,1000000> >::value == std::ratio_less<std::ratio<-60,1024>, std::ratio<-5,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,3>, cxx14::ratio<9223372036854775806,43> >::value == std::ratio_less<std::ratio<-37,3>, std::ratio<9223372036854775806,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,7>, cxx14::ratio<19,1> >::value == std::ratio_less<std::ratio<2,7>, std::ratio<19,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,100>, cxx14::ratio<100,60> >::value == std::ratio_less<std::ratio<47,100>, std::ratio<100,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,17>, cxx14::ratio<-2,47> >::value == std::ratio_less<std::ratio<29,17>, std::ratio<-2,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,47>, cxx14::ratio<3,47> >::value == std::ratio_less<std::ratio<1,47>, std::ratio<3,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,3>, cxx14::ratio<9223372036854775806,1024> >::value == std::ratio_less<std::ratio<-13,3>, std::ratio<9223372036854775806,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,60>, cxx14::ratio<3600,100> >::value == std::ratio_less<std::ratio<-5,60>, std::ratio<3600,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,1024>, cxx14::ratio<-999,7> >::value == std::ratio_less<std::ratio<43,1024>, std::ratio<-999,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,41>, cxx14::ratio<17,7> >::value == std::ratio_less<std::ratio<-31,41>, std::ratio<17,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,5>, cxx14::ratio<1024,19> >::value == std::ratio_less<std::ratio<-1024,5>, std::ratio<1024,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,1000000>, cxx14::ratio<-60,1000000000> >::value == std::ratio_less<std::ratio<4611686018427387903,1000000>, std::ratio<-60,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,2>, cxx14::ratio<-2,17> >::value == std::ratio_less<std::ratio<9223372036854775806,2>, std::ratio<-2,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,1024>, cxx14::ratio<5,29> >::value == std::ratio_less<std::ratio<-999,1024>, std::ratio<5,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,1000000000>, cxx14::ratio<-7,2> >::value == std::ratio_less<std::ratio<-3,1000000000>, std::ratio<-7,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,29>, cxx14::ratio<-7,1000> >::value == std::ratio_less<std::ratio<-41,29>, std::ratio<-7,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,1000000000>, cxx14::ratio<1024,37> >::value == std::ratio_less<std::ratio<-41,1000000000>, std::ratio<1024,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,3600>, cxx14::ratio<-37,1> >::value == std::ratio_less<std::ratio<1000,3600>, std::ratio<-37,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,11>, cxx14::ratio<-2,1024> >::value == std::ratio_less<std::ratio<1000000000,11>, std::ratio<-2,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,37>, cxx14::ratio<-3600,19> >::value == std::ratio_less<std::ratio<-4611686018427387903,37>, std::ratio<-3600,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,23>, cxx14::ratio<9223372036854775806,37> >::value == std::ratio_less<std::ratio<-60,23>, std::ratio<9223372036854775806,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-17,1024>, cxx14::ratio<-4611686018427387903,7> >::value == std::ratio_less<std::ratio<-17,1024>, std::ratio<-4611686018427387903,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,17>, cxx14::ratio<-1,5> >::value == std::ratio_less<std::ratio<3600,17>, std::ratio<-1,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,7>, cxx14::ratio<4611686018427387903,1> >::value == std::ratio_less<std::ratio<-43,7>, std::ratio<4611686018427387903,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,37>, cxx14::ratio<-19,999> >::value == std::ratio_less<std::ratio<100,37>, std::ratio<-19,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,3>, cxx14::ratio<999,13> >::value == std::ratio_less<std::ratio<-1024,3>, std::ratio<999,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,43>, cxx14::ratio<1024,1> >::value == std::ratio_less<std::ratio<-11,43>, std::ratio<1024,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,17>, cxx14::ratio<-37,29> >::value == std::ratio_less<std::ratio<7,17>, std::ratio<-37,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,7>, cxx14::ratio<31,17> >::value == std::ratio_less<std::ratio<-23,7>, std::ratio<31,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,7>, cxx14::ratio<100,999> >::value == std::ratio_less<std::ratio<-3074457345618258602,7>, std::ratio<100,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,1000000>, cxx14::ratio<1024,60> >::value == std::ratio_less<std::ratio<1024,1000000>, std::ratio<1024,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,19>, cxx14::ratio<-17,3600> >::value == std::ratio_less<std::ratio<23,19>, std::ratio<-17,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,41>, cxx14::ratio<-29,1000000> >::value == std::ratio_less<std::ratio<11,41>, std::ratio<-29,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,100>, cxx14::ratio<-60,23> >::value == std::ratio_less<std::ratio<-4611686018427387903,100>, std::ratio<-60,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,31>, cxx14::ratio<-23,1> >::value == std::ratio_less<std::ratio<9223372036854775807,31>, std::ratio<-23,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,47>, cxx14::ratio<-23,1000> >::value == std::ratio_less<std::ratio<43,47>, std::ratio<-23,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,47>, cxx14::ratio<-1024,11> >::value == std::ratio_less<std::ratio<1,47>, std::ratio<-1024,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,999>, cxx14::ratio<2305843009213693952,1000000000> >::value == std::ratio_less<std::ratio<4611686018427387904,999>, std::ratio<2305843009213693952,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,31>, cxx14::ratio<17,17> >::value == std::ratio_less<std::ratio<-3074457345618258602,31>, std::ratio<17,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,1000000>, cxx14::ratio<41,1024> >::value == std::ratio_less<std::ratio<2305843009213693952,1000000>, std::ratio<41,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,2>, cxx14::ratio<999,19> >::value == std::ratio_less<std::ratio<3600,2>, std::ratio<999,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,1000>, cxx14::ratio<999,47> >::value == std::ratio_less<std::ratio<9223372036854775806,1000>, std::ratio<999,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,3>, cxx14::ratio<-7,2> >::value == std::ratio_less<std::ratio<999,3>, std::ratio<-7,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,999>, cxx14::ratio<29,37> >::value == std::ratio_less<std::ratio<1000000000,999>, std::ratio<29,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,31>, cxx14::ratio<43,37> >::value == std::ratio_less<std::ratio<19,31>, std::ratio<43,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,60>, cxx14::ratio<4611686018427387904,23> >::value == std::ratio_less<std::ratio<29,60>, std::ratio<4611686018427387904,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,3600>, cxx14::ratio<-2,3> >::value == std::ratio_less<std::ratio<-11,3600>, std::ratio<-2,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,1>, cxx14::ratio<2,5> >::value == std::ratio_less<std::ratio<-31,1>, std::ratio<2,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,23>, cxx14::ratio<-4611686018427387903,7> >::value == std::ratio_less<std::ratio<3074457345618258602,23>, std::ratio<-4611686018427387903,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,41>, cxx14::ratio<43,31> >::value == std::ratio_less<std::ratio<23,41>, std::ratio<43,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,1000000000>, cxx14::ratio<-41,3600> >::value == std::ratio_less<std::ratio<2305843009213693952,1000000000>, std::ratio<-41,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,41>, cxx14::ratio<-37,1024> >::value == std::ratio_less<std::ratio<7,41>, std::ratio<-37,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,47>, cxx14::ratio<-17,7> >::value == std::ratio_less<std::ratio<19,47>, std::ratio<-17,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,23>, cxx14::ratio<19,11> >::value == std::ratio_less<std::ratio<2,23>, std::ratio<19,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,1000000>, cxx14::ratio<3,3> >::value == std::ratio_less<std::ratio<23,1000000>, std::ratio<3,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,1000>, cxx14::ratio<999,1> >::value == std::ratio_less<std::ratio<-47,1000>, std::ratio<999,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,1000000000>, cxx14::ratio<1000,29> >::value == std::ratio_less<std::ratio<13,1000000000>, std::ratio<1000,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,1>, cxx14::ratio<999,1000000000> >::value == std::ratio_less<std::ratio<1024,1>, std::ratio<999,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,1000000>, cxx14::ratio<-17,23> >::value == std::ratio_less<std::ratio<11,1000000>, std::ratio<-17,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,999>, cxx14::ratio<3600,17> >::value == std::ratio_less<std::ratio<1000000000,999>, std::ratio<3600,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,37>, cxx14::ratio<1000000000,17> >::value == std::ratio_less<std::ratio<-1000,37>, std::ratio<1000000000,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,1000000>, cxx14::ratio<3074457345618258602,999> >::value == std::ratio_less<std::ratio<37,1000000>, std::ratio<3074457345618258602,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,47>, cxx14::ratio<1000,1000000000> >::value == std::ratio_less<std::ratio<4611686018427387904,47>, std::ratio<1000,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,47>, cxx14::ratio<43,5> >::value == std::ratio_less<std::ratio<23,47>, std::ratio<43,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,19>, cxx14::ratio<3074457345618258602,1000000000> >::value == std::ratio_less<std::ratio<9223372036854775806,19>, std::ratio<3074457345618258602,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,31>, cxx14::ratio<-60,31> >::value == std::ratio_less<std::ratio<-1000,31>, std::ratio<-60,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,7>, cxx14::ratio<-43,100> >::value == std::ratio_less<std::ratio<-41,7>, std::ratio<-43,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,11>, cxx14::ratio<1,29> >::value == std::ratio_less<std::ratio<9223372036854775807,11>, std::ratio<1,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,23>, cxx14::ratio<1000000,1> >::value == std::ratio_less<std::ratio<-2,23>, std::ratio<1000000,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,2>, cxx14::ratio<1000,43> >::value == std::ratio_less<std::ratio<23,2>, std::ratio<1000,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,1>, cxx14::ratio<-41,31> >::value == std::ratio_less<std::ratio<999,1>, std::ratio<-41,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,1>, cxx14::ratio<-31,3600> >::value == std::ratio_less<std::ratio<-999,1>, std::ratio<-31,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,47>, cxx14::ratio<-1000,3> >::value == std::ratio_less<std::ratio<3600,47>, std::ratio<-1000,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,999>, cxx14::ratio<-60,1000000> >::value == std::ratio_less<std::ratio<23,999>, std::ratio<-60,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,100>, cxx14::ratio<29,41> >::value == std::ratio_less<std::ratio<-4611686018427387903,100>, std::ratio<29,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,29>, cxx14::ratio<-4611686018427387903,999> >::value == std::ratio_less<std::ratio<-3074457345618258602,29>, std::ratio<-4611686018427387903,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,3600>, cxx14::ratio<-47,1000000000> >::value == std::ratio_less<std::ratio<-3074457345618258602,3600>, std::ratio<-47,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,29>, cxx14::ratio<-11,13> >::value == std::ratio_less<std::ratio<-4611686018427387903,29>, std::ratio<-11,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,3600>, cxx14::ratio<-31,37> >::value == std::ratio_less<std::ratio<9223372036854775807,3600>, std::ratio<-31,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,1000000>, cxx14::ratio<-47,5> >::value == std::ratio_less<std::ratio<1,1000000>, std::ratio<-47,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,31>, cxx14::ratio<-1000000,41> >::value == std::ratio_less<std::ratio<9223372036854775807,31>, std::ratio<-1000000,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,999>, cxx14::ratio<3,100> >::value == std::ratio_less<std::ratio<-13,999>, std::ratio<3,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,60>, cxx14::ratio<7,999> >::value == std::ratio_less<std::ratio<999,60>, std::ratio<7,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,31>, cxx14::ratio<-43,37> >::value == std::ratio_less<std::ratio<41,31>, std::ratio<-43,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,2>, cxx14::ratio<-60,43> >::value == std::ratio_less<std::ratio<-43,2>, std::ratio<-60,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,1000>, cxx14::ratio<17,13> >::value == std::ratio_less<std::ratio<4611686018427387903,1000>, std::ratio<17,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,100>, cxx14::ratio<23,1000000000> >::value == std::ratio_less<std::ratio<-1000000,100>, std::ratio<23,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,13>, cxx14::ratio<-13,47> >::value == std::ratio_less<std::ratio<-1000000000,13>, std::ratio<-13,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,60>, cxx14::ratio<1000000000,47> >::value == std::ratio_less<std::ratio<2305843009213693952,60>, std::ratio<1000000000,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,43>, cxx14::ratio<3074457345618258602,47> >::value == std::ratio_less<std::ratio<-1000,43>, std::ratio<3074457345618258602,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-19,17>, cxx14::ratio<-43,11> >::value == std::ratio_less<std::ratio<-19,17>, std::ratio<-43,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,2>, cxx14::ratio<9223372036854775807,1000> >::value == std::ratio_less<std::ratio<47,2>, std::ratio<9223372036854775807,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,999>, cxx14::ratio<-23,1000000000> >::value == std::ratio_less<std::ratio<-13,999>, std::ratio<-23,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,23>, cxx14::ratio<-13,3600> >::value == std::ratio_less<std::ratio<1024,23>, std::ratio<-13,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,31>, cxx14::ratio<-3600,47> >::value == std::ratio_less<std::ratio<37,31>, std::ratio<-3600,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,1024>, cxx14::ratio<-47,5> >::value == std::ratio_less<std::ratio<-11,1024>, std::ratio<-47,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,17>, cxx14::ratio<1,23> >::value == std::ratio_less<std::ratio<100,17>, std::ratio<1,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,60>, cxx14::ratio<7,1024> >::value == std::ratio_less<std::ratio<2,60>, std::ratio<7,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,3600>, cxx14::ratio<9223372036854775807,47> >::value == std::ratio_less<std::ratio<43,3600>, std::ratio<9223372036854775807,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,37>, cxx14::ratio<4611686018427387904,1000000000> >::value == std::ratio_less<std::ratio<9223372036854775807,37>, std::ratio<4611686018427387904,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,17>, cxx14::ratio<1000000000,41> >::value == std::ratio_less<std::ratio<-3600,17>, std::ratio<1000000000,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,31>, cxx14::ratio<3600,7> >::value == std::ratio_less<std::ratio<999,31>, std::ratio<3600,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,13>, cxx14::ratio<-1000000,3600> >::value == std::ratio_less<std::ratio<4611686018427387903,13>, std::ratio<-1000000,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,11>, cxx14::ratio<11,100> >::value == std::ratio_less<std::ratio<5,11>, std::ratio<11,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,1024>, cxx14::ratio<-5,23> >::value == std::ratio_less<std::ratio<-1,1024>, std::ratio<-5,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,7>, cxx14::ratio<-1000000000,37> >::value == std::ratio_less<std::ratio<-60,7>, std::ratio<-1000000000,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,17>, cxx14::ratio<-60,19> >::value == std::ratio_less<std::ratio<-3074457345618258602,17>, std::ratio<-60,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,60>, cxx14::ratio<-23,60> >::value == std::ratio_less<std::ratio<17,60>, std::ratio<-23,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,1000000000>, cxx14::ratio<-19,3600> >::value == std::ratio_less<std::ratio<4611686018427387904,1000000000>, std::ratio<-19,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,1>, cxx14::ratio<-60,31> >::value == std::ratio_less<std::ratio<31,1>, std::ratio<-60,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,999>, cxx14::ratio<100,11> >::value == std::ratio_less<std::ratio<-41,999>, std::ratio<100,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,100>, cxx14::ratio<5,29> >::value == std::ratio_less<std::ratio<5,100>, std::ratio<5,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,19>, cxx14::ratio<-13,1000000000> >::value == std::ratio_less<std::ratio<-43,19>, std::ratio<-13,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,1000000000>, cxx14::ratio<37,1000000000> >::value == std::ratio_less<std::ratio<1000000000,1000000000>, std::ratio<37,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,37>, cxx14::ratio<37,2> >::value == std::ratio_less<std::ratio<-23,37>, std::ratio<37,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,3>, cxx14::ratio<-5,1000000> >::value == std::ratio_less<std::ratio<-11,3>, std::ratio<-5,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,41>, cxx14::ratio<-31,100> >::value == std::ratio_less<std::ratio<-11,41>, std::ratio<-31,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,41>, cxx14::ratio<1,60> >::value == std::ratio_less<std::ratio<-31,41>, std::ratio<1,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,1000>, cxx14::ratio<-7,41> >::value == std::ratio_less<std::ratio<4611686018427387903,1000>, std::ratio<-7,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,17>, cxx14::ratio<4611686018427387903,1000> >::value == std::ratio_less<std::ratio<1000000,17>, std::ratio<4611686018427387903,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,1>, cxx14::ratio<-1024,1000> >::value == std::ratio_less<std::ratio<31,1>, std::ratio<-1024,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,41>, cxx14::ratio<-7,7> >::value == std::ratio_less<std::ratio<29,41>, std::ratio<-7,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,13>, cxx14::ratio<1000,13> >::value == std::ratio_less<std::ratio<-4611686018427387903,13>, std::ratio<1000,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,5>, cxx14::ratio<3,5> >::value == std::ratio_less<std::ratio<60,5>, std::ratio<3,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,19>, cxx14::ratio<1024,60> >::value == std::ratio_less<std::ratio<1000,19>, std::ratio<1024,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,3600>, cxx14::ratio<31,43> >::value == std::ratio_less<std::ratio<-1000000000,3600>, std::ratio<31,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,3>, cxx14::ratio<1000000000,3> >::value == std::ratio_less<std::ratio<999,3>, std::ratio<1000000000,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-19,29>, cxx14::ratio<1000000,3600> >::value == std::ratio_less<std::ratio<-19,29>, std::ratio<1000000,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,7>, cxx14::ratio<999,2> >::value == std::ratio_less<std::ratio<-3,7>, std::ratio<999,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,999>, cxx14::ratio<-3074457345618258602,1000000000> >::value == std::ratio_less<std::ratio<3074457345618258602,999>, std::ratio<-3074457345618258602,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,7>, cxx14::ratio<-1000000,2> >::value == std::ratio_less<std::ratio<13,7>, std::ratio<-1000000,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,3600>, cxx14::ratio<3600,3> >::value == std::ratio_less<std::ratio<1024,3600>, std::ratio<3600,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,7>, cxx14::ratio<-37,5> >::value == std::ratio_less<std::ratio<100,7>, std::ratio<-37,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,37>, cxx14::ratio<4611686018427387903,1000000> >::value == std::ratio_less<std::ratio<29,37>, std::ratio<4611686018427387903,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,3>, cxx14::ratio<-1000000000,31> >::value == std::ratio_less<std::ratio<5,3>, std::ratio<-1000000000,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,1024>, cxx14::ratio<2305843009213693952,999> >::value == std::ratio_less<std::ratio<3,1024>, std::ratio<2305843009213693952,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,60>, cxx14::ratio<-1,1024> >::value == std::ratio_less<std::ratio<1024,60>, std::ratio<-1,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,37>, cxx14::ratio<-3600,23> >::value == std::ratio_less<std::ratio<-3074457345618258602,37>, std::ratio<-3600,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,999>, cxx14::ratio<-31,100> >::value == std::ratio_less<std::ratio<9223372036854775806,999>, std::ratio<-31,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,31>, cxx14::ratio<3600,41> >::value == std::ratio_less<std::ratio<1000000,31>, std::ratio<3600,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,37>, cxx14::ratio<41,3> >::value == std::ratio_less<std::ratio<-1000000000,37>, std::ratio<41,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,1000000000>, cxx14::ratio<37,1024> >::value == std::ratio_less<std::ratio<1000000,1000000000>, std::ratio<37,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,17>, cxx14::ratio<999,5> >::value == std::ratio_less<std::ratio<-4611686018427387903,17>, std::ratio<999,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,1000>, cxx14::ratio<-100,17> >::value == std::ratio_less<std::ratio<-11,1000>, std::ratio<-100,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,1000>, cxx14::ratio<-3074457345618258602,1024> >::value == std::ratio_less<std::ratio<17,1000>, std::ratio<-3074457345618258602,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,17>, cxx14::ratio<-23,1024> >::value == std::ratio_less<std::ratio<37,17>, std::ratio<-23,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,17>, cxx14::ratio<-4611686018427387903,17> >::value == std::ratio_less<std::ratio<-31,17>, std::ratio<-4611686018427387903,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,23>, cxx14::ratio<3600,19> >::value == std::ratio_less<std::ratio<-5,23>, std::ratio<3600,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,43>, cxx14::ratio<-43,13> >::value == std::ratio_less<std::ratio<9223372036854775806,43>, std::ratio<-43,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,43>, cxx14::ratio<-19,47> >::value == std::ratio_less<std::ratio<-43,43>, std::ratio<-19,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,37>, cxx14::ratio<-2,13> >::value == std::ratio_less<std::ratio<11,37>, std::ratio<-2,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,1000000>, cxx14::ratio<1000,60> >::value == std::ratio_less<std::ratio<-60,1000000>, std::ratio<1000,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,999>, cxx14::ratio<5,13> >::value == std::ratio_less<std::ratio<-3074457345618258602,999>, std::ratio<5,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,1024>, cxx14::ratio<-1,37> >::value == std::ratio_less<std::ratio<-37,1024>, std::ratio<-1,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,1000000000>, cxx14::ratio<-3074457345618258602,1000000000> >::value == std::ratio_less<std::ratio<-1000,1000000000>, std::ratio<-3074457345618258602,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,47>, cxx14::ratio<60,23> >::value == std::ratio_less<std::ratio<60,47>, std::ratio<60,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,1000000000>, cxx14::ratio<5,1000000000> >::value == std::ratio_less<std::ratio<-13,1000000000>, std::ratio<5,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,47>, cxx14::ratio<-1000000000,31> >::value == std::ratio_less<std::ratio<47,47>, std::ratio<-1000000000,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,100>, cxx14::ratio<-100,3> >::value == std::ratio_less<std::ratio<7,100>, std::ratio<-100,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,1000>, cxx14::ratio<13,3600> >::value == std::ratio_less<std::ratio<17,1000>, std::ratio<13,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,43>, cxx14::ratio<4611686018427387903,5> >::value == std::ratio_less<std::ratio<-4611686018427387903,43>, std::ratio<4611686018427387903,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,1000>, cxx14::ratio<1024,13> >::value == std::ratio_less<std::ratio<-1000000000,1000>, std::ratio<1024,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,999>, cxx14::ratio<11,43> >::value == std::ratio_less<std::ratio<-3,999>, std::ratio<11,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,1000000>, cxx14::ratio<13,3600> >::value == std::ratio_less<std::ratio<-1000000000,1000000>, std::ratio<13,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,43>, cxx14::ratio<-1,2> >::value == std::ratio_less<std::ratio<60,43>, std::ratio<-1,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,3600>, cxx14::ratio<-11,1> >::value == std::ratio_less<std::ratio<-3,3600>, std::ratio<-11,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,13>, cxx14::ratio<4611686018427387904,11> >::value == std::ratio_less<std::ratio<43,13>, std::ratio<4611686018427387904,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,5>, cxx14::ratio<-5,1000> >::value == std::ratio_less<std::ratio<11,5>, std::ratio<-5,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,5>, cxx14::ratio<-47,13> >::value == std::ratio_less<std::ratio<-47,5>, std::ratio<-47,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-17,1000000>, cxx14::ratio<-11,2> >::value == std::ratio_less<std::ratio<-17,1000000>, std::ratio<-11,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,29>, cxx14::ratio<29,3600> >::value == std::ratio_less<std::ratio<7,29>, std::ratio<29,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-19,37>, cxx14::ratio<43,1> >::value == std::ratio_less<std::ratio<-19,37>, std::ratio<43,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,7>, cxx14::ratio<-1000000,11> >::value == std::ratio_less<std::ratio<13,7>, std::ratio<-1000000,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,29>, cxx14::ratio<2305843009213693952,29> >::value == std::ratio_less<std::ratio<-3,29>, std::ratio<2305843009213693952,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,60>, cxx14::ratio<1,60> >::value == std::ratio_less<std::ratio<2305843009213693952,60>, std::ratio<1,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,19>, cxx14::ratio<1000000000,3> >::value == std::ratio_less<std::ratio<-60,19>, std::ratio<1000000000,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,2>, cxx14::ratio<1,7> >::value == std::ratio_less<std::ratio<-1024,2>, std::ratio<1,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,37>, cxx14::ratio<29,43> >::value == std::ratio_less<std::ratio<-1000000,37>, std::ratio<29,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,11>, cxx14::ratio<17,1000000000> >::value == std::ratio_less<std::ratio<-1000,11>, std::ratio<17,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,29>, cxx14::ratio<-17,3> >::value == std::ratio_less<std::ratio<-1,29>, std::ratio<-17,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,7>, cxx14::ratio<-23,3600> >::value == std::ratio_less<std::ratio<11,7>, std::ratio<-23,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,7>, cxx14::ratio<-13,1000000000> >::value == std::ratio_less<std::ratio<-4611686018427387903,7>, std::ratio<-13,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,5>, cxx14::ratio<3600,41> >::value == std::ratio_less<std::ratio<-5,5>, std::ratio<3600,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,60>, cxx14::ratio<-3074457345618258602,7> >::value == std::ratio_less<std::ratio<3,60>, std::ratio<-3074457345618258602,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,2>, cxx14::ratio<60,5> >::value == std::ratio_less<std::ratio<9223372036854775807,2>, std::ratio<60,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,19>, cxx14::ratio<41,60> >::value == std::ratio_less<std::ratio<3,19>, std::ratio<41,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,11>, cxx14::ratio<1000,13> >::value == std::ratio_less<std::ratio<19,11>, std::ratio<1000,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,3600>, cxx14::ratio<43,1000000> >::value == std::ratio_less<std::ratio<1000000,3600>, std::ratio<43,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,41>, cxx14::ratio<-2,5> >::value == std::ratio_less<std::ratio<11,41>, std::ratio<-2,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,31>, cxx14::ratio<999,23> >::value == std::ratio_less<std::ratio<-47,31>, std::ratio<999,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,7>, cxx14::ratio<4611686018427387903,60> >::value == std::ratio_less<std::ratio<-60,7>, std::ratio<4611686018427387903,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,1000>, cxx14::ratio<5,1024> >::value == std::ratio_less<std::ratio<100,1000>, std::ratio<5,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,3>, cxx14::ratio<-31,7> >::value == std::ratio_less<std::ratio<999,3>, std::ratio<-31,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,2>, cxx14::ratio<999,31> >::value == std::ratio_less<std::ratio<-13,2>, std::ratio<999,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,41>, cxx14::ratio<17,29> >::value == std::ratio_less<std::ratio<-3600,41>, std::ratio<17,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,23>, cxx14::ratio<13,37> >::value == std::ratio_less<std::ratio<-5,23>, std::ratio<13,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,1000000>, cxx14::ratio<17,1000000000> >::value == std::ratio_less<std::ratio<-5,1000000>, std::ratio<17,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,1024>, cxx14::ratio<2,1000000> >::value == std::ratio_less<std::ratio<4611686018427387904,1024>, std::ratio<2,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,11>, cxx14::ratio<37,5> >::value == std::ratio_less<std::ratio<9223372036854775806,11>, std::ratio<37,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,3>, cxx14::ratio<1000,100> >::value == std::ratio_less<std::ratio<9223372036854775806,3>, std::ratio<1000,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,5>, cxx14::ratio<1024,37> >::value == std::ratio_less<std::ratio<-3600,5>, std::ratio<1024,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,13>, cxx14::ratio<-100,1000000000> >::value == std::ratio_less<std::ratio<4611686018427387903,13>, std::ratio<-100,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,41>, cxx14::ratio<2,11> >::value == std::ratio_less<std::ratio<-1000000000,41>, std::ratio<2,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,1000>, cxx14::ratio<-5,31> >::value == std::ratio_less<std::ratio<3074457345618258602,1000>, std::ratio<-5,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,29>, cxx14::ratio<3,1> >::value == std::ratio_less<std::ratio<-13,29>, std::ratio<3,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,23>, cxx14::ratio<-31,2> >::value == std::ratio_less<std::ratio<-29,23>, std::ratio<-31,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,1024>, cxx14::ratio<-1000,7> >::value == std::ratio_less<std::ratio<-23,1024>, std::ratio<-1000,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-19,19>, cxx14::ratio<19,60> >::value == std::ratio_less<std::ratio<-19,19>, std::ratio<19,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,3600>, cxx14::ratio<-1000,5> >::value == std::ratio_less<std::ratio<-37,3600>, std::ratio<-1000,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,11>, cxx14::ratio<-1000000000,1024> >::value == std::ratio_less<std::ratio<1024,11>, std::ratio<-1000000000,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,23>, cxx14::ratio<-17,19> >::value == std::ratio_less<std::ratio<11,23>, std::ratio<-17,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,47>, cxx14::ratio<-13,60> >::value == std::ratio_less<std::ratio<4611686018427387903,47>, std::ratio<-13,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,2>, cxx14::ratio<1000,1000000000> >::value == std::ratio_less<std::ratio<2305843009213693952,2>, std::ratio<1000,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,999>, cxx14::ratio<1000,13> >::value == std::ratio_less<std::ratio<-4611686018427387903,999>, std::ratio<1000,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,100>, cxx14::ratio<-3,2> >::value == std::ratio_less<std::ratio<-47,100>, std::ratio<-3,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,2>, cxx14::ratio<-23,41> >::value == std::ratio_less<std::ratio<43,2>, std::ratio<-23,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,7>, cxx14::ratio<-23,31> >::value == std::ratio_less<std::ratio<17,7>, std::ratio<-23,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,37>, cxx14::ratio<1,37> >::value == std::ratio_less<std::ratio<29,37>, std::ratio<1,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,1000000000>, cxx14::ratio<7,43> >::value == std::ratio_less<std::ratio<-3600,1000000000>, std::ratio<7,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,100>, cxx14::ratio<17,3600> >::value == std::ratio_less<std::ratio<-1,100>, std::ratio<17,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,3>, cxx14::ratio<-7,2> >::value == std::ratio_less<std::ratio<-13,3>, std::ratio<-7,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,5>, cxx14::ratio<-41,3600> >::value == std::ratio_less<std::ratio<-47,5>, std::ratio<-41,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,13>, cxx14::ratio<-60,43> >::value == std::ratio_less<std::ratio<1000000000,13>, std::ratio<-60,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,5>, cxx14::ratio<29,7> >::value == std::ratio_less<std::ratio<-31,5>, std::ratio<29,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,3600>, cxx14::ratio<-43,23> >::value == std::ratio_less<std::ratio<-29,3600>, std::ratio<-43,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,3600>, cxx14::ratio<-1024,100> >::value == std::ratio_less<std::ratio<-4611686018427387903,3600>, std::ratio<-1024,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,1000000>, cxx14::ratio<-23,3> >::value == std::ratio_less<std::ratio<3074457345618258602,1000000>, std::ratio<-23,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,31>, cxx14::ratio<4611686018427387903,1000000> >::value == std::ratio_less<std::ratio<-1,31>, std::ratio<4611686018427387903,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,31>, cxx14::ratio<7,11> >::value == std::ratio_less<std::ratio<19,31>, std::ratio<7,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,43>, cxx14::ratio<23,100> >::value == std::ratio_less<std::ratio<-29,43>, std::ratio<23,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,100>, cxx14::ratio<13,29> >::value == std::ratio_less<std::ratio<-4611686018427387903,100>, std::ratio<13,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,2>, cxx14::ratio<41,41> >::value == std::ratio_less<std::ratio<-43,2>, std::ratio<41,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,5>, cxx14::ratio<23,1024> >::value == std::ratio_less<std::ratio<-43,5>, std::ratio<23,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,1024>, cxx14::ratio<37,13> >::value == std::ratio_less<std::ratio<-2,1024>, std::ratio<37,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,1024>, cxx14::ratio<-2,100> >::value == std::ratio_less<std::ratio<-60,1024>, std::ratio<-2,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,1000>, cxx14::ratio<-60,11> >::value == std::ratio_less<std::ratio<9223372036854775806,1000>, std::ratio<-60,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-17,47>, cxx14::ratio<9223372036854775806,1000> >::value == std::ratio_less<std::ratio<-17,47>, std::ratio<9223372036854775806,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,17>, cxx14::ratio<-1000,29> >::value == std::ratio_less<std::ratio<-31,17>, std::ratio<-1000,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,2>, cxx14::ratio<-11,47> >::value == std::ratio_less<std::ratio<9223372036854775807,2>, std::ratio<-11,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,60>, cxx14::ratio<3074457345618258602,1> >::value == std::ratio_less<std::ratio<-2,60>, std::ratio<3074457345618258602,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,1000>, cxx14::ratio<-3600,43> >::value == std::ratio_less<std::ratio<13,1000>, std::ratio<-3600,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,23>, cxx14::ratio<9223372036854775806,43> >::value == std::ratio_less<std::ratio<-41,23>, std::ratio<9223372036854775806,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,2>, cxx14::ratio<3074457345618258602,3> >::value == std::ratio_less<std::ratio<-3074457345618258602,2>, std::ratio<3074457345618258602,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,37>, cxx14::ratio<-60,29> >::value == std::ratio_less<std::ratio<-3600,37>, std::ratio<-60,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,29>, cxx14::ratio<23,3> >::value == std::ratio_less<std::ratio<37,29>, std::ratio<23,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,29>, cxx14::ratio<1000000,60> >::value == std::ratio_less<std::ratio<60,29>, std::ratio<1000000,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,60>, cxx14::ratio<-1,13> >::value == std::ratio_less<std::ratio<-60,60>, std::ratio<-1,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,29>, cxx14::ratio<-43,999> >::value == std::ratio_less<std::ratio<-1000000,29>, std::ratio<-43,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,2>, cxx14::ratio<-11,7> >::value == std::ratio_less<std::ratio<-999,2>, std::ratio<-11,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,3600>, cxx14::ratio<-3074457345618258602,7> >::value == std::ratio_less<std::ratio<-37,3600>, std::ratio<-3074457345618258602,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,2>, cxx14::ratio<-17,2> >::value == std::ratio_less<std::ratio<9223372036854775806,2>, std::ratio<-17,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,19>, cxx14::ratio<4611686018427387903,11> >::value == std::ratio_less<std::ratio<-60,19>, std::ratio<4611686018427387903,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,60>, cxx14::ratio<-13,23> >::value == std::ratio_less<std::ratio<-5,60>, std::ratio<-13,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,1>, cxx14::ratio<3600,3> >::value == std::ratio_less<std::ratio<17,1>, std::ratio<3600,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,41>, cxx14::ratio<-47,29> >::value == std::ratio_less<std::ratio<1000000000,41>, std::ratio<-47,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,29>, cxx14::ratio<-37,5> >::value == std::ratio_less<std::ratio<-999,29>, std::ratio<-37,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,43>, cxx14::ratio<-999,19> >::value == std::ratio_less<std::ratio<31,43>, std::ratio<-999,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,7>, cxx14::ratio<1000000,1000> >::value == std::ratio_less<std::ratio<31,7>, std::ratio<1000000,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,1>, cxx14::ratio<1000000000,1000000> >::value == std::ratio_less<std::ratio<-41,1>, std::ratio<1000000000,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,43>, cxx14::ratio<17,60> >::value == std::ratio_less<std::ratio<-11,43>, std::ratio<17,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,5>, cxx14::ratio<-1000000000,1000> >::value == std::ratio_less<std::ratio<-3600,5>, std::ratio<-1000000000,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,29>, cxx14::ratio<4611686018427387903,999> >::value == std::ratio_less<std::ratio<3074457345618258602,29>, std::ratio<4611686018427387903,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,43>, cxx14::ratio<4611686018427387903,7> >::value == std::ratio_less<std::ratio<-41,43>, std::ratio<4611686018427387903,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,1000000>, cxx14::ratio<-31,999> >::value == std::ratio_less<std::ratio<-60,1000000>, std::ratio<-31,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,1000000000>, cxx14::ratio<-13,2> >::value == std::ratio_less<std::ratio<29,1000000000>, std::ratio<-13,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,1000000000>, cxx14::ratio<-37,7> >::value == std::ratio_less<std::ratio<47,1000000000>, std::ratio<-37,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,19>, cxx14::ratio<-47,29> >::value == std::ratio_less<std::ratio<-1000,19>, std::ratio<-47,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,999>, cxx14::ratio<11,1000000000> >::value == std::ratio_less<std::ratio<-31,999>, std::ratio<11,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,3600>, cxx14::ratio<1000000000,19> >::value == std::ratio_less<std::ratio<-23,3600>, std::ratio<1000000000,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,29>, cxx14::ratio<-11,19> >::value == std::ratio_less<std::ratio<2305843009213693952,29>, std::ratio<-11,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,41>, cxx14::ratio<19,11> >::value == std::ratio_less<std::ratio<-1000,41>, std::ratio<19,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,41>, cxx14::ratio<-2,7> >::value == std::ratio_less<std::ratio<41,41>, std::ratio<-2,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,11>, cxx14::ratio<999,1> >::value == std::ratio_less<std::ratio<29,11>, std::ratio<999,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,999>, cxx14::ratio<-3600,1000> >::value == std::ratio_less<std::ratio<5,999>, std::ratio<-3600,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,37>, cxx14::ratio<-23,3600> >::value == std::ratio_less<std::ratio<-3074457345618258602,37>, std::ratio<-23,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,3600>, cxx14::ratio<-31,3> >::value == std::ratio_less<std::ratio<-3,3600>, std::ratio<-31,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,29>, cxx14::ratio<2,11> >::value == std::ratio_less<std::ratio<-4611686018427387903,29>, std::ratio<2,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,31>, cxx14::ratio<19,5> >::value == std::ratio_less<std::ratio<-5,31>, std::ratio<19,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,7>, cxx14::ratio<9223372036854775807,31> >::value == std::ratio_less<std::ratio<-13,7>, std::ratio<9223372036854775807,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,47>, cxx14::ratio<-1000000000,3> >::value == std::ratio_less<std::ratio<-31,47>, std::ratio<-1000000000,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,13>, cxx14::ratio<9223372036854775806,31> >::value == std::ratio_less<std::ratio<-7,13>, std::ratio<9223372036854775806,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,37>, cxx14::ratio<100,29> >::value == std::ratio_less<std::ratio<-3074457345618258602,37>, std::ratio<100,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,100>, cxx14::ratio<-1000000,23> >::value == std::ratio_less<std::ratio<-2,100>, std::ratio<-1000000,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,19>, cxx14::ratio<-13,3600> >::value == std::ratio_less<std::ratio<13,19>, std::ratio<-13,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,999>, cxx14::ratio<1,41> >::value == std::ratio_less<std::ratio<13,999>, std::ratio<1,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,37>, cxx14::ratio<-17,37> >::value == std::ratio_less<std::ratio<-31,37>, std::ratio<-17,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,43>, cxx14::ratio<4611686018427387904,5> >::value == std::ratio_less<std::ratio<-41,43>, std::ratio<4611686018427387904,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,999>, cxx14::ratio<11,1> >::value == std::ratio_less<std::ratio<-41,999>, std::ratio<11,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,23>, cxx14::ratio<37,7> >::value == std::ratio_less<std::ratio<3600,23>, std::ratio<37,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,3>, cxx14::ratio<9223372036854775806,3> >::value == std::ratio_less<std::ratio<-1024,3>, std::ratio<9223372036854775806,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,1>, cxx14::ratio<43,41> >::value == std::ratio_less<std::ratio<43,1>, std::ratio<43,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,1000>, cxx14::ratio<5,7> >::value == std::ratio_less<std::ratio<41,1000>, std::ratio<5,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,999>, cxx14::ratio<999,13> >::value == std::ratio_less<std::ratio<1,999>, std::ratio<999,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,19>, cxx14::ratio<2305843009213693952,37> >::value == std::ratio_less<std::ratio<-60,19>, std::ratio<2305843009213693952,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,41>, cxx14::ratio<-11,1000000> >::value == std::ratio_less<std::ratio<31,41>, std::ratio<-11,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,23>, cxx14::ratio<-23,31> >::value == std::ratio_less<std::ratio<31,23>, std::ratio<-23,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,60>, cxx14::ratio<-41,17> >::value == std::ratio_less<std::ratio<4611686018427387904,60>, std::ratio<-41,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,41>, cxx14::ratio<60,1000000000> >::value == std::ratio_less<std::ratio<-60,41>, std::ratio<60,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,60>, cxx14::ratio<31,2> >::value == std::ratio_less<std::ratio<-41,60>, std::ratio<31,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,31>, cxx14::ratio<-7,2> >::value == std::ratio_less<std::ratio<31,31>, std::ratio<-7,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,37>, cxx14::ratio<-4611686018427387903,100> >::value == std::ratio_less<std::ratio<43,37>, std::ratio<-4611686018427387903,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,31>, cxx14::ratio<17,11> >::value == std::ratio_less<std::ratio<3,31>, std::ratio<17,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,7>, cxx14::ratio<7,19> >::value == std::ratio_less<std::ratio<-41,7>, std::ratio<7,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,5>, cxx14::ratio<-1000,100> >::value == std::ratio_less<std::ratio<43,5>, std::ratio<-1000,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,13>, cxx14::ratio<4611686018427387903,1024> >::value == std::ratio_less<std::ratio<-3,13>, std::ratio<4611686018427387903,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,1000000000>, cxx14::ratio<1024,2> >::value == std::ratio_less<std::ratio<37,1000000000>, std::ratio<1024,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,13>, cxx14::ratio<7,1000> >::value == std::ratio_less<std::ratio<1024,13>, std::ratio<7,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,31>, cxx14::ratio<9223372036854775807,43> >::value == std::ratio_less<std::ratio<-29,31>, std::ratio<9223372036854775807,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,999>, cxx14::ratio<-37,1000000000> >::value == std::ratio_less<std::ratio<1024,999>, std::ratio<-37,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,17>, cxx14::ratio<1000,11> >::value == std::ratio_less<std::ratio<-7,17>, std::ratio<1000,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,29>, cxx14::ratio<-29,1000000> >::value == std::ratio_less<std::ratio<9223372036854775806,29>, std::ratio<-29,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,1024>, cxx14::ratio<2305843009213693952,60> >::value == std::ratio_less<std::ratio<-43,1024>, std::ratio<2305843009213693952,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,43>, cxx14::ratio<17,1024> >::value == std::ratio_less<std::ratio<-999,43>, std::ratio<17,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,29>, cxx14::ratio<-4611686018427387903,1000000> >::value == std::ratio_less<std::ratio<-47,29>, std::ratio<-4611686018427387903,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,23>, cxx14::ratio<-3074457345618258602,11> >::value == std::ratio_less<std::ratio<7,23>, std::ratio<-3074457345618258602,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,19>, cxx14::ratio<-2,1000000000> >::value == std::ratio_less<std::ratio<4611686018427387903,19>, std::ratio<-2,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,1000000>, cxx14::ratio<-4611686018427387903,41> >::value == std::ratio_less<std::ratio<9223372036854775806,1000000>, std::ratio<-4611686018427387903,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,3600>, cxx14::ratio<7,29> >::value == std::ratio_less<std::ratio<4611686018427387903,3600>, std::ratio<7,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,11>, cxx14::ratio<60,3600> >::value == std::ratio_less<std::ratio<-1000,11>, std::ratio<60,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,43>, cxx14::ratio<-3074457345618258602,43> >::value == std::ratio_less<std::ratio<-41,43>, std::ratio<-3074457345618258602,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,1>, cxx14::ratio<43,1> >::value == std::ratio_less<std::ratio<4611686018427387904,1>, std::ratio<43,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,37>, cxx14::ratio<2305843009213693952,23> >::value == std::ratio_less<std::ratio<-47,37>, std::ratio<2305843009213693952,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,100>, cxx14::ratio<-1,100> >::value == std::ratio_less<std::ratio<-1000,100>, std::ratio<-1,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,23>, cxx14::ratio<9223372036854775806,999> >::value == std::ratio_less<std::ratio<1,23>, std::ratio<9223372036854775806,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,43>, cxx14::ratio<5,2> >::value == std::ratio_less<std::ratio<-3,43>, std::ratio<5,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,7>, cxx14::ratio<23,5> >::value == std::ratio_less<std::ratio<-1000000000,7>, std::ratio<23,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,19>, cxx14::ratio<-2,37> >::value == std::ratio_less<std::ratio<-11,19>, std::ratio<-2,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,43>, cxx14::ratio<-1000000,23> >::value == std::ratio_less<std::ratio<-47,43>, std::ratio<-1000000,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,11>, cxx14::ratio<4611686018427387904,3600> >::value == std::ratio_less<std::ratio<4611686018427387904,11>, std::ratio<4611686018427387904,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,1024>, cxx14::ratio<-60,3> >::value == std::ratio_less<std::ratio<-3600,1024>, std::ratio<-60,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,41>, cxx14::ratio<13,17> >::value == std::ratio_less<std::ratio<1,41>, std::ratio<13,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,23>, cxx14::ratio<1,31> >::value == std::ratio_less<std::ratio<1,23>, std::ratio<1,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,47>, cxx14::ratio<1000000,5> >::value == std::ratio_less<std::ratio<-47,47>, std::ratio<1000000,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,999>, cxx14::ratio<11,1000> >::value == std::ratio_less<std::ratio<13,999>, std::ratio<11,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,19>, cxx14::ratio<-3,31> >::value == std::ratio_less<std::ratio<-1024,19>, std::ratio<-3,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,43>, cxx14::ratio<9223372036854775807,1000000000> >::value == std::ratio_less<std::ratio<7,43>, std::ratio<9223372036854775807,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,5>, cxx14::ratio<-4611686018427387903,19> >::value == std::ratio_less<std::ratio<-100,5>, std::ratio<-4611686018427387903,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,13>, cxx14::ratio<1000000,17> >::value == std::ratio_less<std::ratio<7,13>, std::ratio<1000000,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,23>, cxx14::ratio<3074457345618258602,37> >::value == std::ratio_less<std::ratio<-1024,23>, std::ratio<3074457345618258602,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,1024>, cxx14::ratio<13,2> >::value == std::ratio_less<std::ratio<-43,1024>, std::ratio<13,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,1024>, cxx14::ratio<19,3600> >::value == std::ratio_less<std::ratio<-1024,1024>, std::ratio<19,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,5>, cxx14::ratio<41,41> >::value == std::ratio_less<std::ratio<-41,5>, std::ratio<41,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,29>, cxx14::ratio<60,2> >::value == std::ratio_less<std::ratio<-29,29>, std::ratio<60,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,31>, cxx14::ratio<1000000,3600> >::value == std::ratio_less<std::ratio<-2,31>, std::ratio<1000000,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,41>, cxx14::ratio<9223372036854775806,31> >::value == std::ratio_less<std::ratio<-5,41>, std::ratio<9223372036854775806,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,17>, cxx14::ratio<-17,1000000> >::value == std::ratio_less<std::ratio<1000000,17>, std::ratio<-17,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,43>, cxx14::ratio<3600,11> >::value == std::ratio_less<std::ratio<-1000000000,43>, std::ratio<3600,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,60>, cxx14::ratio<1000000000,60> >::value == std::ratio_less<std::ratio<2305843009213693952,60>, std::ratio<1000000000,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,1000000000>, cxx14::ratio<1000000000,3600> >::value == std::ratio_less<std::ratio<-1000000000,1000000000>, std::ratio<1000000000,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,3600>, cxx14::ratio<31,41> >::value == std::ratio_less<std::ratio<-31,3600>, std::ratio<31,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,43>, cxx14::ratio<100,31> >::value == std::ratio_less<std::ratio<-3,43>, std::ratio<100,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,11>, cxx14::ratio<-7,37> >::value == std::ratio_less<std::ratio<-1,11>, std::ratio<-7,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,13>, cxx14::ratio<-5,3> >::value == std::ratio_less<std::ratio<3600,13>, std::ratio<-5,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,1000000>, cxx14::ratio<43,17> >::value == std::ratio_less<std::ratio<-1024,1000000>, std::ratio<43,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,37>, cxx14::ratio<-17,7> >::value == std::ratio_less<std::ratio<-7,37>, std::ratio<-17,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,3>, cxx14::ratio<-3600,1024> >::value == std::ratio_less<std::ratio<19,3>, std::ratio<-3600,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-19,1024>, cxx14::ratio<-23,2> >::value == std::ratio_less<std::ratio<-19,1024>, std::ratio<-23,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,41>, cxx14::ratio<-60,17> >::value == std::ratio_less<std::ratio<1000,41>, std::ratio<-60,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,1000000>, cxx14::ratio<1024,31> >::value == std::ratio_less<std::ratio<-2,1000000>, std::ratio<1024,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,3600>, cxx14::ratio<17,1000000> >::value == std::ratio_less<std::ratio<-1,3600>, std::ratio<17,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,37>, cxx14::ratio<3600,1> >::value == std::ratio_less<std::ratio<5,37>, std::ratio<3600,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,3600>, cxx14::ratio<-31,41> >::value == std::ratio_less<std::ratio<4611686018427387903,3600>, std::ratio<-31,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,60>, cxx14::ratio<1000,2> >::value == std::ratio_less<std::ratio<-13,60>, std::ratio<1000,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,13>, cxx14::ratio<-3600,31> >::value == std::ratio_less<std::ratio<1000000000,13>, std::ratio<-3600,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,1024>, cxx14::ratio<2305843009213693952,41> >::value == std::ratio_less<std::ratio<-13,1024>, std::ratio<2305843009213693952,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,7>, cxx14::ratio<2,47> >::value == std::ratio_less<std::ratio<-1000,7>, std::ratio<2,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,19>, cxx14::ratio<3074457345618258602,1000> >::value == std::ratio_less<std::ratio<9223372036854775806,19>, std::ratio<3074457345618258602,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-17,31>, cxx14::ratio<999,1000> >::value == std::ratio_less<std::ratio<-17,31>, std::ratio<999,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,37>, cxx14::ratio<4611686018427387903,1> >::value == std::ratio_less<std::ratio<-31,37>, std::ratio<4611686018427387903,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,7>, cxx14::ratio<1,43> >::value == std::ratio_less<std::ratio<17,7>, std::ratio<1,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,47>, cxx14::ratio<2305843009213693952,1024> >::value == std::ratio_less<std::ratio<-3600,47>, std::ratio<2305843009213693952,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,23>, cxx14::ratio<2,5> >::value == std::ratio_less<std::ratio<4611686018427387904,23>, std::ratio<2,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,1>, cxx14::ratio<-4611686018427387903,2> >::value == std::ratio_less<std::ratio<-41,1>, std::ratio<-4611686018427387903,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,29>, cxx14::ratio<-37,47> >::value == std::ratio_less<std::ratio<-3074457345618258602,29>, std::ratio<-37,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,999>, cxx14::ratio<-2,17> >::value == std::ratio_less<std::ratio<5,999>, std::ratio<-2,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,1024>, cxx14::ratio<1000,1024> >::value == std::ratio_less<std::ratio<-47,1024>, std::ratio<1000,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,41>, cxx14::ratio<11,23> >::value == std::ratio_less<std::ratio<47,41>, std::ratio<11,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,5>, cxx14::ratio<3074457345618258602,23> >::value == std::ratio_less<std::ratio<-47,5>, std::ratio<3074457345618258602,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,13>, cxx14::ratio<-3600,1> >::value == std::ratio_less<std::ratio<43,13>, std::ratio<-3600,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,19>, cxx14::ratio<100,1000000000> >::value == std::ratio_less<std::ratio<-31,19>, std::ratio<100,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,11>, cxx14::ratio<-999,1> >::value == std::ratio_less<std::ratio<-4611686018427387903,11>, std::ratio<-999,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,999>, cxx14::ratio<5,43> >::value == std::ratio_less<std::ratio<-29,999>, std::ratio<5,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-19,1000>, cxx14::ratio<-2,41> >::value == std::ratio_less<std::ratio<-19,1000>, std::ratio<-2,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,3>, cxx14::ratio<-3,3> >::value == std::ratio_less<std::ratio<13,3>, std::ratio<-3,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,29>, cxx14::ratio<-3074457345618258602,47> >::value == std::ratio_less<std::ratio<1000000,29>, std::ratio<-3074457345618258602,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,11>, cxx14::ratio<-31,3> >::value == std::ratio_less<std::ratio<-13,11>, std::ratio<-31,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,43>, cxx14::ratio<-23,1> >::value == std::ratio_less<std::ratio<-3600,43>, std::ratio<-23,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,11>, cxx14::ratio<9223372036854775806,41> >::value == std::ratio_less<std::ratio<1,11>, std::ratio<9223372036854775806,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,43>, cxx14::ratio<19,60> >::value == std::ratio_less<std::ratio<-100,43>, std::ratio<19,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,3600>, cxx14::ratio<-1024,100> >::value == std::ratio_less<std::ratio<2305843009213693952,3600>, std::ratio<-1024,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,29>, cxx14::ratio<23,1> >::value == std::ratio_less<std::ratio<3074457345618258602,29>, std::ratio<23,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,1000000>, cxx14::ratio<31,11> >::value == std::ratio_less<std::ratio<-1000000,1000000>, std::ratio<31,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,2>, cxx14::ratio<-2,23> >::value == std::ratio_less<std::ratio<-13,2>, std::ratio<-2,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,1024>, cxx14::ratio<17,60> >::value == std::ratio_less<std::ratio<-43,1024>, std::ratio<17,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,1000000000>, cxx14::ratio<3600,11> >::value == std::ratio_less<std::ratio<3,1000000000>, std::ratio<3600,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,1000000000>, cxx14::ratio<-3,37> >::value == std::ratio_less<std::ratio<-1000000000,1000000000>, std::ratio<-3,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,1000000>, cxx14::ratio<13,1000000> >::value == std::ratio_less<std::ratio<29,1000000>, std::ratio<13,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,41>, cxx14::ratio<-1024,43> >::value == std::ratio_less<std::ratio<43,41>, std::ratio<-1024,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,43>, cxx14::ratio<13,1000000> >::value == std::ratio_less<std::ratio<17,43>, std::ratio<13,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,7>, cxx14::ratio<-43,31> >::value == std::ratio_less<std::ratio<-1024,7>, std::ratio<-43,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,1000000>, cxx14::ratio<43,7> >::value == std::ratio_less<std::ratio<3600,1000000>, std::ratio<43,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,5>, cxx14::ratio<-999,999> >::value == std::ratio_less<std::ratio<60,5>, std::ratio<-999,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,17>, cxx14::ratio<37,43> >::value == std::ratio_less<std::ratio<4611686018427387904,17>, std::ratio<37,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,13>, cxx14::ratio<-37,1000000000> >::value == std::ratio_less<std::ratio<17,13>, std::ratio<-37,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,1000000000>, cxx14::ratio<-60,3600> >::value == std::ratio_less<std::ratio<-37,1000000000>, std::ratio<-60,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,7>, cxx14::ratio<43,2> >::value == std::ratio_less<std::ratio<7,7>, std::ratio<43,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,999>, cxx14::ratio<-19,3> >::value == std::ratio_less<std::ratio<17,999>, std::ratio<-19,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,1000000>, cxx14::ratio<100,100> >::value == std::ratio_less<std::ratio<19,1000000>, std::ratio<100,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,2>, cxx14::ratio<-1024,37> >::value == std::ratio_less<std::ratio<3074457345618258602,2>, std::ratio<-1024,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,60>, cxx14::ratio<47,23> >::value == std::ratio_less<std::ratio<-23,60>, std::ratio<47,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,2>, cxx14::ratio<2305843009213693952,1000000> >::value == std::ratio_less<std::ratio<-7,2>, std::ratio<2305843009213693952,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,3600>, cxx14::ratio<-60,1024> >::value == std::ratio_less<std::ratio<-60,3600>, std::ratio<-60,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,60>, cxx14::ratio<17,43> >::value == std::ratio_less<std::ratio<-31,60>, std::ratio<17,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,37>, cxx14::ratio<3,7> >::value == std::ratio_less<std::ratio<1000000,37>, std::ratio<3,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,1000000>, cxx14::ratio<1000,100> >::value == std::ratio_less<std::ratio<-999,1000000>, std::ratio<1000,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,60>, cxx14::ratio<23,1024> >::value == std::ratio_less<std::ratio<3074457345618258602,60>, std::ratio<23,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,11>, cxx14::ratio<-3074457345618258602,37> >::value == std::ratio_less<std::ratio<-3074457345618258602,11>, std::ratio<-3074457345618258602,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,23>, cxx14::ratio<60,41> >::value == std::ratio_less<std::ratio<-999,23>, std::ratio<60,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,13>, cxx14::ratio<999,41> >::value == std::ratio_less<std::ratio<41,13>, std::ratio<999,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,1024>, cxx14::ratio<43,23> >::value == std::ratio_less<std::ratio<-3600,1024>, std::ratio<43,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,19>, cxx14::ratio<-1,41> >::value == std::ratio_less<std::ratio<-43,19>, std::ratio<-1,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,47>, cxx14::ratio<47,29> >::value == std::ratio_less<std::ratio<1000000,47>, std::ratio<47,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,1000000>, cxx14::ratio<1000000000,23> >::value == std::ratio_less<std::ratio<-1024,1000000>, std::ratio<1000000000,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,43>, cxx14::ratio<2,3600> >::value == std::ratio_less<std::ratio<29,43>, std::ratio<2,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,60>, cxx14::ratio<-47,100> >::value == std::ratio_less<std::ratio<4611686018427387904,60>, std::ratio<-47,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,60>, cxx14::ratio<47,3600> >::value == std::ratio_less<std::ratio<-1000,60>, std::ratio<47,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,100>, cxx14::ratio<9223372036854775806,17> >::value == std::ratio_less<std::ratio<60,100>, std::ratio<9223372036854775806,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,37>, cxx14::ratio<4611686018427387903,31> >::value == std::ratio_less<std::ratio<7,37>, std::ratio<4611686018427387903,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,11>, cxx14::ratio<-3,43> >::value == std::ratio_less<std::ratio<1024,11>, std::ratio<-3,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,5>, cxx14::ratio<-13,41> >::value == std::ratio_less<std::ratio<-23,5>, std::ratio<-13,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,17>, cxx14::ratio<23,60> >::value == std::ratio_less<std::ratio<100,17>, std::ratio<23,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,60>, cxx14::ratio<4611686018427387904,7> >::value == std::ratio_less<std::ratio<4611686018427387903,60>, std::ratio<4611686018427387904,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,43>, cxx14::ratio<13,23> >::value == std::ratio_less<std::ratio<1000,43>, std::ratio<13,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,100>, cxx14::ratio<3,1024> >::value == std::ratio_less<std::ratio<-2,100>, std::ratio<3,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,29>, cxx14::ratio<19,1024> >::value == std::ratio_less<std::ratio<-47,29>, std::ratio<19,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,41>, cxx14::ratio<3600,1000000000> >::value == std::ratio_less<std::ratio<1000000,41>, std::ratio<3600,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,37>, cxx14::ratio<-43,1000000000> >::value == std::ratio_less<std::ratio<-5,37>, std::ratio<-43,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,999>, cxx14::ratio<-37,37> >::value == std::ratio_less<std::ratio<-7,999>, std::ratio<-37,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,7>, cxx14::ratio<1024,31> >::value == std::ratio_less<std::ratio<37,7>, std::ratio<1024,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,29>, cxx14::ratio<-41,1> >::value == std::ratio_less<std::ratio<4611686018427387904,29>, std::ratio<-41,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,43>, cxx14::ratio<-2,47> >::value == std::ratio_less<std::ratio<2305843009213693952,43>, std::ratio<-2,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,1000000>, cxx14::ratio<2,3> >::value == std::ratio_less<std::ratio<37,1000000>, std::ratio<2,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,7>, cxx14::ratio<-7,1000000> >::value == std::ratio_less<std::ratio<-5,7>, std::ratio<-7,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,2>, cxx14::ratio<-43,43> >::value == std::ratio_less<std::ratio<-3,2>, std::ratio<-43,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,41>, cxx14::ratio<1024,13> >::value == std::ratio_less<std::ratio<-1,41>, std::ratio<1024,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,41>, cxx14::ratio<3600,60> >::value == std::ratio_less<std::ratio<4611686018427387903,41>, std::ratio<3600,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,31>, cxx14::ratio<-100,13> >::value == std::ratio_less<std::ratio<3074457345618258602,31>, std::ratio<-100,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,1024>, cxx14::ratio<-43,60> >::value == std::ratio_less<std::ratio<2305843009213693952,1024>, std::ratio<-43,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,1000000000>, cxx14::ratio<1000000000,60> >::value == std::ratio_less<std::ratio<2,1000000000>, std::ratio<1000000000,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,1000000000>, cxx14::ratio<-3,47> >::value == std::ratio_less<std::ratio<1000000,1000000000>, std::ratio<-3,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,17>, cxx14::ratio<4611686018427387903,43> >::value == std::ratio_less<std::ratio<-11,17>, std::ratio<4611686018427387903,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,999>, cxx14::ratio<-29,100> >::value == std::ratio_less<std::ratio<-3600,999>, std::ratio<-29,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,5>, cxx14::ratio<-43,999> >::value == std::ratio_less<std::ratio<-2,5>, std::ratio<-43,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,17>, cxx14::ratio<-60,17> >::value == std::ratio_less<std::ratio<-31,17>, std::ratio<-60,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,3600>, cxx14::ratio<-41,23> >::value == std::ratio_less<std::ratio<60,3600>, std::ratio<-41,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,1000>, cxx14::ratio<-2,2> >::value == std::ratio_less<std::ratio<100,1000>, std::ratio<-2,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,17>, cxx14::ratio<-2,1000> >::value == std::ratio_less<std::ratio<2,17>, std::ratio<-2,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,23>, cxx14::ratio<1000,100> >::value == std::ratio_less<std::ratio<47,23>, std::ratio<1000,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,1000000000>, cxx14::ratio<-1,11> >::value == std::ratio_less<std::ratio<31,1000000000>, std::ratio<-1,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,3>, cxx14::ratio<31,17> >::value == std::ratio_less<std::ratio<4611686018427387903,3>, std::ratio<31,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,1024>, cxx14::ratio<1000000,37> >::value == std::ratio_less<std::ratio<-3600,1024>, std::ratio<1000000,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,23>, cxx14::ratio<-43,31> >::value == std::ratio_less<std::ratio<11,23>, std::ratio<-43,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,999>, cxx14::ratio<31,7> >::value == std::ratio_less<std::ratio<-37,999>, std::ratio<31,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,1000>, cxx14::ratio<43,1024> >::value == std::ratio_less<std::ratio<3074457345618258602,1000>, std::ratio<43,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,17>, cxx14::ratio<-100,3600> >::value == std::ratio_less<std::ratio<1000,17>, std::ratio<-100,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,7>, cxx14::ratio<1,100> >::value == std::ratio_less<std::ratio<47,7>, std::ratio<1,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,11>, cxx14::ratio<-1,3600> >::value == std::ratio_less<std::ratio<-5,11>, std::ratio<-1,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,13>, cxx14::ratio<43,1000000000> >::value == std::ratio_less<std::ratio<-4611686018427387903,13>, std::ratio<43,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,1000>, cxx14::ratio<-1000000000,37> >::value == std::ratio_less<std::ratio<41,1000>, std::ratio<-1000000000,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,1000000>, cxx14::ratio<-1000000000,100> >::value == std::ratio_less<std::ratio<13,1000000>, std::ratio<-1000000000,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,3600>, cxx14::ratio<41,1000000> >::value == std::ratio_less<std::ratio<-31,3600>, std::ratio<41,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,29>, cxx14::ratio<3074457345618258602,5> >::value == std::ratio_less<std::ratio<-999,29>, std::ratio<3074457345618258602,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,60>, cxx14::ratio<1000000,47> >::value == std::ratio_less<std::ratio<43,60>, std::ratio<1000000,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,100>, cxx14::ratio<47,11> >::value == std::ratio_less<std::ratio<37,100>, std::ratio<47,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,43>, cxx14::ratio<23,23> >::value == std::ratio_less<std::ratio<-3074457345618258602,43>, std::ratio<23,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,1>, cxx14::ratio<-43,1000000> >::value == std::ratio_less<std::ratio<47,1>, std::ratio<-43,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,41>, cxx14::ratio<-17,13> >::value == std::ratio_less<std::ratio<2,41>, std::ratio<-17,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,1000000>, cxx14::ratio<9223372036854775806,19> >::value == std::ratio_less<std::ratio<4611686018427387903,1000000>, std::ratio<9223372036854775806,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,47>, cxx14::ratio<-4611686018427387903,13> >::value == std::ratio_less<std::ratio<9223372036854775806,47>, std::ratio<-4611686018427387903,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,1>, cxx14::ratio<13,29> >::value == std::ratio_less<std::ratio<23,1>, std::ratio<13,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,23>, cxx14::ratio<3074457345618258602,31> >::value == std::ratio_less<std::ratio<1000000000,23>, std::ratio<3074457345618258602,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,100>, cxx14::ratio<43,7> >::value == std::ratio_less<std::ratio<9223372036854775806,100>, std::ratio<43,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,41>, cxx14::ratio<-1000,1000000> >::value == std::ratio_less<std::ratio<7,41>, std::ratio<-1000,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,19>, cxx14::ratio<-1024,41> >::value == std::ratio_less<std::ratio<-1024,19>, std::ratio<-1024,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,13>, cxx14::ratio<5,17> >::value == std::ratio_less<std::ratio<43,13>, std::ratio<5,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,37>, cxx14::ratio<-23,1000000000> >::value == std::ratio_less<std::ratio<19,37>, std::ratio<-23,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,60>, cxx14::ratio<1000000000,17> >::value == std::ratio_less<std::ratio<-3,60>, std::ratio<1000000000,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,1>, cxx14::ratio<43,100> >::value == std::ratio_less<std::ratio<-41,1>, std::ratio<43,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,43>, cxx14::ratio<4611686018427387903,2> >::value == std::ratio_less<std::ratio<-13,43>, std::ratio<4611686018427387903,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,1024>, cxx14::ratio<-100,11> >::value == std::ratio_less<std::ratio<19,1024>, std::ratio<-100,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,3600>, cxx14::ratio<-1000,11> >::value == std::ratio_less<std::ratio<31,3600>, std::ratio<-1000,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,100>, cxx14::ratio<3074457345618258602,43> >::value == std::ratio_less<std::ratio<-60,100>, std::ratio<3074457345618258602,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,13>, cxx14::ratio<-13,7> >::value == std::ratio_less<std::ratio<5,13>, std::ratio<-13,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,1000000>, cxx14::ratio<2305843009213693952,31> >::value == std::ratio_less<std::ratio<1024,1000000>, std::ratio<2305843009213693952,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,999>, cxx14::ratio<3,31> >::value == std::ratio_less<std::ratio<2,999>, std::ratio<3,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,19>, cxx14::ratio<4611686018427387903,11> >::value == std::ratio_less<std::ratio<-1000000,19>, std::ratio<4611686018427387903,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,41>, cxx14::ratio<3074457345618258602,1024> >::value == std::ratio_less<std::ratio<17,41>, std::ratio<3074457345618258602,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,1>, cxx14::ratio<-1000000000,7> >::value == std::ratio_less<std::ratio<23,1>, std::ratio<-1000000000,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,17>, cxx14::ratio<47,11> >::value == std::ratio_less<std::ratio<1000000,17>, std::ratio<47,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,100>, cxx14::ratio<2305843009213693952,7> >::value == std::ratio_less<std::ratio<-1000000,100>, std::ratio<2305843009213693952,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,11>, cxx14::ratio<-41,1000000> >::value == std::ratio_less<std::ratio<2,11>, std::ratio<-41,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,41>, cxx14::ratio<4611686018427387903,1000000000> >::value == std::ratio_less<std::ratio<-5,41>, std::ratio<4611686018427387903,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,29>, cxx14::ratio<13,11> >::value == std::ratio_less<std::ratio<3074457345618258602,29>, std::ratio<13,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,1024>, cxx14::ratio<-1000000000,13> >::value == std::ratio_less<std::ratio<60,1024>, std::ratio<-1000000000,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,19>, cxx14::ratio<5,1024> >::value == std::ratio_less<std::ratio<999,19>, std::ratio<5,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,7>, cxx14::ratio<-1000000000,41> >::value == std::ratio_less<std::ratio<-31,7>, std::ratio<-1000000000,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,23>, cxx14::ratio<100,17> >::value == std::ratio_less<std::ratio<31,23>, std::ratio<100,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,1>, cxx14::ratio<-1,100> >::value == std::ratio_less<std::ratio<-1,1>, std::ratio<-1,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,100>, cxx14::ratio<13,13> >::value == std::ratio_less<std::ratio<-43,100>, std::ratio<13,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,19>, cxx14::ratio<-1000,1024> >::value == std::ratio_less<std::ratio<4611686018427387903,19>, std::ratio<-1000,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,11>, cxx14::ratio<5,47> >::value == std::ratio_less<std::ratio<60,11>, std::ratio<5,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,29>, cxx14::ratio<4611686018427387903,7> >::value == std::ratio_less<std::ratio<-1000000000,29>, std::ratio<4611686018427387903,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,999>, cxx14::ratio<-41,23> >::value == std::ratio_less<std::ratio<-3074457345618258602,999>, std::ratio<-41,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,5>, cxx14::ratio<11,1000000> >::value == std::ratio_less<std::ratio<-37,5>, std::ratio<11,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,100>, cxx14::ratio<9223372036854775806,19> >::value == std::ratio_less<std::ratio<-29,100>, std::ratio<9223372036854775806,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,17>, cxx14::ratio<-23,1000000000> >::value == std::ratio_less<std::ratio<2305843009213693952,17>, std::ratio<-23,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,3>, cxx14::ratio<1000000,1000> >::value == std::ratio_less<std::ratio<4611686018427387903,3>, std::ratio<1000000,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,1024>, cxx14::ratio<43,43> >::value == std::ratio_less<std::ratio<-11,1024>, std::ratio<43,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,2>, cxx14::ratio<1000,3600> >::value == std::ratio_less<std::ratio<-11,2>, std::ratio<1000,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,5>, cxx14::ratio<-3,1000000> >::value == std::ratio_less<std::ratio<-13,5>, std::ratio<-3,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,5>, cxx14::ratio<9223372036854775807,41> >::value == std::ratio_less<std::ratio<3,5>, std::ratio<9223372036854775807,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,7>, cxx14::ratio<-41,100> >::value == std::ratio_less<std::ratio<-1000000,7>, std::ratio<-41,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,999>, cxx14::ratio<-19,23> >::value == std::ratio_less<std::ratio<-3074457345618258602,999>, std::ratio<-19,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,1000>, cxx14::ratio<-999,41> >::value == std::ratio_less<std::ratio<1024,1000>, std::ratio<-999,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,5>, cxx14::ratio<-1000000000,999> >::value == std::ratio_less<std::ratio<17,5>, std::ratio<-1000000000,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,999>, cxx14::ratio<9223372036854775806,19> >::value == std::ratio_less<std::ratio<-13,999>, std::ratio<9223372036854775806,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,23>, cxx14::ratio<3074457345618258602,11> >::value == std::ratio_less<std::ratio<-5,23>, std::ratio<3074457345618258602,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,47>, cxx14::ratio<17,1000000> >::value == std::ratio_less<std::ratio<-13,47>, std::ratio<17,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,41>, cxx14::ratio<-11,60> >::value == std::ratio_less<std::ratio<-999,41>, std::ratio<-11,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,31>, cxx14::ratio<-37,1> >::value == std::ratio_less<std::ratio<1000000,31>, std::ratio<-37,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,41>, cxx14::ratio<-17,100> >::value == std::ratio_less<std::ratio<-7,41>, std::ratio<-17,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,17>, cxx14::ratio<-1,1> >::value == std::ratio_less<std::ratio<4611686018427387903,17>, std::ratio<-1,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,1000000000>, cxx14::ratio<-17,13> >::value == std::ratio_less<std::ratio<3074457345618258602,1000000000>, std::ratio<-17,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,11>, cxx14::ratio<-7,29> >::value == std::ratio_less<std::ratio<-31,11>, std::ratio<-7,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,29>, cxx14::ratio<-2,100> >::value == std::ratio_less<std::ratio<19,29>, std::ratio<-2,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,17>, cxx14::ratio<4611686018427387903,2> >::value == std::ratio_less<std::ratio<-100,17>, std::ratio<4611686018427387903,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,7>, cxx14::ratio<47,1000> >::value == std::ratio_less<std::ratio<4611686018427387903,7>, std::ratio<47,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,3600>, cxx14::ratio<9223372036854775807,1000> >::value == std::ratio_less<std::ratio<-60,3600>, std::ratio<9223372036854775807,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,13>, cxx14::ratio<-41,2> >::value == std::ratio_less<std::ratio<31,13>, std::ratio<-41,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,100>, cxx14::ratio<-999,31> >::value == std::ratio_less<std::ratio<1000000,100>, std::ratio<-999,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,37>, cxx14::ratio<-11,37> >::value == std::ratio_less<std::ratio<-23,37>, std::ratio<-11,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,23>, cxx14::ratio<-11,1000000> >::value == std::ratio_less<std::ratio<1000000,23>, std::ratio<-11,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,999>, cxx14::ratio<1000000000,23> >::value == std::ratio_less<std::ratio<-11,999>, std::ratio<1000000000,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,19>, cxx14::ratio<-4611686018427387903,23> >::value == std::ratio_less<std::ratio<-3074457345618258602,19>, std::ratio<-4611686018427387903,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,13>, cxx14::ratio<4611686018427387904,1000000> >::value == std::ratio_less<std::ratio<2,13>, std::ratio<4611686018427387904,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,1>, cxx14::ratio<1000000000,1024> >::value == std::ratio_less<std::ratio<-37,1>, std::ratio<1000000000,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,3>, cxx14::ratio<-13,60> >::value == std::ratio_less<std::ratio<17,3>, std::ratio<-13,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,1000000000>, cxx14::ratio<-5,2> >::value == std::ratio_less<std::ratio<3600,1000000000>, std::ratio<-5,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,1000000000>, cxx14::ratio<1,5> >::value == std::ratio_less<std::ratio<-23,1000000000>, std::ratio<1,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,29>, cxx14::ratio<-1024,19> >::value == std::ratio_less<std::ratio<3,29>, std::ratio<-1024,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,60>, cxx14::ratio<11,1000000> >::value == std::ratio_less<std::ratio<-1000000000,60>, std::ratio<11,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,1024>, cxx14::ratio<3074457345618258602,47> >::value == std::ratio_less<std::ratio<43,1024>, std::ratio<3074457345618258602,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,3>, cxx14::ratio<1000,43> >::value == std::ratio_less<std::ratio<-3600,3>, std::ratio<1000,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,1>, cxx14::ratio<5,1000> >::value == std::ratio_less<std::ratio<11,1>, std::ratio<5,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,43>, cxx14::ratio<-43,60> >::value == std::ratio_less<std::ratio<-31,43>, std::ratio<-43,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,31>, cxx14::ratio<47,999> >::value == std::ratio_less<std::ratio<1000000000,31>, std::ratio<47,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,19>, cxx14::ratio<19,1000> >::value == std::ratio_less<std::ratio<17,19>, std::ratio<19,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,37>, cxx14::ratio<2305843009213693952,999> >::value == std::ratio_less<std::ratio<41,37>, std::ratio<2305843009213693952,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,41>, cxx14::ratio<3600,43> >::value == std::ratio_less<std::ratio<3600,41>, std::ratio<3600,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,11>, cxx14::ratio<1000000000,19> >::value == std::ratio_less<std::ratio<100,11>, std::ratio<1000000000,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,19>, cxx14::ratio<60,11> >::value == std::ratio_less<std::ratio<-11,19>, std::ratio<60,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,3>, cxx14::ratio<-7,41> >::value == std::ratio_less<std::ratio<-3600,3>, std::ratio<-7,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,29>, cxx14::ratio<1,100> >::value == std::ratio_less<std::ratio<1000,29>, std::ratio<1,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,1000>, cxx14::ratio<-3600,43> >::value == std::ratio_less<std::ratio<17,1000>, std::ratio<-3600,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,1>, cxx14::ratio<100,999> >::value == std::ratio_less<std::ratio<999,1>, std::ratio<100,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,60>, cxx14::ratio<1000000000,3600> >::value == std::ratio_less<std::ratio<4611686018427387904,60>, std::ratio<1000000000,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,3600>, cxx14::ratio<1000,23> >::value == std::ratio_less<std::ratio<999,3600>, std::ratio<1000,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,5>, cxx14::ratio<3600,11> >::value == std::ratio_less<std::ratio<-41,5>, std::ratio<3600,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,19>, cxx14::ratio<-41,13> >::value == std::ratio_less<std::ratio<13,19>, std::ratio<-41,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,37>, cxx14::ratio<1024,13> >::value == std::ratio_less<std::ratio<-7,37>, std::ratio<1024,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,31>, cxx14::ratio<-3,1> >::value == std::ratio_less<std::ratio<-1000000,31>, std::ratio<-3,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,1>, cxx14::ratio<-17,100> >::value == std::ratio_less<std::ratio<-1000,1>, std::ratio<-17,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,11>, cxx14::ratio<-5,41> >::value == std::ratio_less<std::ratio<2,11>, std::ratio<-5,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,13>, cxx14::ratio<-4611686018427387903,29> >::value == std::ratio_less<std::ratio<2,13>, std::ratio<-4611686018427387903,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-17,1>, cxx14::ratio<-3,47> >::value == std::ratio_less<std::ratio<-17,1>, std::ratio<-3,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,47>, cxx14::ratio<-3600,43> >::value == std::ratio_less<std::ratio<41,47>, std::ratio<-3600,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,2>, cxx14::ratio<-4611686018427387903,31> >::value == std::ratio_less<std::ratio<29,2>, std::ratio<-4611686018427387903,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,100>, cxx14::ratio<43,41> >::value == std::ratio_less<std::ratio<11,100>, std::ratio<43,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,3>, cxx14::ratio<29,3600> >::value == std::ratio_less<std::ratio<-60,3>, std::ratio<29,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,29>, cxx14::ratio<4611686018427387904,100> >::value == std::ratio_less<std::ratio<43,29>, std::ratio<4611686018427387904,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,29>, cxx14::ratio<3600,1> >::value == std::ratio_less<std::ratio<37,29>, std::ratio<3600,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,1000000>, cxx14::ratio<13,60> >::value == std::ratio_less<std::ratio<9223372036854775807,1000000>, std::ratio<13,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,1000>, cxx14::ratio<-3600,19> >::value == std::ratio_less<std::ratio<41,1000>, std::ratio<-3600,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,100>, cxx14::ratio<-13,37> >::value == std::ratio_less<std::ratio<1024,100>, std::ratio<-13,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,999>, cxx14::ratio<4611686018427387903,29> >::value == std::ratio_less<std::ratio<23,999>, std::ratio<4611686018427387903,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,1024>, cxx14::ratio<1024,1000000000> >::value == std::ratio_less<std::ratio<-1000,1024>, std::ratio<1024,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,3600>, cxx14::ratio<3074457345618258602,3600> >::value == std::ratio_less<std::ratio<1000000000,3600>, std::ratio<3074457345618258602,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,37>, cxx14::ratio<7,1000000> >::value == std::ratio_less<std::ratio<37,37>, std::ratio<7,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,31>, cxx14::ratio<1000000000,17> >::value == std::ratio_less<std::ratio<3074457345618258602,31>, std::ratio<1000000000,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,5>, cxx14::ratio<7,100> >::value == std::ratio_less<std::ratio<-2,5>, std::ratio<7,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,11>, cxx14::ratio<3600,23> >::value == std::ratio_less<std::ratio<3,11>, std::ratio<3600,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,23>, cxx14::ratio<7,31> >::value == std::ratio_less<std::ratio<100,23>, std::ratio<7,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,41>, cxx14::ratio<-100,47> >::value == std::ratio_less<std::ratio<-3,41>, std::ratio<-100,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,100>, cxx14::ratio<-7,37> >::value == std::ratio_less<std::ratio<-2,100>, std::ratio<-7,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,100>, cxx14::ratio<-4611686018427387903,3600> >::value == std::ratio_less<std::ratio<1,100>, std::ratio<-4611686018427387903,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,1024>, cxx14::ratio<-1,1000> >::value == std::ratio_less<std::ratio<-2,1024>, std::ratio<-1,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,5>, cxx14::ratio<31,1000000> >::value == std::ratio_less<std::ratio<1000000,5>, std::ratio<31,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,7>, cxx14::ratio<11,3> >::value == std::ratio_less<std::ratio<41,7>, std::ratio<11,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,2>, cxx14::ratio<3,100> >::value == std::ratio_less<std::ratio<999,2>, std::ratio<3,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,3>, cxx14::ratio<-7,5> >::value == std::ratio_less<std::ratio<4611686018427387903,3>, std::ratio<-7,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,60>, cxx14::ratio<4611686018427387904,23> >::value == std::ratio_less<std::ratio<47,60>, std::ratio<4611686018427387904,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-17,1>, cxx14::ratio<3074457345618258602,23> >::value == std::ratio_less<std::ratio<-17,1>, std::ratio<3074457345618258602,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,1000>, cxx14::ratio<17,100> >::value == std::ratio_less<std::ratio<-31,1000>, std::ratio<17,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,19>, cxx14::ratio<19,1000000000> >::value == std::ratio_less<std::ratio<-100,19>, std::ratio<19,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,31>, cxx14::ratio<43,31> >::value == std::ratio_less<std::ratio<9223372036854775807,31>, std::ratio<43,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,3600>, cxx14::ratio<4611686018427387904,5> >::value == std::ratio_less<std::ratio<3,3600>, std::ratio<4611686018427387904,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,19>, cxx14::ratio<-29,37> >::value == std::ratio_less<std::ratio<-60,19>, std::ratio<-29,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,41>, cxx14::ratio<1000,41> >::value == std::ratio_less<std::ratio<5,41>, std::ratio<1000,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,3600>, cxx14::ratio<-37,17> >::value == std::ratio_less<std::ratio<1024,3600>, std::ratio<-37,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,29>, cxx14::ratio<-60,3> >::value == std::ratio_less<std::ratio<-4611686018427387903,29>, std::ratio<-60,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,13>, cxx14::ratio<1024,1> >::value == std::ratio_less<std::ratio<43,13>, std::ratio<1024,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,19>, cxx14::ratio<-17,1000> >::value == std::ratio_less<std::ratio<-2,19>, std::ratio<-17,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,11>, cxx14::ratio<13,17> >::value == std::ratio_less<std::ratio<23,11>, std::ratio<13,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<100,31>, cxx14::ratio<-1000,999> >::value == std::ratio_less<std::ratio<100,31>, std::ratio<-1000,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,37>, cxx14::ratio<-5,3> >::value == std::ratio_less<std::ratio<4611686018427387903,37>, std::ratio<-5,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,2>, cxx14::ratio<-43,13> >::value == std::ratio_less<std::ratio<29,2>, std::ratio<-43,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,1000>, cxx14::ratio<-11,2> >::value == std::ratio_less<std::ratio<-1024,1000>, std::ratio<-11,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,60>, cxx14::ratio<-11,1000> >::value == std::ratio_less<std::ratio<-1000,60>, std::ratio<-11,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,23>, cxx14::ratio<999,1> >::value == std::ratio_less<std::ratio<1,23>, std::ratio<999,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,999>, cxx14::ratio<-17,29> >::value == std::ratio_less<std::ratio<4611686018427387903,999>, std::ratio<-17,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,3600>, cxx14::ratio<-3074457345618258602,41> >::value == std::ratio_less<std::ratio<-47,3600>, std::ratio<-3074457345618258602,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,29>, cxx14::ratio<11,1024> >::value == std::ratio_less<std::ratio<41,29>, std::ratio<11,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,43>, cxx14::ratio<-19,100> >::value == std::ratio_less<std::ratio<60,43>, std::ratio<-19,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,3>, cxx14::ratio<-11,47> >::value == std::ratio_less<std::ratio<-2,3>, std::ratio<-11,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,31>, cxx14::ratio<-4611686018427387903,47> >::value == std::ratio_less<std::ratio<-29,31>, std::ratio<-4611686018427387903,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000,3600>, cxx14::ratio<-999,1000> >::value == std::ratio_less<std::ratio<-1000000,3600>, std::ratio<-999,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,23>, cxx14::ratio<1000000,47> >::value == std::ratio_less<std::ratio<47,23>, std::ratio<1000000,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,17>, cxx14::ratio<-5,23> >::value == std::ratio_less<std::ratio<-23,17>, std::ratio<-5,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,11>, cxx14::ratio<-23,41> >::value == std::ratio_less<std::ratio<999,11>, std::ratio<-23,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,11>, cxx14::ratio<3074457345618258602,7> >::value == std::ratio_less<std::ratio<3074457345618258602,11>, std::ratio<3074457345618258602,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,47>, cxx14::ratio<-5,999> >::value == std::ratio_less<std::ratio<60,47>, std::ratio<-5,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,5>, cxx14::ratio<-29,1000000> >::value == std::ratio_less<std::ratio<11,5>, std::ratio<-29,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,13>, cxx14::ratio<-60,17> >::value == std::ratio_less<std::ratio<-100,13>, std::ratio<-60,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,2>, cxx14::ratio<29,47> >::value == std::ratio_less<std::ratio<5,2>, std::ratio<29,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,3600>, cxx14::ratio<-1,41> >::value == std::ratio_less<std::ratio<3,3600>, std::ratio<-1,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,999>, cxx14::ratio<7,1000> >::value == std::ratio_less<std::ratio<2,999>, std::ratio<7,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,7>, cxx14::ratio<5,60> >::value == std::ratio_less<std::ratio<3,7>, std::ratio<5,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,31>, cxx14::ratio<-41,999> >::value == std::ratio_less<std::ratio<-7,31>, std::ratio<-41,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,1000000>, cxx14::ratio<60,29> >::value == std::ratio_less<std::ratio<4611686018427387904,1000000>, std::ratio<60,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,60>, cxx14::ratio<-23,1000000> >::value == std::ratio_less<std::ratio<19,60>, std::ratio<-23,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-60,1000>, cxx14::ratio<9223372036854775806,29> >::value == std::ratio_less<std::ratio<-60,1000>, std::ratio<9223372036854775806,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,29>, cxx14::ratio<100,17> >::value == std::ratio_less<std::ratio<11,29>, std::ratio<100,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-41,41>, cxx14::ratio<-100,1> >::value == std::ratio_less<std::ratio<-41,41>, std::ratio<-100,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,17>, cxx14::ratio<60,37> >::value == std::ratio_less<std::ratio<9223372036854775806,17>, std::ratio<60,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,1>, cxx14::ratio<11,13> >::value == std::ratio_less<std::ratio<29,1>, std::ratio<11,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,100>, cxx14::ratio<-41,17> >::value == std::ratio_less<std::ratio<9223372036854775807,100>, std::ratio<-41,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,37>, cxx14::ratio<999,37> >::value == std::ratio_less<std::ratio<11,37>, std::ratio<999,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-4611686018427387903,29>, cxx14::ratio<2,2> >::value == std::ratio_less<std::ratio<-4611686018427387903,29>, std::ratio<2,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,60>, cxx14::ratio<9223372036854775807,19> >::value == std::ratio_less<std::ratio<29,60>, std::ratio<9223372036854775807,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,2>, cxx14::ratio<43,999> >::value == std::ratio_less<std::ratio<31,2>, std::ratio<43,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,1000000>, cxx14::ratio<-60,100> >::value == std::ratio_less<std::ratio<-23,1000000>, std::ratio<-60,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,60>, cxx14::ratio<-29,3600> >::value == std::ratio_less<std::ratio<-1000000000,60>, std::ratio<-29,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<5,11>, cxx14::ratio<1000,17> >::value == std::ratio_less<std::ratio<5,11>, std::ratio<1000,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,1000000>, cxx14::ratio<4611686018427387903,1000> >::value == std::ratio_less<std::ratio<-11,1000000>, std::ratio<4611686018427387903,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,31>, cxx14::ratio<7,11> >::value == std::ratio_less<std::ratio<41,31>, std::ratio<7,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,29>, cxx14::ratio<-29,1024> >::value == std::ratio_less<std::ratio<-1000000000,29>, std::ratio<-29,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,19>, cxx14::ratio<-4611686018427387903,1000000> >::value == std::ratio_less<std::ratio<1000,19>, std::ratio<-4611686018427387903,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,7>, cxx14::ratio<1,1024> >::value == std::ratio_less<std::ratio<-1000000000,7>, std::ratio<1,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,17>, cxx14::ratio<-43,5> >::value == std::ratio_less<std::ratio<17,17>, std::ratio<-43,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,37>, cxx14::ratio<-1000000,60> >::value == std::ratio_less<std::ratio<1000,37>, std::ratio<-1000000,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,29>, cxx14::ratio<9223372036854775807,31> >::value == std::ratio_less<std::ratio<37,29>, std::ratio<9223372036854775807,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,60>, cxx14::ratio<-5,47> >::value == std::ratio_less<std::ratio<3074457345618258602,60>, std::ratio<-5,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,3600>, cxx14::ratio<-1,41> >::value == std::ratio_less<std::ratio<-1,3600>, std::ratio<-1,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,19>, cxx14::ratio<-1000,23> >::value == std::ratio_less<std::ratio<17,19>, std::ratio<-1000,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,31>, cxx14::ratio<-37,11> >::value == std::ratio_less<std::ratio<-1,31>, std::ratio<-37,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,19>, cxx14::ratio<-100,13> >::value == std::ratio_less<std::ratio<41,19>, std::ratio<-100,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<7,5>, cxx14::ratio<-23,23> >::value == std::ratio_less<std::ratio<7,5>, std::ratio<-23,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,29>, cxx14::ratio<-1,11> >::value == std::ratio_less<std::ratio<-1,29>, std::ratio<-1,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,1024>, cxx14::ratio<-31,43> >::value == std::ratio_less<std::ratio<-47,1024>, std::ratio<-31,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,60>, cxx14::ratio<-1,7> >::value == std::ratio_less<std::ratio<-3074457345618258602,60>, std::ratio<-1,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,17>, cxx14::ratio<1000000,7> >::value == std::ratio_less<std::ratio<1000000000,17>, std::ratio<1000000,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,3600>, cxx14::ratio<1000,17> >::value == std::ratio_less<std::ratio<1000000,3600>, std::ratio<1000,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<29,17>, cxx14::ratio<3074457345618258602,999> >::value == std::ratio_less<std::ratio<29,17>, std::ratio<3074457345618258602,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,3>, cxx14::ratio<31,60> >::value == std::ratio_less<std::ratio<-999,3>, std::ratio<31,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<37,13>, cxx14::ratio<-3074457345618258602,5> >::value == std::ratio_less<std::ratio<37,13>, std::ratio<-3074457345618258602,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,3>, cxx14::ratio<43,47> >::value == std::ratio_less<std::ratio<-1000,3>, std::ratio<43,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,999>, cxx14::ratio<1,60> >::value == std::ratio_less<std::ratio<-43,999>, std::ratio<1,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,37>, cxx14::ratio<-47,1024> >::value == std::ratio_less<std::ratio<47,37>, std::ratio<-47,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,100>, cxx14::ratio<4611686018427387904,19> >::value == std::ratio_less<std::ratio<-29,100>, std::ratio<4611686018427387904,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,11>, cxx14::ratio<-2,31> >::value == std::ratio_less<std::ratio<-7,11>, std::ratio<-2,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,3>, cxx14::ratio<3,1000000000> >::value == std::ratio_less<std::ratio<43,3>, std::ratio<3,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387903,23>, cxx14::ratio<3074457345618258602,60> >::value == std::ratio_less<std::ratio<4611686018427387903,23>, std::ratio<3074457345618258602,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,7>, cxx14::ratio<-1024,47> >::value == std::ratio_less<std::ratio<-100,7>, std::ratio<-1024,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,29>, cxx14::ratio<-1000,17> >::value == std::ratio_less<std::ratio<-37,29>, std::ratio<-1000,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,13>, cxx14::ratio<-1000,43> >::value == std::ratio_less<std::ratio<3,13>, std::ratio<-1000,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,999>, cxx14::ratio<-47,1000000> >::value == std::ratio_less<std::ratio<-100,999>, std::ratio<-47,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,999>, cxx14::ratio<11,1000000000> >::value == std::ratio_less<std::ratio<13,999>, std::ratio<11,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,29>, cxx14::ratio<3600,17> >::value == std::ratio_less<std::ratio<-43,29>, std::ratio<3600,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,41>, cxx14::ratio<100,1000000000> >::value == std::ratio_less<std::ratio<9223372036854775807,41>, std::ratio<100,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,3600>, cxx14::ratio<-23,31> >::value == std::ratio_less<std::ratio<-1000,3600>, std::ratio<-23,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,41>, cxx14::ratio<-47,11> >::value == std::ratio_less<std::ratio<1000,41>, std::ratio<-47,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,100>, cxx14::ratio<-13,5> >::value == std::ratio_less<std::ratio<-999,100>, std::ratio<-13,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,23>, cxx14::ratio<-17,23> >::value == std::ratio_less<std::ratio<-100,23>, std::ratio<-17,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2305843009213693952,1000000>, cxx14::ratio<-2,43> >::value == std::ratio_less<std::ratio<2305843009213693952,1000000>, std::ratio<-2,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,999>, cxx14::ratio<-7,23> >::value == std::ratio_less<std::ratio<4611686018427387904,999>, std::ratio<-7,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,23>, cxx14::ratio<-47,60> >::value == std::ratio_less<std::ratio<19,23>, std::ratio<-47,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1024,3>, cxx14::ratio<999,3600> >::value == std::ratio_less<std::ratio<-1024,3>, std::ratio<999,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-2,60>, cxx14::ratio<9223372036854775806,37> >::value == std::ratio_less<std::ratio<-2,60>, std::ratio<9223372036854775806,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-999,1000000>, cxx14::ratio<-100,1024> >::value == std::ratio_less<std::ratio<-999,1000000>, std::ratio<-100,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,1>, cxx14::ratio<-47,19> >::value == std::ratio_less<std::ratio<43,1>, std::ratio<-47,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,1024>, cxx14::ratio<100,2> >::value == std::ratio_less<std::ratio<9223372036854775807,1024>, std::ratio<100,2> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,29>, cxx14::ratio<3074457345618258602,1> >::value == std::ratio_less<std::ratio<-100,29>, std::ratio<3074457345618258602,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,7>, cxx14::ratio<5,60> >::value == std::ratio_less<std::ratio<9223372036854775806,7>, std::ratio<5,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,1>, cxx14::ratio<100,5> >::value == std::ratio_less<std::ratio<-3074457345618258602,1>, std::ratio<100,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-47,29>, cxx14::ratio<-60,3600> >::value == std::ratio_less<std::ratio<-47,29>, std::ratio<-60,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,1000>, cxx14::ratio<29,17> >::value == std::ratio_less<std::ratio<9223372036854775807,1000>, std::ratio<29,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,3600>, cxx14::ratio<-11,100> >::value == std::ratio_less<std::ratio<19,3600>, std::ratio<-11,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,60>, cxx14::ratio<2305843009213693952,31> >::value == std::ratio_less<std::ratio<-100,60>, std::ratio<2305843009213693952,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,5>, cxx14::ratio<-17,3> >::value == std::ratio_less<std::ratio<41,5>, std::ratio<-17,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3600,5>, cxx14::ratio<-23,41> >::value == std::ratio_less<std::ratio<3600,5>, std::ratio<-23,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,5>, cxx14::ratio<37,43> >::value == std::ratio_less<std::ratio<23,5>, std::ratio<37,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-23,13>, cxx14::ratio<-19,47> >::value == std::ratio_less<std::ratio<-23,13>, std::ratio<-19,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,17>, cxx14::ratio<-60,41> >::value == std::ratio_less<std::ratio<-1000000000,17>, std::ratio<-60,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,37>, cxx14::ratio<-23,37> >::value == std::ratio_less<std::ratio<-13,37>, std::ratio<-23,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-11,13>, cxx14::ratio<2305843009213693952,13> >::value == std::ratio_less<std::ratio<-11,13>, std::ratio<2305843009213693952,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<999,1000000>, cxx14::ratio<31,23> >::value == std::ratio_less<std::ratio<999,1000000>, std::ratio<31,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,5>, cxx14::ratio<-13,37> >::value == std::ratio_less<std::ratio<43,5>, std::ratio<-13,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,43>, cxx14::ratio<60,37> >::value == std::ratio_less<std::ratio<-31,43>, std::ratio<60,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,1000>, cxx14::ratio<9223372036854775806,3600> >::value == std::ratio_less<std::ratio<9223372036854775807,1000>, std::ratio<9223372036854775806,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3074457345618258602,1000000000>, cxx14::ratio<3600,43> >::value == std::ratio_less<std::ratio<3074457345618258602,1000000000>, std::ratio<3600,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,17>, cxx14::ratio<43,3600> >::value == std::ratio_less<std::ratio<9223372036854775806,17>, std::ratio<43,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<23,43>, cxx14::ratio<-4611686018427387903,17> >::value == std::ratio_less<std::ratio<23,43>, std::ratio<-4611686018427387903,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-19,60>, cxx14::ratio<13,47> >::value == std::ratio_less<std::ratio<-19,60>, std::ratio<13,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<17,11>, cxx14::ratio<-5,1000> >::value == std::ratio_less<std::ratio<17,11>, std::ratio<-5,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,31>, cxx14::ratio<60,3600> >::value == std::ratio_less<std::ratio<-1,31>, std::ratio<60,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,1000>, cxx14::ratio<9223372036854775806,29> >::value == std::ratio_less<std::ratio<11,1000>, std::ratio<9223372036854775806,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,1000>, cxx14::ratio<11,43> >::value == std::ratio_less<std::ratio<9223372036854775807,1000>, std::ratio<11,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<41,1000>, cxx14::ratio<3600,1024> >::value == std::ratio_less<std::ratio<41,1000>, std::ratio<3600,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,999>, cxx14::ratio<4611686018427387903,43> >::value == std::ratio_less<std::ratio<19,999>, std::ratio<4611686018427387903,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,41>, cxx14::ratio<-3,3600> >::value == std::ratio_less<std::ratio<1000000000,41>, std::ratio<-3,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-31,100>, cxx14::ratio<3600,3600> >::value == std::ratio_less<std::ratio<-31,100>, std::ratio<3600,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000000,1000000000>, cxx14::ratio<2305843009213693952,47> >::value == std::ratio_less<std::ratio<1000000000,1000000000>, std::ratio<2305843009213693952,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-17,41>, cxx14::ratio<9223372036854775806,999> >::value == std::ratio_less<std::ratio<-17,41>, std::ratio<9223372036854775806,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,5>, cxx14::ratio<1,47> >::value == std::ratio_less<std::ratio<4611686018427387904,5>, std::ratio<1,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,23>, cxx14::ratio<-7,11> >::value == std::ratio_less<std::ratio<9223372036854775806,23>, std::ratio<-7,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,60>, cxx14::ratio<-29,1000000> >::value == std::ratio_less<std::ratio<11,60>, std::ratio<-29,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1,60>, cxx14::ratio<-3074457345618258602,47> >::value == std::ratio_less<std::ratio<-1,60>, std::ratio<-3074457345618258602,47> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-29,1000>, cxx14::ratio<4611686018427387903,13> >::value == std::ratio_less<std::ratio<-29,1000>, std::ratio<4611686018427387903,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,1>, cxx14::ratio<-43,999> >::value == std::ratio_less<std::ratio<43,1>, std::ratio<-43,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,100>, cxx14::ratio<9223372036854775807,31> >::value == std::ratio_less<std::ratio<-37,100>, std::ratio<9223372036854775807,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775806,43>, cxx14::ratio<3600,17> >::value == std::ratio_less<std::ratio<9223372036854775806,43>, std::ratio<3600,17> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<47,3>, cxx14::ratio<-999,29> >::value == std::ratio_less<std::ratio<47,3>, std::ratio<-999,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,2>, cxx14::ratio<100,37> >::value == std::ratio_less<std::ratio<-1000000000,2>, std::ratio<100,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,41>, cxx14::ratio<2305843009213693952,1> >::value == std::ratio_less<std::ratio<-7,41>, std::ratio<2305843009213693952,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,100>, cxx14::ratio<-43,1024> >::value == std::ratio_less<std::ratio<19,100>, std::ratio<-43,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3,23>, cxx14::ratio<1024,37> >::value == std::ratio_less<std::ratio<-3,23>, std::ratio<1024,37> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<60,31>, cxx14::ratio<17,29> >::value == std::ratio_less<std::ratio<60,31>, std::ratio<17,29> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,3>, cxx14::ratio<13,3600> >::value == std::ratio_less<std::ratio<-1000,3>, std::ratio<13,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,11>, cxx14::ratio<9223372036854775806,1000000> >::value == std::ratio_less<std::ratio<-5,11>, std::ratio<9223372036854775806,1000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000,2>, cxx14::ratio<-1,3> >::value == std::ratio_less<std::ratio<1000,2>, std::ratio<-1,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<13,23>, cxx14::ratio<-1,13> >::value == std::ratio_less<std::ratio<13,23>, std::ratio<-1,13> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<4611686018427387904,1000000000>, cxx14::ratio<-999,1000> >::value == std::ratio_less<std::ratio<4611686018427387904,1000000000>, std::ratio<-999,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,7>, cxx14::ratio<-41,5> >::value == std::ratio_less<std::ratio<43,7>, std::ratio<-41,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,3>, cxx14::ratio<2305843009213693952,60> >::value == std::ratio_less<std::ratio<9223372036854775807,3>, std::ratio<2305843009213693952,60> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1024,17>, cxx14::ratio<1000000000,23> >::value == std::ratio_less<std::ratio<1024,17>, std::ratio<1000000000,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,19>, cxx14::ratio<37,23> >::value == std::ratio_less<std::ratio<1000000,19>, std::ratio<37,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000000000,23>, cxx14::ratio<9223372036854775807,1024> >::value == std::ratio_less<std::ratio<-1000000000,23>, std::ratio<9223372036854775807,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-5,2>, cxx14::ratio<-1000,3600> >::value == std::ratio_less<std::ratio<-5,2>, std::ratio<-1000,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-17,11>, cxx14::ratio<-2,1000> >::value == std::ratio_less<std::ratio<-17,11>, std::ratio<-2,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,43>, cxx14::ratio<3600,1000> >::value == std::ratio_less<std::ratio<-3600,43>, std::ratio<3600,1000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3600,7>, cxx14::ratio<-23,1000000000> >::value == std::ratio_less<std::ratio<-3600,7>, std::ratio<-23,1000000000> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,1>, cxx14::ratio<9223372036854775807,1024> >::value == std::ratio_less<std::ratio<2,1>, std::ratio<9223372036854775807,1024> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-37,7>, cxx14::ratio<-3,3600> >::value == std::ratio_less<std::ratio<-37,7>, std::ratio<-3,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-1000,2>, cxx14::ratio<-3600,3> >::value == std::ratio_less<std::ratio<-1000,2>, std::ratio<-3600,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1000000,29>, cxx14::ratio<3600,999> >::value == std::ratio_less<std::ratio<1000000,29>, std::ratio<3600,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<1,7>, cxx14::ratio<11,5> >::value == std::ratio_less<std::ratio<1,7>, std::ratio<11,5> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-3074457345618258602,43>, cxx14::ratio<-29,3> >::value == std::ratio_less<std::ratio<-3074457345618258602,43>, std::ratio<-29,3> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-19,43>, cxx14::ratio<-999,41> >::value == std::ratio_less<std::ratio<-19,43>, std::ratio<-999,41> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<43,2>, cxx14::ratio<47,999> >::value == std::ratio_less<std::ratio<43,2>, std::ratio<47,999> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-100,60>, cxx14::ratio<9223372036854775806,1> >::value == std::ratio_less<std::ratio<-100,60>, std::ratio<9223372036854775806,1> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,23>, cxx14::ratio<43,19> >::value == std::ratio_less<std::ratio<-43,23>, std::ratio<43,19> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<19,23>, cxx14::ratio<999,43> >::value == std::ratio_less<std::ratio<19,23>, std::ratio<999,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-13,3600>, cxx14::ratio<-1000,43> >::value == std::ratio_less<std::ratio<-13,3600>, std::ratio<-1000,43> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<9223372036854775807,23>, cxx14::ratio<-29,100> >::value == std::ratio_less<std::ratio<9223372036854775807,23>, std::ratio<-29,100> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<2,3600>, cxx14::ratio<7,31> >::value == std::ratio_less<std::ratio<2,3600>, std::ratio<7,31> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-43,1024>, cxx14::ratio<4611686018427387903,7> >::value == std::ratio_less<std::ratio<-43,1024>, std::ratio<4611686018427387903,7> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<3,60>, cxx14::ratio<-1000000,3600> >::value == std::ratio_less<std::ratio<3,60>, std::ratio<-1000000,3600> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<31,23>, cxx14::ratio<5,11> >::value == std::ratio_less<std::ratio<31,23>, std::ratio<5,11> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<11,17>, cxx14::ratio<11,23> >::value == std::ratio_less<std::ratio<11,17>, std::ratio<11,23> >::value, "less");
static_assert(cxx14::ratio_less<cxx14::ratio<-7,999>, cxx14::ratio<100,3600> >::value == std::ratio_less<std::ratio<-7,999>, std::ratio<100,3600> >::value, "less");
static_assert(cxx14::atto::num == std::atto::num, "SI atto num");
static_assert(cxx14::atto::den == std::atto::den, "SI atto den");
static_assert(cxx14::femto::num == std::femto::num, "SI femto num");
static_assert(cxx14::femto::den == std::femto::den, "SI femto den");
static_assert(cxx14::pico::num == std::pico::num, "SI pico num");
static_assert(cxx14::pico::den == std::pico::den, "SI pico den");
static_assert(cxx14::nano::num == std::nano::num, "SI nano num");
static_assert(cxx14::nano::den == std::nano::den, "SI nano den");
static_assert(cxx14::micro::num == std::micro::num, "SI micro num");
static_assert(cxx14::micro::den == std::micro::den, "SI micro den");
static_assert(cxx14::milli::num == std::milli::num, "SI milli num");
static_assert(cxx14::milli::den == std::milli::den, "SI milli den");
static_assert(cxx14::centi::num == std::centi::num, "SI centi num");
static_assert(cxx14::centi::den == std::centi::den, "SI centi den");
static_assert(cxx14::deci::num == std::deci::num, "SI deci num");
static_assert(cxx14::deci::den == std::deci::den, "SI deci den");
static_assert(cxx14::deca::num == std::deca::num, "SI deca num");
static_assert(cxx14::deca::den == std::deca::den, "SI deca den");
static_assert(cxx14::hecto::num == std::hecto::num, "SI hecto num");
static_assert(cxx14::hecto::den == std::hecto::den, "SI hecto den");
static_assert(cxx14::kilo::num == std::kilo::num, "SI kilo num");
static_assert(cxx14::kilo::den == std::kilo::den, "SI kilo den");
static_assert(cxx14::mega::num == std::mega::num, "SI mega num");
static_assert(cxx14::mega::den == std::mega::den, "SI mega den");
static_assert(cxx14::giga::num == std::giga::num, "SI giga num");
static_assert(cxx14::giga::den == std::giga::den, "SI giga den");
static_assert(cxx14::tera::num == std::tera::num, "SI tera num");
static_assert(cxx14::tera::den == std::tera::den, "SI tera den");
static_assert(cxx14::peta::num == std::peta::num, "SI peta num");
static_assert(cxx14::peta::den == std::peta::den, "SI peta den");
static_assert(cxx14::exa::num == std::exa::num, "SI exa num");
static_assert(cxx14::exa::den == std::exa::den, "SI exa den");
