# 第三轮 A 类修复（P1）：deque::insert(pos,count,value) 异常路径泄漏元素（A-CONTAINER-W2-003）

| 项 | 内容 |
|---|---|
| 任务 | task-191（第三轮 A 组；**A 类 P1 内存泄漏**，优先于 B 类） |
| 工作树 / 分支 | `/home/wpx/桌面/tmp/cxx14/wt-r3-fix-container` / `r3/fix-container`（接 A-002 `03c3504`） |
| 基线 | v6 `79e493f` + A-001 `009450d` + A-002 `03c3504` |
| 改动 | `src/include/cxx14/container/deque.hpp`（两个 helper 补异常清理）；新增 `src/tests/unit/container/deque_insert_fill_exception_test.cpp`（156 行 / 3 用例） |
| 判定 | **A 类缺陷已修**：红（cxx14 泄漏 1+2 元素 / ASan 12B / valgrind 12B）→ 绿（0/0、ASan+valgrind CLEAN）；容器 40 TU 全 PASS |

## 1. 缺陷与复现（红）

探针：`probe/round3/exc/repro_deque_insert_fill_leak.cpp`（lead 提供，双构建 cxx14/std）。

```text
$ g++ -std=c++98 -O0 -g -I wt-r3-fix-container/src/include -I hunt-tools repro.cpp -o /tmp/r && /tmp/r 3
A_front k=3 size=4 alive_in_scope=5
B_back  k=4 size=4 alive_in_scope=6
A_front k=1 size=4 alive_in_scope=4
RESULT k=3 leak_front=1 leak_back=2 leak_control=0      (rc=1)
# std 参考（-DORACLE_STD -std=c++14）：
RESULT k=3 leak_front=0 leak_back=0 leak_control=0      (rc=0)

$ ASAN_OPTIONS=verify_asan_link_order=0:detect_leaks=1 /tmp/r_asan 3
SUMMARY: AddressSanitizer: 12 byte(s) leaked in 3 allocation(s).
# 栈：__uninitialized_move_fill（deque.hpp:546）← _M_insert_aux:3591
#     __uninitialized_fill_move（deque.hpp:558）← _M_insert_aux:3630

$ valgrind --leak-check=full -q /tmp/r 3
== 4 bytes in 1 blocks are definitely lost in loss record 1 of 3
== 8 bytes in 2 blocks are definitely lost in loss record 2 of 3
```

**根因**：`deque.hpp:542-561` 的 `__uninitialized_move_fill` / `__uninitialized_fill_move`
两个 helper 缺少 try/catch 清理（GCC 6.4 `bits/stl_uninitialized.h:418-461` 两个函数都有
`__try/__catch` + `_Destroy`）：

- `__uninitialized_move_fill`：先移动构造到新存储，再 `__uninitialized_fill_a` 填充；
  **填充抛出时先前已移动构造的元素不会被销毁**。
- `__uninitialized_fill_move`：先填充，再 `__uninitialized_move_a` 移动构造；
  **移动抛出时已填充的元素不会被销毁**。

调用方 `_M_insert_aux`（前半 `:3585+` / 后半 `:3635+`）的 catch 只 `_M_destroy_nodes`
（释放节点数组，不析构元素）→ 泄漏永久化；普通业务 `deque::insert(pos, count, value)`
中段 fill-insert 遇元素拷贝异常即触发。

## 2. 修复（照 GCC 6.4 原文补清理）

```cpp
// move_fill：先 move -> __cur；fill 抛出时销毁已移动构造的 [first2, __cur)
_ForwardIterator __cur = __uninitialized_move_a(__first1, __last1, __first2, __alloc);
try { __uninitialized_fill_a(__cur, __last2, __x, __alloc); }
catch (...) { _Destroy(__first2, __cur, __alloc); throw; }

// fill_move：先 fill；move 抛出时销毁已填充的 [first, last)
__uninitialized_fill_a(__first, __last, __x, __alloc);
try { __uninitialized_move_a(__first2, __last2, __last, __alloc); }
catch (...) { _Destroy(__first, __last, __alloc); throw; }
```

- 与同文件已正确的 `__uninitialized_move_copy` / `__uninitialized_copy_move`
  完全同模式（`_Destroy` helper 在 `deque.hpp:164`）。
- **第三处同类检查**：`grep __uninitialized_(move|fill|copy|...)` 确认 deque.hpp 仅 4 个
  组合 helper；`move_copy`/`copy_move` 已有清理，底层 `__uninitialized_move_a`/`__uninitialized_fill_a`/
  `__uninitialized_default_a` 各自都有 try/catch+`_Destroy` → **无第三处缺失**。
- 未改其它模块/契约；异常语义保持不变（强保证）。

## 3. 绿（修后证据）

| 检查 | 结果 |
|---|---|
| 探针 cxx14（`/tmp/r 3`） | `RESULT k=3 leak_front=0 leak_back=0 leak_control=0`，**rc=0** |
| 探针 std 参考 | 全 0（不变） |
| ASan `detect_leaks=1` | **0 error / 0 leak**（rc=0） |
| valgrind `--leak-check=full` | **CLEAN**（0 error、0 definitely/possibly lost） |
| 新增回归 `deque_insert_fill_exception_test` | **3/3 PASS**（g++）；ASan 版 3/3 PASS（无泄漏） |
| 容器 TU `ctest -R unit_container`（40 个，含新回归） | **40/40 PASS** |
| 0 告警（容器全量构建 + 新 TU，g++15） | **0 warning** |

## 4. 新增回归测试（`deque_insert_fill_exception_test.cpp`，3 用例）

1. `FrontHalfNoLeakOnFillThrow`：`deque<Res>` push×4 → `insert(begin()+1, 3, Res(42))` 第 3 次拷贝抛
   → catch 后 size=4、内容不变（强保证）、**alive=4（原元素）**，容器析构后 alive=0。
2. `BackHalfNoLeakOnMoveThrow`：`insert(end()-1, 3, Res(42))` 第 4 次拷贝抛 → 同上，alive=4→0。
3. `SuccessPathValues`：正常路径前后半分支插入值与顺序正确（1,42,42,42,2,3,4；再插 2 个 7）。

## 5. 结论

- **A-CONTAINER-W2-003 已修复**：`deque::insert(pos,count,value)` 两分支异常回滚不再泄漏元素；
  与 std 行为一致（std 全 0），ASan/valgrind 双 CLEAN，强保证保持。
- 红→绿可复现：修前 leak_front=1/leak_back=2 + ASan 12B/3 blocks + valgrind 12B；修后全 0/CLEAN。
- 验证范围按任务要求（不跑全量 ctest）：容器 40 TU + 新回归 + ASan + valgrind + 0 告警。
