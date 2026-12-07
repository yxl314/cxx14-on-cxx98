# R2-HUNT-memory —— memory 模块 Round-2 blind hunt 报告

> 任务：task-14；角色：hunter-memory；认领：2026-12-07 10:55；完成：2026-12-07 11:35（90 分钟硬截止内）。
> 模块范围：`src/include/cxx14/memory/**`（公开面）+ 其实现实体
> `src/include/cxx14/detail/memory/**`、`src/include/cxx14/detail/container/{allocator,memory}.hpp`、
> `src/include/cxx14/detail/iterator/addressof.hpp`；测试面 `src/tests/unit/memory/**`（只读，用于确认契约已有覆盖，不改）。
> 判定口径：`docs/round2-hunting-spec.md` §0（只记 B1/B2/B3；语言限制、纯编译期诊断差异不记）；
> 契约：`docs/test-contract/memory.md`（#1~#45、K1/K2/K3、§2 oracle、§3 负向）。
> 盲猎：未读 `第五轮bug审查.md`、未读 `reports/` 下历史缺陷清单/结论；只读了契约与实现源码。

**结论：B1 = 1，B2 = 1，B3 = 0。** 两条缺陷均可被 6 种编译器/2 种字长独立复现；其余全部差分/消毒器/老编译器矩阵未见运行期背离。

---

## 0. 一句话结论

1. **P2 / B1 — `allocator_traits::construct` 的钩子探测与分派实参类别不一致**：钩子形参取非 const 左值引用时，std C++14 完美转发命中该重载，本库把实参折叠成 `const&` 再调用——同时提供 const 重载时**运行期命中不同重载**（可观测副作用差异），只提供非 const 重载时**合法程序直接编译失败**。公共 `cxx14::allocator_traits` 与容器子集 traits 共用同一实现（`detail/container/allocator.hpp`），影响面覆盖整个 construct 0~8 元家族。
2. **P3 / B2 — `pointer_traits<P>::rebind` 缺少 `__replace_first_arg` 回退**：对“类模板实例化指针、有 `element_type`、无嵌套 `rebind<U>::other`”的 P，std C++14 给出 `Template<U, Args...>`，本库直接硬编译错误；该回退 C++98 完全可表达（库内 `__alloc_rebind` 已用 1~8 元模板模板形参偏特化实现同款逻辑），契约 K3 只声明了“无 element_type”的情形，本用例未被契约覆盖。

---

## 1. 做了什么（方法与工具，尽量用足）

### 1.1 差分探针（同一份纯 C++98 源码，两侧编译，逐值比 stdout）

公共头 `hunt-reports/memory/common.hpp`：`-DUSE_STD` 侧用 `std::` + `-std=c++14`，否则用 `<cxx14/memory/memory.hpp>` + `-std=c++98`；两侧打印同一张表，`diff` 逐行比较。

| 探针 | 覆盖面 | 行数/结论 |
|---|---|---|
| `p1_alloc_traits.cpp` | allocator_traits 全表：pointer/const_pointer/void_pointer/const_void_pointer/difference_type/size_type 回退（minimal、fancy pointer `difference_type=short`、仅 pointer 的分配器）、rebind_traits、max_size（成员/回退）、allocate hint 转发与回退、SOC3、construct/destroy 0~3 元钩子优先与回退、默认 allocator 成员、有状态分配器 POC 特征、`is_always_equal` 回退 | 55 行，仅 **K1 已声明差异** + C++98 花式指针 rebind 载体差异（见 §4） |
| `p2_ptr_align_addr.cpp` | pointer_traits（内建/花式/无 element_type 模板指针/K3）、addressof（重载 `operator&`、const、数组、引用）、`align` 矩阵（9 种对齐 × 3 种偏移 × 12 种 space × 4 种 size，含精确 fit/差 1/ptr 不变/空指针/非 2 幂）、uses_allocator（cv、跨类型、void）、pointer_safety 6 名字、`allocator::address/construct/destroy/max_size`、`allocator<void>` 类型 | 1320 行，仅 **K3、align 非 2 幂（契约 #30 B 边界）、C++98 花式指针 rebind 载体** 3 处差异（均契约已声明/语言载体，见 §4） |
| `p3_uninit.cpp` | uninitialized_copy/copy_n/fill/fill_n、uninitialized_default_n、destroy/destroy_n：返回值、空区间、n=0、异类型拷贝、代理输入迭代器、构造抛异常时的已构造元素析构配平、重载 `operator&` 类型走 addressof | **0 差异** |
| `p4_hooks_stateful.cpp` | const& 钩子优先计数、抛异常钩子透传、计数分配器全链路（allocate/deallocate/construct/destroy）、有状态 POC（pocca/pocma/pocs/iae/SOC3/跨类型构造）、`allocate(0)`、`allocate(max_size()+1)`→bad_alloc | **0 差异** |
| `p7_exc_iterators.cpp` | 输入迭代器 `operator*`/`operator++` 抛异常、目标构造抛异常、copy_n 中途抛：已构造计数/析构配平/异常透传 | **0 差异**（含一条与 std 同源的边界，见 §4.6） |
| `p8_traits_corners.cpp` | `is_always_equal` 的 `is_empty` 回退（空/多态/非空/空基类派生）、`size_type=make_unsigned<difference_type>` 回退（char/schar/short/ushort/int/long long/size_t/ptrdiff_t）、小 size_type（unsigned short）max_size 回退公式、`allocator<void>` traits、默认 allocator 跨类型比较/构造/rebind | **0 差异** |
| `p9_default_n_throw.cpp` | `uninitialized_default_n`（对 `std::__uninitialized_default_n` 对照）：默认构造抛异常时析构配平、返回值 | **0 差异** |
| `p6_overaligned_cxx14.cpp`（cxx14 专有扩展） | over-aligned（64/128/4096）allocator/new_allocator/traits 路径：allocate(0~5) 对齐、写满/回收、`max_size()` 上界必 bad_alloc（不回绕）、allocate(0) | 全部 aligned=1、max_size_bad_alloc=1；ASan/UBSan/LSan 全清 |

### 1.2 动态工具

- **ASan + UBSan + LSan**：p2/p3/p4/p6/p7 全部 `-fsanitize=address,undefined` 运行，`detect_leaks=1`；**零报告**（p6 覆盖 over-aligned 隐藏头写入/释放，p3/p7 覆盖异常清理）。
  本机 ASan 因宿主注入 `/opt/.trld/lib/libtr_inject64.so` 需 `ASAN_OPTIONS=verify_asan_link_order=0`（只影响本机启动顺序，不影响库行为）。
- **`-D_GLIBCXX_DEBUG`**：p1/p3/p7/p8 编译运行，输出与普通构建逐字节一致、零断言。
- **`-m32`**：本机与 centos6（g++4.4.7，有 32 位环境）编译运行 p1/p3/p6 + p2/p4/p7/p8，输出与 x86-64 **逐字节一致**。
- 未使用 TSan/Valgrind：memory 模块无并发语义。

### 1.3 老编译器 / 多编译器矩阵（cxx14 侧）

把 `src/include`（679KB tar）+ 探针 scp 到 `ubuntu16:~/r2hunt-memory/`、`centos6:~/r2hunt-memory/` 后编译运行。

| 编译器 | 结果 |
|---|---|
| 本机 g++ 15.2.0（Ubuntu 26.04，x86-64） | 全探针 PASS，输出为基准 |
| 本机 clang++ 22.1.2 | 全探针 PASS，与 g++ 输出逐字节一致 |
| ubuntu16 g++ 5.4.0 / clang++ 3.8（192.168.253.135） | 全探针 PASS，输出与基准逐字节一致 |
| centos6 g++ 4.4.7 / clang++ 3.4.2（192.168.253.130） | 全探针 PASS（p1/p3 另做 -m32 亦 PASS），输出与基准逐字节一致 |
| ubuntu16 std 侧（gcc 5.4，C++14） | p3/p7/p9 的 std 侧可编译运行，与 cxx14 侧逐值一致；p1/p8 的 `is_always_equal`、p2 的 `pointer_safety` 在 gcc 5.4 的 libstdc++ 中不存在（std 版本差异，非缺陷）。centos6 gcc 4.4 无 C++14 libstdc++，std 侧不适用 |

> 交付物落盘位置：本机 `hunt-reports/memory/`（含全部 `.cpp/.log/.out`）；远端 `~/r2hunt-memory/` 保留同套探针与输出，可复跑。

---

## 2. 缺陷清单

### R2-memory-001（P2 / B1）— `allocator_traits::construct`：非 const 左值引用钩子被折叠成 const&

- **现象**：C++14 分配器若提供 `void construct(T*, T&)` 形式（非 const 左值引用）的钩子，
  1. 同时提供 `construct(T*, const T&)` 时：`std::allocator_traits::construct(a, p, 非const左值)` 经完美转发命中 **非 const 重载**；本库先按非 const 左值**探测**为“有钩子”，再以 `const _A1&` **分派**，命中 **const 重载** → 运行期可观测（副作用/计数）与 std 不同。
  2. 只提供非 const 重载时：探测通过、分派 `const&` 绑定失败 → **合法 C++14 程序硬编译错误**（`binding reference ... discards qualifiers`）。
- **最小复现**（A：运行期重载不同；B：编译失败面见同目录 `findings/f1_construct_nonconst_ref_only.cpp`）：

```cpp
// findings/f2_construct_nonconst_ref_overload.cpp
#include <cstddef>
#include <cstdio>
#ifdef USE_STD
#  include <memory>
#  define TRAITS(A) std::allocator_traits<A>
#else
#  include <cxx14/memory/memory.hpp>
#  define TRAITS(A) cxx14::allocator_traits<A>
#endif

template <class T>
struct dual_hook_alloc
{
  typedef T value_type;
  static int calls_nonconst, calls_const;
  T *allocate(std::size_t n)
  { return static_cast<T *>(::operator new(n * sizeof(T))); }
  void deallocate(T *p, std::size_t) { ::operator delete(p); }
  void construct(T *p, T &v)        { ++calls_nonconst; ::new ((void *)p) T(v); }
  void construct(T *p, const T &v)  { ++calls_const;    ::new ((void *)p) T(v); }
  void destroy(T *p) { p->~T(); }
};
template <class T> int dual_hook_alloc<T>::calls_nonconst = 0;
template <class T> int dual_hook_alloc<T>::calls_const = 0;

int main()
{
  typedef TRAITS(dual_hook_alloc<int>) TR;
  dual_hook_alloc<int> a;
  TR::pointer p = TR::allocate(a, 1);
  int lv = 5;                              // 非 const 左值
  TR::construct(a, p, lv);
  std::printf("nonconst=%d const=%d value=%d\n",
              dual_hook_alloc<int>::calls_nonconst,
              dual_hook_alloc<int>::calls_const, *p);
  TR::destroy(a, p); TR::deallocate(a, p, 1);
  return 0;
}
```

- **复现命令**：

```bash
INC=/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include
# cxx14 侧（C++98）
g++ -std=c++98 -Wall -Wextra -pedantic -I $INC findings/f2_construct_nonconst_ref_overload.cpp -o f2_cxx14 && ./f2_cxx14
# std 对照（C++14）
g++ -std=c++14 -Wall -Wextra -pedantic -DUSE_STD findings/f2_construct_nonconst_ref_overload.cpp -o f2_std && ./f2_std
```

- **实际输出（cxx14）**：

```text
nonconst=0 const=1 value=5
```

- **std 输出（C++14）**：

```text
nonconst=1 const=0 value=5
```

- **编译失败面（`findings/f1_construct_nonconst_ref_only.cpp`，只保留 `construct(T*, T&)`）**：
  `f1 cxx14 rc=1`：

```text
/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include/cxx14/detail/container/allocator.hpp:836:20:
error: binding reference of type ‘int&’ to ‘const int’ discards qualifiers
```

  std 侧：`f1 std rc=0`，`./f1_std` 退出码 0（钩子被调用 1 次且值正确）。
- **分类**：**B1**（运行期重载选择/副作用与 std 不同）；编译失败面属 B2 表现（同一根因）。
- **契约是否已声明**：**未声明**。`docs/test-contract/memory.md` #21 声明“construct：优先调用分配器成员 construct/destroy 钩子；缺失回退 placement new/显式析构”，本用例钩子存在且 std 会调用，实现未按该语义命中；契约未声明“钩子形参必须是 const 引用”。
- **实现位置（供 lead 复核，非要求修法）**：`detail/container/allocator.hpp:613`（`__alloc_has_construct1` 用 `_B1*` 取 `*__b1` 作**非 const 左值**探测）vs `:832-838`（`__alloc_construct_dispatch1::_S_do(..., const _A1&)` 以 `const&` 分派）；0/2~8 元家族同构（`:832-960`、`:1010` 附近）。该实现被**公共 `cxx14::allocator_traits` 与容器子集 traits 共用**（`__alloc_construct_ops` 基类），容器用同一分配器时同样受影响。
- **跨平台复核**：g++ 15.2、g++ 5.4、g++ 4.4.7、clang++ 22、clang++ 3.8、clang++ 3.4 **均复现**（A 面运行期差异一致；B 面均硬错，错误文本不同）。

### R2-memory-002（P3 / B2）— `pointer_traits<P>::rebind` 缺少 `__replace_first_arg`（模板指针 replacement）回退

- **现象**：对“类模板实例化指针、自身提供 `element_type`、但未提供嵌套 `template rebind<U>::other`”的 P，`std::pointer_traits<P>::rebind<U>`（C++14）按 `[pointer.traits.types]` 走 `__replace_first_arg` 得到 `Template<U, Args...>`；本库只实现“成员优先”，无 replacement 回退 → 硬编译错误。
- **最小复现**（`findings/f3_pointer_traits_template_rebind.cpp`）：

```cpp
#include <cstddef>
#ifdef USE_STD
#  include <memory>
#  define PTR_TRAITS(P) std::pointer_traits<P>
#  define PTR_REBIND(P, U) typename std::pointer_traits<P>::template rebind<U>
#else
#  include <cxx14/memory/memory.hpp>
#  define PTR_TRAITS(P) cxx14::pointer_traits<P>
#  define PTR_REBIND(P, U) typename cxx14::pointer_traits<P>::template rebind<U>::other
#endif

template <class T>
struct elem_ptr
{
  typedef T element_type;              // 有 element_type
  T *raw;
  elem_ptr(T *p = 0) : raw(p) {}
  // 没有嵌套 rebind 成员 —— std C++14 用 replacement 得到 elem_ptr<U>
};

template <class P, class U>
struct rebind_helper { typedef PTR_REBIND(P, U) type; };

int main()
{
  typedef rebind_helper<elem_ptr<int>, double>::type reb;
  reb r;
  return sizeof(r) > 0 ? 0 : 1;
}
```

- **复现命令**：同 R2-memory-001，文件换成 `f3_pointer_traits_template_rebind.cpp`。
- **实际输出（cxx14）**：rc=1：

```text
/home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include/cxx14/detail/memory/pointer_traits.hpp:90:56:
error: no class template named ‘rebind’ in ‘struct elem_ptr<int>’
```

- **std 输出（C++14）**：rc=0，`./f3_std` 退出码 0（`reb` = `elem_ptr<double>`）。
- **分类**：**B2**（C++14 标准要求、且 C++98 可表达——用 1 元模板模板形参偏特化即可，库内 `__alloc_rebind` 已用同一技术实现 1~8 元 Note A 兜底——但本库未提供）。
- **契约是否已声明**：**未完全声明**。`memory.md` #26 主模板一行写“成员优先、缺失回退（element_type 缺失→C++98 边界；difference→ptrdiff_t）”，未列 rebind 的 replacement 回退；K3 只登记“**无 element_type 成员**的类模板指针”的 element_type 差异（并注明“rebind 同理不可用”限该场景，负向用例 `neg_pointer_traits_rebind_missing.cpp` 用的是**非模板**指针）。本用例有 element_type、只缺 rebind 成员，属未被覆盖的 replacement 回退缺口。按规范 §5“契约未提及 → 以 std 为准”记 B2；**若 lead 裁决 K3 边界应涵盖此情形，可降级为“已声明边界”，此时 B2 计数归零**。
- **跨平台复核**：6 种编译器均复现（cxx14 硬错，std 编译运行均正常）。

---

## 3. 覆盖矩阵（做了什么、覆盖了哪些面）

- **allocator / allocator_traits**：嵌套类型与全部回退推导（pointer/const_pointer/void_pointer/const_void_pointer/difference_type/size_type）、`rebind_traits`、Note A（双类型参/非类型第二参/tracker 风格见 oracle 已有，探针覆盖常用回退）、`allocate`/`deallocate`/hint 转发/`max_size`（成员/回退/小 size_type）/SOC3/`propagate_on_container_{copy_assignment,move_assignment,swap}`/`is_always_equal`（成员与 is_empty 回退）、construct 0~8 元钩子优先与回退、destroy 钩子优先与回退、`allocator<void>` 类型与 traits、默认 allocator 成员与跨类型比较/构造。
- **addressof**：重载 `operator&`（非 const/const）、数组/引用、cv 限定、`pointer_traits<T*>::pointer_to` 绕过重载。
- **align**：1320 点矩阵（对齐 1~1024、偏移、space 0~80、size 0/1/7/64）、精确 fit、差 1、失败时参数不变、空指针、非 2 幂（契约 B 边界）。
- **uninitialized_ 系列**：返回值/空区间/n=0/异类型/代理输入迭代器/`operator&` 重载类型/构造抛异常（1~3 次）清理配平/`operator*`·`operator++` 抛异常/`uninitialized_default_n` 抛异常/`destroy`、`destroy_n`（含 0）。
- **pointer_traits / rebind**：内建指针（含 cv）、花式指针全成员、仅 element_type、无 element_type 模板指针（K3）、仅 difference 回退、`__ptr_rebind`（契约测试已有，探针经 pointer_traits 覆盖）、模板指针 replacement 回退（**缺陷 R2-memory-002**）。
- **有状态 allocator + POC**：traits 特征值（pocca/pocma/pocs/iae）、SOC3 状态改变、跨 value_type 构造、状态比较、计数分配器全链路；容器层 POC 运行期分派属容器模块，不在 memory 公开面（仅 traits 值差分）。
- **异常安全**：构造钩子抛、元素构造抛、输入迭代器 `*`/`++` 抛、默认构造抛、析构抛（C++98 侧；C++14 侧析构隐式 noexcept → 语言差异不计）—— 无泄漏/无重复析构（ASan/LSan + 计数配平）。
- **over-aligned 扩展**：64/128/4096 对齐、alignof>long double、allocate(0~5)、写满、max_size 上界 bad_alloc、new_allocator 与 traits 路径、-m32（alignof(long double)=4 时仍走扩展路径）。
- **pointer_safety**（契约 #45）：6 个公开名字、枚举值 0/1/2、get 恒 relaxed、undeclare 返回原指针、4 个钩子空操作。

未覆盖/不适用：win11 MSVC、macOS/ARM（本轮任务口径只要求 centos6/ubuntu16/-m32；MSVC 专用探测分支未验证，但 R2-memory-001 的 const& 折叠是平台无关逻辑，预期同样受影响）；9+ 元 construct 与 Note A 9+ 类型形参属契约声明的 **0~8 元边界**，不计。

---

## 4. 契约已声明 / 语言载体的差异（复核后**不计缺陷**）

1. **K1 allocator::max_size 除数**：本机 g++15 std = `PTRDIFF_MAX/sizeof(T)`（LWG3190）vs cxx14 = `SIZE_MAX/sizeof(T)`（GCC 6.4 口径）。p1 中 `def.max_size_ratio` std=0 / cxx14=1。ubuntu16（gcc 5.4 libstdc++ 尚未应用 LWG3190）两侧都为 1 —— 证实属“现代 GCC 与 GCC 6.4 参考口径”差异，契约 K1 已双向锁定。
2. **K2 over-aligned max_size 扣减**：cxx14 扩展路径；p6 实测 `allocate(max_size())` 必 `bad_alloc`、对齐正确、ASan/LSan 干净，与契约 #4/#5/K2 一致。
3. **K3 无 element_type 的类模板指针**：`pointer_traits<TmplPtr<int>>::element_type` std=int / cxx14=内部占位（p2 `pt.tmpl.elem_is_int` 1 vs 0），契约 K3 已声明。
4. **align 非 2 的幂**：std 实现返回非空指针、本库返回空且不改参数（p2 `align.nonpow.ret_null` 0 vs 1），契约 #30 已声明为 B 边界（UB 场景）。
5. **C++98 花式指针 rebind 载体**：`pointer_traits<P>::rebind<U>` 在 C++98 用 `::other` 载体（契约 #26 已声明“std 为 alias”）。因此“同一份 C++98 风格 FancyPtr（`rebind<U>::other`）”在 std C++14 侧的 `pointer_traits::rebind` 得到的是 `rebind` 包装结构本身而非 `FancyPtr<U>`（p2 `pt.fancy.rebind` / p1 `dpa.const_pointer_fancy_c` 的 diff 即此），属**语言载体差异**（C++98 无法写 alias template），非库缺陷。
6. **上游共享边界（非缺陷）**：`uninitialized_copy` 在输入迭代器 `operator++` 抛异常时会少析构一个已构造元素（p7 `exc.inc_ctor=3/dtor=2`）。经与 std 侧逐值对照 **完全一致**（同为 `for (; first != last; ++first, ++cur)` 中 `++first` 抛异常时 `++cur` 未执行），不构成 B1/B3，仅记录。
7. **契约 #45 pointer_safety 载体**：非真正 scoped enum、可默认构造、无 noexcept —— 契约已声明的 C++98 载体差异；运行语义（值 0/1/2、relaxed、空操作、返回原指针）实测与 std 一致。
8. **std 版本差异（非缺陷）**：gcc 5.4 libstdc++ 无 `is_always_equal`（C++17 名字）与 `pointer_safety` 公开名，导致老机 std 侧部分对照探针不可编译；不影响 cxx14 侧结论。

---

## 5. 未解决 / 需 lead 裁决

1. **R2-memory-002 的契约归属**：若 lead 认为 K3（`memory.md` §2 “无 element_type 的类模板指针 … rebind 同理不可用”）应涵盖“有 element_type 但无 rebind 成员的类模板指针”，则该条降级为已声明边界，B2 计数归零；否则按 B2/P3 登记。判据：负向用例 `neg_pointer_traits_rebind_missing.cpp` 使用的是**非模板** `NoRebindPtr`，未覆盖本形态。
2. **R2-memory-001 的影响面延伸**：缺陷实体在 `detail/container/allocator.hpp` 的共享 `__alloc_construct_ops`，公共 allocator_traits 与容器子集 traits 共用；若 lead 判定 memory 模块只对公共面负责，条目仍成立（复现走公共 `cxx14::allocator_traits`），但修复影响可能波及容器模块（本任务不改产品源码，仅报告）。
3. 未验证 win11 MSVC 专用探测分支（`CXX14_COMPILER_MSVC` 的 decltype 探测与本缺陷的 const& 分派是两处独立逻辑）。

---

## 6. 复现资产清单（全部已落盘）

本机目录：`/home/wpx/桌面/tmp/cxx14-local/hunt-reports/memory/`

```text
common.hpp                         差分探针公共头（std / cxx14 双语宏）
p1_alloc_traits.cpp                分配器 traits 全表差分
p2_ptr_align_addr.cpp              pointer_traits / align / addressof / uses_allocator / pointer_safety
p3_uninit.cpp                      uninitialized_* / destroy 差分 + 异常安全
p4_hooks_stateful.cpp              construct/destroy 钩子、抛异常钩子、有状态 POC、allocate 边界
p6_overaligned_cxx14.cpp           over-aligned 扩展（cxx14 侧，ASan/UBSan/LSan）
p7_exc_iterators.cpp               抛异常输入迭代器 / 目标构造抛 / copy_n
p8_traits_corners.cpp              is_empty / make_unsigned / 小 size_type max_size / allocator<void>
p9_default_n_throw.cpp             uninitialized_default_n 异常安全
findings/f1_construct_nonconst_ref_only.cpp       缺陷 001 编译失败面最小复现
findings/f2_construct_nonconst_ref_overload.cpp   缺陷 001 运行期差异最小复现
findings/f3_pointer_traits_template_rebind.cpp    缺陷 002 最小复现
findings/*.final.log / *.final.out                规范构建命令的逐字输出（含 g++ 15.2 错误文本）
p*_cxx14.out / p*_std.out / p*.diff / *.m32.out  逐值差分与 -m32 结果
```

远端：`ubuntu16:~/r2hunt-memory/`、`centos6:~/r2hunt-memory/`（同套探针 + `include/` 源码树 + 各编译器输出，可原样复跑 §1.3 矩阵）。

---

## 7. 计数与结论

| 类别 | 数量 | 条目 |
|---|---|---|
| B1 背离 std | **1** | R2-memory-001（P2）：construct 非 const 左值引用钩子——std 命中非 const 重载，本库命中 const 重载（同根因另有“仅非 const 重载 → 硬编译错误”表现） |
| B2 接口缺失 | **1** | R2-memory-002（P3）：pointer_traits 模板指针 rebind 缺 replacement 回退（待 lead 按 K3 契约范围裁决，可能归零） |
| B3 行为有误 | **0** | — |
| 合计 P1/P2/P3 | 0 / 1 / 1 | 无 P1（无数据丢失/UB/泄漏/崩溃） |

除上述两条外：7 组双标准差分探针 + 1 组 over-aligned 专有探针在 g++15.2/clang22/g++5.4/clang3.8/g++4.4.7/clang3.4、x86-64 与 -m32 上输出一致；ASan/UBSan/LSan/_GLIBCXX_DEBUG 全清；契约 K1/K2/K3、align 非 2 幂、pointer_safety 载体差异均按契约声明复核为非缺陷。
