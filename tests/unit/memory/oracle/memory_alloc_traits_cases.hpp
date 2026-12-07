#ifndef CXX14_TESTS_MEMORY_ALLOC_TRAITS_CASES_HPP
#define CXX14_TESTS_MEMORY_ALLOC_TRAITS_CASES_HPP 1

/* ===========================================================================
 * memory 模块 oracle 组 1（allocator_traits 契约）共享声明/类型。
 *
 * 被测侧：memory_alloc_traits_oracle_test.cpp（gtest，-std=c++98，cxx14::）
 * 参考侧：oracle/memory_alloc_traits_stdref.cpp（-std=c++14，std::）
 * 两侧按同一张用例名表各自求值，运行期逐项比对（名字 + int 值）。
 *
 * 本文件被 C++98 侧 include，必须是纯 C++98 语法。
 * 已知差异（B 类）不进等值比对表：由 mem_oracle_std_known_* 单独导出 std
 * 侧期望值，测试里两侧期望都写死（差异消失/扩散都会失败）。
 * =========================================================================== */

struct MEM_ORACLE_CASE
{
  const char *name;
  int value;
};

extern "C" const MEM_ORACLE_CASE *mem_oracle_std_cases(void);
extern "C" int mem_oracle_std_count(void);

/* 已知差异 K1：GCC 15 std::allocator<T>::max_size() 已按 LWG3190 用
 * PTRDIFF_MAX/sizeof(T)；cxx14 保持 GCC 6.4 参考实现的 SIZE_MAX/sizeof(T)。
 * 返回 std 侧谓词值（std：1）。被测侧断言本库谓词为 0。 */
extern "C" int mem_oracle_std_known_alloc_max_size_uses_ptrdiff(void);

/* 已知差异 K2：over-aligned 类型的 max_size()（BUG-MEMORY-001 修复后按
 * (SIZE_MAX - align - sizeof(void*))/sizeof(T) 扣减头部，保证
 * allocate(max_size()) 必抛 bad_alloc 而不是回绕；std 侧无该扣减）。 */
extern "C" int mem_oracle_std_known_overaligned_max_size_uses_ptrdiff(void);

/* 已知差异 K3：无 element_type 成员的类模板指针，std C++14 的
 * pointer_traits 经 __get_first_arg 得到首模板实参；C++98 无法对任意
 * Template<T, Args...> 做偏特化（文档化 B 类边界）。 */
extern "C" int mem_oracle_std_known_template_pointer_element_type(void);

/* ---------------------------------------------------------------------------
 * 两侧共享的测试分配器类型（纯 C++98 语法，std/cxx14 两侧行为一致）
 * ------------------------------------------------------------------------- */

// 最小分配器：只有 value_type + allocate/deallocate（其余全走 traits 回退）
template <typename T>
struct MemMinimalAlloc
{
  typedef T value_type;
  MemMinimalAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
};

// 无 rebind 的双类型形参分配器：Note A 兜底 → MemTaggedAlloc<U, Tag>
template <typename T, typename Tag>
struct MemTaggedAlloc
{
  typedef T value_type;
  MemTaggedAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 9; }
};

// tracker 风格：第二模板形参是类型；嵌套 rebind 必须把 Under 一并 rebind
template <typename T, typename Under = MemMinimalAlloc<T> >
struct MemTrackerAlloc
{
  typedef T value_type;
  template <typename U>
  struct rebind
  {
    typedef MemTrackerAlloc<U, MemMinimalAlloc<U> > other;
  };
  MemTrackerAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 13; }
};

// 第二模板形参是非类型 + 嵌套 rebind：Note A 无法匹配，只能靠 rebind 探测
template <typename T, int Bucket>
struct MemNonTypeRebindAlloc
{
  typedef T value_type;
  template <typename U>
  struct rebind
  {
    typedef MemNonTypeRebindAlloc<U, Bucket> other;
  };
  MemNonTypeRebindAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 15; }
};

// 类模板指针但无 element_type 成员：C++98 不自动取首模板实参（B 类边界，
// 已知差异 K3；std C++14 经 __get_first_arg 得到 int）。
template <typename T>
struct MemTmplPtr
{
  T *raw;
};

// 只给 difference_type（无 size_type/pointer）
template <typename T>
struct MemDiffOnlyAlloc
{
  typedef T value_type;
  typedef short difference_type;
  MemDiffOnlyAlloc() {}
  T *allocate(std::size_t n)
  {
    return static_cast<T *>(::operator new(n * sizeof(T)));
  }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 19; }
};

// 非空且无 is_always_equal 成员：回退 is_empty = false
struct MemNonEmptyAlloc
{
  typedef int value_type;
  int state;
  MemNonEmptyAlloc() : state(0) {}
  int *allocate(std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
  std::size_t max_size() const { return 23; }
};

// 无 max_size 成员（BUG-MEMORY-004 回退观测量）
struct MemNoMaxAlloc
{
  typedef int value_type;
  int *allocate(std::size_t n)
  {
    return static_cast<int *>(::operator new(n * sizeof(int)));
  }
  void deallocate(int *p, std::size_t) { ::operator delete(p); }
};

// over-aligned 类型（对齐 64；C++98 用编译器扩展属性；MSVC 用 __declspec）
#if defined(_MSC_VER)
# define MEM_ORACLE_ALIGNAS(n) __declspec(align(n))
#else
# define MEM_ORACLE_ALIGNAS(n) __attribute__((aligned(n)))
#endif
struct MEM_ORACLE_ALIGNAS(64) MemAligned64
{
  char c[64];
};

#endif /* CXX14_TESTS_MEMORY_ALLOC_TRAITS_CASES_HPP */
