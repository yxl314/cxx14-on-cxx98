// ===========================================================================
// src/tests/unit/variadic/oracle/variadic_oracle_stdref.cpp
//
// oracle 参考侧：-std=c++14 编译，用**真正的可变参数模板**表达同一构造语义
// （new T(args...) / placement new），与 C++98 侧 variadic::construct 的结果
// 逐项比对。转发形态镜像为 `A&...`：
//   * 值实参 → 目标按值形参（与 cxx14 const A& 同样一次拷贝）；
//   * 引用实参 → A&（写穿一致）；
//   * 数组 → A 推导为数组类型，形参 int(&)[N]；
//   * 函数 → A 推导为函数类型，形参 R(&)(...)。
// 不涉及 tag/移动载体（C++14 语义不同，属 C++98 载体 B 类边界，仅单元测试）。
// ===========================================================================
#include <cstddef>
#include <new>

#include "variadic_oracle_targets.hpp"


namespace
{

template <class T, class... A>
T *direct_new(A &... a)
{
  return new T(a...);
}

template <class T, class... A>
T *direct_place(void *storage, A &... a)
{
  return new (storage) T(a...);
}

int __add2(int a, int b) { return a + b; }

int pack_target(const vtest::variadic_target *p)
{
  return p->arity * 1000 + p->sum;
}

} // namespace

extern "C" int vstd_arity0()
{
  int *p = new int(0);
  delete p;
  vtest::variadic_target *t = direct_new<vtest::variadic_target>();
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vstd_arity1()
{
  int a1 = 1;
  vtest::variadic_target *t = direct_new<vtest::variadic_target>(a1);
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vstd_arity2()
{
  int a1 = 1, a2 = 2;
  vtest::variadic_target *t = direct_new<vtest::variadic_target>(a1, a2);
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vstd_arity3()
{
  int a1 = 1, a2 = 2, a3 = 3;
  vtest::variadic_target *t = direct_new<vtest::variadic_target>(a1, a2, a3);
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vstd_arity8()
{
  int a1 = 1, a2 = 2, a3 = 3, a4 = 4, a5 = 5, a6 = 6, a7 = 7, a8 = 8;
  vtest::variadic_target *t = direct_new<vtest::variadic_target>(
      a1, a2, a3, a4, a5, a6, a7, a8);
  const int r = pack_target(t);
  delete t;
  return r;
}

extern "C" int vstd_mixed4()
{
  int i = 7;
  char c = 'x';
  const char *s = "hi";
  bool f = true;
  vtest::mixed_target *t =
      direct_new<vtest::mixed_target>(i, c, s, f);
  const int r = t->i * 100 + static_cast<int>(t->c) + (t->f ? 1 : 0) +
                static_cast<int>(t->s[0]);
  delete t;
  return r;
}

extern "C" int vstd_copy_count_1()
{
  vtest::counted c(5);
  vtest::counted::copies = 0;
  vtest::counted_holder *t = direct_new<vtest::counted_holder>(c);
  const int r = vtest::counted::copies * 100 + t->value.v;
  delete t;
  return r;
}

extern "C" int vstd_copy_count_2()
{
  vtest::counted c(5);
  int extra = 3;
  vtest::counted::copies = 0;
  vtest::counted_holder *t =
      direct_new<vtest::counted_holder>(c, extra);
  const int r = vtest::counted::copies * 100 + t->value.v;
  delete t;
  return r;
}

extern "C" int vstd_ref_write_through()
{
  int x = 10;
  vtest::ref_writer *w = direct_new<vtest::ref_writer>(x);
  w->bump();
  const int r = x;
  delete w;
  return r;
}

extern "C" int vstd_array_bind()
{
  int arr[3] = {4, 5, 6};
  vtest::array_reader *t = direct_new<vtest::array_reader>(arr);
  const int r = (t->addr == &arr[0] ? 1000 : 0) + t->sum() * 10 + t->first;
  delete t;
  return r;
}

extern "C" int vstd_function_bind()
{
  vtest::fn_user *t = direct_new<vtest::fn_user>(__add2);
  const int r = t->call(4, 5);
  delete t;
  return r;
}

extern "C" int vstd_in_place()
{
  vtest::storage<vtest::variadic_target> store;
  int a1 = 2, a2 = 3;
  vtest::variadic_target *t = direct_place<vtest::variadic_target>(&store, a1,
                                                                   a2);
  const int r = pack_target(t) + ((void *)t == (void *)&store ? 100000 : 0);
  t->~variadic_target();
  return r;
}

extern "C" int vstd_const_ref_holder()
{
  const vtest::counted c(9);
  vtest::counted::copies = 0;
  vtest::counted_holder *t = direct_new<vtest::counted_holder>(c);
  const int r = vtest::counted::copies * 100 + t->value.v;
  delete t;
  return r;
}
