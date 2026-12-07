// 负向测试（B 类边界：construct 只特化 0~8 元；9 元类型表没有匹配特化 →
// 主模板保持不完整类型，使用处必须编译失败——诚实不可用，不静默截断到 8 元）。
// 类型表本身无元数上限（这里用手写 9 层嵌套表验证），但 construct 分派只到 8。
#include <cxx14/variadic/variadic.hpp>

struct NegNineTarget
{
  int v;
  NegNineTarget(int, int, int, int, int, int, int, int, int) : v(0) {}
};

typedef cxx14::typelist<
    int, cxx14::typelist<
             int, cxx14::typelist<
                      int, cxx14::typelist<
                               int, cxx14::typelist<
                                        int, cxx14::typelist<
                                                 int, cxx14::typelist<
                                                          int, cxx14::typelist<
                                                                   int,
                                                                   cxx14::typelist<
                                                                       int> > > > > > > > >
    nine;

int main()
{
  // NEG-EXPECT: (incomplete|no member|invalid use|implicit instantiation|no matching)
  // NEG-LINE: 9 元类型表的 construct 无特化，必须编译失败
  cxx14::variadic::construct<NegNineTarget, nine>::apply(1, 2, 3, 4, 5, 6, 7,
                                                         8, 9);
  return 0;
}
