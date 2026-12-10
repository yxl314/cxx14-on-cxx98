// move/rvalue 单元测试的全局 operator delete/new[] 替换（helper TU，不注册 CTest）。
//
// CMake 按 `<stem>_*.cpp` 把本 TU 链入 cxx14_test_unit_move_rvalue_test 目标。
// 全部全局分配替换（标量/数组 new 与 delete）都放在本 TU，主测试 TU 只通过
// accessor 读取标量 new 计数：
//   * 与主 TU 的调用点分离（不同 TU），GCC 14+ 无法把 delete 内联到 new 点，
//     避免 -Wmismatched-new-delete 误报（报告 R04）；
//   * new/delete 成对（malloc/free），保持标准替换形态。
#include <cstddef>
#include <cstdlib>
#include <new>

namespace
{
  unsigned long g_new_calls = 0;
}

unsigned long rvalue_test_new_calls()
{
  return g_new_calls;
}

void* operator new(std::size_t size) throw(std::bad_alloc)
{
  ++g_new_calls;
  void* raw = std::malloc(size == 0 ? 1 : size);
  if (raw == 0)
  {
    throw std::bad_alloc();
  }
  return raw;
}

void* operator new[](std::size_t size) throw(std::bad_alloc)
{
  void* raw = std::malloc(size == 0 ? 1 : size);
  if (raw == 0)
  {
    throw std::bad_alloc();
  }
  return raw;
}

void operator delete(void* raw) throw()
{
  std::free(raw);
}

void operator delete[](void* raw) throw()
{
  std::free(raw);
}
