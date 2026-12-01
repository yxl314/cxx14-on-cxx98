# stack / queue / priority_queue C++14 分支矩阵（GCC 6.4 → cxx14）

> 排版范围：手写代码；移植头保持 GCC 原文镜像（行号可按锚点 grep 复核）。
> **口径**：按 `__cplusplus == 201402L` 对 GCC 6.4 源文件中的每个 `#if/#elif` 求值，取 **C++14
> 编译器会编译的分支**；C++11 主分支 / C++14 子分支用 cxx14 设施（tag move、定长 emplace、trait）
> 落地，C++98-only 回退与 C++17+ 分支跳过。方法论原文见 `docs/待办事项.md` §2.1 与
> `AGENT_BRIEF.md` §5。
>
> 本轮适配器属**复核**性质：三个头在 task-29 已按 GCC 6.4 改造完成、均无 `__cplusplus` 条件分支，
> 任务是逐条确认「现版实现 = C++14 选中分支语义」并给出落地行号；只有发现实质差异才改码。
> **复核结论：`stack.hpp` / `queue.hpp` 代码零改动（17 项等价/保留）；`priority_queue.hpp` 修正
> 1 项实质差异（删除 GCC/C++14 均不提供的六个比较运算符，见 §2.1）；底层 `algorithm.hpp` 只读
> 评估，发现 2 项支撑层缺口（不属本任务写范围）记入 §2.2/§2.3。**

- 生成日期：2026-11-27（task-5，owner `adaptor-dev`，分支 `feat/cxx14-adaptor`）
- 依据源（`ref/gcc-6.4/bits/`，与仓库内 `src/third_party/gcc-6.4/include/c++/6/bits/` 同文件一致；
  `stl_stack.h` 仅 ref 版有一处注释笔误 `pop_front`/`pop_back`，代码相同）：
  `stl_stack.h` 335 行、`stl_queue.h` 632 行（queue 段 95~353、priority_queue 段 395~628）、
  `stl_heap.h` 540 行
- 现版头：`src/include/cxx14/container/stack.hpp` 279 行、`queue.hpp` 279 行、
  `priority_queue.hpp` 253 行；底层 `src/include/cxx14/detail/container/algorithm.hpp` 547 行
  （只读评估，不在本任务写范围）
- 回归基线：main `52e9f44`；本轮改动面 = `priority_queue.hpp`（删 6 运算符 + 注释）、
  `container_priority_queue_test.cpp`（对应断言 + 口径探针）、三个头的 C++14 复核注释、两份文档

> **状态更新（最终 main `d273387`）**：本文是分支时点记录。文中列出的「他人基线/已知问题」
> （5 个 move 测试 TU 的 23 条 `-Wmismatched-new-delete`、Windows `sys/socket.h` 缺失与
> `functional_hash.hpp` 的 17 条 `-Wlong-long`、list.hpp C++14 分支差分阻塞、`container_set_test`
> 空引用 UB 等）均已由 platform / vector / set 任务修复并合入 main；最终三端 0 警告、ctest（当时快照）57/57、
> asan-test/ubsan-test 全过，以 `README.md` 与 `docs/el6_gcc44验证.md` 为准。

## 0. 总览

### 0.1 条件项统计（与源文件 grep 一致）

| 源文件 | 总行数 | `#if/#elif` 总数 | 含 `__cplusplus` 处数 | `#elif` | 对应 cxx14 头 |
|---|---|---|---|---|---|
| `bits/stl_stack.h` | 335 | 8 | 7 | 0 | `container/stack.hpp` |
| `bits/stl_queue.h` | 632 | 13 | 12 | 0 | `container/queue.hpp`（queue 段）+ `container/priority_queue.hpp`（priority_queue 段） |
| `bits/stl_heap.h` | 540 | 2 | 1 | 0 | `detail/container/algorithm.hpp`（只读评估） |
| **合计** | **1507** | **23** | **20** | **0** | — |

3 处非 `__cplusplus` 的 `#if` 均为 include guard（`stl_stack.h:56`、`stl_queue.h:56`、
`stl_heap.h:55`），逐条列在 §1 各表首行；三个源文件均无 `#elif`、无嵌套 `#if`。统计命令：

```bash
cd ref/gcc-6.4/bits
for f in stl_stack.h stl_queue.h stl_heap.h; do
  echo "$f lines=$(wc -l < $f) conds=$(grep -cE '^#[[:space:]]*(if|ifdef|ifndef|elif)' $f) \
cplusplus=$(grep -c '__cplusplus' $f) elif=$(grep -c '#elif' $f)"
done
# stl_stack.h lines=335 conds=8  cplusplus=7  elif=0
# stl_queue.h lines=632 conds=13 cplusplus=12 elif=0
# stl_heap.h  lines=540 conds=2  cplusplus=1  elif=0
```

现版三头复核：`grep -cE '^#[[:space:]]*(if|elif).*__cplusplus'` 均为 **0**（`stack.hpp` /
`queue.hpp` / `priority_queue.hpp` 已无 `__cplusplus` 条件分支；`priority_queue.hpp` 仅剩 include
guard 与 GCC 4.4 的 `#pragma GCC system_header` 条件）。

### 0.2 处置统计（按矩阵行）

| 处置 | 行数 | 分布 |
|---|---|---|
| **等价/保留**（现版已是 C++14 选中分支语义，本轮未改码） | 17 | stack 5 / queue 5 / priority_queue 7 |
| **改写**（include guard 改名为 cxx14 头宏） | 3 | 3 个源文件各 1 |
| **跳过**（C++14 选中分支中按全库 C++98 约定不实现的项 + C++98-only 未选中项） | 14 | 理由逐条见 §1 说明与 §2.4~§2.7 |
| **本轮修改**（源文件无对应项，历史误加 → 删除） | 1 | priority_queue 六个比较运算符（§2.1） |
| **合计矩阵行** | **35** | 覆盖全部 23 个条件项（多子项条件拆行，`#` 列后缀 a/b/c 同属一个条件） |

## 1. 逐条矩阵

列说明：`行区间` 为 GCC 6.4 源文件 1-based 行号；`C++14 求值` 为 `__cplusplus == 201402L`
下条件真假；`选中分支` 为 C++14 编译器实际编译的代码；`落地位置` 给 `文件:行` 可 grep 锚点。

### 1.1 `bits/stl_stack.h`（335 行）→ `container/stack.hpp`（279 行）

| # | 源文件 | 行区间 | 条件原文 | C++14 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| S1 | stl_stack.h | 56-57 | `#ifndef _STL_STACK_H` / `#define _STL_STACK_H 1` | 未定义 → 进入 | 整文件 | 改写 | `stack.hpp:1-2`（`_CXX14_CONTAINER_STACK_HPP`） | include guard 按 cxx14 命名改名；作用等价（3 个源文件 guard 共 3 项）。 |
| S2 | stl_stack.h | 61-63 | `#if __cplusplus >= 201103L` | 真 | `#include <bits/uses_allocator.h>` | 跳过 | 无（`stack.hpp:33-37` include 清单不含） | 仅服务 allocator 扩展构造 / `uses_allocator` 特化；本库 C++98 无分配器传播约定，全库统一跳过（§2.4）。 |
| S3 | stl_stack.h | 103-106 | `#if __cplusplus < 201103L` | 假 | 空（不写 `__glibcxx_class_requires(_Tp,_SGIAssignableConcept)` 与 `(_Sequence,_BackInsertionSequenceConcept)`） | 跳过 | 无（`stack.hpp:64-84` 无概念宏） | 概念宏只在 `_GLIBCXX_CONCEPT_CHECKS` 调试开关下展开；C++14 分支同样不含该段（共享体的 `__glibcxx_class_requires2` 本库亦整体删除，属调试设施，§2.7）。 |
| S4 | stl_stack.h | 117-121 | `#if __cplusplus >= 201103L` | 真 | `template<typename _Alloc> using _Uses = enable_if<uses_allocator<_Sequence,_Alloc>::value>::type;` | 跳过 | 无 | 仅为 allocator 扩展构造提供默认模板实参（同 S2/S5c）；C++98 无 `using` 别名与 `uses_allocator`。 |
| S5a | stl_stack.h | 143-146 | `#if __cplusplus < 201103L` … `#else`（同一条件 `139-172`） | 假 → 取 `#else` | `explicit stack(const _Sequence& __c) : c(__c) { }` | 等价/保留 | `stack.hpp:95-100`：`explicit stack(const _Sequence &__c) : c(__c)` | 逐字等价（保留 explicit）。 |
| S5b | stl_stack.h | 148-150 | 同上 `139-172` | 假 → 取 `#else` | `explicit stack(_Sequence&& __c = _Sequence()) : c(std::move(__c)) { }` | 等价/保留（C++98 载体化） | `stack.hpp:90-93`：`stack() : c()`；`stack.hpp:102-113`：`stack(const cxx14::tag<stack>&)` / `operator=(const cxx14::tag<stack>&)` | C++14 的「默认构造（默认实参）+ 右值容器构造」在本库落为「默认构造 + `const _Sequence&` 拷贝构造」（临时容器按拷贝降级）；C++14 的隐式移动构造/赋值由 tag 载体承担。 |
| S5c | stl_stack.h | 152-171 | 同上 `139-172` | 假 → 取 `#else` | 5 个 allocator 扩展构造（模板 `<typename _Alloc, typename _Requires = _Uses<_Alloc>>`）：`stack(const _Alloc&)`、`stack(const _Sequence&, const _Alloc&)`、`stack(_Sequence&&, const _Alloc&)`、`stack(const stack&, const _Alloc&)`、`stack(stack&&, const _Alloc&)` | 跳过 | 无 | 同 §2.4：C++98 无 allocator 传播，本库容器构造不接收 allocator 实参；不影响标准用法。 |
| S6 | stl_stack.h | 221-230 | `#if __cplusplus >= 201103L` | 真 | `void push(value_type&&)`；`template<typename... _Args> void emplace(_Args&&...) { c.emplace_back(std::forward<_Args>(__args)...); }` | 等价/保留（C++98 载体化） | `stack.hpp:145-150`：`push(const cxx14::tag<value_type>&)`；`stack.hpp:152-212`：`emplace` 0~8 元定长重载 | 右值 push→tag（委派底层容器 tag `push_back` / `emplace_back`）；变参 emplace→0~8 元（variadic 支撑层契约；9 元起编译失败，负向用例 `neg_container_adaptor_emplace9` 固化）。 |
| S7 | stl_stack.h | 250-258 | `#if __cplusplus >= 201103L` | 真 | `void swap(stack&) noexcept(__is_nothrow_swappable<_Tp>::value) { using std::swap; swap(c, __s.c); }` | 等价/保留 | `stack.hpp:220-225`：`void swap(stack &__s) { using std::swap; swap(c, __s.c); }` | 保留 `using std::swap; swap(c, __s.c)` ADL 形态；`noexcept`/`__is_nothrow_swappable`（C++11 设施）删去（C++98 动态异常规格不等价，不写）。 |
| S8a | stl_stack.h | 321-325 | `#if __cplusplus >= 201103L`（同一条件 `320-330`） | 真 | `template<...> void swap(stack<_Tp,_Seq>&, stack<_Tp,_Seq>&) noexcept(noexcept(__x.swap(__y))) { __x.swap(__y); }` | 等价/保留 | `stack.hpp:270-275` | noexcept 删去，其余逐字等价（类内 friend 声明 `stack.hpp:71-77` 与新命名空间全局 swap 匹配）。 |
| S8b | stl_stack.h | 327-329 | 同上 `320-330` | 真 | `struct uses_allocator<stack<_Tp,_Seq>, _Alloc> : public uses_allocator<_Seq,_Alloc>::type { };` | 跳过 | 无 | 同 §2.4。 |

### 1.2 `bits/stl_queue.h`（632 行）→ `container/queue.hpp`（279 行）/ `container/priority_queue.hpp`（253 行）

#### 1.2.1 queue 段（源 95~353 行）

| # | 源文件 | 行区间 | 条件原文 | C++14 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| Q1 | stl_queue.h | 56-57 | `#ifndef _STL_QUEUE_H` / `#define _STL_QUEUE_H 1` | 未定义 → 进入 | 整文件 | 改写 | `queue.hpp:1-2`（`_CXX14_CONTAINER_QUEUE_HPP`） | include guard 改名；priority_queue 段独立成头，故 `priority_queue.hpp:1-2` 用 `_CXX14_CONTAINER_PRIORITY_QUEUE_HPP`。 |
| Q2 | stl_queue.h | 61-63 | `#if __cplusplus >= 201103L` | 真 | `#include <bits/uses_allocator.h>` | 跳过 | 无（`queue.hpp:26-30`） | 同 S2（§2.4）。 |
| Q3 | stl_queue.h | 113-117 | `#if __cplusplus >= 201103L` | 真 | `template<typename _Alloc> using _Uses = ...;` | 跳过 | 无 | 同 S4。 |
| Q4a | stl_queue.h | 146-148 | `#if __cplusplus < 201103L` … `#else`（同一条件 `141-174`） | 假 → 取 `#else` | `explicit queue(const _Sequence& __c) : c(__c) { }` | 等价/保留 | `queue.hpp:85-90` | 逐字等价（保留 explicit）。 |
| Q4b | stl_queue.h | 150-152 | 同上 `141-174` | 假 → 取 `#else` | `explicit queue(_Sequence&& __c = _Sequence()) : c(std::move(__c)) { }` | 等价/保留（C++98 载体化） | `queue.hpp:80-83`（`queue() : c()`）；`queue.hpp:91-102`（tag 移动构造/赋值） | 同 S5b。 |
| Q4c | stl_queue.h | 154-173 | 同上 `141-174` | 假 → 取 `#else` | 5 个 allocator 扩展构造（同 S5c 形状，类名换成 `queue`） | 跳过 | 无 | 同 §2.4。 |
| Q5 | stl_queue.h | 245-254 | `#if __cplusplus >= 201103L` | 真 | `push(value_type&&)` + 变参 `emplace` | 等价/保留（C++98 载体化） | `queue.hpp:145-150`（push tag）；`queue.hpp:152-212`（emplace 0~8） | 委派底层容器 `push_back(tag)` / `emplace_back`；`pop` 调 `pop_front`（`queue.hpp:214-218`），默认容器 `cxx14::deque`。 |
| Q6 | stl_queue.h | 274-282 | `#if __cplusplus >= 201103L` | 真 | `void swap(queue&) noexcept(__is_nothrow_swappable<_Tp>::value)` | 等价/保留 | `queue.hpp:220-225` | 同 S7。 |
| Q7a | stl_queue.h | 344-348 | `#if __cplusplus >= 201103L`（同一条件 `343-353`） | 真 | 非成员 `swap(queue<_Tp,_Seq>&, queue<_Tp,_Seq>&) noexcept(...)` | 等价/保留 | `queue.hpp:270-275` | 同 S8a。 |
| Q7b | stl_queue.h | 350-352 | 同上 `343-353` | 真 | `struct uses_allocator<queue<_Tp,_Seq>, _Alloc> : ...` | 跳过 | 无 | 同 §2.4。 |

#### 1.2.2 priority_queue 段（源 395~628 行）

| # | 源文件 | 行区间 | 条件原文 | C++14 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| Q8 | stl_queue.h | 408-412 | `#if __cplusplus >= 201103L` | 真 | `template<typename _Alloc> using _Uses = ...;` | 跳过 | 无 | 同 S4。 |
| Q9a | stl_queue.h | 437-441 | `#if __cplusplus < 201103L` … `#else`（同一条件 `430-474`） | 假 → 取 `#else` | `explicit priority_queue(const _Compare& __x, const _Sequence& __s) : c(__s), comp(__x) { make_heap(...); }` | 等价/保留 | `priority_queue.hpp:87-92` | 现版少 `explicit`（更宽松），见 §2.6 弱化差异。 |
| Q9b | stl_queue.h | 443-447 | 同上 `430-474` | 假 → 取 `#else` | `explicit priority_queue(const _Compare& __x = _Compare(), _Sequence&& __s = _Sequence()) : c(std::move(__s)), comp(__x) { make_heap(...); }` | 等价/保留（C++98 载体化） | `priority_queue.hpp:73-77`（默认构造）+ `79-85`（`explicit priority_queue(const _Compare&)`） | C++14 的「comp 默认 + 右值容器默认」两种调用形态拆成默认构造与 comp-only 构造；临时容器按拷贝降级；整体移动由 tag 载体（`priority_queue.hpp:105-117`）承担。 |
| Q9c | stl_queue.h | 449-473 | 同上 `430-474` | 假 → 取 `#else` | 6 个 allocator 扩展构造：`(const _Alloc&)`、`(const _Compare&, const _Alloc&)`、`(const _Compare&, const _Sequence&, const _Alloc&)`、`(const _Compare&, _Sequence&&, const _Alloc&)`、`(const priority_queue&, const _Alloc&)`、`(priority_queue&&, const _Alloc&)` | 跳过 | 无 | 同 §2.4。 |
| Q10a | stl_queue.h | 503-512 | `#if __cplusplus < 201103L` … `#else`（同一条件 `491-524`） | 假 → 取 `#else` | 区间构造 `(first, last, const _Compare& __x, const _Sequence& __s)`（4 参均无默认实参） | 等价/保留（两重载合并） | `priority_queue.hpp:94-103` | 现版把 C++14 的两个区间构造重载合并为一个带默认实参的模板 `(first, last, const _Compare& = _Compare(), const _Sequence& = _Sequence())`：调用面等价（2/3/4 参均可），lvalue/rvalue 容器均按拷贝降级；C++14 原 4 参无默认重载与本库合并形态兼容。 |
| Q10b | stl_queue.h | 514-523 | 同上 `491-524` | 假 → 取 `#else` | 区间构造 `(first, last, const _Compare& __x = _Compare(), _Sequence&& __s = _Sequence())` | 等价/保留（并入 Q10a） | `priority_queue.hpp:94-103` | 同 Q10a（合并说明）。 |
| Q11 | stl_queue.h | 564-579 | `#if __cplusplus >= 201103L` | 真 | `push(value_type&&)`（push_back 后 `push_heap`）+ 变参 `emplace`（emplace_back 后 `push_heap`） | 等价/保留（C++98 载体化） | `priority_queue.hpp:144-149`（push tag）+ `151-220`（emplace 0~8） | 堆调用顺序与 GCC 原文一致：push 后 `cxx14::push_heap`；emplace 后同样 `push_heap`。 |
| Q12 | stl_queue.h | 600-610 | `#if __cplusplus >= 201103L` | 真 | `void swap(priority_queue&) noexcept(__is_nothrow_swappable<_Tp>::value && __is_nothrow_swappable<_Compare>::value) { using std::swap; swap(c, ...); swap(comp, ...); }` | 等价/保留 | `priority_queue.hpp:229-235` | 保留双 swap（容器 + 比较器，有状态比较器随容器交换，测试固化）；noexcept 删去。 |
| Q13a | stl_queue.h | 616-621 | `#if __cplusplus >= 201103L`（同一条件 `615-627`） | 真 | 非成员 `swap(priority_queue<_Tp,_Sequence,_Compare>&, ...)` noexcept(...) | 等价/保留 | `priority_queue.hpp:243-249` | 同 S8a。 |
| Q13b | stl_queue.h | 623-626 | 同上 `615-627` | 真 | `struct uses_allocator<priority_queue<...>, _Alloc> : ...` | 跳过 | 无 | 同 §2.4。 |

### 1.3 `bits/stl_heap.h`（540 行）→ `detail/container/algorithm.hpp`（547 行，只读评估）

| # | 源文件 | 行区间 | 条件原文 | C++14 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| H1 | stl_heap.h | 55-56 | `#ifndef _STL_HEAP_H` / `#define _STL_HEAP_H 1` | 未定义 → 进入 | 整文件 | 改写 | `algorithm.hpp:1-2`（`_CXX14_CONTAINER_ALGORITHM_HPP`） | guard 改名；本文件不属 task-5 写范围，只读评估。 |
| H2a | stl_heap.h | 466-487、494-508（条件 `455-535`） | `#if __cplusplus >= 201103L` | 真 | `is_heap_until(first, last)`、`is_heap_until(first, last, comp)`（C++11 新增算法，实现委托共享体 `std::__is_heap_until`） | 跳过/待补 | 无（`algorithm.hpp:373-543` 只含 push/pop/make/sort_heap） | 支撑层缺口（§2.3）：C++14 公开面缺 4 个堆查询函数；`priority_queue` / `stack` / `queue` 均不依赖（GCC 原文适配器只用 make/push/pop_heap），故不影响本任务交付；建议支撑层任务后续补齐。 |
| H2b | stl_heap.h | 517-520、530-534（条件 `455-535`） | `#if __cplusplus >= 201103L` | 真 | `is_heap(first, last)`、`is_heap(first, last, comp)`（委托 `is_heap_until`） | 跳过/待补 | 无 | 同 H2a。 |

共享主体（`stl_heap.h:57-452`，无 `#if`）在 C++98/11/14 三模式是同一份实现，已有移植：
`__push_heap`(`algorithm.hpp:373`)、`__push_heap_aux`(390)、`push_heap`(399/411)、`__adjust_heap`(421)、
`__pop_heap`(446)、`pop_heap`(457/470)、`__make_heap`(479)、`make_heap`(500/508)、
`__sort_heap`(517)、`sort_heap`(530/538)；适配器用到的 4 个算法（make/push/pop/sort_heap）全部就位。
但 GCC 源用 `_GLIBCXX_MOVE`（C++14 下 = `std::move`）搬元素，现版按值拷贝 → §2.2 支撑层缺口。

### 1.4 源文件外的差异（本轮唯一改码项）

| # | 对象 | 源文件对应 | 现版旧行为 | 处置 | 落地位置 | 说明 |
|---|---|---|---|---|---|---|
| X1 | priority_queue 比较运算符 | **无对应项**：GCC 6.4 `stl_queue.h:613` 明写 `// No equality/comparison operators are provided for priority_queue`（GCC 4.4.7 同文，C++14 标准亦不提供） | 提供了 `==`/`<`/`!=`/`>`/`<=`/`>=` 六个运算符（按 stack/queue 形状误加） | **本轮修改：删除** | `priority_queue.hpp` 已无运算符；删除位置原为旧版 256-310 行，现 236-249 为非成员 swap | 依据/影响/验证见 §2.1。 |

## 2. 未决 / 风险与差异说明

### 2.1 本轮修改：删除 priority_queue 的六个比较运算符（唯一代码语义改动）

**依据（三重）**

1. GCC 6.4 源 `bits/stl_queue.h:613`：`// No equality/comparison operators are provided for priority_queue.`
   且该文件 priority_queue 段（395~628 行）无任何运算符定义；
2. GCC 4.4.7（el6 权威老编译器）同文件同注释（`/usr/include/c++/4.4.7/bits/stl_queue.h:562`），
   即 C++98 与 C++14 两个口径都不提供；
3. C++14 标准（N4140 [container.adaptors]）只为 `stack`/`queue` 提供关系运算符，`priority_queue`
   不提供。**语义上也不可靠**：priority_queue 的内部堆序列不唯一（push 序列/区间构造不同 → 相同
   多重集可有不同底层序列），逐元素 `==` 不构成稳定可观察语义；GCC 注释 "No equality/comparison
   operators" 正是因此。

**改动**

- `src/include/cxx14/container/priority_queue.hpp`：删除 6 个模板运算符与仅供其使用的
  `container_adaptor_detail::__pq_equal/__pq_less` 助手、两个类内 friend 声明；文件头补 2026-11-27
  复核说明。非成员 `swap`（C++14 选中分支 `stl_queue.h:615-627`）保留。
- `src/tests/container_priority_queue_test.cpp`：删除 8 条运算符断言（原 287-305 行段）；
  构造函数用例里两处 `f == d` / `g = d` 的堆等价断言改为「完整 pop 序列相等」（`__drain` 助手，
  语义更强）；新增 **C++98 SFINAE 探针** `has_equal_operator` 固化口径：
  - `std::queue<int>` 检出 ==（探针自检，C++98 标准提供）；
  - `cxx14::priority_queue<int>` 检不出 ==（本库口径）；
  - `std::priority_queue<int>` 检不出 ==（与 std 一致）。
- 副产物：`container_priority_queue_test` 运行时检查数 **1155 → 1150**（删 8 + 增 3），
  `container_stack_queue_test` 保持 2292，均 0 failures（本机 g++15 / el6 g++4.4.7 实测）。

**全仓依赖排查**：`grep -rn 'cxx14::priority_queue' src/ docs/ --include=*.cpp --include=*.hpp --include=*.md`
命中仅 `container_priority_queue_test.cpp`、负向用例 `neg_container_adaptor_priority_no_random.cpp`
（只构造不比较）与文档；map/set/tree/hashtable 等模块**无任何** priority_queue 使用，删除无连锁影响。

**probe 家族自验（lead 要求）**：`probe_headers` 88 项 FAIL 5、`probe_include_order` 3919 项
FAIL 52、`probe_modes`（clang++）220 项 FAIL 105 —— 三项计数与 lead 给的 main 基线完全一致
（headers 5 / include_order 52 / modes 182 中的 clang 子集），失败项**无一来自**
`stack.hpp` / `queue.hpp` / `priority_queue.hpp` 或本次改动（逐个失败明细溯源：
`deque.hpp:2338` clang `-Wdeprecated-builtins`、`vector.hpp:72` `length_error`、`vector.hpp:1743/1760`、
`list.hpp:1084` 等，均属 deque/vector/list 任务范围），见 §3.4。

### 2.2 支撑层缺口 1：堆算法的 C++14 移动语义未落地（`algorithm.hpp`，不在本任务写范围）

GCC 6.4 `stl_heap.h` 的**共享主体**（C++98/C++11/C++14 同一份代码）用 `_GLIBCXX_MOVE` 搬运
元素；`bits/move.h` 中 C++11 起 `_GLIBCXX_MOVE(x)` = `std::move(x)`，即 **C++14 口径下堆算法是
移动语义**（`__push_heap` 形参仍按值，但由 `_ValueType __value = _GLIBCXX_MOVE(*(__last-1))` 移入，
内部逐层 `= _GLIBCXX_MOVE(...)`）。现版 `algorithm.hpp:373-543` 按值拷贝移植（C++98 下
`_GLIBCXX_MOVE` 即恒等），因此：

- 可观察语义对可拷贝元素完全一致（本任务测试 2292 + 1150 checks、与 std 差分均通过）；
- **边界**：不可拷贝（仅 tag 可移动）元素不能用于 `priority_queue` —— 已在
  `docs/容器_stack_queue_对齐.md` §1.3 与测试注释固化；C++14 下相同元素类型可工作。
- 建议：后续支撑层任务把堆算法改为 tag move 版（`_ValueType __value(cxx14::move(...))` 等），
  可解除该边界；本轮按任务约定**不改 `algorithm.hpp`**，仅记录。

### 2.3 支撑层缺口 2：`is_heap` / `is_heap_until` 未实现（`algorithm.hpp`，不在本任务写范围）

`stl_heap.h` 唯一 `__cplusplus` 条件 `455-535` 在 C++14 下为真 → 选中 C++11 新增的 4 个函数
（`is_heap_until` ×2、`is_heap` ×2）。现版 `algorithm.hpp` 只移植适配器所需的
make/push/pop/sort_heap（各 2 重载），未移植上述 4 个函数。适配器不依赖（GCC 原文
`priority_queue` 仅用 make/push/pop_heap），故本任务交付不受影响；记为支撑层 C++14 口径缺口，
建议后续补齐（实现可照搬共享体 `__is_heap_until`/`__is_heap` + 4 个公开重载）。

### 2.4 已知跳过：allocator 扩展构造 / `uses_allocator` 特化（全库统一口径）

C++14 分支中 stack/queue/priority_queue 各有 5/5/6 个 allocator 扩展构造，以及三个
`uses_allocator` 特化；本库 C++98 无分配器传播约定（容器 allocator 由类型参数决定、构造不接收
allocator 实参），全库各容器任务一致跳过。影响面：仅 `scoped_allocator_adaptor` 一类用法不可用，
标准常规用法（默认分配器）不受影响。`docs/容器_stack_queue_对齐.md` §1.2 已记录。

### 2.5 弱化差异：`_Sequence&&` 容器移动构造无 tag 形态（stack/queue/priority_queue 各 1~2 处）

C++14 分支的「右值容器构造」（`stack(_Sequence&& = _Sequence())`、
`priority_queue(const _Compare&, _Sequence&&)`、区间构造的 `_Sequence&&` 重载）在本库没有独立的
tag 载体形态（`const cxx14::tag<_Sequence>&`），而是由同名 `const _Sequence&` 重载承接：临时容器
按拷贝、`cxx14::move(lvalue_container)` **不能**直接传入适配器。影响：仅多一次容器拷贝（可观察
语义等价：被移动后的源容器状态在 C++98 无移动语义约定下不可依赖）；标准常规用法不受影响。
本轮不改：新增 tag 构造属接口扩展（非 C++14 分支逐字落地），且对无 tag 移动构造的自定义容器
反而不如 C++14 的「无 move 则拷贝」通用；如需，后续以支撑层 `move_traits` 分派方式统一加。

### 2.6 弱化差异：构造函数的 `explicit` 修饰（更宽松）

C++14 分支把 `stack(const _Sequence&)`、`stack(_Sequence&& = _Sequence())`、
`queue(...)`、`priority_queue(const _Compare& = _Compare(), _Sequence&& = _Sequence())`、
`priority_queue(const _Compare&, const _Sequence&)` 均标 `explicit`。现版：容器构造已 `explicit`；
**默认构造与非 explicit 的 `priority_queue(const _Compare&, const _Sequence&)` 更宽松**
（如 `priority_queue<int> pq = {cmp, cont};` 在 C++14 非法、本库合法）。不影响标准用法，本轮
不改（避免为形式重写引入回归；§5.5 原则）。

### 2.7 其它语义等价 / 调试设施差异（不改码）

| 项 | GCC 6.4 原文 | 本库落地 | 等价性 |
|---|---|---|---|
| 容器级比较运算 | `operator==` 用 `__x.c == __y.c`；`operator<` 用 `__x.c < __y.c`（要求容器有容器级运算符） | `cxx14::equal` / `cxx14::lexicographical_compare` 逐元素比较（`stack.hpp:44-62`、`queue.hpp:35-53`） | 可观察语义与字典序完全一致；代价：要求自定义底层容器提供 `begin()/end()` |
| 默认比较器 | `less<typename _Sequence::value_type>`（`std` 命名空间） | `cxx14::detail::container::less<...>`（`priority_queue.hpp:52-54`） | `a < b` 语义相同；换命名空间是为不依赖 include 顺序（顶层 `cxx14::less` 被 smart_ptr 兼容层占用） |
| 概念宏 / 调试断言 | `__glibcxx_class_requires*`、`__glibcxx_requires_nonempty`、`__glibcxx_requires_valid_range` | 全部删除 | 宏仅在 `_GLIBCXX_CONCEPT_CHECKS`/`_GLIBCXX_DEBUG` 调试开关下生效，默认构建为空语句 |
| `noexcept` / `constexpr` / `= delete` / `using` 别名 / `auto` / `decltype` / `initializer_list` / 变参 / 右值引用 | 直接使用 | 按库既有 C++98 约定改写或不实现（tag move、0~8 元 emplace、删 noexcept 等） | 见各条 §1 说明；对 C++98 可观察行为无影响 |
| 可见性/诊断宏 | `_GLIBCXX_VISIBILITY`、`_GLIBCXX_BEGIN_NAMESPACE_VERSION`、`__glibcxx_requires_*` | 删除 | 头文件级库无 ABI 版本命名空间需求 |
| priority_queue 比较运算符 | 不提供（源 613 行注释） | 旧版误加 6 个 | **本轮已删除**（§2.1） |
| GCC 4.4 编译误报 | — | `priority_queue.hpp:7-9`：GCC 4.4 `-O2` 的 `-Wuninitialized` 误报用头级 `#pragma GCC system_header` 屏蔽 | 仅 GCC 4.4.x 生效，其余编译器无影响（历史修复 `d24638a`） |

## 3. 复核命令与结果摘要

### 3.1 条件求值复核

条件均为简单比较（无宏组合、无嵌套），按 `__cplusplus == 201402L` 人工 + 机械求值：
20 处 `__cplusplus` 条件中，`__cplusplus >= 201103L` 共 **15 处** → 真；`__cplusplus < 201103L`
共 **5 处**（S3、S5、Q4、Q9、Q10）→ 假。逐条结果见各表「C++14 求值」列。可用
`g++ -std=c++14 -E -dM` 复核 `__cplusplus` 值：

```bash
echo | g++ -std=c++14 -E -dM -x c++ - | grep __cplusplus   # #define __cplusplus 201402L
```

### 3.2 三端门禁命令与结果（2026-11-27，本分支 `feat/cxx14-adaptor`）

**(a) 本机 g++ 15.2.0（Ubuntu）**：

```bash
cd /home/yxl/桌面/cxx14-work
bash scripts/gate-linux.sh --repo wt/adaptor --cxx g++ \
     --out logs/adaptor/gate-local-1 --jobs 4 --mode all --layout
```

结果（main 合并 deque/vector/list 后的 `4dd47ea` 树）：自测 54 TU **0 编译失败 / 0 运行失败**；
负向（当时快照）84/84 PASS**；**C++14 差分 4/4 PASS**（list.hpp 缺口已由 list 任务修复）；布局 **PASS**；
适配器两个 TU `container_stack_queue_test` **2292 checks / 0 failures / WARN 0**、
`container_priority_queue_test` **1150 checks / 0 failures / WARN 0**。
门禁整体仅余 **1 项 FAIL：23 警告 / 5 个 move 测试**（`-Wmismatched-new-delete`，platform
任务范围）；vector `-O2` 偶发与 diff 失败均已随 main 合并消失。

**(b) el6 g++ 4.4.7（老编译器权威门禁）**：

```bash
ssh -F ~/.ssh/config el6 'mkdir -p /tmp/cxx14-work-adaptor'
rsync -az --delete -e "ssh -F $HOME/.ssh/config" wt/adaptor/src/ el6:/tmp/cxx14-work-adaptor/src/
scp -F ~/.ssh/config scripts/gate-linux.sh el6:/tmp/gate-linux.sh
ssh -F ~/.ssh/config el6 '/tmp/gate-linux.sh --repo /tmp/cxx14-work-adaptor --cxx g++ \
     --out /tmp/gate-adaptor-self --jobs 4 --mode self'
ssh -F ~/.ssh/config el6 '/tmp/gate-linux.sh --repo /tmp/cxx14-work-adaptor --cxx g++ \
     --out /tmp/gate-adaptor-neg --jobs 4 --mode neg'
```

结果：**self = GATE_RESULT: PASS**（54/54、0 警告、0 失败；两个适配器 TU 2292 / 1150 checks、
0 failures、0 警告）；**neg = GATE_RESULT: PASS**（84/84）。
另按 lead 指示补跑 **el6 双编译器 `el6_ci.py` 等价门禁**（`/usr/local/bin/python3.11`）：

```bash
rsync -az --delete -e "ssh -F $HOME/.ssh/config" wt/adaptor/src/ el6:/tmp/cxx14-work-adaptor/src/
ssh -F ~/.ssh/config el6 'cd /tmp/cxx14-work-adaptor &&   /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4'
ssh -F ~/.ssh/config el6 'cd /tmp/cxx14-work-adaptor &&   /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 4'
```

结果（含 main 合并 deque/vector/list 后复跑）：**GCC 4.4.7 = PASS**（自测 54/54、0 警告、
负向（当时快照）84/84、布局/port_audit 全过，34.4s）；**GCC 9.1.1 = PASS**（自测 54/54、0 警告、
负向（当时快照）84/84、布局/port_audit 全过，50.5s）。

**(c) windows MSYS2 UCRT64 g++ 16.2.0（现状记录）**：

```bash
bash scripts/win-sync.sh wt/adaptor adaptor-dev
ssh -F ~/.ssh/config windows 'C:\msys64\usr\bin\bash.exe -lc \
     "bash /c/Users/yxl/cxx14-win/bin/win-build.sh /c/Users/yxl/cxx14-win/adaptor-dev"'
```

结果：`errors 1 / warnings 17`，与 main 基线**完全一致**且**均非适配器文件**：
`diamond_resource_test.cpp:23: sys/socket.h` 不存在（POSIX 资源测试，platform 任务范围）+
17 处 `-Wlong-long` 在 `detail/container/functional_hash.hpp`（LLP64 下 64 位常量，platform
任务范围）。适配器三个头与两个测试 TU 在 g++ 16.2 下无错误/无告警（platform 任务修复前 ctest
未能跑完，按 AGENT_BRIEF §6(d) 记录现状；platform 分支合入后复跑）。

### 3.3 测试计数（回归基线对照）

| TU | 基线（main `52e9f44`，g++15） | 本轮（g++15 / g++4.4.7） | 变化 |
|---|---|---|---|
| `container_stack_queue_test` | 2292 checks / 0 failures | 2292 / 0 · 2292 / 0 | 无（代码未动） |
| `container_priority_queue_test` | 1155 checks / 0 failures | 1150 / 0 · 1150 / 0 | 删 8 条运算符断言 + 增 3 条口径探针；拷贝等价断言改 pop 序列 |

### 3.4 probe 家族自验（lead 要求；与 main 基线对照）

```bash
cd wt/adaptor/src
python3.11 tools/probe/probe_headers.py      --repo . --cxx g++ --cxx clang++ --jobs 8
python3.11 tools/probe/probe_include_order.py --repo . --cxx g++ --cxx clang++ --jobs 8
python3.11 tools/probe/probe_modes.py        --repo . --cxx clang++ --jobs 8
```

| 探测项 | 本轮结果 | lead 给的 main 基线 | 结论 |
|---|---|---|---|
| `probe_headers` | 88 项，FAIL 5 | 88 项，FAIL 5 | 完全一致 |
| `probe_include_order` | 3919 项，FAIL 52 | 3919 项，FAIL 52 | 完全一致 |
| `probe_modes`（clang++ 子集） | 220 项，FAIL 104 | 440 项，FAIL 182（g+++clang++ 全量） | 只有 clang 子集，无本头来源失败 |

- `probe_headers` 的 5 项 FAIL 均因 clang `-Wdeprecated-builtins` 命中 `deque.hpp:2338`
  （经 `container.hpp`/`deque.hpp` 传递到 `queue.hpp`/`stack.hpp`/`cxx14.hpp` 单 TU）——
  deque 任务范围，非本次改动；
- `probe_include_order` 的 52 项 FAIL 错误源全部在 `vector.hpp:72`（`length_error`）与
  `array.hpp:52`；涉及 `priority_queue.hpp` 的 10 个「先包含 X → 再包含 priority_queue.hpp」
  失败对均是 `vector.hpp:72` 报错，**无一错误落在**我们三个头；
- `probe_modes`（clang++）：FAIL 明细全部来自 `deque.hpp:2338`、`vector.hpp:1743/1760`、
  `list.hpp:1084`（其它任务），我们两个测试 TU 的 FAIL 行均为「C++98 库头出现告警（deque 传递）」
  或「rc=1 错误全在 list.hpp」，无新增。

即：**删除运算符未引入任何新 probe 失败，三头相关项 0 告警 0 错误（继承自 deque/vector/list
的基线告警除外）**。

### 3.6 cxx_tools 门禁结果（lead 要求；`config/` 来自 main `7276790`）

| 工具 | 命令 | 结果 |
|---|---|---|
| `cxx-ci` | `PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.ci -c config/ci.toml` | **PASS**：clean / configure / build / test 全 ok，ctest（当时快照）57/57 passed**（`4dd47ea` 树，19.9s；vector `-O2` 偶发已随 main 合并修复） |
| `cxx-standardize` | `... -m cxx_tools.standardize -c config/standardize.toml --check <本任务文件>`（main `e65f84b` 起范围收窄：`src/include/cxx14/**` 移植头保持 GCC 原文排版、不做重排；main `72f6b2d` 起再排除 `src/tests/{negative,diff,cross}`；仅 `src/src`、其余 `src/tests`、`example` 在范围内） | 移植三头 **不在范围内**（与 `port_audit.py` 逐字保留率门禁一致）；显式跑本任务文件：processed 2 / changed 2 / failed 0（exit 1），差异为排版（tabs→2 空格、80 列）+ tidy 命名建议（report-only）。**按 lead 指示只 --check、不 --apply（全局排版由 lead 合并后统一执行）**；报告 `build/standardize/standardize.diff` |
| `cxx-audit` | `... -m cxx_tools.audit -c config/audit.toml all`（main `4dd47ea` 终态） | **AUDIT_RC=1**，分项如实记录：**asan / ubsan / debug 三项 BUILT ✓**；**asan-test PASS ✓**（1/1 测试命令通过）；**ubsan-test 56/57 通过，仅 `container_set_test:219` 空引用 UB 失败**（platform 任务范围，main 待合入，与本任务无关）；`tidy` **OK**（55 文件、**0 错误**、8066 warnings——`fail_on_warnings=false` 后为 report-only 基线噪声，适配器三头仅少量命名建议）；`compat` **FAIL 219 条**（全仓基线，较 main `4f2afb7` 时 245 条减少，**三个适配器头 0 命中**）；`cpd` **FAIL 145 组**（全仓基线，stack/queue 因 GCC 原文同构）。报告 `reports/summary.txt` |

### 3.5 本任务改动文件清单

| 文件 | 改动 | 类型 |
|---|---|---|
| `src/include/cxx14/container/priority_queue.hpp` | 删 6 个比较运算符 + 2 个私有比较助手 + 2 个 friend；补 C++14 复核注释 | 代码（语义，§2.1） |
| `src/include/cxx14/container/stack.hpp` | 仅补 C++14 口径复核注释（无代码改动） | 注释 |
| `src/include/cxx14/container/queue.hpp` | 仅补 C++14 口径复核注释（无代码改动） | 注释 |
| `src/tests/container_priority_queue_test.cpp` | 删运算符断言、拷贝断言改 pop 序列、增 SFINAE 口径探针 | 测试 |
| `docs/容器_stack_queue_对齐.md` | 口径/复核结论/矩阵索引/接口矩阵/计数同步 | 文档 |
| `docs/容器_stack_queue_C++14分支矩阵.md` | 本文件（23 条件项 + 1 源外项，35 行） | 文档 |
