# 第三轮 A 类修复：map/set tag 移动不传播/不校验 allocator（A-CONTAINER-W2-004）

| 项 | 内容 |
|---|---|
| 任务 | task-197（第三轮 A 组；A 类 P2，有状态分配器下节点由错误实例释放） |
| 工作树 / 分支 | `/home/wpx/桌面/tmp/cxx14/wt-r3-fix-container` / `r3/fix-container`（接 task-190 `5edd9f5`） |
| 基线 | v6 `79e493f` + A-001 `009450d` + A-002 `03c3504` + A-003 `86f8d2b` + Wave-3 `5edd9f5` |
| 改动 | `map.hpp` / `multimap.hpp` / `set.hpp` / `multiset.hpp`（tag 移动构造/赋值委托 `_Rb_tree`）；新增 `assoc_allocator_move_stateful_test.cpp`（6 用例）；文档 2 处 + coverage 例外行号重映射 |
| 判定 | **A 类缺陷已修**：红（map ctor dst_id=0、mismatch=3；map assign mismatch=3）→ 绿（与 std 逐字节一致）；容器 41/41 TU PASS |

## 1. 缺陷与复现（红）

探针：`probe/round3/exc/repro_map_move_alloc.cpp`（`IdAlloc` 在分配块头写实例 id，deallocate 时 id 不符计 mismatch）。

```text
# v6 基线头文件（wt-integration @ 79e493f）：
map_move_ctor: dst_alloc_id=0 src_alloc_id=1 mismatched_free=3   (std expect 1/1/0)
map_move_assign: dst_alloc_id=2 mismatched_free=3                (std expect 2/0)
set_move_ctor: mismatched_free=0                                 (std expect 0)
rc=1
# std C++14 参考：
map_move_ctor: dst_alloc_id=1 src_alloc_id=1 mismatched_free=0
map_move_assign: dst_alloc_id=2 mismatched_free=0
set_move_ctor: mismatched_free=0   (rc=0)
```

**根因**：
1. **map/multimap tag 移动构造丢 allocator**：`map.hpp:192-194` / `multimap.hpp:163-165` 为
   `_M_t()` 默认构造后 `_M_t.swap(__x.get()._M_t)` → 目标 allocator 是默认实例（id=0），
   源树节点最终由错误 allocator 释放（mismatched_free=3，潜在 UB）。
2. **map/multimap/set/multiset tag 移动赋值不校验 allocator**：均为 `clear(); _M_t.swap(...)`。
   POCMA=false 且 allocator 不相等时，C++14 要求用**目标 allocator** 逐元素重建、源节点由
   **源 allocator** 释放；直接 swap 会把源节点换到目标容器，析构用目标 allocator 释放（错配 3 次）。
3. set/multiset tag 移动构造原已正确（显式传源 allocator），但赋值同样有此缺陷。

## 2. 修复（委托 `_Rb_tree` 既有 move-aware 实现）

`_Rb_tree` 已具备 C++14 语义的 tag 移动设施（`tree.hpp:1736 _Rb_tree(const tag<_Rb_tree>&)`
移动 key_comp + Node_allocator；`:2298 operator=(const tag<_Rb_tree>&)` 按
`_Move_storage = POCMA || is_always_equal` 分派 `_M_move_assign`），容器层直接复用：

```cpp
// 四个容器 tag 移动构造（原 _M_t() + swap）
map(const cxx14::tag<map>& __x) : _M_t(cxx14::move(__x.get()._M_t)) { }

// 四个容器 tag 移动赋值（原 clear() + swap）
operator=(const cxx14::tag<map>& __x)
{ if (&__x.get() != this) _M_t = cxx14::move(__x.get()._M_t); return *this; }
```

`_Rb_tree::_M_move_assign` 语义：
- POCMA=true 或 `is_always_equal`（如 `cxx14::allocator`）→ `_M_move_data(true_type)`：O(1) 接管；
- POCMA=false 且 allocator 不相等 → `_M_move_assign(false_type)`：`_Reuse_or_alloc_node` 以
  **目标 allocator** 重建全部节点，随后 `__x.clear()` 由**源 allocator** 释放源节点 → 无错配；
- 自 tag 赋值：容器层 `&__x.get() != this` + `_Rb_tree::operator=` 内层双保险 → no-op。

> C++98 近似说明：`_M_move_assign(false_type)` 在 C++98 无右值引用下以「复制构造到目标 allocator
> 节点」代替 C++14 的逐元素 move（该近似在 `tree.hpp` 原注释已登记）；**allocator 归属/配平语义
> 与 std 一致**（本缺陷的可观察部分），move-only value_type 在「不等 allocator 移动赋值」路径
> 仍受 C++98 载体限制（既有 documented B 边界，非本次回归引入）。

## 3. 绿（修后证据）

| 检查 | 结果 |
|---|---|
| 同一探针（修复后头文件） | `map_move_ctor: 1/1/0`、`map_move_assign: 2/0`、`set_move_ctor: 0`，**与 std 逐字节一致，rc=0** |
| 新回归 `assoc_allocator_move_stateful_test`（6 用例） | **6/6 PASS**（g++）；clang **6/6**、ASan **6/6**（0 leak） |
| 现有 `assoc_allocator_tag_move_regression_test`（BUG-TESTREWRITE-CONTAINER-001 修复回归） | **4/4 PASS**（不回归） |
| 容器 TU `ctest -R unit_container`（41 个） | **41/41 PASS** |
| 容器全量构建警告 | **0 warning** |

新回归覆盖（`src/tests/unit/container/assoc_allocator_move_stateful_test.cpp`）：
1. `MapMoveCtorPropagatesAllocator`：map tag 移动构造 → dst id=src id=1、mismatch=0、源空、值正确；
2. `MapMoveAssignUnequalAllocator`：POCMA=false 且 id 2≠1 → dst id 保持 2、mismatch=0、源空；
3. `MapMoveAssignEqualAllocatorO1`：allocator 相等 → O(1) 接管（swap 路径）；
4. `SetMoveCtorAndAssign`：set 构造/不相等赋值；
5. `MultiMapAndMultiSet`：multimap/multiset 同构路径 + 等键计数；
6. `SelfTagAssignSafe`：map/set 自 tag 赋值 no-op 且不丢节点。

## 4. 文档与覆盖率

- `docs/test-contract/container-associative.md`：
  - row 2 边界列「分配器不相等时的 tag 移动构造缺陷见 §6（红）」已过期 → 改为
    「tag 移动构造按 C++14 传播源 allocator（有状态分配器安全，A-CONTAINER-W2-004 已修）」；
  - row 3 语义列「元素赋值、分配器不传播」限定为「copy assign 不传播；tag move assign 按
    POCMA 分派（true/相等 → O(1) 接管；false 且不等 → 目标 allocator 重建节点...）」。
- `docs/test-contract/container.coverage-exceptions` 与 `container-associative.coverage-exceptions`：
  map.hpp 行号漂移（本修复 +10 行）→ 例外 `map.hpp:423` 重映射为 `:433`；
  D10 gate 复跑 **PASS（line/branch 100%）**。

## 5. 结论

- **A-CONTAINER-W2-004 已修复**：map/multimap tag 移动构造传播源 allocator；map/multimap/set/multiset
  tag 移动赋值按 POCMA 分派，POCMA=false 且 allocator 不相等时不再串用 allocator 释放节点
  （mismatch=0，与 std 一致）；相等路径保持 O(1) 接管；自 tag 赋值安全。
- 红→绿可复现：v6 基线 `dst_id=0/1、mismatch=3` → 修后 `1/1/0`、`2/0`、`0`（std 逐字节一致）。
- 验证：容器 41/41 PASS、0 告警、ASan clean、D10 gate PASS。
