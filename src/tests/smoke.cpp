// cxx14::smart_ptr 冒烟测试：纯 C++98，覆盖三大指针 + 基础模块。
// 不依赖测试框架，返回非 0 表示有失败。
#include <cxx14/cxx14.hpp>

#include <cstdio>

namespace
{

int g_failures = 0;

#define CHECK(cond)                                                            \
  do                                                                           \
    {                                                                          \
      if (!(cond))                                                             \
        {                                                                      \
          std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);          \
          ++g_failures;                                                        \
        }                                                                      \
    }                                                                          \
  while (0)

struct tracked
{
  static int alive;
  int v;
  explicit tracked(int x) : v(x) { ++alive; }
  ~tracked() { --alive; }
};
int tracked::alive = 0;

struct counting_deleter
{
  int *calls;
  explicit counting_deleter(int *c) : calls(c) {}
  void
  operator()(tracked *p) const
  {
    ++*calls;
    delete p;
  }
};

struct base
{
  virtual ~base() {}
  virtual int
  id() const
  {
    return 1;
  }
};

struct derived : base
{
  int
  id() const
  {
    return 2;
  }
};

struct self : cxx14::enable_shared_from_this<self>
{
  int v;
  explicit self(int x) : v(x) {}
};

void
test_unique()
{
  cxx14::unique_ptr<tracked> a(new tracked(1));
  CHECK(a.get() != 0);
  CHECK(a->v == 1);
  CHECK((*a).v == 1);
  CHECK(static_cast<bool>(a));

  cxx14::unique_ptr<tracked> b(cxx14::move(a));
  CHECK(!a);
  CHECK(b->v == 1);

  int calls = 0;
  {
    cxx14::unique_ptr<tracked, counting_deleter> c(new tracked(2),
                                                   counting_deleter(&calls));
    CHECK(c->v == 2);
  }
  CHECK(calls == 1);

  cxx14::unique_ptr<int[]> arr(new int[4]);
  for (int i = 0; i < 4; ++i)
    arr[i] = i * i;
  CHECK(arr[3] == 9);

  cxx14::unique_ptr<tracked> m(cxx14::make_unique<tracked>(7));
  CHECK(m->v == 7);

  cxx14::unique_ptr<derived> d(new derived());
  cxx14::unique_ptr<base> pb(cxx14::move(d));
  CHECK(!d);
  CHECK(pb->id() == 2);
}

void
test_shared()
{
  CHECK(tracked::alive == 0);
  {
    cxx14::shared_ptr<tracked> a(cxx14::make_shared<tracked>(10));
    CHECK(a.use_count() == 1);
    cxx14::shared_ptr<tracked> b(a);
    CHECK(a.use_count() == 2);
    CHECK(b->v == 10);

    b.reset();
    CHECK(a.use_count() == 1);

    cxx14::shared_ptr<int> alias(a, &a->v);
    CHECK(*alias == 10);
    CHECK(a.use_count() == 2);
  }
  CHECK(tracked::alive == 0);

  {
    cxx14::shared_ptr<base> pb(new derived());
    cxx14::shared_ptr<derived> pd = cxx14::dynamic_pointer_cast<derived>(pb);
    CHECK(pd != 0);
    CHECK(pd->id() == 2);
    cxx14::shared_ptr<base> pb2 = cxx14::static_pointer_cast<base>(pd);
    CHECK(pb2.get() == pb.get());
  }
}

void
test_weak()
{
  cxx14::weak_ptr<int> w;
  CHECK(w.expired());
  CHECK(w.lock() == 0);
  CHECK(w.use_count() == 0);

  {
    cxx14::shared_ptr<int> s(new int(42));
    w = s;
    CHECK(!w.expired());
    CHECK(w.use_count() == 1);
    cxx14::shared_ptr<int> l = w.lock();
    CHECK(l != 0);
    CHECK(*l == 42);
  }

  CHECK(w.expired());
  CHECK(w.lock() == 0);
}

void
test_esft()
{
  cxx14::shared_ptr<self> s(cxx14::make_shared<self>(5));
  cxx14::shared_ptr<self> t = s->shared_from_this();
  CHECK(t != 0);
  CHECK(t.get() == s.get());
  CHECK(s.use_count() == 2);
}

} // namespace

int
main()
{
  test_unique();
  test_shared();
  test_weak();
  test_esft();

  if (g_failures == 0)
    {
      std::printf("cxx14::smart_ptr smoke: all checks passed\n");
      std::printf("module: %s\n", cxx14::smart_ptr_module_version());
      return 0;
    }
  std::printf("cxx14::smart_ptr smoke: %d failure(s)\n", g_failures);
  return 1;
}
