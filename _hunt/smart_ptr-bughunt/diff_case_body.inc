// 由 diff_smart.cpp 以「CT + FN」宏包含两次（cxx14 侧 / std 侧同体）。
// 注意：本文件只能使用两侧 C++14 公共接口；结果写入 Obs，由 main 逐字段比较。
static void FN(Obs& o)
{
  struct Del
  {
    void operator()(int* p) const { ++g_deleter_calls; delete p; }
  };
  struct Tracked
  {
    int v;
    Tracked() : v(1) { ++g_ctor_calls; }
    explicit Tracked(int x) : v(x) { ++g_ctor_calls; }
    ~Tracked() { }
  };
  struct Esft : CT::enable_shared_from_this<Esft>
  {
    int v;
    Esft() : v(3) { }
  };
  struct Base
  {
    virtual ~Base() { }
    int b;
  };
  struct Derived : Base
  {
    int d;
  };
  struct UniqDel
  {
    int* c;
    UniqDel() : c(0) { }
    explicit UniqDel(int* p) : c(p) { }
    void operator()(int* p) const { if (c) ++*c; delete p; }
  };

  std::memset(o.use_counts, 0, sizeof(o.use_counts));
  o.deleter_calls = 0; o.make_shared_ctor = 0;
  o.weak_live_before = 0; o.weak_live_after = 0; o.weak_null_after = 0;
  o.alias_same_ptr = 0; o.alias_owner_same = 0;
  o.cast_static_ok = 0; o.cast_dynamic_ok = 0; o.cast_const_ok = 0;
  o.owner_less_self = 0; o.owner_less_diff = 0; o.cmp_eq = 0;
  o.uniq_release = 0; o.uniq_reset_delete = 0; o.uniq_array_delete = 0;
  o.atomic_load_ok = 0; o.atomic_store_ok = 0; o.atomic_exchange_ok = 0;
  o.atomic_cas_ok = 0; o.atomic_cas_false_update = 0;
  o.get_deleter_ok = 0; o.esft_ok = 0; o.shared_from_unique_ok = 0;
  g_deleter_calls = 0; g_ctor_calls = 0;

  // 1) 引用计数 / 删除器
  {
    CT::shared_ptr<int> p(new int(5), Del());
    o.use_counts[0] = static_cast<int>(p.use_count());
    {
      CT::shared_ptr<int> q(p);
      o.use_counts[1] = static_cast<int>(p.use_count());
      CT::shared_ptr<int> r;
      r = q;
      o.use_counts[2] = static_cast<int>(p.use_count());
      r.reset();
      o.use_counts[3] = static_cast<int>(p.use_count());
    }
    o.use_counts[4] = static_cast<int>(p.use_count());
    p.reset();
    o.use_counts[5] = static_cast<int>(p.use_count());
    o.deleter_calls = g_deleter_calls;
  }
  // 2) make_shared
  {
    CT::shared_ptr<Tracked> p = CT::make_shared<Tracked>(7);
    o.make_shared_ctor = g_ctor_calls;
    o.use_counts[6] = static_cast<int>(p.use_count());
  }
  // 3) weak_ptr 生命周期
  {
    CT::weak_ptr<int> w;
    {
      CT::shared_ptr<int> p(new int(11));
      w = p;
      CT::shared_ptr<int> l = w.lock();
      o.weak_live_before = (l.get() != 0) ? 1 : 0;
      o.use_counts[7] = static_cast<int>(p.use_count());
    }
    o.weak_null_after = w.expired() ? 1 : 0;
    CT::shared_ptr<int> l2 = w.lock();
    o.weak_live_after = (l2.get() != 0) ? 1 : 0;
  }
  // 4) 别名 / owner_before / 比较
  {
    CT::shared_ptr<int> owner(new int(3));
    CT::shared_ptr<int> other(new int(3));
    CT::shared_ptr<int> alias(owner, owner.get());
    o.alias_same_ptr = (alias.get() == owner.get()) ? 1 : 0;
    o.alias_owner_same = (!alias.owner_before(owner) && !owner.owner_before(alias)) ? 1 : 0;
    o.use_counts[8] = static_cast<int>(owner.use_count());
    CT::owner_less<CT::shared_ptr<int> > less;
    o.owner_less_self = (less(alias, owner) || less(owner, alias)) ? 0 : 1;
    o.owner_less_diff = (less(alias, other) || less(other, alias)) ? 1 : 0;
    o.cmp_eq = (alias == owner) ? 1 : 0;
    CT::shared_ptr<int> alias2(owner, owner.get());
    o.use_counts[9] = static_cast<int>(owner.use_count());
    o.alias_owner_same = (o.alias_owner_same && !less(alias2, alias) && !less(alias, alias2)) ? 1 : 0;
  }
  // 5) casts
  {
    CT::shared_ptr<Derived> d(new Derived());
    CT::shared_ptr<Base> b = CT::static_pointer_cast<Base>(d);
    o.cast_static_ok = (b.get() == static_cast<Base*>(d.get())) ? 1 : 0;
    CT::shared_ptr<Derived> d2 = CT::dynamic_pointer_cast<Derived>(b);
    o.cast_dynamic_ok = (d2.get() == d.get()) ? 1 : 0;
    CT::shared_ptr<const int> ci = CT::const_pointer_cast<const int>(CT::shared_ptr<int>(new int(1)));
    o.cast_const_ok = (ci.get() != 0) ? 1 : 0;
  }
  // 6) get_deleter
  {
    CT::shared_ptr<int> p(new int(2), Del());
    o.get_deleter_ok = (CT::get_deleter<Del>(p) != 0) ? 1 : 0;
  }
  // 7) enable_shared_from_this
  {
    CT::shared_ptr<Esft> e = CT::make_shared<Esft>();
    CT::shared_ptr<Esft> f = e->shared_from_this();
    o.esft_ok = (f.get() == e.get() && f->v == 3) ? 1 : 0;
  }
  // 8) shared_ptr 接管 unique_ptr
  {
    CT::unique_ptr<int> u(new int(21));
    CT::shared_ptr<int> s(CT::move(u));
    o.shared_from_unique_ok = (s.get() != 0 && *s.get() == 21 && u.get() == 0) ? 1 : 0;
  }
  // 9) unique_ptr release / reset / 数组 delete[]
  {
    int* raw = new int(0);
    {
      CT::unique_ptr<int, Del> u(raw, Del());
      o.uniq_release = (u.release() == raw) ? 1 : 0;
    }
    delete raw;
    int del_calls = 0;
    {
      CT::unique_ptr<int, UniqDel> u(new int(4), UniqDel(&del_calls));
      u.reset();
    }
    o.uniq_reset_delete = del_calls;
    struct ArrObj
    {
      ~ArrObj() { ++g_arr_dtor; }
    };
    g_arr_dtor = 0;
    {
      CT::unique_ptr<ArrObj[]> a(new ArrObj[3]);
      (void)a;
    }
    o.uniq_array_delete = g_arr_dtor;
  }
  // 10) 原子自由函数（单线程语义）
  {
    CT::shared_ptr<int> p = CT::make_shared<int>(5);
    CT::shared_ptr<int> q = CT::atomic_load(&p);
    o.atomic_load_ok = (q && *q == 5) ? 1 : 0;
    CT::atomic_store(&p, CT::make_shared<int>(6));
    o.atomic_store_ok = (p && *p == 6) ? 1 : 0;
    CT::shared_ptr<int> old = CT::atomic_exchange(&p, CT::make_shared<int>(7));
    o.atomic_exchange_ok = (old && *old == 6 && p && *p == 7) ? 1 : 0;
    CT::shared_ptr<int> expected = p;
    bool ok = CT::atomic_compare_exchange_strong(&p, &expected, CT::make_shared<int>(8));
    o.atomic_cas_ok = (ok && p && *p == 8) ? 1 : 0;
    expected = CT::make_shared<int>(9);
    bool ok2 = CT::atomic_compare_exchange_strong(&p, &expected, CT::make_shared<int>(10));
    o.atomic_cas_false_update = (!ok2 && expected && *expected == 8) ? 1 : 0;
  }
}
