# M-container 狩猎发现报告（task-24）

> 模块：`container`（`include/cxx14/container/` 17 头 + `detail/container/`）
> 仓库 HEAD：`d67d7f1`（= main `253a718` 合入）；分支 `hunt/container`（worktree 隔离）
> 方法：**只读代码**，差分/压力/sanitizer 探针全部放在本目录，未改 `include/`、`tests/`。
> 产出：本文件 + `probe/`（可复跑源码）。

## 0. 结论摘要

| 编号 | 严重度 | 结论 |
|---|---|---|
| **F-01** | **P2（新确认，未登记）** | `cxx14::vector::insert(pos, n, v)` / `insert(pos, first, last)` 返回 **void**，C++14 要求返回 `iterator` → 合法 C++14 代码编译失败 |
| B-01 | P3（继承基线边界） | `max_size()` 口径 = `SIZE_MAX / sizeof(T)`（与 GCC 6.4 `new_allocator` 一致），与现行 libstdc++ 的 `PTRDIFF_MAX` 口径不同；32 位下 `vector<int>::max_size()` 超过 `difference_type` 可表示上限 |
| B-02 | P3（继承基线边界） | `_M_next_bkt(n)` 对 `n==SIZE_MAX` 的 `n+1` 回绕：`rehash(SIZE_MAX)`/`reserve(SIZE_MAX)` 不抛 `length_error`，桶数回落小值；GCC 15 已修，GCC 6.4 基线同样存在 |
| — | — | 运行时语义（迭代器失效/异常安全/allocator/32 位/O3/哈希冲突/rehash 稳定性/move-only/比较器严格弱序）**未发现新缺陷**，全部差分/sanitizer 探针通过（数据见 §3） |

## 1. F-01（P2）：`vector::insert` 填充/区间重载返回类型错误

### 现象（最小复现）

```cpp
#include <cxx14/container/container.hpp>
int main() {
  cxx14::vector<int> v(3, 1);
  // C++14 [sequence.reqmts]：insert(p, n, t) 与 insert(p, first, last) 返回 iterator
  cxx14::vector<int>::iterator it = v.insert(v.begin(), (std::size_t)2, 7);  // 编译错误
  cxx14::vector<int>::iterator it2 = v.insert(v.begin(), a, a + 2);         // 编译错误
  return 0;
}
```

```
error: conversion from 'void' to non-scalar type
'cxx14::vector<int>::iterator' requested
```

std 侧（`-std=c++14` + `std::vector`）同一代码编译通过；**同一探针对照**：

```
vec_insert_value   ref=OK  cc=OK     # insert(pos, v) 返回 iterator：正确
vec_insert_n       ref=OK  cc=FAIL   # insert(pos, n, v)：cxx14 返回 void
vec_insert_range   ref=OK  cc=FAIL   # insert(pos, first, last)：cxx14 返回 void
vbool_insert_n     ref=OK  cc=OK     # vector<bool> 同功能正确返回 iterator
vbool_insert_range ref=OK  cc=OK
deq_insert_n       ref=OK  cc=OK     # deque 正确
deq_insert_range   ref=OK  cc=OK
list_insert_n      ref=OK  cc=OK
list_insert_range  ref=OK  cc=OK
```

- 证据文件：`_hunt/container/probe/api_compat.txt`（`bash api_compat.sh <repo>` 生成，共 43 条；仅这 2 条 ref=OK/cc=FAIL）。
- 代码位置：`include/cxx14/container/vector.hpp:1371-1381`
  ```cpp
  void
  insert(const_iterator __position, size_type __n, const value_type& __x)
  { _M_fill_insert(__position._M_cast(), __n, __x); }        // <- 应为 iterator
  template <typename _InputIterator>
  void
  insert(const_iterator __position, _InputIterator __first, _InputIterator __last)
  { insert(__position._M_cast(), __first, __last); }          // <- 应为 iterator
  ```
- 反差证据：同文件 `vector<bool>`（`stl_bvector` 改造段）、`deque.hpp:1969-1980`、`list.hpp` 均已按 C++14 返回 iterator；契约文档 `docs/test-contract/container-sequences.md` §1 行 38/39 也按 A 类登记但**未记录返回类型偏差**，能力对照表/负向用例均未登记 → 属未登记缺口，不是已知 WONTFIX。
- 影响：C++14 源码兼容性。`auto it = v.insert(pos, n, x);`、泛型代码（按标准签名取返回值）在 cxx14 上编译失败；仅编译期，无运行期 UB。
- 建议修法（交 task-25）：参照 `deque.hpp` — 记录 `__position - cbegin()` 后 `_M_fill_insert`，`return begin() + __offset;`；区间重载同理（空区间按标准返回 `position`）；补 `tests/unit/container/sequence_vector_insert_test.cpp` 返回值断言（含 n==0 / 空区间 / 扩容路径）。
- 复现平台：**全部平台**（编译期，与编译器/优化/位宽无关）。

## 2. 继承基线/已登记边界（非本模块新缺陷，建议契约登记或保持）

### B-01（P3）max_size 口径（GCC 6.4 基线语义 vs 现行 std）

```
64-bit: std::vector<int>().max_size()      = 2305843009213693951
        cxx14::vector<int>().max_size()    = 4611686018427387903  (= SIZE_MAX/4)
        std::unordered_map<int,int>().max_size()   = 576460752303423487
        cxx14::unordered_map<int,int>().max_size() = 2305843009213693951 (= SIZE_MAX/8)
32-bit: std::vector<int>().max_size() = 536870911；cxx14 = 1073741823 (> PTRDIFF_MAX/4)
```

根因：`detail/container/allocator.hpp:234-245` 的 `max_size()` 返回 `size_t(-1)/sizeof(_Tp)`
（**与 GCC 6.4 `ext/new_allocator.h` 原文一致**，移植保真）；现行 libstdc++ 在容器层
按 `PTRDIFF_MAX` 收窄。影响：32 位下 `max_size()` 超过 `difference_type` 表示上限
（[container.requirements] 隐含约束）；`reserve(max_size())` 可能申请 >2^31 元素使
iterator 差值溢出（需先真实分配，实际触发概率低）。属「忠实移植 GCC 6.4」的继承边界，
建议在契约 §B 边界登记口径，不建议为修此偏离上游语义。

### B-02（P3）`_M_next_bkt` 的 `n+1` 回绕（GCC 6.4 同源）

- `hashtable_policy.hpp:640-660`：`_M_next_bkt(n)` 用 `*__mid < __n + 1`；`n == SIZE_MAX`
  时 `n+1 == 0` → 二分落到最小素数，而非报错。
- 实测（64 位）：`rehash((size_t)-1)`：std GCC15 抛 `bad_alloc`；cxx14 **不抛**、桶数 17。
  `reserve((size_t)-1)`：双方都不抛（std 同样回绕，属上游通病），数组回落到 2。
- [unord.req] 要求 `n > max_size()` 时抛 `length_error`；实际仅荒谬入参可触发，且
  基线 GCC 6.4 同源；建议修复任务顺手加显式上界检查（低优先级，P3）。

### 已登记边界（本探针确认行为与登记一致，**非缺陷**）

| 边界 | 登记位置 | 验证 |
|---|---|---|
| POC-CA=true 且实例不等时，**sequence 容器拷贝赋值不传播**分配器 | 能力对照表 `R2-CONTAINER-SEQ-002`（WONTFIX） | `alloc_clean.cpp`：vector/list 命中登记行为 |
| 有序关联容器拷贝赋值不传播分配器 | `docs/test-contract/container-associative.md` §1 行 3 明文 | map 与 `alloc_clean.cpp` 实测一致 |
| `select_on_container_copy_construction` 固定兜底（不调用户钩子） | `R2-CONTAINER-SEQ-003`（P3 WONTFIX） | vector 拷贝构造 id 1 而非 101 |
| C++11 右值重载 → `cxx14::move(lvalue)` tag 载体；**直接传右值临时对象不承诺** | 各容器头 B 类边界注释 | 按载体写法（lvalue + `cxx14::move`）move-only 全部通过 |
| `forward_list` 无 `size()`；无 `push_back`/`rbegin` | 契约 §1.5 行 99/104（负向锁定） | api 探针一致 |
| `forward_list::splice_after` 空区间 `last==before_begin` 形态为继承边界 | 契约 §1.7（已登记） | 未作为缺陷重复登记 |

## 3. 未发现缺陷的覆盖与数据（可复跑）

所有探针均为「同一源码编译两次：`-std=c++14 -DREF_SIDE`（std 参考侧）vs
`-std=c++98`（cxx14 被测侧）」，逐行 diff 输出（实现自由度已剔除：unordered 迭代顺序
用交换律校验、bucket_count/capacity 不输出、erase 位置用 key 而非迭代器序号）。

| 探针 | 规模 | 结果 |
|---|---|---|
| `probe/fuzz_*`（差分随机模糊） | **1,440,154 op**：vector/deque/list/forward_list/map/multimap/set/multiset/unordered_*×4/stack/queue/priority_queue/vector<bool> + deque 块边界（±512B 边界尺寸 0..1281） | 6 配置**逐字节一致**：gcc15 `-O0`/`-O2`/`-O3`/`-O3 -D_FORTIFY_SOURCE=2`、`-m32`、clang22、gcc11（各 1,440,154 行 diff 全等） |
| 同上 + ASan+UBSan+LeakSanitizer（`-O1 -fsanitize=address,undefined`） | 1,440,154 op | rc=0，无 ASan/UBSan/泄漏报告，输出与未消毒版逐字节一致 |
| `probe/exc_invariants.cpp`（异常注入不变量） | 2,200 次不变量检查 × 11 容器（vector/deque/list/forward_list/map/multimap/set/multiset/unordered_*×4）：每次 op 让第 K 次拷贝抛 `bad_alloc`，检查 size/双次遍历校验和/有序性/bucket 覆盖/可用性 | std 与 cxx14 均 **0 失败**；cxx14 侧 ASan/UBSan/Leak 全干净（`final_live=0`），异常后容器保持有效、可继续插入/删除 |
| `probe/semantics.cpp` | 比较器等价类（map/set/multimap/multiset，含 |x| 等价类与逆序）、unordered rehash 后指针/引用稳定、erase 其它元素后引用稳定、map 引用稳定、deque 两端 push 引用稳定、list/forward_list splice 迭代器/引用稳定、全冲突哈希（ZeroHash 2000 键 + Mod3）、hash±0.0 契约、unordered_map<double> 用 -0.0 查找、9 类容器 6 种关系运算符 | 62 观测与 std **完全一致**，`fail=0` |
| `probe/api_semantics.cpp` | insert/erase 返回值（list/deque 全形态）、任意（含错误位置）hint insert（map/set/multimap/unordered_map）、自引用元素插入（扩容/嵌套 vector）、move-only `unique_ptr` tag 载体路径（vector/list/deque/forward_list/map：push/insert/emplace/erase/reserve/splice/operator[]）、emplace 0~8 元 | 35 观测与 std 一致，`fail=0` |
| `probe/api_compat.sh`（C++14 API 签名矩阵） | 43 条 C++14 常见调用（返回值/新成员/cbegin 等） | 41 条两边 OK；**2 条 FAIL = F-01**（见 §1） |
| `probe/alloc_clean.cpp` | POC-SW 真/假、POC-CA、SOC、tag 移动赋值（等/不等分配器） | 合规场景 `mismatch=0`、无泄漏；POC-SW 修复路径与 std 一致；POC-CA/SOC 命中已登记边界（§2） |
| `probe/probe_ms.cpp` / 32 位 | `max_size`、`reserve/rehash(SIZE_MAX)`、`reserve(max/2+1)` 异常类别 | 命中 B-01/B-02 继承边界 |

## 4. 平台矩阵（`_matrix/run_matrix.sh`，源码 = `git archive HEAD`）

| 标签 | 平台/编译器/配置 | 结果 | 备注 |
|---|---|---|---|
| `local-gcc15-O2-64` | localhost gcc 15.2 / O2 / 64 | **335/335 PASS, warns=0** | 全绿 |
| `local-gcc15-O3-32` | localhost gcc 15.2 / O3 / **-m32** | **334/335**，warns=2 | 唯一失败 `install_export_guard`（infra，32 位安装路径，非 container）；2 条 warning 在 `tests/unit/chrono/ratio_test.cpp`（long-long，非 container） |
| `ubuntu16-gcc54-O2-64` | ubuntu16 gcc 5.4 / O2 / 64 | **331/335** | 失败 4 项均 infra/负向门禁：`cross_compile_fail_repro_void_neg`、`gcc_tests`、`module_guard`、`negative_tests`；**container 49 个单测全 PASS** |
| `ubuntu22-gcc11-O2-64` | ubuntu22 gcc 11.4 / O2 / 64 | 快照传输失败（SSH banner 超时） | 主机负载/网络；非缺陷，可重跑 |
| `centos6-gcc447-O2-64` | centos6 gcc 4.4.7 / CMake 2.8.12 / 64 | configure PASS，**build FAIL** | 失败于 `atomic_diff_test`（atomic 模块 gcc4.4.7，非 container 范围，infra/修复任务负责） |
| `macos-appleclang-O2-64` | macos AppleClang 17 / O2 / 64 | 运行中（未在本次窗口完成） | 结果落 `_matrix/results/` |

> 说明：矩阵结果文件在 `_matrix/results/hunt-container-*.txt`（不入本分支提交，见 worktree
> 约定）；container 相关单测在各平台均未出现失败。

## 5. 复现方式（探针源码均在 `_hunt/container/probe/`）

```bash
cd _hunt/container/probe
python3 gen_ops.py ops.bin                     # 生成 1e5/类随机 op 流
g++ -std=c++14 -O2 -o fuzz_ref fuzz_ref.cpp
g++ -std=c++98 -O2 -I ../../../include -o fuzz_cc fuzz_cc.cpp
./fuzz_ref ops.bin > ref.trace && ./fuzz_cc ops.bin > cc.trace && diff ref.trace cc.trace
g++ -std=c++14 -O1 -g -fsanitize=address,undefined -DREF_SIDE -o excinv_ref exc_invariants.cpp
g++ -std=c++98 -O1 -g -fsanitize=address,undefined -I ../../../include -o excinv_cc exc_invariants.cpp
bash api_compat.sh ../../.. api_compat.txt     # F-01 证据
```

## 6. 给 task-25（修复）的建议

1. **F-01（P2，必修）**：`include/cxx14/container/vector.hpp:1371-1381` 两个 `insert`
   重载改为返回 `iterator`（record offset 后 `begin()+offset`；区间重载空区间返回
   `position`），补返回值回归断言；同步契约 `container-sequences.md` #38/#39 记录
   （修后仍为 A 类，无偏差）。
2. **B-01/B-02（P3）**：不建议改行为（忠实 GCC 6.4 基线）；在契约 §B 边界与
   `docs/cxx14与std的能力对照表.md` 登记「max_size 口径」「荒谬 rehash 入参不抛
   length_error」，或作为独立任务评估收敛到 `PTRDIFF_MAX` 口径。
3. 其余无运行时缺陷，**不要**为本报告未见问题做无依据改动；回归请直接使用
   `probe/` 下差分探针（1.44M op 可在数秒内跑完）。
