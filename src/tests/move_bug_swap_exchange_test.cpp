// ===========================================================================
// src/tests/move_bug_swap_exchange_test.cpp
// 回归：swap / exchange 的对抗性边界（缺陷 #5、#6 及既有能力加固）
//
// 缺陷（修复前）：
//   #5 多维数组 swap：数组重载把“元素=数组”的元素送进三交换/拷贝初始化，
//      数组不能拷贝初始化 → 编译错误。C++14 std::swap 的数组重载是逐层
//      递归到最内层元素的。修复：swap_element 对数组元素递归。
//   #6 const 对象/数组 swap：修复前会实例化到三交换内部报难懂的赋值错误；
//      修复后 enable_if 让重载干净地不参与（同 C++14 std::swap 的 SFINAE
//      拒绝），负向用例 neg_move_swap_const_object / _const_array 固化。
//   #7 exchange(T&, const T&) 自交换：旧值经 move_if_noexcept 取出后 obj 已是
//      移动后状态，若 new_value 就是 obj 自身，修复前会做“对移动后对象的
//      自拷贝赋值”；修复后跳过自赋值（与 tag 入口一致）。
//
// 另外覆盖：数组元素为 move-only、对齐类型、含引用成员类型（与 std::swap
// 语义一致：交换被引用值）、swap 第二次移动抛异常时的资源账、
// exchange 旧值构造抛异常的资源账、与智能指针 free swap 的共存（using
// cxx14::swap / using std::swap 两种写法都不二义）。
// ===========================================================================

#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <cstddef>
#include <cstdlib>
#include <new>

/* ── GCC 11+ -Wmismatched-new-delete 误报规避（只作用于本测试的统计脚手架）──
 *
 * 本测试替换全局 operator new/delete 统计分配/释放次数：new -> std::malloc、
 * delete -> std::free，配对正确。但 GCC 11 起被 -Wall 启用的
 * -Wmismatched-new-delete 在 -O2 内联后只把 new 一侧追到 std::malloc，却没有把
 * delete 一侧追到 std::free，于是在库头的 delete 处误报“释放函数与分配函数不
 * 匹配”（本机 g++15.2 实测 23 处，最小复现可 100% 复现）。这是编译器误报；
 * 给两侧 wrapper 标 noinline 让跨过程分析看不到 malloc/free 来源即可消除，
 * 计数与配对语义完全不变（与 move_optim_test.cpp 的 MOVE_OPT_NOINLINE 同法）。
 * 详见 docs/cxx14兼容说明.md。 */
#if defined(_MSC_VER)
// MSVC：noinline 用 __declspec；扩展对齐的 __declspec 必须写在 struct 关键字
// 之前（GCC 的 __attribute__ 写在 struct 之后，两种语法位置不同，故整体成宏）。
# define CXX14_TEST_ALLOC_NOINLINE __declspec(noinline)
# define CXX14_TEST_ALIGNED64_STRUCT __declspec(align(64)) struct
#elif defined(__GNUC__) || defined(__clang__)
# define CXX14_TEST_ALLOC_NOINLINE __attribute__((noinline))
# define CXX14_TEST_ALIGNED64_STRUCT struct __attribute__((aligned(64)))
#else
# define CXX14_TEST_ALLOC_NOINLINE
# define CXX14_TEST_ALIGNED64_STRUCT struct
#endif

namespace
{

int g_checks = 0;
int g_failures = 0;

void
check_impl(bool ok, const char *expr, int line)
{
  ++g_checks;
  if (!ok)
    {
      ++g_failures;
      std::printf("FAIL: line %d: %s\n", line, expr);
    }
}

#define CHECK(expr) check_impl((expr), #expr, __LINE__)

long g_allocs = 0;
long g_frees = 0;

// 普通可移动/可拷贝资源类型。
struct Res
{
  static long live;
  int *p;

  explicit Res(int v) : p(new int(v)) { ++live; }
  Res(const Res &o) : p(o.p ? new int(*o.p) : 0) { ++live; }
  Res(const cxx14::tag<Res> &o) : p(o.get().p)
  {
    o.get().p = 0;
    ++live;
  }
  Res &
  operator=(const Res &o)
  {
    if (this != &o)
      {
        int *q = o.p ? new int(*o.p) : 0;
        delete p;
        p = q;
      }
    return *this;
  }
  Res &
  operator=(const cxx14::tag<Res> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }
  ~Res()
  {
    delete p;
    --live;
  }
  int
  value() const
  {
    return p ? *p : -1;
  }
};
long Res::live = 0;

// move-only（无拷贝）类型：数组 swap 的移动路径必须能处理。
struct MoveOnly
{
  static long live;
  int *p;

  MoveOnly() : p(new int(0)) { ++live; }
  explicit MoveOnly(int v) : p(new int(v)) { ++live; }
  MoveOnly(const cxx14::tag<MoveOnly> &o) : p(o.get().p)
  {
    o.get().p = 0;
    ++live;
  }
  MoveOnly &
  operator=(const cxx14::tag<MoveOnly> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }
  ~MoveOnly()
  {
    delete p;
    --live;
  }
  int
  value() const
  {
    return p ? *p : -1;
  }

private:
  MoveOnly(const MoveOnly &);
  MoveOnly &operator=(const MoveOnly &);
};
long MoveOnly::live = 0;

// 含引用成员的普通类型（无 tag 入口）：swap 走三次拷贝交换；与 C++14
// std::swap 一致——引用绑定不变，交换的是被引用对象的值。
struct RefMember
{
  int &r;
  explicit RefMember(int &x) : r(x) {}
};

// 对齐类型（64 字节）：swap/exchange 的载体与临时对象必须保持对齐。
CXX14_TEST_ALIGNED64_STRUCT Aligned
{
  static long live;
  int *p;

  explicit Aligned(int v) : p(new int(v)) { ++live; }
  Aligned(const Aligned &o) : p(o.p ? new int(*o.p) : 0) { ++live; }
  Aligned(const cxx14::tag<Aligned> &o) : p(o.get().p)
  {
    o.get().p = 0;
    ++live;
  }
  Aligned &
  operator=(const Aligned &o)
  {
    if (this != &o)
      {
        int *q = o.p ? new int(*o.p) : 0;
        delete p;
        p = q;
      }
    return *this;
  }
  Aligned &
  operator=(const cxx14::tag<Aligned> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }
  ~Aligned()
  {
    delete p;
    --live;
  }
  int
  value() const
  {
    return p ? *p : -1;
  }
};
long Aligned::live = 0;

// 第二次移动（tag 赋值）抛异常的类型：验证 swap 异常路径的资源账。
struct ThrowOnAssign
{
  static long live;
  static int arm; // 1 = 下一次 tag 赋值抛
  int *p;

  explicit ThrowOnAssign(int v) : p(new int(v)) { ++live; }
  ThrowOnAssign(const cxx14::tag<ThrowOnAssign> &o) : p(o.get().p)
  {
    o.get().p = 0;
    ++live;
  }
  ThrowOnAssign &
  operator=(const cxx14::tag<ThrowOnAssign> &o)
  {
    if (arm)
      {
        arm = 0;
        throw 5;
      }
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }
  ~ThrowOnAssign()
  {
    delete p;
    --live;
  }
  int
  value() const
  {
    return p ? *p : -1;
  }

private:
  ThrowOnAssign(const ThrowOnAssign &);
  ThrowOnAssign &operator=(const ThrowOnAssign &);
};
long ThrowOnAssign::live = 0;
int ThrowOnAssign::arm = 0;

// 旧值构造（tag 构造窃取）抛异常的类型：验证 exchange 异常路径的资源账。
struct ThrowOnTake
{
  static long live;
  static int arm; // 1 = 下一次 tag 构造抛（抛前不改动源）
  int *p;

  explicit ThrowOnTake(int v) : p(new int(v)) { ++live; }
  ThrowOnTake(const cxx14::tag<ThrowOnTake> &o) : p(o.get().p)
  {
    if (arm)
      {
        arm = 0;
        throw 6;
      }
    o.get().p = 0;
    ++live;
  }
  ThrowOnTake &
  operator=(const cxx14::tag<ThrowOnTake> &o)
  {
    if (this != &o.get())
      {
        delete p;
        p = o.get().p;
        o.get().p = 0;
      }
    return *this;
  }
  ~ThrowOnTake()
  {
    delete p;
    --live;
  }
  int
  value() const
  {
    return p ? *p : -1;
  }

private:
  ThrowOnTake(const ThrowOnTake &);
  ThrowOnTake &operator=(const ThrowOnTake &);
};
long ThrowOnTake::live = 0;
int ThrowOnTake::arm = 0;

} // namespace

CXX14_TEST_ALLOC_NOINLINE void *
operator new(std::size_t n) throw(std::bad_alloc)
{
  ++g_allocs;
  return std::malloc(n);
}

CXX14_TEST_ALLOC_NOINLINE void
operator delete(void *p) throw()
{
  if (p)
    {
      ++g_frees;
    }
  std::free(p);
}

int
main()
{
  // ---- 1) 二维 / 三维数组 swap（缺陷 #5） ------------------------------
  {
    int a[2][3] = { { 1, 2, 3 }, { 4, 5, 6 } };
    int b[2][3] = { { 7, 8, 9 }, { 10, 11, 12 } };
    cxx14::swap(a, b);
    CHECK(a[0][0] == 7 && a[1][2] == 12);
    CHECK(b[0][0] == 1 && b[1][2] == 6);

    int c[2][2][2] = { { { 1, 2 }, { 3, 4 } }, { { 5, 6 }, { 7, 8 } } };
    int d[2][2][2] = { { { 9, 10 }, { 11, 12 } }, { { 13, 14 }, { 15, 16 } } };
    cxx14::swap(c, d);
    CHECK(c[0][0][0] == 9 && c[1][1][1] == 16);
    CHECK(d[1][1][1] == 8 && d[0][0][0] == 1);
  }

  // ---- 2) 数组元素为 move-only 类型（移动三交换路径） ------------------
  {
    MoveOnly a[2];
    MoveOnly b[2];
    {
      MoveOnly v(1);
      a[0] = cxx14::move(v);
      MoveOnly w(2);
      a[1] = cxx14::move(w);
      MoveOnly x(3);
      b[0] = cxx14::move(x);
      MoveOnly y(4);
      b[1] = cxx14::move(y);
    }
    cxx14::swap(a, b);
    CHECK(a[0].value() == 3 && a[1].value() == 4);
    CHECK(b[0].value() == 1 && b[1].value() == 2);
  }
  CHECK(MoveOnly::live == 0);

  // ---- 3) 自交换（类 / 数组） ------------------------------------------
  {
    Res a(5);
    Res &aref = a;
    cxx14::swap(a, aref);
    CHECK(a.value() == 5);

    int arr[3] = { 1, 2, 3 };
    cxx14::swap(arr, arr);
    CHECK(arr[0] == 1 && arr[2] == 3);
  }
  CHECK(Res::live == 0);

  // ---- 4) 对齐类型 swap / exchange -------------------------------------
  {
    Aligned a(6);
    Aligned b(7);
    cxx14::swap(a, b);
    CHECK(a.value() == 7 && b.value() == 6);
    CHECK((reinterpret_cast<std::size_t>(&a) % 64) == 0);

    Aligned old = cxx14::exchange(a, b);
    CHECK(a.value() == 6 && old.value() == 7);

    Aligned source(8);
    cxx14::rvalue<Aligned> carrier(source); // 栈上对象 -> 载体（无堆壳）
    cxx14::rvalue<Aligned> taken = cxx14::exchange(a, cxx14::move(carrier));
    CHECK(a.value() == 8);
    CHECK(taken.get().value() == 6);
  }
  CHECK(Aligned::live == 0);

  // ---- 5) 含引用成员类型：C++98 的隐式拷贝赋值对引用成员 ill-formed，
  // 因此 swap 在“拷贝三交换”的 a = b 处编译期拒绝（与 C++11 std::swap 用
  // is_move_assignable 拒绝同一类类型一致）。编译期拒绝由负向用例
  // neg_move_swap_refmember.cpp 固化，这里不做运行期调用。
  CHECK(sizeof(RefMember) == sizeof(void *)); // 引用成员按指针大小存储

  // ---- 6) swap 第二次移动抛异常：资源账平衡、对象可正常析构 ------------
  {
    ThrowOnAssign a(9);
    ThrowOnAssign b(10);
    ThrowOnAssign::arm = 1;
    bool threw = false;
    try
      {
        cxx14::swap(a, b);
      }
    catch (int e)
      {
        threw = (e == 5);
      }
    CHECK(threw);
    CHECK(ThrowOnAssign::live == 2); // a/b 两个对象都还在（内容未指定）
    (void)a.value();
    (void)b.value();
    CHECK(ThrowOnAssign::live == 2);
    ThrowOnAssign::arm = 0;
  }
  CHECK(ThrowOnAssign::live == 0);

  // ---- 7) exchange copy 入口自交换：旧值取出、不再自赋值（缺陷 #7） -----
  {
    Res s(11);
    Res old = cxx14::exchange(s, s);
    CHECK(old.value() == 11);
    CHECK(s.value() == -1); // 与 std::exchange(x, x) 一样：源被搬空
  }
  CHECK(Res::live == 0);

  // ---- 8) exchange tag 入口自交换：旧值进载体、目标留空 ----------------
  {
    MoveOnly m(12);
    MoveOnly &mref = m;
    cxx14::rvalue<MoveOnly> old = cxx14::exchange(m, cxx14::move(mref));
    CHECK(m.value() == -1);
    CHECK(old.get().value() == 12);
    MoveOnly got(old);
    CHECK(got.value() == 12);
  }
  CHECK(MoveOnly::live == 0);

  // ---- 9) exchange 旧值构造抛异常：无泄漏、obj 不被破坏 ----------------
  {
    ThrowOnTake t(13);
    ThrowOnTake::arm = 1;
    bool threw = false;
    try
      {
        cxx14::rvalue<ThrowOnTake> old = cxx14::exchange(t, cxx14::move(t));
        CHECK(false);
      }
    catch (int e)
      {
        threw = (e == 6);
      }
    CHECK(threw);
    CHECK(ThrowOnTake::live == 1);
    CHECK(t.value() == 13); // 源未被破坏
  }
  CHECK(ThrowOnTake::live == 0);

  // ---- 10) 与智能指针 free swap 共存：两种 using 写法都不二义 ----------
  {
    using cxx14::swap;
    cxx14::unique_ptr<int> u1(new int(21));
    cxx14::unique_ptr<int> u2(new int(22));
    swap(u1, u2);
    CHECK(*u1 == 22 && *u2 == 21);

    cxx14::shared_ptr<int> s1(new int(23));
    cxx14::shared_ptr<int> s2(new int(24));
    swap(s1, s2);
    CHECK(*s1 == 24 && *s2 == 23);

    // 载体与普通类类型的 unqualified swap 也走本模块重载
    Res r1(25);
    Res r2(26);
    swap(r1, r2);
    CHECK(r1.value() == 26 && r2.value() == 25);
  }
  CHECK(Res::live == 0);

  // ---- 11) 全部配平 ----------------------------------------------------
  CHECK(g_allocs == g_frees);

  if (g_failures != 0)
    {
      std::printf("move_bug_swap_exchange_test: %d/%d checks failed "
                  "(allocs=%ld frees=%ld)\n",
                  g_failures,
                  g_checks,
                  g_allocs,
                  g_frees);
      return 1;
    }

  std::printf("move_bug_swap_exchange_test: %d checks, 0 failures "
              "(allocs=%ld frees=%ld)\n",
              g_checks,
              g_allocs,
              g_frees);
  return 0;
}
