/* variadic_bug_tuple_ref_test.cpp —— BUG-4 回归：cxx14::tuple（两元素，
   供 unique_ptr 的 `tuple<pointer, deleter>` 使用）对引用/数组/函数类型
   成员的构造与 get 支持。

   背景（缺陷）
     tuple 的构造函数写成 `tuple(const T1&, const T2&)`，引用成员
     （tuple<int&, int&>）在 GCC 上触发非法的“引用的引用”直接编译失败；
     即便绕过构造，get<I>() 的返回类型 `tuple_element<I>::type&` 对引用
     成员也会形成 `int& &`（C++98 非法），GCC 报 no matching function，
     Clang 只是宽进。unique_ptr 的 reference deleter 走 reference_wrapper
     存储未触发，但 tuple<int&, ...> 属于公开可实例化的边界用例。

   修复
     * 构造形参：detail::tuple_param<Ai>::type（值 -> const&，引用 -> Ai，
       函数类型 -> R(&)(...)）；
     * get 返回类型：detail::tuple_ref / tuple_cref（引用成员按引用折叠
       返回 Ai，const tuple 对引用成员仍返回 Ai，与标准 tuple_element 的
       add_const 规则一致）。

   覆盖
     * tuple<int&, int&>：构造、地址指向原对象、写入穿透、swap；
     * tuple<const int, int&>：const 成员读取；
     * tuple<int Mem::*, int>（函数类型不能作数据成员；数组成员可声明但
       C++ 数组不可复制，无法从数组值构造，均不在 tuple 覆盖范围内）；
     * 嵌套 tuple；const tuple 的 get 返回 const&；
     * 默认构造不因成员不可默认构造而被实例化（模板惰性）。 */

#include <cxx14/cxx14.hpp>

#include <cstdio>

#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);          \
          return 1;                                                            \
        }                                                                      \
    }                                                                          \
  while (0)

#define SA(id, expr) typedef char cxx14_bug_sa_##id[(expr) ? 1 : -1]

struct Mem
{
  int m;
};

namespace
{

struct NoDefault
{
  explicit NoDefault(int) {}
};

} // namespace

/* 只声明、不实例化默认构造：成员不可默认构造不应影响 tuple 类型本身。 */
typedef cxx14::tuple<NoDefault *, NoDefault> tuple_nodefault;

int
main()
{
  /* 1) 引用成员：构造、地址、写入穿透（get 返回 int&，能直接写回原对象） */
  {
    int x = 3;
    int y = 4;
    cxx14::tuple<int &, int &> t(x, y);
    CHECK(&cxx14::get<0>(t) == &x);
    CHECK(&cxx14::get<1>(t) == &y);
    cxx14::get<0>(t) = 9;
    CHECK(x == 9);
  }

  /* 2) const 成员 + 引用成员混搭 */
  {
    int y = 5;
    cxx14::tuple<const int, int &> t(11, y);
    CHECK(cxx14::get<0>(t) == 11);
    cxx14::get<1>(t) = 6;
    CHECK(y == 6);
  }

  /* 5) 成员指针成员 + 顶层 const 转发 */
  {
    int Mem::*pm = &Mem::m;
    cxx14::tuple<int Mem::*, int> t(pm, 1);
    Mem obj;
    obj.*cxx14::get<0>(t) = 42;
    CHECK(obj.m == 42);
  }

  /* 6) 嵌套 tuple + const get 返回 const 引用 */
  {
    typedef cxx14::tuple<int, char> inner;
    cxx14::tuple<inner, double> t(inner(1, 'a'), 2.5);
    CHECK(cxx14::get<0>(cxx14::get<0>(t)) == 1);

    const cxx14::tuple<int, char> ct(3, 'b');
    const int &cr = cxx14::get<0>(ct);
    CHECK(cr == 3);
  }

  /* 7) swap：值成员交换 */
  {
    cxx14::tuple<int, char> a(1, 'x');
    cxx14::tuple<int, char> b(2, 'y');
    cxx14::swap(a, b);
    CHECK(cxx14::get<0>(a) == 2 && cxx14::get<1>(a) == 'y');
    CHECK(cxx14::get<0>(b) == 1 && cxx14::get<1>(b) == 'x');
  }

  /* 8) 引用成员的 swap：交换的是被引用对象的值（C++ 不能重绑引用） */
  {
    int x = 1;
    int y = 2;
    cxx14::tuple<int &, int &> a(x, y);
    cxx14::tuple<int &, int &> b(y, x);
    cxx14::swap(a, b);
    // W1：tuple 改为 GCC<std::tuple> 语义——逐元素 swap（引用元素即交换被引用
    // 对象的值，顺序执行）；旧两元素实现是“先缓存再赋值”，结果不同。按 GCC 语义，
    // 交换前 a 引用 (x,y)、b 引用 (y,x)：swap(x,y) 后 x=2,y=1；再 swap(y,x)
    // 后 x=1,y=2。
    CHECK(x == 1 && y == 2);
  }

  std::printf("variadic_bug_tuple_ref_test: all checks passed\n");
  return 0;
}
