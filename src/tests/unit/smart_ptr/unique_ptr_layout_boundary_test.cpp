// ===========================================================================
// src/tests/unit/smart_ptr/unique_ptr_layout_boundary_test.cpp
//
// D11 收敛回归：unique_ptr 主模板/数组特化抽出共用存储 helper
// （unique_ptr_detail::_Unique_ptr_ops）后：
//   * 布局不变：helper 不引入任何数据成员，sizeof/对齐/成员偏移与“指针 +
//     删除器”存储逐字一致（空删除器 EBO 仍为指针大小）；
//   * 转换构造/转换赋值/移动赋值/析构语义不变：源置空、旧指针恰好删除一次；
//   * 引用删除器（_Ref_tuple 引用存储）的 get/release/swap/移动赋值路径；
//   * 删除器转换抛出时源对象仍持有指针（数组特化复用同一 helper 的路径）。
//
// 编译（C++98，与 CMake 测试目标同口径）：
//   g++ -std=c++98 -Wall -Wextra -I src/include <本文件>
// ===========================================================================

#include <gtest/gtest.h>

#include <cstddef>

#include <cxx14/smart_ptr/smart_ptr.hpp>
#include <cxx14/tuple/tuple.hpp>

namespace up_layout_boundary
{

struct boom
{
};

struct base
{
  static long live;

  base() { ++live; }
  virtual ~base() { --live; }
};

long base::live = 0;

struct derived : base
{
  static long derived_live;

  derived() { ++derived_live; }
  ~derived() { --derived_live; }
};

long derived::derived_live = 0;

// 空（无状态）删除器：EBO 后 unique_ptr 仍为指针大小。
struct del_count
{
  static long calls;

  void operator()(int *__p) const
  {
    ++calls;
    delete __p;
  }
};

long del_count::calls = 0;

// 有状态删除器：验证“指针在前、删除器紧随其后”，helper 没有插到 _M_t 前面。
struct del_state
{
  int state;

  explicit del_state(int __s = 0) : state(__s) {}

  template <typename _Tp>
  void operator()(_Tp *__p) const
  {
    delete __p;
  }
};

// 引用删除器：存储走 _Ref_tuple（引用成员），get_deleter() 返回原对象引用。
struct del_ref
{
  static long calls;

  void operator()(int *__p) const
  {
    ++calls;
    delete __p;
  }
};

long del_ref::calls = 0;

// 数组删除器（计数）：数组特化的转换构造/赋值路径。
struct del_arr
{
  static long calls;

  template <typename _Tp>
  void operator()(_Tp *__p) const
  {
    ++calls;
    delete[] __p;
  }
};

long del_arr::calls = 0;

// 删除器拷贝/赋值抛出：注入转换构造、转换赋值的异常路径（单对象）。
struct del_throwing
{
  del_throwing() {}

  del_throwing(const del_throwing &) { throw boom(); }

  del_throwing &operator=(const del_throwing &)
  {
    throw boom();
    return *this;
  }

  void operator()(int *__p) const { delete __p; }
};

// 删除器拷贝/赋值抛出：数组版本（delete[]）。
struct del_throwing_arr
{
  del_throwing_arr() {}

  del_throwing_arr(const del_throwing_arr &) { throw boom(); }

  del_throwing_arr &operator=(const del_throwing_arr &)
  {
    throw boom();
    return *this;
  }

  template <typename _Tp>
  void operator()(_Tp *__p) const
  {
    delete[] __p;
  }
};

// ---------------------------------------------------------------------------
// 1) 布局：helper 无数据成员，sizeof/对齐/偏移不变
// ---------------------------------------------------------------------------
TEST(UniquePtrLayoutBoundary, storage_layout_unchanged)
{
  // 空删除器：EBO 后与裸指针同大小（主模板 + 数组特化）
  EXPECT_TRUE(sizeof(cxx14::unique_ptr<int>) == sizeof(int *));
  EXPECT_TRUE(sizeof(cxx14::unique_ptr<int[]>) == sizeof(int *));
  EXPECT_TRUE(sizeof(cxx14::unique_ptr<int, del_count>) == sizeof(int *));
  EXPECT_TRUE(sizeof(cxx14::unique_ptr<base>) == sizeof(base *));

  typedef cxx14::unique_ptr<int> plain_ptr;
  typedef cxx14::unique_ptr<int[]> plain_arr_ptr;
  typedef cxx14::unique_ptr<int, del_count> empty_del_ptr;
  EXPECT_TRUE(CXX14_ALIGNOF(plain_ptr) == CXX14_ALIGNOF(int *));
  EXPECT_TRUE(CXX14_ALIGNOF(plain_arr_ptr) == CXX14_ALIGNOF(int *));
  EXPECT_TRUE(CXX14_ALIGNOF(empty_del_ptr) == CXX14_ALIGNOF(int *));

  // 有状态删除器：存储与 cxx14::tuple<pointer, deleter> 逐字同布局
  // （helper 未在 _M_t 之外引入任何数据成员）
  typedef cxx14::unique_ptr<int, del_state> stateful_ptr;
  typedef cxx14::tuple<int *, del_state> storage_tuple;
  EXPECT_TRUE(CXX14_ALIGNOF(stateful_ptr) == CXX14_ALIGNOF(int *));
  EXPECT_TRUE(sizeof(stateful_ptr) == sizeof(storage_tuple));
  EXPECT_TRUE(CXX14_ALIGNOF(stateful_ptr) == CXX14_ALIGNOF(storage_tuple));

  del_state d(7);
  stateful_ptr p(new int(3), d);
  storage_tuple t(static_cast<int *>(0), del_state(1));
  // 偏移用「指针→size_t 地址」后相减计算：同一对象的两个子对象之间做指针
  // 相减不是合法指针算术（clang-analyzer PointerSub 判 UB），转成整型地址
  // 后相减只依赖实现定义的对象地址，无 UB。
  const std::size_t up_off =
      reinterpret_cast<std::size_t>(&p.get_deleter()) -
      reinterpret_cast<std::size_t>(&p);
  const std::size_t tup_off =
      reinterpret_cast<std::size_t>(&cxx14::get<1>(t)) -
      reinterpret_cast<std::size_t>(&t);
  EXPECT_TRUE(up_off == tup_off);
  EXPECT_TRUE(p.get_deleter().state == 7);
  EXPECT_TRUE(*p == 3);
}

// ---------------------------------------------------------------------------
// 2) 转换构造/转换赋值/移动赋值/析构边界
// ---------------------------------------------------------------------------
TEST(UniquePtrLayoutBoundary, conversion_move_boundary)
{
  base::live = 0;
  derived::derived_live = 0;
  {
    cxx14::unique_ptr<derived> d(new derived());
    EXPECT_TRUE(base::live == 1);

    cxx14::unique_ptr<base> b(cxx14::move(d)); // 转换移动构造
    EXPECT_TRUE(d.get() == 0);
    EXPECT_TRUE(b.get() != 0);
    EXPECT_TRUE(base::live == 1);

    cxx14::unique_ptr<derived> d2(new derived());
    b = cxx14::move(d2); // 转换移动赋值：先删除目标旧指针，再接管
    EXPECT_TRUE(d2.get() == 0);
    EXPECT_TRUE(base::live == 1);

    cxx14::unique_ptr<base> empty;
    b = cxx14::move(empty); // 从空源移动赋值
    EXPECT_TRUE(b.get() == 0);
    EXPECT_TRUE(base::live == 0);

    cxx14::unique_ptr<base> b2(new derived());
    cxx14::unique_ptr<base> b3;
    b3.swap(b2); // 交换边界：空/非空
    EXPECT_TRUE(b2.get() == 0 && b3.get() != 0);
    b3.reset();
    EXPECT_TRUE(b3.get() == 0 && base::live == 0);

    cxx14::unique_ptr<base> b4(new derived());
    base *raw = b4.release();
    EXPECT_TRUE(b4.get() == 0);
    delete raw; // release 后由调用方释放
    EXPECT_TRUE(base::live == 0);
  }
  EXPECT_TRUE(base::live == 0);
  EXPECT_TRUE(derived::derived_live == 0);
}

// ---------------------------------------------------------------------------
// 3) 数组特化：转换构造/转换赋值 + 数组删除器计数
// ---------------------------------------------------------------------------
TEST(UniquePtrLayoutBoundary, array_conversion_and_delete_count)
{
  del_arr::calls = 0;
  {
    cxx14::unique_ptr<int[], del_arr> a(new int[3]);
    EXPECT_TRUE(a.get() != 0);

    cxx14::unique_ptr<const int[], del_arr> c(cxx14::move(a)); // 数组转换构造
    EXPECT_TRUE(a.get() == 0 && c.get() != 0);

    cxx14::unique_ptr<const int[], del_arr> d(new int[1]);
    cxx14::unique_ptr<int[], del_arr> b(new int[2]);
    d = cxx14::move(b); // 数组转换赋值：d 的旧数组先 delete[]，再接管
    EXPECT_TRUE(b.get() == 0 && d.get() != 0);
    EXPECT_TRUE(del_arr::calls == 1);
  }
  // c 析构删 1 次；d 赋值时删 d 旧数组 1 次；d 析构删接管的 b 数组 1 次
  EXPECT_TRUE(del_arr::calls == 3);
}

// ---------------------------------------------------------------------------
// 4) 引用删除器：helper 对 _Ref_tuple（引用存储）的 get/release/移动/交换
// ---------------------------------------------------------------------------
TEST(UniquePtrLayoutBoundary, reference_deleter_storage_ops)
{
  del_ref::calls = 0;
  del_ref d;
  {
    cxx14::unique_ptr<int, del_ref &> p(new int(1), d);
    EXPECT_TRUE(*p == 1);
    EXPECT_TRUE(&p.get_deleter() == &d); // 引用删除器不拷贝

    cxx14::unique_ptr<int, del_ref &> q(cxx14::move(p)); // 引用存储移动构造
    EXPECT_TRUE(p.get() == 0 && q.get() != 0);

    cxx14::unique_ptr<int, del_ref &> r(new int(2), d);
    q = cxx14::move(r); // 移动赋值：q 的旧指针恰好删除一次
    EXPECT_TRUE(del_ref::calls == 1);
    EXPECT_TRUE(r.get() == 0 && *q == 2);

    cxx14::unique_ptr<int, del_ref &> s(new int(3), d);
    q.swap(s);
    EXPECT_TRUE(*q == 3 && *s == 2);

    int *raw = q.release();
    EXPECT_TRUE(q.get() == 0);
    delete raw; // release 后调用方释放，不再走删除器
  }
  // r 接管前删 q 的旧指针 1 次 + s 析构删 1 次
  EXPECT_TRUE(del_ref::calls == 2);
}

// ---------------------------------------------------------------------------
// 5) 删除器转换抛出：源对象仍持有指针（数组特化复用同一 helper）
// ---------------------------------------------------------------------------
TEST(UniquePtrLayoutBoundary, throwing_deleter_conversion_keeps_source)
{
  // 单对象：删除器拷贝构造抛出 → 源未被改动
  {
    int *raw = new int(5);
    cxx14::unique_ptr<int, del_throwing> src(raw);
    bool threw = false;
    try
      {
        cxx14::unique_ptr<int, del_throwing> dst(cxx14::move(src));
      }
    catch (const boom &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    int *kept = src.release();
    EXPECT_TRUE(kept == raw);
    delete kept;
  }

  // 数组特化：_Ops::adopt 路径同主模板（删除器转换抛出时源未动）
  {
    int *raw = new int[2];
    // 数组裸指针构造会拷贝 deleter_type()（该删除器拷贝即抛），故用
    // 默认构造 + reset 准备源对象，专测“转换构造的删除器拷贝阶段”。
    cxx14::unique_ptr<int[], del_throwing_arr> src;
    src.reset(raw);
    bool threw = false;
    try
      {
        cxx14::unique_ptr<const int[], del_throwing_arr> dst(
            cxx14::move(src));
      }
    catch (const boom &)
      {
        threw = true;
      }
    EXPECT_TRUE(threw);
    int *kept = src.release();
    EXPECT_TRUE(kept == raw);
    delete[] kept;
  }
}

} // namespace up_layout_boundary
