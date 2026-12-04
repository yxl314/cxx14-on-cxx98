# 第三轮 A 类修复：序列/无序容器 tag 移动赋值 allocator 错配释放（A-011，A-006 同族闭环）

| 项 | 内容 |
|---|---|
| 任务 | task-226（CAP-CONT 发现；A 类 P1 内存安全，A-006 同族） |
| 工作树 / 分支 | `/home/wpx/桌面/tmp/cxx14/wt-r3-fix-cont-alloc` / `r3/fix-cont-alloc` @ 集成树 `c494d48` |
| 改动 | `vector` / `deque` / `forward_list` + `unordered_{map,multimap,set,multiset}` 共 7 头（tag 移动赋值 allocator 分派）；新增回归 12 容器 TU；报告 |
| 判定 | **A-011 已修**：探针 TOTAL mismatch=28 → **0**，与 std C++14 输出逐字节 SAME；容器 42/42 TU PASS、0 告警 |

## 1. 缺陷与复现（红）

探针 `/home/wpx/桌面/tmp/cxx14/probe/round3/cap/container/x_cap_allocmove.cpp`（`IdAlloc` 在分配块头写实例 id，deallocate 时 id 不符计 mismatch；POCMA=false、源 id=1/目标 id=2）。

修前（集成树 `c494d48` 头文件，`-std=c++98`）：
```
forward_list.FN_TOTAL mismatch=3     (std 0; 且 move_assign 源容器 std 非空/本库为空)
vector.FN_TOTAL mismatch=1           (std 0)
deque.FN_TOTAL mismatch=4            (std 0)
list/map/multimap/set/multiset = 0   （list 与 A-006 四树已修）
unordered_set.FN_TOTAL mismatch=5、unordered_multiset=5（std 0；unordered_map/multimap 另有未打印项）
TOTAL mismatch=28
```
std 同源 TU：TOTAL **0**。错配 deallocate 是 UB 面（某 allocator 分配的内存被另一 allocator 释放）。

**根因**：7 个容器的 `operator=(const cxx14::tag<C>&)` 直接 `clear(); swap/窃取存储`，**未按 C++14 语义检查 allocator 是否相等**：
- `vector` / `deque`：目标清空后窃取源 buffer，析构时目标 allocator（id=2）释放源 allocator（id=1）分配的 buffer；
- `forward_list`：窃取源节点链并清空源，目标 allocator 释放源 allocator 节点（且源状态与 std 不一致：std 保留被移出元素、源非空）；
- `unordered_*`：`clear(); _M_h.swap(...)` 直接换桶/节点，目标 allocator（未随 swap 传播）释放源 allocator 分配的桶/节点。
（A-006 只修了 R-B 树四容器；`list` 已有同款 move-aware 分派，属正确先例。）

## 2. 修复（沿用 A-006/list 先例：allocator 相等性分派）

7 个容器的 tag 移动赋值统一按运行期 allocator 相等性分派（本库分配器简化契约下
`propagate_on_container_move_assignment`/`is_always_equal` 为不传播/近似，故判据 =
`this_alloc == src_alloc`）：

```cpp
if (this_alloc == __x.get_alloc())        // 相等（std 语义：可窃取）
  { clear(); swap/steal; }                // O(1) 接管，保持原路径
else                                      // 不相等：逐元素 move_if_noexcept
  { clear();
    for (iterator i = __x.get().begin(); i != __x.get().end(); ++i)
      push_back/insert(cxx14::move_if_noexcept(*i));   // 用自身 allocator 分配
    __x.get().clear(); }                  // vector/deque/unordered：std 源为空
// forward_list 例外：不 clear 源（元素被移出、节点保留）——std 可观察语义一致
```
- `vector<bool>`：bit 代理无 move 语义 → 不等路径逐元素拷贝到自身 allocator 后清空源；
- `forward_list`：逐元素 `insert_after(before_begin()/tail, move_if_noexcept(...))`，源保持有效非空；
- `unordered_*`：逐元素 `insert(move_if_noexcept(*i))` 到自身 allocator 节点后清空源；
- 相等路径保持原 O(1) 窃取，无行为变化；异常语义不变。

## 3. 绿（修后证据）

| 检查 | 结果 |
|---|---|
| 同一 CAP 探针（g++15 `-std=c++98 -Wall -Wextra -pedantic`） | **TOTAL mismatch=0**；`diff` 与 std C++14 输出 **逐字节 SAME**（含 forward_list `src_empty=0` 对齐） |
| ASan（detect_leaks=1）同一探针 | rc=0，**TOTAL mismatch=0**，0 report |
| clang++ 同口径 | 编译+运行通过；头文件 0 warning（探针自身 1 warning） |
| 12 容器矩阵（新回归 TU） | **12/12 PASS**（vector/deque/list/forward_list/map/multimap/set/multiset/unordered 四容器） |
| 容器测试 `ctest -R cxx14_test_unit_container`（42 个 TU，含新 TU） | **42/42 PASS** |
| 容器构建告警 | **0 warning** |

新回归 `src/tests/unit/container/container_allocator_move_stateful_test.cpp`（12 TEST）：
每个容器覆盖 ① tag 移动构造（dst allocator id=源 id、mismatch=0、源空）② 不等 allocator 移动赋值（dst id 保持 2、mismatch=0、源状态 std 对齐：序列/无序清空、list/forward_list 非空）③ 相等 allocator O(1) 路径（vector/deque 族）；全局 `g_mismatch` 在每个作用域后断言为 0（错配释放检测）。

## 4. 平台可编译性

- 改动只用 C++98 语法与既有 tag 载体模式（无新语言特性/无变参/无 auto），与 g++4.4.7/MSVC 既有 tag 编译路径一致；
- 本机实测 g++ 15.2 / clang 22 `-std=c++98 -Wall -Wextra -pedantic` 均 0 头文件告警；
- g++4.4.7 与 MSVC 工具链本机不可用，未直接验证（沿用 v6 六机矩阵既有路径，改动不引入新依赖/新语法面）。

## 5. 结论

- **A-011 已修复闭环**：有状态 allocator（POCMA=false、allocator 不等）下 12 容器 tag 移动构造/赋值不再跨 allocator 释放内存（探针 mismatch 28→0，与 std 逐字节一致）；forward_list 源容器语义对齐 std；相等 allocator 路径保持 O(1) 窃取不回归。
- 红→绿可复现；容器 42/42 TU PASS、0 告警；报告与回归随提交交付。
