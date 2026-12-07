#ifndef CXX14_TESTS_MEMORY_MISC_CASES_HPP
#define CXX14_TESTS_MEMORY_MISC_CASES_HPP 1

/* ===========================================================================
 * memory 模块 oracle 组 2（pointer_traits / align / addressof /
 * uses_allocator / uninitialized_* 异常安全）共享声明/类型。
 *
 * 被测侧：memory_misc_oracle_test.cpp（gtest，-std=c++98，cxx14::）
 * 参考侧：oracle/memory_misc_oracle_stdref.cpp（-std=c++14，std::）
 * 两侧按同一张用例名表各自求值，运行期逐项比对（名字 + int 值）。
 * 本文件必须是纯 C++98 语法。
 * =========================================================================== */

struct MEM_MISC_CASE
{
  const char *name;
  int value;
};

extern "C" const MEM_MISC_CASE *mem_misc_std_cases(void);
extern "C" int mem_misc_std_count(void);

/* 重载 operator& 的类型：addressof / pointer_traits<T*>::pointer_to 必须绕过 */
struct MemHijack
{
  int value;
  MemHijack() : value(0) {}
  MemHijack *operator&() { return 0; }
  const MemHijack *operator&() const { return 0; }
};

struct MemPlain
{
  int value;
};

/* 对齐探针缓冲：显式 1024 对齐，保证 align 网格用例在不同字长/ABI/栈布局下
 * 的输入地址模对齐值可复现（两侧 oracle 跑在不同进程里，绝不能依赖栈地址）。 */
#if defined(_MSC_VER)
# define MEM_MISC_ALIGNAS(n) __declspec(align(n))
#else
# define MEM_MISC_ALIGNAS(n) __attribute__((aligned(n)))
#endif
/* 对齐探针缓冲：显式 1024 对齐必然产生尾部填充（C4324 信息性告警）；
 * 该填充是类型语义的一部分（用例要保证地址模对齐值），定点抑制。 */
#if defined(_MSC_VER)
# pragma warning(push)
# pragma warning(disable: 4324)
#endif
struct MEM_MISC_ALIGNAS(1024) MemAlignBuffer
{
  double force_align;
  char bytes[4096];
};
#if defined(_MSC_VER)
# pragma warning(pop)
#endif

#endif /* CXX14_TESTS_MEMORY_MISC_CASES_HPP */
