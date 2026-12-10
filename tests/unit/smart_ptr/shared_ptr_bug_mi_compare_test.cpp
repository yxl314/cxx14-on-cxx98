// shared_ptr 跨类型关系比较的严格弱序回归：多继承/虚继承下同一对象的 pd==pb 与
// pd<pb 必须互斥（< 与 == 须用同一调整后地址）；owner_before 才是所有者语义。

#include <gtest/gtest.h>

#include <functional>

#include <cxx14/smart_ptr/smart_ptr.hpp>

namespace
{

struct B1
{
  int x;
  B1() : x(1) {}
  virtual ~B1() {}
};

struct B2
{
  int y;
  B2() : y(2) {}
  virtual ~B2() {}
};

struct D : B1, B2
{
  int z;
  D() : z(3) {}
  ~D() {}
};

// 虚继承：基类子对象偏移在运行期确定，派生→基地址调整不可省。
struct V1
{
  int a;
  V1() : a(1) {}
  virtual ~V1() {}
};

struct V2
{
  int b;
  V2() : b(2) {}
  virtual ~V2() {}
};

struct VD : virtual V1, virtual V2
{
  int c;
  VD() : c(3) {}
  ~VD() {}
};

// 严格弱序（针对“同一对象的不同静态类型”这一等价类）不变量：irreflexive/
// antisymmetry/equivalence/total order on comparable。
template <typename _P1, typename _P2>
void
expect_same_object_ordered_equal(const _P1 &__a, const _P2 &__b)
{
  EXPECT_TRUE(__a == __b);
  EXPECT_FALSE(__a != __b);
  EXPECT_FALSE(__a < __b);
  EXPECT_FALSE(__b < __a);
  EXPECT_TRUE(__a <= __b);
  EXPECT_TRUE(__b <= __a);
  EXPECT_FALSE(__a > __b);
  EXPECT_FALSE(__b > __a);
  EXPECT_TRUE(__a >= __b);
  EXPECT_TRUE(__b >= __a);
  // 与 == 自洽：相等对象之间不存在序关系。
  EXPECT_FALSE((__a == __b) && ((__a < __b) || (__b < __a)));
}

} // namespace

// 非首基类：B2 子对象有地址偏移，== / < 必须用同一个（调整后的）地址。
TEST(SharedPtrBugMiCompare, non_first_base_same_object)
{
  cxx14::shared_ptr<D> pd(new D);
  cxx14::shared_ptr<B2> pb = pd;
  // 前置条件：两种静态类型的 get() 地址确实不同（否则用例无意义）。
  EXPECT_TRUE(static_cast<const void *>(pd.get())
              != static_cast<const void *>(pb.get()));
  expect_same_object_ordered_equal(pd, pb);
}

// 虚继承基类：VD*→V2* 为运行期调整。
TEST(SharedPtrBugMiCompare, virtual_base_same_object)
{
  cxx14::shared_ptr<VD> pd(new VD);
  cxx14::shared_ptr<V2> pv = pd;
  EXPECT_TRUE(static_cast<const void *>(pd.get())
              != static_cast<const void *>(pv.get()));
  expect_same_object_ordered_equal(pd, pv);
}

// 同一对象内的不同别名子对象（固定偏移，跨进程可复现）：< 必须是严格
// 弱序（反对称 + 传递），且与 == 自洽。
TEST(SharedPtrBugMiCompare, alias_subobjects_strict_weak_order)
{
  cxx14::shared_ptr<D> pd(new D);
  cxx14::shared_ptr<int> px(pd, &pd->x);
  cxx14::shared_ptr<int> pz(pd, &pd->z);
  EXPECT_TRUE(px.get() != pz.get());

  const bool xy = (px < pz);
  const bool yx = (pz < px);
  EXPECT_TRUE(xy != yx);                 // 反对称
  EXPECT_FALSE(px == pz);
  EXPECT_EQ(xy, px <= pz);               // <= 与 < 自洽
  EXPECT_EQ(yx, pz <= px);
  EXPECT_EQ(xy, pz > px);                // > 是 < 的反向
  EXPECT_EQ(yx, px > pz);
  EXPECT_EQ(xy, pz >= px);               // >= 与 < 自洽
  EXPECT_EQ(yx, px >= pz);
  EXPECT_FALSE((px == pz) && (xy || yx));

  // 同一子对象的两次别名：同一所有者 + 同一地址 → 相等且不可序。
  cxx14::shared_ptr<int> pz2(pd, &pd->z);
  expect_same_object_ordered_equal(pz, pz2);
  // owner_before 语义独立于 <：共享所有者时两向皆 false。
  EXPECT_FALSE(pz.owner_before(pz2));
  EXPECT_FALSE(pz2.owner_before(pz));
}

// 同类型拷贝：== 真、< 假（回归基线，确保改动没有破坏普通路径）。
TEST(SharedPtrBugMiCompare, same_type_copy)
{
  cxx14::shared_ptr<D> p1(new D);
  cxx14::shared_ptr<D> p2 = p1;
  expect_same_object_ordered_equal(p1, p2);
}

// std::less<shared_ptr<T>>（容器比较器）按地址给出严格全序：别名子对象
// 地址不同则必须可序且反对称；owner_less 才是所有者语义（同一所有者视为
// 等价，两向皆 false）。
TEST(SharedPtrBugMiCompare, std_less_shared_ptr_uses_address)
{
  cxx14::shared_ptr<D> pd(new D);
  cxx14::shared_ptr<int> px(pd, &pd->x);
  cxx14::shared_ptr<int> pz(pd, &pd->z);

  std::less<cxx14::shared_ptr<int> > less;
  EXPECT_EQ(px.get() < pz.get(), less(px, pz));
  EXPECT_EQ(pz.get() < px.get(), less(pz, px));
  EXPECT_TRUE(less(px, pz) != less(pz, px));   // 反对称

  cxx14::owner_less<cxx14::shared_ptr<int> > owner_less;
  EXPECT_FALSE(owner_less(px, pz));            // 同一所有者：等价
  EXPECT_FALSE(owner_less(pz, px));
}
