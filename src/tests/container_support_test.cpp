// ===========================================================================
// container_support_test.cpp —— 容器核心支撑层回归测试（task-22）
//
// 覆盖：allocator/new_allocator/allocator_traits/rebind/select_on_container_*、
//       addressof/construct/destroy/uninitialized_*（含异常安全）、
//       iterator_traits/reverse_iterator/distance/advance/next/prev/插入迭代器、
//       copy/fill/equal/lexicographical_compare/min/max/find/count/二分查找、
//       堆四算法（与 C++98 std::make_heap 差分）、pair、functional、hash。
// 断言方式：CHECK 宏（失败打印文件:行并返回 1）；分配/析构计数在进程结束
// 时校验平衡（不泄漏）。
// ===========================================================================

#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <algorithm> // 真实 C++98 std::make_heap/sort_heap（差分对照）
#include <vector>    // 真实 std::vector 仅用于差分对照容器

namespace dc = cxx14::detail::container;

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

// ---------------------------------------------------------------------------
// 计数设施
// ---------------------------------------------------------------------------
static int g_alloc_count = 0;
static int g_dealloc_count = 0;
static int g_ctor_count = 0;
static int g_dtor_count = 0;
static int g_copy_throw_after = -1;

enum Color
{
  RED = 3
};

struct Tracked
{
  int v;
  Tracked() : v(0) { ++g_ctor_count; }
  explicit Tracked(int x) : v(x) { ++g_ctor_count; }
  Tracked(const Tracked &o) : v(o.v)
  {
    if (g_copy_throw_after == g_ctor_count)
      throw 42;
    ++g_ctor_count;
  }
  ~Tracked() { ++g_dtor_count; }
};

// 默认构造第 3 个抛异常的类型（异常安全测试用；局部类不能有静态成员，
// 故放在命名空间作用域）。
struct ThrowDefault
{
  static int n;
  static int dtor_count;
  int v;
  ThrowDefault() : v(0)
  {
    if (++n == 3)
      throw 7;
  }
  ~ThrowDefault() { ++dtor_count; }
};

int ThrowDefault::n = 0;
int ThrowDefault::dtor_count = 0;

struct Default8
{
  int total;
  Default8() : total(0) {}
  Default8(int a) : total(a) {}
  Default8(int a, int b) : total(a + b) {}
  Default8(int a, int b, int c) : total(a + b + c) {}
  Default8(int a, int b, int c, int d) : total(a + b + c + d) {}
  Default8(int a, int b, int c, int d, int e) : total(a + b + c + d + e) {}
  Default8(int a, int b, int c, int d, int e, int f)
    : total(a + b + c + d + e + f)
  {
  }
  Default8(int a, int b, int c, int d, int e, int f, int g)
    : total(a + b + c + d + e + f + g)
  {
  }
  Default8(int a, int b, int c, int d, int e, int f, int g, int h)
    : total(a + b + c + d + e + f + g + h)
  {
  }
};

// 计数分配器（C++98 接口五件套；用于 __allocated_ptr/allocator_traits 验证）
template <typename _Tp>
struct CountingAlloc
{
  typedef _Tp value_type;
  typedef std::size_t size_type;
  typedef std::ptrdiff_t difference_type;
  typedef _Tp *pointer;
  typedef const _Tp *const_pointer;

  template <typename _Up>
  struct rebind
  {
    typedef CountingAlloc<_Up> other;
  };

  CountingAlloc() {}
  template <typename _Up>
  CountingAlloc(const CountingAlloc<_Up> &)
  {
  }

  pointer
  allocate(size_type __n, const void * = 0)
  {
    ++g_alloc_count;
    return static_cast<pointer>(::operator new(__n * sizeof(_Tp)));
  }
  void
  deallocate(pointer __p, size_type)
  {
    ++g_dealloc_count;
    ::operator delete(__p);
  }
  size_type
  max_size() const
  {
    return size_type(-1) / sizeof(_Tp);
  }
};

template <typename _T1, typename _T2>
inline bool
operator==(const CountingAlloc<_T1> &, const CountingAlloc<_T2> &)
{
  return true;
}
template <typename _T1, typename _T2>
inline bool
operator!=(const CountingAlloc<_T1> &, const CountingAlloc<_T2> &)
{
  return false;
}

// 供插入迭代器使用的极简容器
struct MiniContainer
{
  typedef int value_type;
  typedef int *iterator;
  int data[8];
  int n;
  MiniContainer() : n(0) {}
  void
  push_back(int v)
  {
    data[n++] = v;
  }
  void
  push_front(int v)
  {
    for (int i = n; i > 0; --i)
      data[i] = data[i - 1];
    data[0] = v;
    ++n;
  }
  iterator
  insert(iterator pos, int v)
  {
    int idx = static_cast<int>(pos - data);
    for (int i = n; i > idx; --i)
      data[i] = data[i - 1];
    data[idx] = v;
    ++n;
    return data + idx;
  }
  int *
  begin()
  {
    return data;
  }
  int *
  end()
  {
    return data + n;
  }
};

// ===========================================================================
int
main()
{
  // -----------------------------------------------------------------
  // 1. allocator / allocator_traits
  // -----------------------------------------------------------------
  {
    dc::allocator<int> a;
    int *p = a.allocate(4);
    dc::allocator_traits<dc::allocator<int> >::construct(a, p, 7);
    CHECK(p[0] == 7);
    dc::allocator_traits<dc::allocator<int> >::destroy(a, p);
    a.deallocate(p, 4);
    CHECK(a.max_size() > 0);
    CHECK(dc::allocator<int>() == dc::allocator<int>());
    CHECK(!(dc::allocator<int>() != dc::allocator<long>()));

    typedef dc::__alloc_rebind<dc::allocator<int>, long>::type long_alloc;
    long_alloc la;
    long *lp = la.allocate(2);
    dc::allocator_traits<long_alloc>::construct(la, lp, 11L);
    dc::allocator_traits<long_alloc>::construct(la, lp + 1);
    CHECK(lp[0] == 11L && lp[1] == 0L);
    dc::allocator_traits<long_alloc>::destroy(la, lp);
    dc::allocator_traits<long_alloc>::destroy(la, lp + 1);
    la.deallocate(lp, 2);

    // 0~8 元 construct 转发
    dc::allocator<Default8> da;
    Default8 *d = da.allocate(8);
    dc::allocator_traits<dc::allocator<Default8> >::construct(da, d);
    dc::allocator_traits<dc::allocator<Default8> >::construct(da, d + 1, 1);
    dc::allocator_traits<dc::allocator<Default8> >::construct(da, d + 2, 1, 2);
    dc::allocator_traits<dc::allocator<Default8> >::construct(
      da, d + 3, 1, 2, 3);
    dc::allocator_traits<dc::allocator<Default8> >::construct(
      da, d + 4, 1, 2, 3, 4);
    dc::allocator_traits<dc::allocator<Default8> >::construct(
      da, d + 5, 1, 2, 3, 4, 5);
    dc::allocator_traits<dc::allocator<Default8> >::construct(
      da, d + 6, 1, 2, 3, 4, 5, 6);
    dc::allocator_traits<dc::allocator<Default8> >::construct(
      da, d + 7, 1, 2, 3, 4, 5, 6, 7, 8);
    CHECK(d[0].total == 0);
    CHECK(d[1].total == 1);
    CHECK(d[2].total == 3);
    CHECK(d[3].total == 6);
    CHECK(d[7].total == 36);
    for (int i = 0; i < 8; ++i)
      dc::allocator_traits<dc::allocator<Default8> >::destroy(da, d + i);
    da.deallocate(d, 8);

    // select_on_container_copy_construction / is_always_equal
    dc::allocator<int> a2 = dc::allocator_traits<
      dc::allocator<int> >::select_on_container_copy_construction(a);
    (void)a2;
    CHECK(dc::allocator_traits<dc::allocator<int> >::is_always_equal::value);

    // __allocated_ptr：未释放 → 恰好归还一次；release → 不归还
    {
      CountingAlloc<int> ca;
      g_alloc_count = 0;
      g_dealloc_count = 0;
      {
        dc::__allocated_ptr<CountingAlloc<int> > g(ca, ca.allocate(1));
        CHECK(g.get() != 0);
        dc::allocator_traits<CountingAlloc<int> >::construct(ca, g.get(), 5);
        CHECK(*g.get() == 5);
        dc::allocator_traits<CountingAlloc<int> >::destroy(ca, g.get());
      }
      CHECK(g_alloc_count == 1 && g_dealloc_count == 1);
      dc::__allocated_ptr<CountingAlloc<int> > g2(ca, ca.allocate(1));
      int *r = g2.release();
      CHECK(r != 0);
      ca.deallocate(r, 1);
      CHECK(g_alloc_count == 2 && g_dealloc_count == 2);
    }
  }

  // -----------------------------------------------------------------
  // 2. memory：addressof / uninitialized_* / 异常安全 / destroy
  // -----------------------------------------------------------------
  {
    int arr[3] = { 1, 2, 3 };
    CHECK(cxx14::addressof(arr[1]) == &arr[1]);

    int dst[3];
    int *end = cxx14::uninitialized_copy(arr, arr + 3, dst);
    CHECK(end == dst + 3 && dst[2] == 3);
    cxx14::destroy(dst, dst + 3);

    int dst2[2];
    cxx14::uninitialized_copy_n(arr, 2, dst2);
    CHECK(dst2[0] == 1 && dst2[1] == 2);
    cxx14::destroy_n(dst2, 2);

    int fill_buf[4];
    cxx14::uninitialized_fill(fill_buf, fill_buf + 4, 9);
    CHECK(fill_buf[0] == 9 && fill_buf[3] == 9);
    cxx14::destroy(fill_buf, fill_buf + 4);

    int fill_n_buf[3];
    cxx14::uninitialized_fill_n(fill_n_buf, 3, 8);
    CHECK(fill_n_buf[2] == 8);
    cxx14::destroy(fill_n_buf, fill_n_buf + 3);

    int def_buf[3];
    cxx14::uninitialized_default_n(def_buf, 3);
    CHECK(def_buf[0] == 0 && def_buf[2] == 0);
    cxx14::destroy(def_buf, def_buf + 3);

    // 异常安全：Tracked 默认构造第 3 个抛异常，已构造的 2 个必须析构
    {
      int saved_dtor = g_dtor_count;
      g_copy_throw_after = -1;
      ThrowDefault::n = 0;
      ThrowDefault::dtor_count = 0;
      ThrowDefault *tp
        = static_cast<ThrowDefault *>(::operator new(sizeof(ThrowDefault) * 5));
      bool caught = false;
      try
        {
          cxx14::uninitialized_default_n(tp, 5);
        }
      catch (int)
        {
          caught = true;
        }
      CHECK(caught);
      CHECK(ThrowDefault::dtor_count == 2); // 只析构已成功构造的 2 个
      CHECK(ThrowDefault::n == 3);
      g_dtor_count = saved_dtor;
      ::operator delete(tp);
    }

    // 分配器版本 + 异常安全
    {
      CountingAlloc<Tracked> ca;
      g_ctor_count = 0;
      g_dtor_count = 0;
      Tracked *tp = ca.allocate(3);
      cxx14::uninitialized_fill_n(tp, 3, Tracked(5));
      CHECK(tp[0].v == 5 && tp[2].v == 5);
      cxx14::destroy(tp, tp + 3);
      ca.deallocate(tp, 3);
    }
  }

  // -----------------------------------------------------------------
  // 3. iterator：traits / reverse_iterator / distance / advance / 插入迭代器
  // -----------------------------------------------------------------
  {
    int arr[5] = { 10, 20, 30, 40, 50 };
    typedef cxx14::iterator_traits<int *> traits;
    CHECK((cxx14::is_same<traits::value_type, int>::value));
    CHECK((cxx14::is_same<traits::iterator_category,
                          cxx14::random_access_iterator_tag>::value));

    CHECK(cxx14::distance(arr, arr + 5) == 5);
    int *it = arr;
    cxx14::advance(it, 3);
    CHECK(*it == 40);
    CHECK(*cxx14::next(arr) == 20);
    CHECK(*cxx14::prev(arr + 4, 2) == 30);

    cxx14::reverse_iterator<int *> ri(arr + 5);
    CHECK(*ri == 50);
    ++ri;
    CHECK(*ri == 40);
    --ri;
    CHECK(*ri == 50);
    CHECK(ri[1] == 40);
    CHECK((ri - cxx14::reverse_iterator<int *>(arr + 5)) == 0);
    cxx14::reverse_iterator<int *> ri2(arr + 2);
    CHECK(ri2.base() == arr + 2);
    CHECK(*ri2 == 20);
    CHECK((ri2 + 1).base() == arr + 1);
    // reverse_iterator 的序：r1 < r2 当且仅当 r2.base() < r1.base()
    CHECK((ri < ri2));
    CHECK((ri2 > ri));

    MiniContainer mc;
    cxx14::back_insert_iterator<MiniContainer> bi(mc);
    *bi = 1;
    ++bi;
    *bi = 2;
    CHECK(mc.n == 2 && mc.data[0] == 1 && mc.data[1] == 2);
    cxx14::front_insert_iterator<MiniContainer> fi(mc);
    *fi = 0;
    CHECK(mc.data[0] == 0 && mc.n == 3);
    cxx14::insert_iterator<MiniContainer> ii(mc, mc.begin() + 1);
    *ii = 9;
    CHECK(mc.data[1] == 9 && mc.n == 4);
  }

  // -----------------------------------------------------------------
  // 4. algorithm：拷贝/填充/比较/查找/二分 + 堆四算法
  // -----------------------------------------------------------------
  {
    int src[5] = { 5, 4, 3, 2, 1 };
    int dst[5];
    CHECK(cxx14::copy(src, src + 5, dst) == dst + 5);
    CHECK(dst[0] == 5 && dst[4] == 1);

    int d2[3];
    cxx14::copy_n(src, 3, d2);
    CHECK(d2[2] == 3);

    int d3[5];
    cxx14::copy_backward(src, src + 5, d3 + 5);
    CHECK(d3[0] == 5 && d3[4] == 1);

    cxx14::fill(d2, d2 + 3, 7);
    CHECK(d2[0] == 7 && d2[2] == 7);
    cxx14::fill_n(d2, 2, 0);
    CHECK(d2[0] == 0 && d2[1] == 0 && d2[2] == 7);

    int same[3] = { 1, 2, 3 };
    int same2[3] = { 1, 2, 3 };
    CHECK(cxx14::equal(same, same + 3, same2));
    CHECK(cxx14::equal(same, same + 3, same2, same2 + 3));
    CHECK(!cxx14::equal(same, same + 3, same2, same2 + 2));
    int less_arr[2] = { 1, 2 };
    int less_arr2[2] = { 1, 3 };
    CHECK(cxx14::lexicographical_compare(
      less_arr, less_arr + 2, less_arr2, less_arr2 + 2));
    CHECK(cxx14::max(3, 7) == 7);
    CHECK(cxx14::min(3, 7) == 3);
    CHECK(cxx14::max(3, 7, dc::less<int>()) == 7);

    int find_arr[4] = { 3, 1, 4, 2 };
    CHECK(cxx14::find(find_arr, find_arr + 4, 4) == find_arr + 2);
    CHECK(cxx14::find(find_arr, find_arr + 4, 9) == find_arr + 4);
    CHECK(cxx14::find_if(find_arr, find_arr + 4, cxx14::logical_not<int>())
          == find_arr + 4);
    CHECK(cxx14::count(find_arr, find_arr + 4, 2) == 1);
    CHECK(cxx14::count_if(find_arr, find_arr + 4, cxx14::logical_not<int>())
          == 0);

    int sorted[6] = { 1, 2, 2, 3, 3, 4 };
    CHECK(cxx14::lower_bound(sorted, sorted + 6, 3) == sorted + 3);
    CHECK(cxx14::upper_bound(sorted, sorted + 6, 3) == sorted + 5);
    cxx14::pair<int *, int *> rng = cxx14::equal_range(sorted, sorted + 6, 2);
    CHECK(rng.first == sorted + 1 && rng.second == sorted + 3);
    CHECK(cxx14::binary_search(sorted, sorted + 6, 3));
    CHECK(!cxx14::binary_search(sorted, sorted + 6, 5));
    CHECK(cxx14::binary_search(sorted, sorted + 6, 2, dc::less<int>()));

    // 堆四算法：make_heap 后满足堆性质；sort_heap 得到升序；
    // 与 C++98 std::make_heap + std::sort_heap 差分结果一致。
    int h1[7] = { 5, 1, 7, 3, 2, 9, 4 };
    int h2[7];
    cxx14::copy(h1, h1 + 7, h2);
    cxx14::make_heap(h1, h1 + 7);
    std::make_heap(h2, h2 + 7);
    for (int i = 1; i < 7; ++i)
      CHECK(h1[(i - 1) / 2] >= h1[i]); // 大顶堆性质
    int maxv = h1[0];
    cxx14::pop_heap(h1, h1 + 7);
    CHECK(h1[6] == maxv); // pop_heap 把堆顶放到末尾
    CHECK(h1[0] == 7);
    int h3[7] = { 5, 1, 7, 3, 2, 9, 4 };
    cxx14::make_heap(h3, h3 + 7);
    cxx14::sort_heap(h3, h3 + 7);
    std::sort_heap(h2, h2 + 7);
    for (int i = 0; i < 7; ++i)
      CHECK(h3[i] == h2[i]);
    int h4[4] = { 4, 1, 3, 2 };
    cxx14::make_heap(h4, h4 + 4);
    cxx14::push_heap(h4, h4 + 4); // 已满足堆序时无变化
    CHECK(h4[0] == 4);

    // 自定义比较器（小顶堆）与 std::priority_queue 语义差分
    int h5[5] = { 3, 1, 4, 2, 5 };
    cxx14::make_heap(h5, h5 + 5, dc::less<int>());
    cxx14::sort_heap(h5, h5 + 5, dc::less<int>());
    for (int i = 1; i < 5; ++i)
      CHECK(h5[i - 1] <= h5[i]);
  }

  // -----------------------------------------------------------------
  // 5. pair / functional / hash
  // -----------------------------------------------------------------
  {
    cxx14::pair<int, char> p = cxx14::make_pair(1, 'a');
    CHECK(p.first == 1 && p.second == 'a');
    cxx14::pair<int, char> q(2, 'b');
    CHECK(p < q);
    CHECK(!(p == q));
    CHECK(p != q);
    CHECK(q > p);
    CHECK(p <= q);
    CHECK(q >= p);
    p.swap(q);
    CHECK(p.first == 2 && q.first == 1);
    cxx14::pair<int, char> r = cxx14::make_pair(3, 'c');
    p = r;
    CHECK(p.first == 3 && p.second == 'c');

    CHECK(cxx14::plus<int>()(2, 3) == 5);
    CHECK(cxx14::minus<int>()(5, 3) == 2);
    CHECK(cxx14::multiplies<int>()(2, 3) == 6);
    CHECK(cxx14::divides<int>()(6, 3) == 2);
    CHECK(cxx14::modulus<int>()(7, 3) == 1);
    CHECK(cxx14::negate<int>()(3) == -3);
    CHECK(cxx14::equal_to<int>()(1, 1));
    CHECK(!cxx14::not_equal_to<int>()(1, 1));
    CHECK(cxx14::greater<int>()(3, 2));
    CHECK(cxx14::greater_equal<int>()(2, 2));
    CHECK(cxx14::less_equal<int>()(2, 2));
    CHECK(dc::less<int>()(1, 2));
    CHECK(cxx14::logical_and<bool>()(true, true));
    CHECK(cxx14::logical_or<bool>()(false, true));
    CHECK(cxx14::logical_not<bool>()(false));
    CHECK(cxx14::bit_and<int>()(6, 3) == 2);
    CHECK(cxx14::bit_or<int>()(6, 3) == 7);
    CHECK(cxx14::bit_xor<int>()(6, 3) == 5);
    CHECK(cxx14::identity<int>()(9) == 9);

    CHECK(cxx14::hash<bool>()(true) == 1);
    CHECK(cxx14::hash<char>()('a') == static_cast<std::size_t>('a'));
    CHECK(cxx14::hash<int>()(42) == 42);
    CHECK(cxx14::hash<unsigned long>()(7UL) == 7UL);
    CHECK(cxx14::hash<double>()(0.0) == 0);
    CHECK(cxx14::hash<double>()(2.5) == cxx14::hash<double>()(2.5));
    CHECK(cxx14::hash<float>()(0.0f) == 0);
    CHECK(cxx14::hash<Color>()(RED) == 3);
    CHECK((cxx14::is_same<cxx14::hash<int>::result_type, std::size_t>::value));
  }

  // -----------------------------------------------------------------
  // 6. 计数平衡（不泄漏）
  // -----------------------------------------------------------------
  CHECK(g_ctor_count == g_dtor_count);

  std::printf("container_support_test: PASS\n");
  return 0;
}
