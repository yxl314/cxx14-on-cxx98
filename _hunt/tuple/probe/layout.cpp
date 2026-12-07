// layout.cpp —— tuple 布局差分（sizeof/对齐；EBO、嵌套、引用/const 元素、pair 互操作）
// 同源码两次编译：-std=c++14（std 参考侧）vs -std=c++98（cxx14 被测侧），diff。
#include <cstdio>
#include <cstddef>

#ifdef REF_SIDE
#include <tuple>
#include <utility>
namespace NS = std;
#else
#include <cxx14/container/container.hpp>
#include <cxx14/tuple/tuple.hpp>
namespace NS = cxx14;
#endif

struct Empty {};
struct Empty2 {};
struct NT { int v; NT(int x = 0) : v(x) {} };
struct Big { char c[13]; };

template <typename T>
struct AlignOf { char c; T t; };

template <typename T>
static void show(const char *__tag)
{
  printf("%-46s sizeof=%-3zu align=%-3zu\n", __tag, sizeof(T),
         sizeof(AlignOf<T>) - sizeof(T));
}

#define SHOW(...) show<__VA_ARGS__>(#__VA_ARGS__)

int main()
{
  // 基础元数
  SHOW(NS::tuple<>);
  SHOW(NS::tuple<int>);
  SHOW(NS::tuple<int, int>);
  SHOW(NS::tuple<char, int, double>);
  SHOW(NS::tuple<char, short, int, long, float, double>);
  SHOW(NS::tuple<int, int, int, int, int, int, int, int>);
  // EBO
  SHOW(NS::tuple<Empty>);
  SHOW(NS::tuple<Empty, int>);
  SHOW(NS::tuple<int, Empty>);
  SHOW(NS::tuple<Empty, Empty2>);
  SHOW(NS::tuple<Empty, Empty, Empty>);
  SHOW(NS::tuple<Empty, char, Empty, int>);
  SHOW(NS::tuple<Empty, int, Empty, int, Empty>);
  SHOW(NS::tuple<Empty, NT>);
  // 对齐/大对象
  SHOW(NS::tuple<Big>);
  SHOW(NS::tuple<char, Big, char>);
  SHOW(NS::tuple<double, char>);
  SHOW(NS::tuple<char, double>);
  // 引用/const 元素
  SHOW(NS::tuple<int &>);
  SHOW(NS::tuple<int &, int &>);
  SHOW(NS::tuple<const int &>);
  SHOW(NS::tuple<int &, char>);
  SHOW(NS::tuple<const int>);
  // 嵌套
  SHOW(NS::tuple<NS::tuple<>, int>);
  SHOW(NS::tuple<NS::tuple<int>, int>);
  SHOW(NS::tuple<NS::tuple<int, char>, double>);
  SHOW(NS::tuple<NS::tuple<int, char>, NS::tuple<double>, Empty>);
  // 指针/函数指针
  SHOW(NS::tuple<int *, int **>);
  SHOW(NS::tuple<void (*)(), int>);
  // pair 互操作（utility 模块）
  SHOW(NS::pair<int, char>);
  SHOW(NS::pair<NS::tuple<int, int>, double>);
  SHOW(NS::pair<Empty, Empty>);
  // 成员偏移（tuple 非 standard-layout，用 pair 的 public 成员做跨侧对照）
  typedef NS::pair<int, char> P1;
  typedef NS::pair<Empty2, char> P2;
  printf("pair<int,char> offsets: %zu %zu\n", offsetof(P1, first),
         offsetof(P1, second));
  printf("pair<Empty2,char> offsets: %zu %zu\n", offsetof(P2, first),
         offsetof(P2, second));
  return 0;
}
