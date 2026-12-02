// cxx14::smart_ptr 冒烟测试：纯 C++98，覆盖三大指针 + 基础模块。
// 布局：src/tests/integration/composite/；GoogleTest 1.8.1（C++98）。
// 编译通过即证明伞头/核心模块可用，运行期逐项 EXPECT_TRUE 断言。
#include <gtest/gtest.h>
#include <cxx14/cxx14.hpp>

namespace
{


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

TEST(Smoke, unique)
{
  cxx14::unique_ptr<tracked> a(new tracked(1));
  EXPECT_TRUE(a.get() != 0);
  EXPECT_TRUE(a->v == 1);
  EXPECT_TRUE((*a).v == 1);
  EXPECT_TRUE(static_cast<bool>(a));

  cxx14::unique_ptr<tracked> b(cxx14::move(a));
  EXPECT_TRUE(!a);
  EXPECT_TRUE(b->v == 1);

  int calls = 0;
  {
    cxx14::unique_ptr<tracked, counting_deleter> c(new tracked(2),
                                                   counting_deleter(&calls));
    EXPECT_TRUE(c->v == 2);
  }
  EXPECT_TRUE(calls == 1);

  cxx14::unique_ptr<int[]> arr(new int[4]);
  for (int i = 0; i < 4; ++i)
    arr[i] = i * i;
  EXPECT_TRUE(arr[3] == 9);

  cxx14::unique_ptr<tracked> m(cxx14::make_unique<tracked>(7));
  EXPECT_TRUE(m->v == 7);

  cxx14::unique_ptr<derived> d(new derived());
  cxx14::unique_ptr<base> pb(cxx14::move(d));
  EXPECT_TRUE(!d);
  EXPECT_TRUE(pb->id() == 2);
}

TEST(Smoke, shared)
{
  EXPECT_TRUE(tracked::alive == 0);
  {
    cxx14::shared_ptr<tracked> a(cxx14::make_shared<tracked>(10));
    EXPECT_TRUE(a.use_count() == 1);
    cxx14::shared_ptr<tracked> b(a);
    EXPECT_TRUE(a.use_count() == 2);
    EXPECT_TRUE(b->v == 10);

    b.reset();
    EXPECT_TRUE(a.use_count() == 1);

    cxx14::shared_ptr<int> alias(a, &a->v);
    EXPECT_TRUE(*alias == 10);
    EXPECT_TRUE(a.use_count() == 2);
  }
  EXPECT_TRUE(tracked::alive == 0);

  {
    cxx14::shared_ptr<base> pb(new derived());
    cxx14::shared_ptr<derived> pd = cxx14::dynamic_pointer_cast<derived>(pb);
    EXPECT_TRUE(pd != 0);
    EXPECT_TRUE(pd->id() == 2);
    cxx14::shared_ptr<base> pb2 = cxx14::static_pointer_cast<base>(pd);
    EXPECT_TRUE(pb2.get() == pb.get());
  }
}

TEST(Smoke, weak)
{
  cxx14::weak_ptr<int> w;
  EXPECT_TRUE(w.expired());
  EXPECT_TRUE(w.lock() == 0);
  EXPECT_TRUE(w.use_count() == 0);

  {
    cxx14::shared_ptr<int> s(new int(42));
    w = s;
    EXPECT_TRUE(!w.expired());
    EXPECT_TRUE(w.use_count() == 1);
    cxx14::shared_ptr<int> l = w.lock();
    EXPECT_TRUE(l != 0);
    EXPECT_TRUE(*l == 42);
  }

  EXPECT_TRUE(w.expired());
  EXPECT_TRUE(w.lock() == 0);
}

TEST(Smoke, esft)
{
  cxx14::shared_ptr<self> s(cxx14::make_shared<self>(5));
  cxx14::shared_ptr<self> t = s->shared_from_this();
  EXPECT_TRUE(t != 0);
  EXPECT_TRUE(t.get() == s.get());
  EXPECT_TRUE(s.use_count() == 2);
}

} // namespace
