// memory 模块：[util.dynamic.safety] 指针安全 / 最小 GC 钩子
// （C++14 N4140 20.6.4 [pointer.safety]；GCC 6.4 libstdc++ <memory> L120-147）。
//
// 回归编号：A-R4-MEMORY-001（P2）。修复前 6 个名字全部
// “is not a member of 'cxx14'”，任何使用即编译失败；修复后本 TU 为绿色证据。
//
// 契约（详见 docs/test-contract/memory.md #45）：
//   - enum class pointer_safety { relaxed, preferred, strict }（C++98 载体：
//     struct + 内层 enum _enum + 内层 enum 隐式转换，库内惯例同
//     error/errc、concurrency/cv_status/future_errc）；
//   - pointer_safety get_pointer_safety()：只支持 relaxed pointer safety，
//     恒返回 pointer_safety::relaxed（GCC 6.4 参考实现同）；
//   - void declare_reachable(void*) / template<class T> T*
//     undeclare_reachable(T*) / void declare_no_pointers(char*, size_t) /
//     void undeclare_no_pointers(char*, size_t)：均为空操作（无 GC 要求，
//     GCC 6.4 参考实现同），undeclare_reachable 返回原指针。
//
// 载体差异（文档化，非缺陷）：C++14 的 scoped enum 无默认构造/无到 int 的
// 隐式转换；本库 struct 载体默认构造为 relaxed、可隐式转内层 _enum。
// 本 TU 固定该载体的确定性行为（默认构造 = relaxed、枚举值 = 0/1/2），
// 与 GCC 6.4 参考实现的枚举值一致。
#include <cxx14/memory/memory.hpp>

#include <gtest/gtest.h>

#include <cstddef>

namespace
{

int g_global = 42;
int g_global_array[3] = { 7, 8, 9 };

} // namespace

// 枚举三值可用 / 可比较；值与 GCC 6.4 参考实现（enum class 的隐式值）一致。
TEST(MemoryPointerSafety, EnumConstantsAndComparison)
{
  EXPECT_EQ(0, static_cast<int>(cxx14::pointer_safety::relaxed));
  EXPECT_EQ(1, static_cast<int>(cxx14::pointer_safety::preferred));
  EXPECT_EQ(2, static_cast<int>(cxx14::pointer_safety::strict));

  // 顺序与 C++14 概要一致：relaxed < preferred < strict。
  EXPECT_TRUE(cxx14::pointer_safety::relaxed <
              cxx14::pointer_safety::preferred);
  EXPECT_TRUE(cxx14::pointer_safety::preferred <
              cxx14::pointer_safety::strict);

  // 值语义：同值比较为真、异值比较为假；拷贝/赋值保持值。
  cxx14::pointer_safety a = cxx14::pointer_safety::relaxed;
  cxx14::pointer_safety b = cxx14::pointer_safety::relaxed;
  cxx14::pointer_safety c = cxx14::pointer_safety::strict;
  EXPECT_TRUE(a == b);
  EXPECT_FALSE(a == c);
  EXPECT_TRUE(a != c);
  b = c;
  EXPECT_TRUE(b == c);
  EXPECT_FALSE(b == a);

  // 内层 enum 载体名字本身可用（C++98 无 scoped enum；C++14 代码里的
  // `pointer_safety::relaxed` 拼写原样保留，值类型可显式取用）。
  cxx14::pointer_safety::_enum raw = cxx14::pointer_safety::preferred;
  EXPECT_TRUE(raw == cxx14::pointer_safety::preferred);
  EXPECT_EQ(1, static_cast<int>(raw));

  // 载体确定性行为：默认构造 = relaxed（C++14 scoped enum 无默认构造，
  // 属文档化载体差异）。
  cxx14::pointer_safety def;
  EXPECT_TRUE(def == cxx14::pointer_safety::relaxed);
}

// 只支持 relaxed pointer safety：get_pointer_safety() 恒返回 relaxed。
TEST(MemoryPointerSafety, GetPointerSafetyIsRelaxed)
{
  cxx14::pointer_safety ps = cxx14::get_pointer_safety();
  EXPECT_TRUE(ps == cxx14::pointer_safety::relaxed);
  EXPECT_EQ(static_cast<int>(cxx14::pointer_safety::relaxed),
            static_cast<int>(ps));

  // 幂等：多次调用返回同一枚举值（无隐藏状态/无 GC 探测）。
  EXPECT_TRUE(cxx14::get_pointer_safety() == cxx14::get_pointer_safety());
  EXPECT_FALSE(cxx14::get_pointer_safety() == cxx14::pointer_safety::preferred);
  EXPECT_FALSE(cxx14::get_pointer_safety() == cxx14::pointer_safety::strict);
}

// undeclare_reachable 是空操作并返回原指针（全局/局部/数组/堆/const/void*）。
TEST(MemoryPointerSafety, UndeclareReachableReturnsOriginalPointer)
{
  // 全局对象
  EXPECT_TRUE(cxx14::undeclare_reachable(&g_global) == &g_global);
  // 全局数组（首元素地址 / 中间元素地址）
  EXPECT_TRUE(cxx14::undeclare_reachable(g_global_array) == g_global_array);
  EXPECT_TRUE(cxx14::undeclare_reachable(&g_global_array[2]) ==
              &g_global_array[2]);

  // 局部对象 / 局部数组
  int local = 5;
  int local_array[4] = { 1, 2, 3, 4 };
  EXPECT_TRUE(cxx14::undeclare_reachable(&local) == &local);
  EXPECT_TRUE(cxx14::undeclare_reachable(local_array) == local_array);
  EXPECT_TRUE(cxx14::undeclare_reachable(&local_array[3]) ==
              &local_array[3]);

  // 动态分配对象（调用前后对象仍可读写，delete 正常）
  int *heap = new int(11);
  EXPECT_TRUE(cxx14::undeclare_reachable(heap) == heap);
  EXPECT_EQ(11, *heap);
  *heap = 12;
  EXPECT_EQ(12, *heap);
  delete heap;

  // cv 限定指针：T 分别推导为 const int / volatile int
  const int *cp = &g_global;
  volatile int *vp = &g_global;
  EXPECT_TRUE(cxx14::undeclare_reachable(cp) == cp);
  EXPECT_TRUE(cxx14::undeclare_reachable(vp) == vp);

  // char* / 其他元素类型
  char ch = 'x';
  EXPECT_TRUE(cxx14::undeclare_reachable(&ch) == &ch);

  // void*：T = void（GCC 6.4 模板同形，接受 void*）
  void *vp_void = &g_global;
  EXPECT_TRUE(cxx14::undeclare_reachable(vp_void) == vp_void);
}

// declare_reachable 是空操作：不改变对象状态、不崩、可重复/可对空指针调用。
TEST(MemoryPointerSafety, DeclareReachableIsNoOp)
{
  int local = 1;
  cxx14::declare_reachable(&local);
  EXPECT_EQ(1, local);
  cxx14::declare_reachable(&local); // 重复 declare 合法（无状态）
  EXPECT_EQ(1, local);

  cxx14::declare_reachable(g_global_array);
  EXPECT_EQ(7, g_global_array[0]);

  int *heap = new int(3);
  cxx14::declare_reachable(heap);
  EXPECT_EQ(3, *heap);
  delete heap;

  // 空指针：GCC 6.4 参考实现直接忽略实参，不崩。
  cxx14::declare_reachable(static_cast<void *>(0));
  EXPECT_TRUE(cxx14::undeclare_reachable(static_cast<void *>(0)) == 0);
}

// declare_no_pointers / undeclare_no_pointers 是空操作：字节内容不被改写。
TEST(MemoryPointerSafety, NoPointersHooksAreNoOps)
{
  char buf[16];
  for (int i = 0; i < 16; ++i)
    buf[i] = static_cast<char>(i + 1);

  cxx14::declare_no_pointers(buf, sizeof buf);
  for (int i = 0; i < 16; ++i)
    EXPECT_EQ(static_cast<char>(i + 1), buf[i]);
  cxx14::undeclare_no_pointers(buf, sizeof buf);
  for (int i = 0; i < 16; ++i)
    EXPECT_EQ(static_cast<char>(i + 1), buf[i]);

  // 局部对象/全局数组的字节区间同样接受（无对齐/区间注册要求）。
  cxx14::declare_no_pointers(reinterpret_cast<char *>(&g_global),
                             sizeof g_global);
  cxx14::undeclare_no_pointers(reinterpret_cast<char *>(&g_global),
                               sizeof g_global);
  EXPECT_EQ(42, g_global);

  // n == 0 合法（无操作）。
  cxx14::declare_no_pointers(buf, 0);
  cxx14::undeclare_no_pointers(buf, 0);
  EXPECT_EQ(static_cast<char>(1), buf[0]);
}
