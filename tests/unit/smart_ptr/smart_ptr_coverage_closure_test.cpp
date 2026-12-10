// smart_ptr_coverage_closure_test.cpp
//
// smart_ptr 内部防御性 / 备选策略入口覆盖：_Sp_counted_base 默认 _M_destroy 体、
// __make_shared / __allocate_shared 的 _S_single/_S_mutex 锁策略实例化、聚合头自足。
// 仅测试侧覆盖，不改 include/。

#include <gtest/gtest.h>

#include <cxx14/smart_ptr/smart_ptr.hpp>

#include <cstddef>
#include <stdexcept>
#include <typeinfo>

namespace
{

// 不覆写 _M_destroy 的内部控制块子类：唯一能到达基类默认 `{ delete this; }`
// 的形态（公开 _Sp_counted_ptr/deleter/inplace 均覆写）。
template <cxx14::__gnu_cxx::_Lock_policy _Lp>
class MinCounted : public cxx14::_Sp_counted_base<_Lp>
{
public:
  explicit MinCounted(int* p) : ptr(p) { }
  virtual void _M_dispose() { delete ptr; }
  virtual void* _M_get_deleter(const std::type_info&) { return 0; }
  int* ptr;
};

struct Wide
{
  int sum;
  Wide() : sum(0) { }
  explicit Wide(int a) : sum(a) { }
  Wide(int a, int b) : sum(a + b) { }
  Wide(int a, int b, int c) : sum(a + b + c) { }
  Wide(int a, int b, int c, int d) : sum(a + b + c + d) { }
};

// 构造必抛：驱动 __allocate_shared/__make_shared 的返回临时量构造失败，
// 触发函数清理/`}` landing pad（gcov 该行仅在异常展开路径执行）。
struct Throw0 { Throw0() { throw std::runtime_error("throw0"); } };
struct Throw1 { explicit Throw1(int) { throw std::runtime_error("throw1"); } };
struct Throw2 { Throw2(int, int) { throw std::runtime_error("throw2"); } };
struct Throw3 { Throw3(int, int, int) { throw std::runtime_error("throw3"); } };
struct Throw4 { Throw4(int, int, int, int) { throw std::runtime_error("throw4"); } };

} // namespace

TEST(SmartPtrCoverageClosure, BaseCountedDefaultDestroyDeletesSelf)
{
  MinCounted<cxx14::__gnu_cxx::_S_atomic>* p
      = new MinCounted<cxx14::__gnu_cxx::_S_atomic>(new int(7));
  cxx14::_Sp_counted_base<cxx14::__gnu_cxx::_S_atomic>* base = p;
/* 真实 shared_ptr 路径是 _M_release → _M_dispose → _M_destroy；本用例只测基类
* 默认 delete this 臂，须先 dispose（释放 ptr），否则内部 int 泄漏。 */
  p->_M_dispose();
  base->_M_destroy(); // 虚派发到基类默认体：delete this
  SUCCEED();
}

TEST(SmartPtrCoverageClosure, MakeSharedAlternateLockPolicies)
{
  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_single> s0
      = cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_single>();
  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_single> s1
      = cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_single>(1);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_single> s2
      = cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_single>(1, 2);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_single> s3
      = cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_single>(1, 2, 3);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_single> s4
      = cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_single>(1, 2, 3, 4);

  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_mutex> m0
      = cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_mutex>();
  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_mutex> m1
      = cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_mutex>(1);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_mutex> m2
      = cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(1, 2);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_mutex> m3
      = cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(1, 2, 3);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_mutex> m4
      = cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(1, 2, 3, 4);

  EXPECT_EQ(1, *s1);
  EXPECT_EQ(3, s2->sum);
  EXPECT_EQ(1, m0.use_count());
  EXPECT_EQ(1, *m1);
}

TEST(SmartPtrCoverageClosure, AllocateSharedAlternateLockPolicies)
{
  using cxx14::__gnu_cxx::_S_single;
  using cxx14::__gnu_cxx::_S_mutex;
  typedef cxx14::allocator<int> AllocInt;
  typedef cxx14::allocator<Wide> AllocWide;

  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_single> s0
      = cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_single>(AllocInt());
  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_single> s1
      = cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_single>(AllocInt(), 1);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_single> s2
      = cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_single>(AllocWide(), 1, 2);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_single> s3
      = cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_single>(AllocWide(), 1, 2, 3);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_single> s4
      = cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_single>(AllocWide(), 1, 2, 3, 4);

  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_mutex> m0
      = cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_mutex>(AllocInt());
  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_mutex> m1
      = cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_mutex>(AllocInt(), 1);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_mutex> m2
      = cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(AllocWide(), 1, 2);
  cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_mutex> m3
      = cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_mutex>(AllocInt(), 1);
  cxx14::__shared_ptr<Wide, cxx14::__gnu_cxx::_S_mutex> m4
      = cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(AllocWide(), 1, 2, 3, 4);

  EXPECT_EQ(1, *s1);
  EXPECT_EQ(3, s2->sum);
  EXPECT_EQ(1, m0.use_count());
  EXPECT_EQ(1, *m1);
}

TEST(SmartPtrCoverageClosure, MakeAllocateSharedDiscardedTemporaries)
{
/* inline 返回临时量的 } 行（gcov 记为返回/清理合并块）只有在调用点丢弃返回值
* （临时量立即析构）时才被记为执行；绑定到具名对象会走调用点析构路径、callee 的
* } 块保持 0。此处对 0~4 元 × 三档锁策略全部以丢弃临时量形态调用。 */
  typedef cxx14::allocator<Wide> AllocWide;

  (void)cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_single>();
  (void)cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_single>(1);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_single>(1, 2);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_single>(1, 2, 3);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_single>(1, 2, 3, 4);
  (void)cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_mutex>();
  (void)cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_mutex>(1);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(1, 2);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(1, 2, 3);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(1, 2, 3, 4);
  (void)cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_atomic>();
  (void)cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_atomic>(1);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_atomic>(1, 2);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_atomic>(1, 2, 3);
  (void)cxx14::__make_shared<Wide, cxx14::__gnu_cxx::_S_atomic>(1, 2, 3, 4);

  (void)cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_single>(cxx14::allocator<int>());
  (void)cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_single>(cxx14::allocator<int>(), 1);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_single>(AllocWide(), 1, 2);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_single>(AllocWide(), 1, 2, 3);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_single>(AllocWide(), 1, 2, 3, 4);
  (void)cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_mutex>(cxx14::allocator<int>());
  (void)cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_mutex>(cxx14::allocator<int>(), 1);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(AllocWide(), 1, 2);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(AllocWide(), 1, 2, 3);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_mutex>(AllocWide(), 1, 2, 3, 4);
  (void)cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_atomic>(cxx14::allocator<int>());
  (void)cxx14::__allocate_shared<int, cxx14::__gnu_cxx::_S_atomic>(cxx14::allocator<int>(), 1);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_atomic>(AllocWide(), 1, 2);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_atomic>(AllocWide(), 1, 2, 3);
  (void)cxx14::__allocate_shared<Wide, cxx14::__gnu_cxx::_S_atomic>(AllocWide(), 1, 2, 3, 4);
  SUCCEED();
}

TEST(SmartPtrCoverageClosure, MakeAllocateSharedThrowUnwindsThroughFunctionBraces)
{
/* __allocate_shared/__make_shared 是内部自由函数（公开 make_shared 走 shared_ptr
* 的 tag 构造，不经它们）；其 } 行只在元素构造抛异常、异常展开穿过该函数时作为
* 清理 landing pad 执行。对 0~4 元各档用构造必抛类型驱动一次。 */
  typedef cxx14::allocator<Throw0> A0;

  try { (void)cxx14::__allocate_shared<Throw0, cxx14::__gnu_cxx::_S_single>(A0()); } catch (...) { }
  try { (void)cxx14::__allocate_shared<Throw1, cxx14::__gnu_cxx::_S_single>(cxx14::allocator<Throw1>(), 1); } catch (...) { }
  try { (void)cxx14::__allocate_shared<Throw2, cxx14::__gnu_cxx::_S_single>(cxx14::allocator<Throw2>(), 1, 2); } catch (...) { }
  try { (void)cxx14::__allocate_shared<Throw3, cxx14::__gnu_cxx::_S_single>(cxx14::allocator<Throw3>(), 1, 2, 3); } catch (...) { }
  try { (void)cxx14::__allocate_shared<Throw4, cxx14::__gnu_cxx::_S_single>(cxx14::allocator<Throw4>(), 1, 2, 3, 4); } catch (...) { }

  try { (void)cxx14::__make_shared<Throw0, cxx14::__gnu_cxx::_S_single>(); } catch (...) { }
  try { (void)cxx14::__make_shared<Throw1, cxx14::__gnu_cxx::_S_single>(1); } catch (...) { }
  try { (void)cxx14::__make_shared<Throw2, cxx14::__gnu_cxx::_S_single>(1, 2); } catch (...) { }
  try { (void)cxx14::__make_shared<Throw3, cxx14::__gnu_cxx::_S_single>(1, 2, 3); } catch (...) { }
  try { (void)cxx14::__make_shared<Throw4, cxx14::__gnu_cxx::_S_single>(1, 2, 3, 4); } catch (...) { }

  /* 备选锁策略（_S_mutex/_S_atomic）各抽两档，确保模板体在非默认策略下也实例化。 */
  try { (void)cxx14::__allocate_shared<Throw0, cxx14::__gnu_cxx::_S_mutex>(A0()); } catch (...) { }
  try { (void)cxx14::__allocate_shared<Throw1, cxx14::__gnu_cxx::_S_atomic>(cxx14::allocator<Throw1>(), 1); } catch (...) { }
  try { (void)cxx14::__make_shared<Throw0, cxx14::__gnu_cxx::_S_mutex>(); } catch (...) { }
  try { (void)cxx14::__make_shared<Throw1, cxx14::__gnu_cxx::_S_atomic>(1); } catch (...) { }
  SUCCEED();
}

TEST(SmartPtrCoverageClosure, BoolDummyBodyCallableThroughConversionPointer)
{
  /* C++98 安全布尔惯用法：`operator _UnspecifiedBoolType_()` 返回成员指针
     `&__shared_ptr::_M_bool_dummy`（该 typedef/桩函数在 __shared_ptr 的
     public 区）。经该成员指针调用空桩函数体，覆盖该实现行
     实现行。 */
  typedef cxx14::__shared_ptr<int, cxx14::__gnu_cxx::_S_atomic> SP;
  SP sp = cxx14::__make_shared<int, cxx14::__gnu_cxx::_S_atomic>(7);
  SP::_UnspecifiedBoolType_ b = sp;
  ASSERT_TRUE(b != 0);
  (sp.*b)(); // 调用 _M_bool_dummy：不经过名字访问控制
  SP empty;
  EXPECT_TRUE(static_cast<SP::_UnspecifiedBoolType_>(empty) == 0);
}

TEST(SmartPtrCoverageClosure, AggregateHeaderSelfContained)
{
  cxx14::shared_ptr<int> sp = cxx14::make_shared<int>(5);
  cxx14::weak_ptr<int> wp = sp;
  cxx14::unique_ptr<int> up(new int(3));
  EXPECT_EQ(5, *sp);
  EXPECT_FALSE(wp.expired());
  EXPECT_EQ(3, *up);
}
