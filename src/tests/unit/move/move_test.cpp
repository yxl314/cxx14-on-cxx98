// ===========================================================================
// src/tests/move_test.cpp —— cxx14/move/move.hpp 的自测（纯 C++98）
//
// 覆盖：
//   * tag 基础与幂等（move(move(x))、在“移动构造”里转调基类/成员的形态）；
//   * 移动构造 / 移动赋值（映射自 C++14 的 T(T&&) / operator=(T&&)）；
//   * rvalue 载体：工厂返回值 + 直接初始化、未消费时自动回收、复制即转移、
//     赋值即转移、release()；
//   * 自移动（自移动赋值、载体自赋值）不破坏目标对象；
//   * 不可拷贝类型也能穿过载体返回（载体的存在意义）；
//   * is_tag / is_rvalue 判定 trait；
//   * move 六入口：① 平凡类型（返回副本，源不变）、⑤ 数组（四 cv no-op）、
//     ④ rvalue 载体 -> tag（零副作用，转移推迟到消费）；
//   * move 的 const/volatile 左值降级（C++14 std::move 能力对齐）：
//     const T& 降级返回 const T&、volatile T& 降级返回 volatile T&（no-op）；
//   * tag 是“借用凭证”不是普通值：拷贝 tag 只复制凭证、不移动被标记对象；
//   * 派生类移动构造按基类子对象重新打标（兼容说明 §4.3 约定 4 的本库形态）；
//   * B 边界：tag 传给 std 容器入口时仍是“移动构造临时 + 容器拷贝”，
//     跨 std 边界只能拷贝（本库不向 std 注入移动重载）；
//   * 泄漏总检查（对象计数 + 缓冲分配/释放计数）。
//
// 负向用例（const 左值 / 字面量 / 载体拷贝初始化）**故意不放进本 TU**，
// 否则整份自测无法通过编译；见文件末尾注释，仓库外临时文件用于人工验证。
//
// 编译：
//   g++ -std=c++98 -Wall -Wextra -pedantic -I src/include
//   src/tests/move_test.cpp -o /tmp/mv /tmp/mv
// ===========================================================================

#include <gtest/gtest.h>
#include <cxx14/move/move.hpp>
#include <cstdio>
#include <vector>

namespace
{

int g_failures = 0;


// ---------------------------------------------------------------------------
// 计数器：用于验证载体析构回收、移动后不重复释放（无泄漏、无双删）。
// ---------------------------------------------------------------------------
int g_obj_live = 0; // 存活的 Buffer 对象数
int g_buf_new = 0;  // new int 的次数（每个 Buffer 一份缓冲）
int g_buf_free = 0; // delete int 的次数

// 模拟一个“拥有资源”的类型：C++14 里它有拷贝构造 + 移动构造。
class Buffer
{
public:
  explicit Buffer(int v) : _M_p(new int(v))
  {
    ++g_obj_live;
    ++g_buf_new;
  }

  // 普通拷贝构造（C++14: Buffer(const Buffer&)）
  Buffer(const Buffer &o) : _M_p(new int(*o._M_p))
  {
    ++g_obj_live;
    ++g_buf_new;
  }

  // 对应 C++14 的 Buffer(Buffer&& o)：窃取缓冲，把源置空。
  // 形参形状 const cxx14::tag<Buffer>& 就是后续移植 GCC 源码时要写的形态，
  // 它能被 cxx14::move(x) 和 cxx14::rvalue<Buffer> 载体直接调用。
  Buffer(const cxx14::tag<Buffer> &o) : _M_p(o.get()._M_p)
  {
    o.get()._M_p = 0; // 移动后源对象有效但内容未指定
    ++g_obj_live;
  }

  Buffer &
  operator=(const Buffer &o)
  {
    if (this != &o)
      {
        int *np = new int(*o._M_p);
        delete _M_p;
        _M_p = np;
        ++g_buf_new;
      }
    return *this;
  }

  // 对应 C++14 的 Buffer& operator=(Buffer&&)
  Buffer &
  operator=(const cxx14::tag<Buffer> &o)
  {
    if (this != &o.get()) // 自移动：保持有效
      {
        delete _M_p;
        _M_p = o.get()._M_p; // 窃取源缓冲
        o.get()._M_p = 0;    // 源对象置空
        ++g_buf_free;
      }
    return *this;
  }

  ~Buffer()
  {
    if (_M_p)
      {
        delete _M_p;
        ++g_buf_free;
      }
    --g_obj_live;
  }

  bool
  empty() const
  {
    return _M_p == 0;
  }
  int
  value() const
  {
    return _M_p ? *_M_p : -1;
  }

private:
  int *_M_p;
};

// 读取一个 tag（不窃取），用于验证“函数形参 const tag<T>&”的调用点形状。
int
peek(const cxx14::tag<Buffer> &t)
{
  return t.get().value();
}

// 模拟 GCC 源码里“移动构造里再 std::move 转调”的写法：
//   shared_ptr(shared_ptr&& r) : __shared_ptr(std::move(r))
// 改造后：形参是 const tag<T>&，内部再 cxx14::move(形参) —— 必须幂等可用。
int
forward_peek(const cxx14::tag<Buffer> &t)
{
  return peek(cxx14::move(t));
}

// 载体工厂：按值返回一个 Buffer。返回载体只搬指针，不拷贝 Buffer。
cxx14::rvalue<Buffer>
make_buffer(int v)
{
  // 载体必须直接初始化（rvalue(T*) 是 explicit）。
  return cxx14::rvalue<Buffer>(new Buffer(v));
}

// ---------------------------------------------------------------------------
// 不可拷贝类型：验证“载体不需要 T 可拷贝”这个核心用途。
// ---------------------------------------------------------------------------
int g_nc_live = 0;

class NonCopyable
{
public:
  explicit NonCopyable(int v) : _M_v(v) { ++g_nc_live; }

  // 对应 NonCopyable(NonCopyable&&)
  NonCopyable(const cxx14::tag<NonCopyable> &o) : _M_v(o.get()._M_v)
  {
    o.get()._M_v = -1; // 源有效但内容未指定
    ++g_nc_live;
  }

  NonCopyable &
  operator=(const cxx14::tag<NonCopyable> &o)
  {
    if (this != &o.get())
      {
        _M_v = o.get()._M_v;
        o.get()._M_v = -1;
      }
    return *this;
  }

  ~NonCopyable() { --g_nc_live; }

  int
  value() const
  {
    return _M_v;
  }

private:
  // 纯 C++98 的“不可拷贝”：只声明不定义。
  NonCopyable(const NonCopyable &);
  NonCopyable &operator=(const NonCopyable &);

  int _M_v;
};

cxx14::rvalue<NonCopyable>
make_noncopyable(int v)
{
  return cxx14::rvalue<NonCopyable>(new NonCopyable(v));
}

// ---------------------------------------------------------------------------
// 派生类移动构造：C++98 下 tag<Derived> 不能跨类型转成 tag<Base>（本头已知
// 局限），派生类要把基类子对象重新打标后再交给基类的 tag 移动构造：
//     Base(cxx14::move(static_cast<Base&>(o.get())))
// 兼容说明 §4.3 约定 4 的 `base(cxx14::tag<base>(o))` 形态在本库不成立。
// ---------------------------------------------------------------------------
class DBase
{
public:
  explicit DBase(int v) : _M_v(v) { }

  DBase(const DBase &o) : _M_v(o._M_v) { }

  DBase(const cxx14::tag<DBase> &o) : _M_v(o.get()._M_v)
  {
    o.get()._M_v = -1; // 源“有效但内容未指定”
  }

  int
  value() const
  {
    return _M_v;
  }

private:
  int _M_v;
};

class DDerived : public DBase
{
public:
  explicit DDerived(int v) : DBase(v), _M_q(v + 1) { }

  DDerived(const DDerived &o) : DBase(o), _M_q(o._M_q) { }

  // 对应 C++14 的 DDerived(DDerived&& o) : DBase(std::move(o)), _M_q(o._M_q)
  DDerived(const cxx14::tag<DDerived> &o)
    : DBase(cxx14::move(static_cast<DBase &>(o.get()))), _M_q(o.get()._M_q)
  {
    o.get()._M_q = -1;
  }

  int
  q() const
  {
    return _M_q;
  }

private:
  int _M_q;
};

} // namespace


TEST(Move, main_cases)
{

  // ---- 1) tag 基础：move(T&) 产生标记；move(tag) 幂等 -----------------
  {
    Buffer a(11);
    cxx14::tag<Buffer> t1 = cxx14::move(a);
    EXPECT_TRUE(&t1.get() == &a);
    EXPECT_TRUE(t1.get().value() == 11);
    EXPECT_TRUE(peek(cxx14::move(a)) == 11);
    EXPECT_TRUE(forward_peek(cxx14::move(a)) == 11);

    // move(tag) 幂等：返回的是同一个 tag<T>，仍指向同一个对象，不复制对象。
    cxx14::tag<Buffer> t2 = cxx14::move(t1);
    EXPECT_TRUE(&t2.get() == &a);

    // 链式幂等：move(move(t2)) 仍是 tag<Buffer>，不会被推成 tag<tag<Buffer> >。
    cxx14::tag<Buffer> t3 = cxx14::move(cxx14::move(t2));
    EXPECT_TRUE(&t3.get() == &a);

    EXPECT_TRUE(g_obj_live == 1); // tag 不拥有对象，不新增 Buffer
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 2) 移动构造：T(const tag<T>&) 承接 cxx14::move(x) --------------
  {
    int live_before = g_obj_live;
    Buffer a(21);
    Buffer b(cxx14::move(a)); // 对应 Buffer y(Buffer&&)
    EXPECT_TRUE(b.value() == 21);
    EXPECT_TRUE(a.empty()); // 源“有效但内容未指定”（本实现置空）
    EXPECT_TRUE(g_obj_live == live_before + 2);

    // GCC 源码里也常见 “_Tp __tmp = std::move(__x);” 的拷贝初始化写法。
    Buffer c = cxx14::move(b);
    EXPECT_TRUE(c.value() == 21);
    EXPECT_TRUE(b.empty());
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 3) 移动赋值：operator=(const tag<T>&) --------------------------
  {
    Buffer a(31);
    Buffer b(32);
    int free_before = g_buf_free;
    b = cxx14::move(a); // 对应 b = std::move(a)
    EXPECT_TRUE(b.value() == 31);
    EXPECT_TRUE(a.empty());
    EXPECT_TRUE(g_buf_free == free_before + 1); // b 的旧缓冲被释放，无泄漏
  }
  EXPECT_TRUE(g_obj_live == 0);
  EXPECT_TRUE(g_buf_new == g_buf_free);

  // ---- 4) 自移动：不得破坏目标对象 ------------------------------------
  {
    Buffer a(41);
    Buffer &self = a;
    a = cxx14::move(self);  // 自移动赋值
    EXPECT_TRUE(a.value() == 41); // 本实现有自赋值守卫；契约只保证“有效”

    Buffer b(cxx14::move(a));
    Buffer &self_b = b;
    b = cxx14::move(self_b); // 再自移动一次
    EXPECT_TRUE(b.value() == 41);
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 5) 载体：工厂返回 + 直接初始化 + 未消费时自动回收 --------------
  {
    int live_before = g_obj_live;

    // 载体作为返回值直接初始化目标：堆壳在完整表达式结束时回收。
    Buffer a(make_buffer(51));
    EXPECT_TRUE(a.value() == 51);
    EXPECT_TRUE(g_obj_live == live_before + 1);

    // move(载体) 幂等后消费。
    Buffer b(cxx14::move(make_buffer(52)));
    EXPECT_TRUE(b.value() == 52);
    EXPECT_TRUE(g_obj_live == live_before + 2);
  }
  EXPECT_TRUE(g_obj_live == 0);

  // 载体未被消费：析构自动回收
  {
    int live_before = g_obj_live;
    {
      // 直接初始化（rvalue(T*) 是 explicit，不能写成 = new Buffer(...)）。
      cxx14::rvalue<Buffer> r(new Buffer(53));
      EXPECT_TRUE(r.get().value() == 53);
      EXPECT_TRUE(!r.empty());
      EXPECT_TRUE(g_obj_live == live_before + 1);
    }
    EXPECT_TRUE(g_obj_live == live_before); // 未消费，载体析构 delete 堆对象
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 6) 载体复制即转移 / 赋值即转移 / release -----------------------
  {
    int live_before = g_obj_live;
    {
      cxx14::rvalue<Buffer> r1(new Buffer(61));
      cxx14::rvalue<Buffer> r2(r1); // 复制即转移
      EXPECT_TRUE(r1.empty());
      EXPECT_TRUE(!r2.empty());
      EXPECT_TRUE(r2.get().value() == 61);
      EXPECT_TRUE(g_obj_live == live_before + 1); // 仍只有一个堆对象

      Buffer *raw = r2.release(); // 交出所有权
      EXPECT_TRUE(raw != 0);
      EXPECT_TRUE(r2.empty());
      EXPECT_TRUE(raw->value() == 61);
      delete raw;
      EXPECT_TRUE(g_obj_live == live_before); // 手工 delete 后归零
    }
    EXPECT_TRUE(g_obj_live == live_before);
  }
  EXPECT_TRUE(g_obj_live == 0);

  {
    int live_before = g_obj_live;
    {
      cxx14::rvalue<Buffer> r1(new Buffer(71));
      cxx14::rvalue<Buffer> r2(new Buffer(72));
      r2 = r1; // 赋值即转移：r2 旧对象被回收
      EXPECT_TRUE(r1.empty());
      EXPECT_TRUE(r2.get().value() == 71);
      EXPECT_TRUE(g_obj_live == live_before + 1);

      cxx14::rvalue<Buffer> &self = r2;
      r2 = self; // 载体自赋值：不得自删
      EXPECT_TRUE(!r2.empty());
      EXPECT_TRUE(r2.get().value() == 71);
    }
    EXPECT_TRUE(g_obj_live == live_before);
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 7) 不可拷贝类型：载体的存在意义（不依赖 T 的拷贝构造） ---------
  {
    int nc_before = g_nc_live;

    NonCopyable n(make_noncopyable(81)); // 从载体直接初始化
    EXPECT_TRUE(n.value() == 81);
    EXPECT_TRUE(g_nc_live == nc_before + 1);

    NonCopyable m(cxx14::move(n)); // 移动构造
    EXPECT_TRUE(m.value() == 81);
    EXPECT_TRUE(n.value() == -1); // 源有效但内容未指定
    EXPECT_TRUE(g_nc_live == nc_before + 2);

    NonCopyable &self = m;
    m = cxx14::move(self); // 自移动
    EXPECT_TRUE(m.value() == 81);

    NonCopyable k(82);
    k = cxx14::move(m); // 移动赋值
    EXPECT_TRUE(k.value() == 81);
    EXPECT_TRUE(m.value() == -1);
  }
  EXPECT_TRUE(g_nc_live == 0);

  // ---- 7.5) "存包装"形态：rvalue<T> r = cxx14::move(x) -----------------
  // 参考实现在 rvalue 上提供非 explicit 的 rvalue(const tag<T>&) 构造，
  // 使 copy-init 的存包装形态合法：载体自身可拷贝（拷贝=转移），
  // 因此最终那次"载体拷贝"不涉及 T 的拷贝构造（T 不可拷贝也能用）。
  {
    NonCopyable src(77);
    EXPECT_TRUE(src.value() == 77);
    EXPECT_TRUE(g_nc_live == 1);

    // copy-init：cxx14::move(src) 返回 tag<NonCopyable>，经非 explicit
    // 构造转成载体；随后载体再拷贝初始化 r（拷贝构造=转移）。
    cxx14::rvalue<NonCopyable> r = cxx14::move(src);
    EXPECT_TRUE(src.value() == -1); // 源已被窃取（内容未指定）
    EXPECT_TRUE(r.get().value() == 77);
    EXPECT_TRUE(g_nc_live == 2); // src + 载体内的对象

    // 载体 -> 目标对象：直接初始化消费（触发 tag 移动构造）
    NonCopyable dst(r);
    EXPECT_TRUE(dst.value() == 77);
    EXPECT_TRUE(g_nc_live == 3); // src + 载体内对象 + dst

    // 未消费的载体析构时回收自己持有的对象
    {
      cxx14::rvalue<NonCopyable> r2 = cxx14::move(dst);
      EXPECT_TRUE(dst.value() == -1);
      EXPECT_TRUE(r2.get().value() == 77);
    }
    // src + r 持有的"被搬空"对象 + dst：r2 析构回收了它持有的对象
    EXPECT_TRUE(g_nc_live == 3);
  }

  // ---- 8) 判定 trait ---------------------------------------------------
  {
    EXPECT_TRUE(cxx14::is_tag<cxx14::tag<int> >::value == 1);
    EXPECT_TRUE(cxx14::is_tag<cxx14::rvalue<int> >::value == 1);    // 载体 is-a tag
    EXPECT_TRUE(cxx14::is_tag<const cxx14::tag<int> >::value == 1); // 顶层 cv 被忽略
    EXPECT_TRUE(cxx14::is_tag<int>::value == 0);
    EXPECT_TRUE(cxx14::is_tag<int &>::value == 0);
    EXPECT_TRUE(cxx14::is_rvalue<cxx14::rvalue<int> >::value == 1);
    EXPECT_TRUE(cxx14::is_rvalue<cxx14::tag<int> >::value == 0);
    EXPECT_TRUE(cxx14::is_rvalue<int>::value == 0);
    EXPECT_TRUE(cxx14::is_rvalue<const cxx14::rvalue<int> >::value == 1);
  }

  // ---- 8.5) 六入口 ①：平凡类型 move = 拷贝（源不变） -------------------
  {
    int x = 91;
    int y = cxx14::move(x);
    EXPECT_TRUE(x == 91 && y == 91);

    double d = 2.5;
    double e = cxx14::move(d);
    EXPECT_TRUE(d == 2.5 && e == 2.5);

    int *p = &x;
    int *q = cxx14::move(p); // 指针也是平凡类型：拷贝指针值
    EXPECT_TRUE(p == q && q == &x);
  }

  // ---- 8.6) 六入口 ⑤：数组 move 是 no-op（四 cv 形态） -----------------
  {
    double arr[3] = { 1.0, 2.0, 3.0 };
    double (&ra)[3] = cxx14::move(arr);
    EXPECT_TRUE(&ra[0] == &arr[0] && ra[1] == 2.0);

    const double carr[2] = { 4.0, 5.0 };
    const double (&cra)[2] = cxx14::move(carr);
    EXPECT_TRUE(&cra[0] == &carr[0] && cra[1] == 5.0);

    volatile double varr[2] = { 6.0, 7.0 };
    volatile double (&vra)[2] = cxx14::move(varr);
    EXPECT_TRUE(&vra[0] == &varr[0]);

    const volatile double cvarr[2] = { 8.0, 9.0 };
    const volatile double (&cvra)[2] = cxx14::move(cvarr);
    EXPECT_TRUE(&cvra[0] == &cvarr[0]);
  }

  // ---- 8.7) 六入口 ④：rvalue<T> -> tag<T>（零副作用） -----------------
  {
    int live_before = g_obj_live;
    {
      cxx14::rvalue<Buffer> r(new Buffer(93));
      cxx14::tag<Buffer> t = cxx14::move(r); // ④：只返回基类标记
      EXPECT_TRUE(&t.get() == &r.get());           // 仍指向载体内同一个对象
      EXPECT_TRUE(r.get().value() == 93);          // move 本身不窃取
      Buffer dst(t);                         // 消费时才窃取
      EXPECT_TRUE(dst.value() == 93);
      EXPECT_TRUE(r.get().empty());               // 载体内对象已被搬空
      EXPECT_TRUE(g_obj_live == live_before + 2); // dst + 载体内的空壳对象
    }
    EXPECT_TRUE(g_obj_live == live_before); // 载体析构回收空壳

    // 载体临时量经 move() 再消费（与直接消费载体等价）
    Buffer dst2(cxx14::move(make_buffer(94)));
    EXPECT_TRUE(dst2.value() == 94);
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 8.8) move 的 const 左值降级：返回 const T&，消费端走拷贝 ----------
  {
    Buffer b(95);
    const Buffer &cb = b;
    const Buffer &cr = cxx14::move(cb); // 降级：不窃取、不复制
    EXPECT_TRUE(&cr == &cb);
    Buffer d(cxx14::move(cb)); // 消费：拷贝构造（源不变）
    EXPECT_TRUE(d.value() == 95 && cb.value() == 95);

    const int ci = 96;
    const int &cir = cxx14::move(ci); // 平凡 const 同样降级为引用
    EXPECT_TRUE(&cir == &ci);
    int iv(cxx14::move(ci)); // 消费：读引用拷贝
    EXPECT_TRUE(iv == 96 && ci == 96);
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 8.9) move 的 volatile 左值降级：返回 volatile T&（no-op） --------
  {
    Buffer b(97);
    volatile Buffer &vb = b;
    volatile Buffer &vr = cxx14::move(vb); // 降级：同址 no-op
    EXPECT_TRUE(&vr == &b);
    EXPECT_TRUE(b.value() == 97);
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 8.10) tag 是借用凭证：拷贝 tag 不触发移动 ------------------------
  {
    int live_before = g_obj_live;
    Buffer a(98);
    cxx14::tag<Buffer> t1 = cxx14::move(a);
    cxx14::tag<Buffer> t2 = t1;   // copy-init 拷贝标记
    cxx14::tag<Buffer> t3(t1);    // 直接初始化拷贝标记
    EXPECT_TRUE(&t2.get() == &a && &t3.get() == &a);
    EXPECT_TRUE(a.value() == 98);       // 源对象未被搬空：拷贝 tag 不是移动
    EXPECT_TRUE(g_obj_live == live_before + 1); // 也没有拷贝出新的 Buffer

    // 消费其中一个标记仍然是“移动同一个源对象”。
    Buffer b(t2);
    EXPECT_TRUE(b.value() == 98 && a.empty());
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 8.11) 派生类移动构造：基类子对象重新打标后交给基类 tag 构造 ------
  {
    DDerived d(101);
    DDerived e(cxx14::move(d)); // 对应 DDerived(DDerived&&)
    EXPECT_TRUE(e.value() == 101 && e.q() == 102);
    EXPECT_TRUE(d.value() == -1 && d.q() == -1); // 基类/派生成员都被搬空
  }

  // ---- 8.12) B 边界：tag 不触发 std 容器的移动入口（兼容说明 §4.4） ------
  // C++98 std::vector 的 push_back 只有拷贝入口：tag 先经 Buffer 的 tag 移动
  // 构造生成临时对象（源被搬空），再由 vector 把临时拷进容器 —— std 侧仍是
  // 一次拷贝，本库无法向 std 注入移动重载。
  {
    int live_before = g_obj_live;
    {
      Buffer a(103);
      std::vector<Buffer> v;
      v.push_back(cxx14::move(a));
      EXPECT_TRUE(a.empty());          // 移动确实发生：源对象被搬空
      EXPECT_TRUE(v.size() == 1);
      EXPECT_TRUE(v[0].value() == 103); // 容器拿到的是拷贝后的内容
      EXPECT_TRUE(g_obj_live == live_before + 2); // a 的空壳 + 容器内对象
    }
    EXPECT_TRUE(g_obj_live == live_before);
  }
  EXPECT_TRUE(g_obj_live == 0);

  // ---- 9) 泄漏总检查 ---------------------------------------------------
  EXPECT_TRUE(g_obj_live == 0);
  EXPECT_TRUE(g_buf_new == g_buf_free);
  EXPECT_TRUE(g_nc_live == 0);

  EXPECT_EQ(g_failures, 0);

  std::printf(
    "move_test: all checks passed (obj_live=%d, buf_new=%d, buf_free=%d)\n",
    g_obj_live,
    g_buf_new,
    g_buf_free);

}


// ---------------------------------------------------------------------------
// 负向用例（**故意不放进本 TU**，否则自测无法通过编译；请在仓库外用临时
// 文件验证，见报告里的验证命令与期望的编译错误）：
//
//  (1) const 左值的 move 结果不能直接当“移动入口”实参 —— 消费端编译错误
//        const Buffer cb;
//        sink(cxx14::move(cb));   // sink 形参为 const tag<Buffer>&
//      语义（C++14 对齐）：move(const Buffer&) 本身合法（返回 const Buffer&，
//      可被拷贝构造消费）；拒绝发生在严格移动入口。见负向用例
//      neg_move_const_object / neg_move_const_moveonly_consume。
//
//  (2) volatile 左值的 move 结果不可被消费 —— 编译错误
//        volatile Buffer vb;
//        sink(cxx14::move(vb));             // 移动入口拒绝
//        Buffer d(cxx14::move(vb));         // 拷贝入口也拒绝（volatile 源）
//      见负向用例 neg_move_volatile_object / neg_move_volatile_store。
//
//  (3) move 字面量 / 裸临时量 —— 编译错误
//        cxx14::move(42);        // 42 是右值，绑不到 T&（C++98 无法表达 T&&）
//
//  (4) 用拷贝初始化构造载体 —— 编译错误
//        cxx14::rvalue<Buffer> r = new Buffer(1);   // rvalue(T*) 是 explicit
//      必须写成直接初始化：
//        cxx14::rvalue<Buffer> r(new Buffer(1));
// ---------------------------------------------------------------------------
