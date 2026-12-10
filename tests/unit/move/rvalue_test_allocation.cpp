// move/rvalue 单元测试的全局 operator delete/new[] 替换（helper TU，不注册 CTest）。
//
// CMake 按 `<stem>_*.cpp` 把本 TU 链入 cxx14_test_unit_move_rvalue_test 目标。
// 主测试 TU 只保留计数用标量 operator new（g_heap_new_calls 口径）；数组
// new[]/delete[] 与标量 delete 的替换放在本 TU（成对）：
//   * 与主 TU 的 malloc 型 operator new 成对（std::free），保持标准替换形态；
//   * 定义与调用点分属不同 TU，GCC 14+ 无法把 delete 内联到 new 点，避免
//     -Wmismatched-new-delete 误报（报告 R04：rvalue_test.cpp:48 的
//     `operator delete` → `std::free` 站点）。
#include <cstddef>
#include <cstdlib>
#include <new>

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
