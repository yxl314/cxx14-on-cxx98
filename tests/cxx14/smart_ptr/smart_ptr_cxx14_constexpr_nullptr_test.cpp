// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <memory>
#include <type_traits>

#include <gtest/gtest.h>

namespace {

struct FancyPtr
{
  FancyPtr() : p(nullptr) { }
  explicit FancyPtr(std::nullptr_t) : p(nullptr) { }
  FancyPtr &operator=(std::nullptr_t) { p = nullptr; return *this; }
  operator bool() const { return p != nullptr; }
  int *p;
};

inline bool operator==(const FancyPtr &a, const FancyPtr &b) { return a.p == b.p; }
inline bool operator!=(const FancyPtr &a, const FancyPtr &b) { return a.p != b.p; }
inline bool operator==(const FancyPtr &a, std::nullptr_t) { return a.p == nullptr; }
inline bool operator==(std::nullptr_t, const FancyPtr &a) { return a.p == nullptr; }
inline bool operator!=(const FancyPtr &a, std::nullptr_t) { return a.p != nullptr; }
inline bool operator!=(std::nullptr_t, const FancyPtr &a) { return a.p != nullptr; }

struct FancyDel
{
  typedef FancyPtr pointer;
  void operator()(FancyPtr) const { }
};

struct Tracked
{
  static int alive;
  Tracked() { ++alive; }
  ~Tracked() { --alive; }
};

int Tracked::alive = 0;

struct EsftNoexcept : cxx14::enable_shared_from_this<EsftNoexcept> { };
struct StdEsftNoexcept : std::enable_shared_from_this<StdEsftNoexcept> { };

struct EsftProbe : cxx14::enable_shared_from_this<EsftProbe>
{
  int value;
  EsftProbe() : value(0) { }
};

struct StdEsftProbe : std::enable_shared_from_this<StdEsftProbe> { };

const cxx14::default_delete<int> make_single_deleter()
{
  return cxx14::default_delete<int>();
}

const cxx14::default_delete<int[]> make_array_deleter()
{
  return cxx14::default_delete<int[]>();
}

const int deleter_constant_eval()
{
  cxx14::default_delete<int> del;
  cxx14::default_delete<int[]> arr;
  (void)del;
  (void)arr;
  return static_cast<int>(sizeof(cxx14::default_delete<int>)
                          + sizeof(cxx14::default_delete<int[]>));
}

const cxx14::default_delete<int> kSingleDeleter = make_single_deleter();
const cxx14::default_delete<int[]> kArrayDeleter = make_array_deleter();

}

TEST(SmartPtrCxx14Constexpr, DefaultDeleteConstexprAndDeleteBehavior)
{
  (void)kSingleDeleter;
  (void)kArrayDeleter;

Tracked::alive = 0;
  Tracked *one = new Tracked();
  EXPECT_EQ(Tracked::alive, 1);
  cxx14::default_delete<Tracked> del_one;
  del_one(one);
  EXPECT_EQ(Tracked::alive, 0);

  Tracked *many = new Tracked[3];
  EXPECT_EQ(Tracked::alive, 3);
  cxx14::default_delete<Tracked[]> del_many;
  del_many(many);
  EXPECT_EQ(Tracked::alive, 0);
}

TEST(SmartPtrCxx14Nullptr, UniquePtrSingleNullptrTraitsAndReset)
{
cxx14::unique_ptr<int> p(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(p.get(), nullptr);
  EXPECT_FALSE(static_cast<bool>(p));

  p.reset(new int(8));
  EXPECT_NE(p.get(), nullptr);
  EXPECT_EQ(*p, 8);
  p = nullptr;
  EXPECT_EQ(p.get(), nullptr);

  p.reset(new int(9));
  EXPECT_EQ(*p, 9);
  p.reset(nullptr);
  EXPECT_EQ(p.get(), nullptr);

  cxx14::unique_ptr<int> a(new int(3));
  std::unique_ptr<int> b(new int(3));
  a = nullptr;
  b = nullptr;
  EXPECT_EQ(a.get(), b.get());
  EXPECT_EQ(a.get(), nullptr);

  a.reset(new int(4));
  b.reset(new int(4));
  EXPECT_EQ(*a, *b);
  a.reset(nullptr);
  b.reset();
  EXPECT_EQ(a.get(), b.get());
}

TEST(SmartPtrCxx14Nullptr, UniquePtrArrayNullptrTraitsAndReset)
{
cxx14::unique_ptr<int[]> arr(0);
  EXPECT_EQ(arr.get(), nullptr);
  EXPECT_FALSE(static_cast<bool>(arr));

  cxx14::default_delete<int[]> del_lvalue;
  cxx14::unique_ptr<int[]> arr2(0, del_lvalue);
  EXPECT_EQ(arr2.get(), nullptr);

  cxx14::unique_ptr<int[]> arr3(0,
                                cxx14::default_delete<int[]>());
  EXPECT_EQ(arr3.get(), nullptr);

  arr3.reset(nullptr);
  EXPECT_EQ(arr3.get(), nullptr);

  cxx14::unique_ptr<int[]> xa(0);
  std::unique_ptr<int[]> xb(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(xa.get(), xb.get());

  xa.reset(new int[2]);
  xb.reset(new int[2]);
  EXPECT_NE(xa.get(), nullptr);
  EXPECT_EQ(xa.get() != nullptr, xb.get() != nullptr);
  xa.reset(nullptr);
  xb.reset();
  EXPECT_EQ(xa.get(), xb.get());
}

TEST(SmartPtrCxx14Nullptr, FancyPointerDeleterNullptrConstruction)
{
  typedef cxx14::unique_ptr<int, FancyDel> FancyUnique;
  typedef std::unique_ptr<int, FancyDel> StdFancyUnique;
  typedef cxx14::unique_ptr<int[], FancyDel> FancyUniqueArray;
  typedef std::unique_ptr<int[], FancyDel> StdFancyUniqueArray;

  // C++98 面：fancy 指针的零值由 pointer 自身的默认构造给出（nullptr_t 构造属 C++11 层）
  FancyPtr null_fancy_ptr;
  cxx14::unique_ptr<int, FancyDel> fp(null_fancy_ptr);
  EXPECT_EQ(fp.get().p, nullptr);
  fp.reset();
  EXPECT_EQ(fp.get().p, nullptr);

  std::unique_ptr<int, FancyDel> fs(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(fs.get().p, nullptr);

  FancyPtr null_fancy_ptr_array;
  cxx14::unique_ptr<int[], FancyDel> fa(null_fancy_ptr_array);
  EXPECT_EQ(fa.get().p, nullptr);

  std::unique_ptr<int[], FancyDel> fsa(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(fsa.get().p, nullptr);

  FancyPtr null_ptr;
  EXPECT_TRUE(fp.get() == null_ptr);
  EXPECT_TRUE(null_ptr == fp.get());
  EXPECT_TRUE(fp.get() == nullptr);
  EXPECT_TRUE(nullptr == fp.get());
  int *storage = new int(1);
  FancyPtr live;
  live.p = storage;
  FancyPtr live_copy = live;
  EXPECT_TRUE(live != FancyPtr());
  EXPECT_TRUE(FancyPtr() != live);
  EXPECT_TRUE(live != nullptr);
  EXPECT_TRUE(nullptr != live);
  EXPECT_TRUE(live == live_copy);
  delete storage;

  EXPECT_EQ(fp.get().p, fs.get().p);
  EXPECT_EQ(fa.get().p, fsa.get().p);
}

TEST(SmartPtrCxx14Nullptr, SharedPtrAndWeakPtrNullptrState)
{
cxx14::shared_ptr<int> s0;
  EXPECT_EQ(s0.get(), nullptr);
  EXPECT_EQ(s0.use_count(), 0L);
  EXPECT_FALSE(static_cast<bool>(s0));
  EXPECT_TRUE(s0 == nullptr);

  cxx14::shared_ptr<int> s1(static_cast<std::nullptr_t>(nullptr));
  EXPECT_EQ(s1.get(), nullptr);
  EXPECT_EQ(s1.use_count(), 0L);

  cxx14::shared_ptr<int> s2 = nullptr;
  EXPECT_EQ(s2.get(), nullptr);
  EXPECT_EQ(s2.use_count(), 0L);

  std::shared_ptr<int> t0;
  std::shared_ptr<int> t1(static_cast<std::nullptr_t>(nullptr));
  std::shared_ptr<int> t2 = nullptr;
  EXPECT_EQ(s0.use_count(), t0.use_count());
  EXPECT_EQ(s1.use_count(), t1.use_count());
  EXPECT_EQ(s2.use_count(), t2.use_count());

  s2 = cxx14::make_shared<int>(5);
  EXPECT_EQ(s2.use_count(), 1L);
  EXPECT_EQ(*s2, 5);
  s2 = nullptr;
  EXPECT_EQ(s2.get(), nullptr);
  EXPECT_EQ(s2.use_count(), 0L);

  s2 = cxx14::make_shared<int>(6);
  s2.reset();
  EXPECT_EQ(s2.use_count(), 0L);
  EXPECT_EQ(s2.get(), nullptr);

  cxx14::weak_ptr<int> w0;
  EXPECT_TRUE(w0.expired());
  EXPECT_EQ(w0.use_count(), 0L);
  EXPECT_EQ(w0.lock().get(), nullptr);

  std::weak_ptr<int> tw0;
  EXPECT_EQ(w0.use_count(), tw0.use_count());
  EXPECT_EQ(w0.expired(), tw0.expired());

  cxx14::weak_ptr<int> w_empty(s0);
  EXPECT_TRUE(w_empty.expired());
  EXPECT_EQ(w_empty.use_count(), 0L);

  cxx14::shared_ptr<int> s3 = cxx14::make_shared<int>(9);
  cxx14::weak_ptr<int> w(s3);
  EXPECT_EQ(w.use_count(), 1L);
  EXPECT_FALSE(w.expired());
  {
    cxx14::weak_ptr<int> w2(w);
    cxx14::shared_ptr<int> locked = w2.lock();
    EXPECT_EQ(locked.get(), s3.get());
    EXPECT_EQ(locked.use_count(), 2L);
  }
  EXPECT_EQ(w.lock().get(), s3.get());

  std::shared_ptr<int> ts3 = std::make_shared<int>(9);
  std::weak_ptr<int> tw(ts3);
  EXPECT_EQ(w.use_count(), tw.use_count());
  EXPECT_EQ(w.expired(), tw.expired());

  s3 = nullptr;
  EXPECT_TRUE(w.expired());
  EXPECT_EQ(w.use_count(), 0L);
  EXPECT_EQ(w.lock().get(), nullptr);

  ts3 = nullptr;
  EXPECT_EQ(w.expired(), tw.expired());
  EXPECT_EQ(w.use_count(), tw.use_count());
  EXPECT_EQ(w.lock().get(), tw.lock().get());
}

TEST(SmartPtrCxx14Nullptr, EnableSharedFromThisConstexprAndOwnerPaths)
{
cxx14::shared_ptr<EsftProbe> sp = cxx14::make_shared<EsftProbe>();
  EXPECT_EQ(sp->shared_from_this().get(), sp.get());
  EXPECT_EQ(sp->shared_from_this().use_count(), 2L);

  std::shared_ptr<StdEsftProbe> ssp = std::make_shared<StdEsftProbe>();
  EXPECT_EQ(sp->shared_from_this().use_count(), ssp->shared_from_this().use_count());
  EXPECT_EQ(sp->value, 0);

  EsftProbe *raw = new EsftProbe();
  cxx14::shared_ptr<EsftProbe> sp2(raw);
  const cxx14::shared_ptr<EsftProbe> csp = sp2;
  EXPECT_EQ(csp->shared_from_this().get(), raw);
  EXPECT_EQ(sp2->shared_from_this().get(), raw);
  EXPECT_EQ(csp->shared_from_this().use_count(), 3L);

  StdEsftProbe *sraw = new StdEsftProbe();
  std::shared_ptr<StdEsftProbe> ssp2(sraw);
  const std::shared_ptr<StdEsftProbe> scsp = ssp2;
  EXPECT_EQ(csp->shared_from_this().use_count(), scsp->shared_from_this().use_count());

  sp2 = nullptr;
  EXPECT_EQ(csp.get(), raw);
  EXPECT_EQ(csp->shared_from_this().get(), raw);
  EXPECT_EQ(csp->shared_from_this().use_count(), 2L);
}
