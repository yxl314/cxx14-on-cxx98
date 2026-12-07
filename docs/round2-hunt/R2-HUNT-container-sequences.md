# R2-HUNT-container-sequences —— 序列容器盲猎报告

> 任务：task-9（团队 hunter-seq）｜模块：`container` 序列容器半区
> 范围：`src/include/cxx14/container/{vector,deque,list,forward_list,array}.hpp`（含 `vector<bool>`）
> 实验目录：`hunt-reports/container-seq/`（含一键复现 `run_all.sh`）
> 判定口径：`docs/round2-hunting-spec.md` §0（B1/B2/B3；语言限制与纯编译期差异不记；契约已声明 C/D 不记）
> 契约对照：`docs/test-contract/container-sequences.md`（`container.md` 在本工作区不存在，按序列半区契约对照）
> 盲猎声明：未读取 `第五轮bug审查.md` 与 `reports/` 历史缺陷清单/结论。

## 结论摘要

| 分类 | 条数 | 编号 |
|---|---|---|
| **B1** 背离 std | 0 | — |
| **B2** 应提供接口缺失/不可用 | 1 | R2-CONTAINER-SEQ-001 |
| **B3** 提供接口行为有误 | 2 | R2-CONTAINER-SEQ-002、-003 |
| P1（崩溃/泄漏/数据丢失/UB） | **0** | — |

- 运行期值语义、边界、异常安全、迭代器算术、`vector<bool>` 位代理/位迭代器、`array`、splice/merge/sort/unique/remove、
  input-iterator 分派等大面积与 `std` C++14 **逐值一致**（见 §4 未发现清单）；ASan/UBSan/LSan/valgrind 全程零报告。
- 三条发现均为**编译期不可用**或**有状态 allocator 语义偏差**，无内存安全后果（allocator 归属检测 `mismatch=0`）。
- 最严重：**`deque` 以 `std::` 命名空间内的类型为元素（`std::string`/`std::pair`/`std::vector` 等）时，填充构造/赋值/resize/insert
  直接编译失败**（R2-CONTAINER-SEQ-001，P2/B2）——现代宿主 libstdc++（gcc 15 / clang 22）下 `cxx14::deque<std::string>` 基本不可用。

---

## 缺陷清单

### R2-CONTAINER-SEQ-001（P2，B2）`deque<E>`（E 关联 `namespace std`）的填充/赋值/析构路径编译失败

- **现象**：元素类型的关联命名空间含 `std` 时（`std::string`、`std::pair<int,int>`、`std::vector<int>` …），
  `cxx14::deque` 的 `deque(n,v)`、`operator=(const deque&)`、`resize(n)`、`resize(n,v)`、`assign(n,v)`、
  `assign(first,last)`、`insert(pos,n,v)`、`insert(pos,first,last)` 实例化即编译失败：
  unqualified `_Destroy(first,last,alloc)` 经 ADL 同时命中 `cxx14::__deque_detail::_Destroy` 与宿主
  `std::_Destroy`（`/usr/include/c++/15/bits/alloc_traits.h:1026`），报 **ambiguous**。
  `deque<int>`、`deque<cxx14::pair<...>>`、用户自定义类型（全局/自有命名空间）均正常；`vector/list/forward_list`
  同元素类型同操作均正常。仅 `deque` 的实现用了未限定的 `_Destroy`（`deque.hpp:493/512/535/574`）。
- **最小复现**：`hunt-reports/container-seq/repro_deque_string.cpp`

```cpp
// repro_deque_string.cpp
#include <cxx14/container/deque.hpp>
#include <string>
int main()
{
  cxx14::deque<std::string> d;
  d.resize(4, std::string("x"));   // 也可 d.assign(3, std::string("y")) / deque<std::string> d(3, std::string("x"))
  return 0;
}
```
  std 对照 `repro_deque_string_std.cpp`：

```cpp
#include <deque>
#include <string>
#include <cstdio>
int main()
{
  std::deque<std::string> d;
  d.resize(4, std::string("x"));
  d.assign(3, std::string("y"));
  for (std::deque<std::string>::iterator i = d.begin(); i != d.end(); ++i) std::printf("%s\n", i->c_str());
  return 0;
}
```

- **复现命令**：
  - 被测：`g++ -std=c++98 -I /home/wpx/桌面/tmp/cxx14-local/on_cxx98/src/include -fsyntax-only repro_deque_string.cpp`
  - 对照：`g++ -std=c++14 repro_deque_string_std.cpp -o rds && ./rds`
  - 交叉：`clang++ -std=c++14 -I .../src/include -fsyntax-only repro_deque_string.cpp`（同样失败）
  - 老编译器交叉：`ssh centos6 g++ -std=c++98 -I .../include -fsyntax-only repro_deque_string.cpp` → **通过**（rc=0）；
    `ssh ubuntu16` 同上 → **通过**（rc=0）。
- **实际输出**（本机 gcc 15.2.0，逐字节选）：

```
.../src/include/cxx14/container/deque.hpp:512:15: error: call of overloaded '_Destroy(cxx14::_Deque_iterator<std::__cxx11::basic_string<char>, std::__cxx11::basic_string<char>&, std::__cxx11::basic_string<char>*>&, cxx14::_Deque_iterator<std::__cxx11::basic_string<char>, std::__cxx11::basic_string<char>&, std::__cxx11::basic_string<char>*>&, cxx14::detail::container::allocator<std::__cxx11::basic_string<char> >&)' is ambiguous
.../src/include/cxx14/container/deque.hpp:493:15: error: ... ambiguous
.../src/include/cxx14/container/deque.hpp:574:15: error: ... ambiguous
note: candidate 1: 'void cxx14::__deque_detail::_Destroy(_ForwardIterator, _ForwardIterator, _Alloc&)'
note: candidate 2: 'void std::_Destroy(_ForwardIterator, _ForwardIterator, _Allocator&)'   // bits/alloc_traits.h:1026
```
  **std 输出**（`-std=c++14` 同程序）：
```
y
y
y
```
- **复现矩阵**（本机 gcc15，仅编译；✔=通过，✘=失败）：

| deque 操作 | `int` | `std::string` | `std::pair<int,int>` | `std::vector<int>` | `cxx14::pair` |
|---|---|---|---|---|---|
| `deque(n,v)` / `copy assign` / `resize(n[,v])` / `assign(n)` / `assign(range)` / `insert(pos,n,v)` / `insert(pos,range)` | ✔ | ✘ | ✘ | ✘ | ✔ |
| `push_back/push_front/emplace_back/emplace_front/insert(pos,v)/erase/clear/swap/比较/at/shrink_to_fit/ctor_copy/ctor_range` | ✔ | ✔ | ✔ | ✔ | ✔ |

- **分类**：**B2**（契约声明这些接口为 A/等价，`container-sequences.md` §1.3 #54/#56/#64/#66 行 94/96/104/106；
  实现使合法 C++14 用法（`deque<std::string>`）无法构造/赋值）。**不是**纯编译期差异：不是报错文本/SFINAE 形状差异，
  而是同一合法程序在 std 可编译运行、在本库无法编译；也不是 C++98 语言限制（旧编译器上可编译）。
- **契约是否已声明**：未声明（契约把这些接口列为 A，未登记任何类型限制）。
- **影响评级说明**：工作区矩阵目标含 ubuntu26/gcc15 与 clang22（宿主 libstdc++ 15 会引入 `std::_Destroy(first,last,alloc)`），
  故在受支持宿主上 `deque` 基本不能装 `std::string`/`std::pair`/`std::vector` 等标准类型。绕法：改用 `vector/list`，
  或用自有命名空间的包装类型（见实验 `compile_matrix2_deque_*.cpp`）。无内存安全后果，故 P2 而非 P1。

---

### R2-CONTAINER-SEQ-002（P2，B3）`propagate_on_container_copy_assignment=true` 时序列容器拷贝赋值不传播分配器实例

- **现象**：用户分配器以**嵌套类型**声明 `propagate_on_container_copy_assignment = true_type` 且实例不等时，
  按 C++14 [container.requirements.general] 表 95，拷贝赋值 `a = b` 应把 `b` 的分配器实例传播给 `a`（`get_allocator()` 变为 b 的实例）。
  本库 `vector/deque/list/forward_list` 拷贝赋值后 `get_allocator()` 仍是旧实例（std 是本库 4 个容器全部不一致）。
  库内自有分配器归属一致（全局“指针→分配实例”登记表 `mismatch=0`），**无跨 allocator 释放/UB**，仅分配器身份（及后续分配归属）与 std 不同。
  本库的无序容器已按 POC-CA 分派（`detail/container/hashtable.hpp`），序列容器未分派：
  `list.hpp:116` 定义了 `_S_propagate_on_copy_assign()` 但全库无调用点；`vector/deque/forward_list` 连定义都没有。
- **最小复现**：`hunt-reports/container-seq/probe_alloc2.cpp`（完整可编译；核心如下）

```cpp
template<bool B, class TD, class TF> struct sel { typedef TD type; };
template<class TD, class TF> struct sel<false, TD, TF> { typedef TF type; };
template<class T> struct A {
  typedef T value_type; typedef T* pointer; typedef const T* const_pointer;
  typedef T& reference; typedef const T& const_reference;
  typedef std::size_t size_type; typedef std::ptrdiff_t difference_type;
  template<class U> struct rebind { typedef A<U> other; };
  typedef NS::true_type propagate_on_container_copy_assignment;   // NS = std / cxx14
  typedef NS::false_type propagate_on_container_move_assignment;
  typedef NS::false_type propagate_on_container_swap;
  typedef NS::false_type is_always_equal;
  int id; A() : id(0) {} explicit A(int i) : id(i) {}
  template<class U> A(const A<U>& o) : id(o.id) {}
  pointer allocate(size_type n) { return (pointer)::operator new(n*sizeof(T)); }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  pointer address(reference r) const { return &r; }
  const_pointer address(const_reference r) const { return &r; }
  size_type max_size() const { return (size_type)-1/sizeof(T); }
};
int main() {
  NS::vector<int,A<int> > a((A<int>(5))), b((A<int>(7)));
  a.push_back(1); b.push_back(9); b = a;
  printf("%d\n", b.get_allocator().id);   // std: 5（传播）；本库: 7（未传播）
}
```

- **复现命令**：
  - 被测：`g++ -std=c++98 -I .../src/include -O1 probe_alloc2.cpp -o pa2_lib && ./pa2_lib`
  - 对照：`g++ -std=c++14 -DSELECT_STD -O1 probe_alloc2.cpp -o pa2_std && ./pa2_std`
- **实际输出**（本机 gcc15 逐字；centos6 gcc4.4.7 与 ubuntu16 gcc5.4 上复跑**逐行相同**）：

```
# cxx14（被测）                                # std C++14（对照）
pocca vector copy-assign alloc=7 size=1         pocca vector copy-assign alloc=5 size=1
pocca deque  copy-assign alloc=7 size=1         pocca deque  copy-assign alloc=5 size=1
pocca list   copy-assign alloc=7 size=1         pocca list   copy-assign alloc=5 size=1
pocca flist  copy-assign alloc=7                pocca flist  copy-assign alloc=5
pocca mismatch=0                                pocca mismatch=0
```
- **分类**：**B3**（接口存在、行为与 std 不同）。
- **契约是否已声明**：`docs/test-contract/container-sequences.md` **未声明** POC-CA 边界（§1.2 #22/#23 行 57-58 只声明
  「POCMA/is_always_equal 为不传播近似」；§1.4 #71 行 116 只写移动赋值分派）。`docs/cxx14兼容说明.md:138` 也只声明
  POCMA/is_always_equal。注：`docs/第五轮处理报告.md:101` 有一行“POC-CA 仅无序容器按它分派”的既有设计说明，
  但它不属于规范 §5 所指的 `docs/test-contract/` 契约，故仍按未声明记录，**建议 lead 裁决**（若判为已知 B 类近似可降级/剔除）。
- P2 理由：标准明确要求、4 个序列容器全缺失、可用“拷贝后手动重建容器/避免 POC-CA=true 分配器”绕过；无 UB。

---

### R2-CONTAINER-SEQ-003（P3，B3）`select_on_container_copy_construction` 钩子被序列容器忽略

- **现象**：分配器提供 `select_on_container_copy_construction()` 钩子时，C++14 规定容器拷贝构造用
  `allocator_traits<A>::select_on_container_copy_construction(src.get_allocator())` 的结果做新容器的分配器。
  本库序列容器的 `detail::container::allocator_traits::_S_select` 是无条件兜底（`allocator.hpp:1126-1132`：
  `static _Alloc2 _S_select(_Alloc2& a, ...) { return a; }`），钩子永不调用 → 拷贝构造得到源分配器副本而非钩子返回值（std 全额不一致）。
  注：同一库的 `detail/memory/allocator_traits.hpp:163-177` 有正确的成员钩子探测（`__has_select`），两套 traits 行为不一致。
- **最小复现**：`hunt-reports/container-seq/probe_alloc2.cpp`（同一 TU，核心如下）

```cpp
template<class T> struct SA {
  typedef T value_type; typedef T* pointer; typedef const T* const_pointer;
  typedef T& reference; typedef const T& const_reference;
  typedef std::size_t size_type; typedef std::ptrdiff_t difference_type;
  template<class U> struct rebind { typedef SA<U> other; };
  typedef NS::false_type propagate_on_container_copy_assignment;
  typedef NS::false_type propagate_on_container_move_assignment;
  typedef NS::false_type propagate_on_container_swap;
  typedef NS::false_type is_always_equal;
  int id; SA() : id(0) {} explicit SA(int i) : id(i) {}
  template<class U> SA(const SA<U>& o) : id(o.id) {}
  SA select_on_container_copy_construction() const { return SA(id + 100); }   // 钩子
  pointer allocate(size_type n) { return (pointer)::operator new(n*sizeof(T)); }
  void deallocate(pointer p, size_type) { ::operator delete(p); }
  pointer address(reference r) const { return &r; }
  const_pointer address(const_reference r) const { return &r; }
  size_type max_size() const { return (size_type)-1/sizeof(T); }
};
int main() {
  NS::vector<int,SA<int> > v((SA<int>(5))); v.push_back(1);
  NS::vector<int,SA<int> > c(v);
  printf("%d\n", c.get_allocator().id);   // std: 105（钩子生效）；本库: 5（忽略钩子）
}
```

- **复现命令**：同 002（`probe_alloc2.cpp` 两标准各编一次）
- **实际输出**（本机 gcc15；centos6/ubuntu16 复跑相同）：

```
# cxx14（被测）                                # std C++14（对照）
soccc vector copy-ctor alloc=5                  soccc vector copy-ctor alloc=105
soccc deque  copy-ctor alloc=5                  soccc deque  copy-ctor alloc=105
soccc list   copy-ctor alloc=5                  soccc list   copy-ctor alloc=105
soccc flist  copy-ctor alloc=5                  soccc flist  copy-ctor alloc=105
soccc mismatch=0                                soccc mismatch=0
```
- **分类**：**B3**；契约未声明该钩子边界（`container-sequences.md` 未提及 SOCCC；`memory.md:64` 只声明
  `detail/memory` 的 traits 有钩子调用，容器走的是另一套 traits）。
- P3 理由：C++11 新增的 allocator 可选钩子，C++98 生态分配器通常不定义；源码注释（`allocator.hpp:1127`）明示为 C++98 兜底。
  无 UB/泄漏，仅在用户分配器**显式提供**该钩子时 `get_allocator()`/分配归属与 std 不同。

---

## 4. 覆盖与未发现（结论 = 这些面未发现 B1/B2/B3）

> 方法：同一份探针源码用 `-DSELECT_STD` 分叉，`-std=c++98` 编 `cxx14::`、`-std=c++14` 编 `std::`，逐值/逐行 diff；
> 每轮 lib 侧开 `-fsanitize=address,undefined`（含 LSan），并做 C++14 std 对照与老编译器/`-m32` 复跑。

| # | 覆盖面 | 探针 | 规模/结果 |
|---|---|---|---|
| 1 | vector 构造/赋值/assign/reserve/shrink/clear/resize/insert/erase/push/pop/at/`operator[]`/front/back/data/迭代器/swap/比较 | `p1_vector.cpp` | 66 项断言，lib/std 逐行一致 |
| 2 | vector/`vector<bool>` 随机操作差分（含扩容、insert fill/range、shrink、swap、copy/assign） | `fuzz_vector.cpp` | 4,000 + 2,000 步随机，逐行一致；ASan/UBSan 零报告 |
| 3 | deque 随机操作差分（两端/中间 insert、erase、resize、assign、swap、比较、越界 at） | `fuzz_deque.cpp` | 5,000 步随机 + 300 元素跨块扫描/跨块迭代器算术，一致 |
| 4 | list / forward_list 随机操作差分（sort/reverse/unique/remove/merge/splice/splice_after/insert_after/erase_after/resize/assign/swap/比较） | `fuzz_list.cpp` | list 5,000 步 + forward_list 4,000 步，一致（含合法空区间 `splice_after(before_begin, begin)`） |
| 5 | 非平凡元素类型（`std::string`）运行期差分 + LSan 泄漏检测 | `fuzz_str2.cpp` | vector 1,500 / list 1,200 / forward_list 800 / deque 800 步随机，一致；零泄漏 |
| 6 | 异常安全：元素拷贝构造/拷贝赋值/默认构造/比较器抛异常；分配失败逐点注入（1..8 次 allocate 失败） | `probe_exc.cpp`、`probe_fail.cpp` | 12 + 88（分配失败逐点）+ 7（比较器抛异常）个场景：抛异常后 size/hash/元素值/live 计数/分配块数/跨 allocator 释放计数全部与 std 一致；无泄漏、无数据丢失 |
| 7 | 有状态 allocator：copy ctor/assign、不等实例、POC-SW=true 交换（含 id 交换）、POC-MA 运行时判据、tag 移动构造+alloc、tag 移动赋值（相等/不等） | `probe_alloc.cpp`、`probe_alloc2.cpp` | 除 002/003 两处外全部一致；POC-SW 分配器交换已验证**正确**（无差异）；跨 allocator 释放 `mismatch=0` |
| 8 | input iterator 分派（`istream_iterator`、自造单遍 input iterator、forward iterator）：构造/assign/insert、空区间、返回位置 | `probe_input.cpp` | 全部一致（含单遍迭代器解引用计数：lib 与 std 相同，无二次消费） |
| 9 | `array`：聚合初始化、`fill/swap/比较/get/tuple_size/tuple_element/at/const/空数组 N=0` | `probe_misc.cpp` | 全部一致 |
| 10 | `vector<bool>`：位代理赋值/取反/flip、字边界 insert/erase（0~70 步长 7）、位迭代器随机访问算术/比较/反向迭代器、copy/assign/resize/compare/swap、`at/front/back`（含 const/越界）；`deque<bool>` 常规操作 | `probe_misc.cpp`、`fuzz_vector.cpp`、`probe_edge2.cpp` | 全部一致 |
| 11 | emplace 0~3 元（vector/deque/list/forward_list，含返回迭代器） | `probe_misc.cpp` | 全部一致（8 元上限按契约 B 类，未展开） |
| 12 | move-only 元素（私有拷贝 + tag 移动构造/赋值）：`reserve`/`insert(tag)`/`erase`/`deque insert`/`list splice`/`forward_list push_front` | `probe_misc.cpp` | 全部一致 |
| 13 | 编译期可用性矩阵：4 容器 × 5 元素类型 × 20 操作 | `compile_matrix/`、`compile_matrix2_*.cpp` | 仅 deque + `std::` 关联类型命中 001；其余全通过 |
| 14 | 自赋值/自 swap、空容器 swap/clear/erase(begin,end)/shrink、空 deque/list/forward_list 操作 | `probe_edge2.cpp` | 全部一致 |
| 15 | `max_size()`/超限构造、`reserve/resize/insert` 超限的异常类型 | `probe_misc.cpp` | `reserve/resize/insert` 超限均与 std 同为 `length_error`；`vector(n)` 超限本库 `bad_alloc` vs std `length_error`（`container-sequences.md` §1.2 #17 已声明该 B 边界，**不记**） |

**明确未发现**（同样逐值一致）：

- 迭代器类别/算术/`iterator→const_iterator` 转换、`cbegin/cend/crbegin/crend`、反向迭代器。
- list/forward_list 的 `sort` 稳定性、`merge`、`unique(pred)`、`remove_if`、`reverse`；`list::splice` 三种形态（跨容器/单元素/区间）。
- `swap` 自身/空容器/不同 allocator（POC-SW=true）交换；拷贝赋值自赋值安全；tag 自移动守卫。
- `vector<bool>` 与 `deque` 的 `at()` 越界 `out_of_range`；比较运算字典序（含空容器/前缀/短长度）。
- `forward_list::splice_after` 合法空区间 `(before_begin, begin)` 两侧均 no-op（与 std 一致；契约 §1.7 #123 所记
  “继承边界”形态 `before_first==before_last==before_begin` 未作为缺陷计入：std GCC15 实测同样泄漏，属上游继承行为，契约已登记）。
- `forward_list::sort` 比较器抛异常后 std GCC15 与本库**同样**出现环/双释放（`fl_sort_min.cpp`，两侧输出与崩溃行为相同）——
  属宿主 libstdc++ 同源缺陷，非本库引入，按 B1 口径（与 std 一致）不记；`list::sort` 比较器抛异常后两侧均保全部元素且无泄漏
  （元素顺序 std 规定 unspecified，顺序不同不记）。

## 5. 工具与交叉验证证据

| 手段 | 结果 |
|---|---|
| ASan + UBSan + LSan（`-fsanitize=address,undefined`，lib 侧全部探针） | **零 ERROR / 零泄漏**（`grep -c 'ERROR: AddressSanitizer\|runtime error'` = 0） |
| valgrind memcheck（`probe_exc.cpp`，`--leak-check=full`） | 退出码 0，零错误；输出与 std 参考逐行一致 |
| `-D_GLIBCXX_DEBUG`（`fuzz_deque.cpp` lib 侧） | 输出与 std 参考一致，无宿主 debug 断言 |
| 老编译器 centos6 gcc 4.4.7（`-std=c++98`，`~/r2hunt-seq/`） | `p1_vector/fuzz_vector/fuzz_deque/probe_exc/probe_input/probe_alloc/probe_misc` 输出与**本机 C++14 std 参考逐行相同**；仅 002/003 两处差异同样复现（→ 编译器无关的真实行为差异）。`fuzz_list` 因探针用了 gcc4.4 不接受的模板外 `typename` 未编过（探针写法问题，非库问题） |
| ubuntu16 gcc 5.4（同标准 + `-std=c++14` std 对照） | 全部探针（含 `fuzz_list`）lib 输出 = std 输出 = 本机 std 参考；002/003 同样复现 |
| `-m32`（本机 gcc15 `-m32`，lib 与 std 两侧） | `fuzz_vector/fuzz_deque/fuzz_list`、`probe_exc/p1_vector` 等 32 位 lib ≡ 32 位 std ≡ 64 位结果（仅 `max_size`/超限 ctor 等实现定义量与 64 位不同，属预期；`probe_alloc` 差异仅 002/003） |
| 001 的环境依赖 | centos6 gcc4.4.7 / ubuntu16 gcc5.4 上 `deque<std::string>` **可编译**；本机 gcc15.2 + clang22（宿主 libstdc++ 15）**失败** → 与宿主 libstdc++ 是否声明 `std::_Destroy(first,last,alloc)` 相关；ubuntu26 矩阵宿主即 gcc15，故在本项目受支持宿主上仍属有效缺陷 |

## 6. 复现资产索引（`hunt-reports/container-seq/`）

| 文件 | 用途 |
|---|---|
| `run_all.sh` | 一键复现 3 条发现 + 差分回归（含 sanitizer 统计） |
| `repro_deque_string.cpp` / `repro_deque_string_std.cpp` | 001 最小复现（被测 / std 对照） |
| `probe_alloc2.cpp` | 002/003 最小复现（4 容器 × POC-CA/SOCCC，两侧同源编译） |
| `common.hpp` | 差分公共设施（容器选择宏、RNG、内容哈希、比较辅助） |
| `p1_vector.cpp`、`fuzz_vector.cpp`、`fuzz_deque.cpp`、`fuzz_list.cpp`、`fuzz_str2.cpp`、`probe_input.cpp`、`probe_exc.cpp`、`probe_fail.cpp`、`probe_misc.cpp`、`probe_alloc.cpp`、`probe_edge2.cpp` | §4 各覆盖面的差分探针 |
| `compile_matrix/gen.py`、`compile_matrix/gen2.py`、`compile_matrix2_*.cpp` | 容器 × 元素类型 × 操作的编译期可用性矩阵（001 的证据矩阵） |
| `fl_sort_min.cpp` | forward_list::sort 抛异常行为（std/库同源，非缺陷） |
| `remote/{centos6,ubuntu16}/` | 老编译器复跑输出（与本地 std 参考逐行 diff 的证据） |

## 7. 未解决 / 限制

1. `deque` 的 001 是否只影响宿主 libstdc++ ≥ 某版本未逐版本二分（已确认：gcc4.4.7/5.4 通过，gcc15.2/clang22 失败；本项目矩阵含 gcc15）。
2. 契约文件 `docs/test-contract/container.md` 在本地工作区不存在（只有 `container-sequences.md` 与 `container-associative.md`），
   本报告按序列半区契约对照；若 lead 处有汇总版 `container.md` 需要再核一遍 002/003 是否被登记为 B 类。
3. 002 的 POC-CA、003 的 SOCCC 是否按“已知设计近似”豁免，需 lead 按用户口径裁决（本报告已按规范 §5 记录，并附上
   `docs/cxx14兼容说明.md:138`、`docs/第五轮处理报告.md:101` 的既有说明供裁决）。
4. 90 分钟硬截止下未做的事：`vector<bool>` 的 `hash<vector<bool>>`（DR1182）数值无法与 std 跨实现比较，仅验证存在性未做；
   超大容量/内存耗尽路径未压测；并发（TSan）不属序列容器契约面，未做。
