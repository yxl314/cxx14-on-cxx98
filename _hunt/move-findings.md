# move 模块缺陷狩猎报告（task-34）

- 模块：`move`（单头 `include/cxx14/move/move.hpp` 1,099 行 + detail 转发垫片；tag/rvalue 载体、move_traits、move/forward/move_if_noexcept、swap、exchange、addressof）
- 工作树：`/home/wpx/桌面/tmp/main-project/_wt/fix-code-move`（分支 `hunt/move`，基于 main `d86bb70`）
- 方法：双标准差分（cxx14 C++98 vs std C++17，可观察语义对齐）、接受性编译差分（74 组）、异常/分配失败注入、ASan/UBSan、32 位、`-O3 -Werror`、gcc 4.4.7/5.4/11/15 + clang 3.4/3.8/14/22 矩阵、负向用例复核
- 代码只读（本任务为狩猎）；修复另开任务。与 functional 修复的关系见 §五

## 一、缺陷清单（P0 在前）

**未发现 P0/P1 运行时缺陷。** 发现 2 条 P2 编译期可用性缺陷（同一根因家族）+ 1 条 P3 边界文档项。

### FIND-MOVE-001（P2，编译期可用性）：`swap` 对「有 tag 移动构造（explicit）且只有拷贝赋值」的合法类型不可用

**现象**：类型 `T` 提供 `explicit T(const cxx14::tag<T>&)`（标签移动构造）+ 常规拷贝构造/拷贝赋值（无 `operator=(const tag<T>&)`）时：

- `cxx14::swap(a, b)` **编译失败**（数组元素/数组重载同样失败）；
- `std::swap` 对等价类型（真实移动构造 + 拷贝赋值）**编译通过**（rvalue 绑定 `const T&` 走拷贝赋值，满足 MoveAssignable）。

**最小复现**（`_hunt/move/accept_matrix.py` case #060/#067；独立复现见下）：

```cpp
#include <cxx14/move/move.hpp>
struct ET {
  int v;
  explicit ET(int x) : v(x) {}
  ET(const ET& o) : v(o.v) {}
  ET& operator=(const ET& o) { v = o.v; return *this; }
  explicit ET(const cxx14::tag<ET>& o) : v(o.get().v) { o.get().v = -1; }
};
int main() { ET a(1), b(2); cxx14::swap(a, b); }   // FAIL
```

```bash
g++ -std=c++98 -Iinclude -fsyntax-only repro.cpp
# include/cxx14/move/move.hpp:927/928: error: no match for 'operator='
#   (operand types 'ET' and 'cxx14::tag<ET>')
```

对照 std（真实移动构造 + 拷贝赋值）：`std::swap(a, b)` 编译通过。

**根因**：`swap_dispatch<true>`（`move.hpp:917-930`）在 `has_tag_ctor<T>` 为真时无条件执行三次标签移动：
`T tmp(move(a)); a = move(b); b = move(tmp);`。其中 `a = move(b)` 要求 `operator=(const tag<T>&)` 存在，或 `tag<T>` 能**隐式**转换成 `T`（即 tag 构造非 explicit）再绑定拷贝赋值。`has_tag_ctor` 只探测构造（且 explicit 直接初始化合法），不探测 tag 赋值入口 → explicit tag 构造 + 拷贝赋值的类型落入“移动分支”后失败。

**修复建议**（最小、保持 C++98）：新增 `has_tag_assign<T>` 探针（镜像 `has_tag_ctor` 的表达式/`__is_assignable` 探测），`swap_dispatch` 改三档：
1. `has_tag_ctor && has_tag_assign` → 现三次标签移动；
2. `has_tag_ctor && !has_tag_assign` → 混合：`T tmp(move(a)); a = b; b = T(move(tmp));`（外显式构造临时 + 拷贝赋值，要求可拷贝赋值；二者都不可赋值时与 std 一样编译失败）；
3. 否则 → 现拷贝三交换。
同步契约 #20 边界说明与正/负向用例。

### FIND-MOVE-002（P2，编译期可用性，与 001 同根）：`exchange(T&, const tag<T>&)` 对同类类型不可用

**现象**：`ET` 同上（explicit tag 构造 + 拷贝赋值）时：

- `cxx14::exchange(a, cxx14::move(b))` **编译失败**（`obj = cxx14::move(new_value)` 需要 tag 赋值/隐式转换，`move.hpp` exchange tag 入口）；
- `std::exchange(a, std::move(b))` 对等价类型**编译通过**（拷贝赋值）。

**复现**：`_hunt/move/accept_matrix.py` case #069。**建议**：与 001 共用 `has_tag_assign` 探针；tag 入口在缺 tag 赋值但有拷贝赋值时用 `obj = T(cxx14::move(new_value));`（显式构造临时 + 拷贝赋值）；两者都无则保持编译失败（与 std 一致）。

### FIND-MOVE-003（P3，边界文档）：`tag<void>` 实例化是类体内硬错误，且跨模块影响已被发现

- `sizeof(cxx14::tag<void>)`（或任何迫使 `tag<void>` 完整的用法）在 move.hpp:278/443 报 `forming reference to void`，且错误在 `tag` 类体内（非立即上下文）→ **不可 SFINAE 隔离**。`std` 无对应类型（C++14 没有 tag 载体），本身不是可观察语义差异；但 functional 狩猎（task-28）通过 **`bind<void>` P0** 发现：`bind` 的 `tag<_Func>` 重载族会以 `_Func=void` 实例化 `tag<void>` → 硬错误。
- 修复分支 `hunt/functional`（commit `0de3ff6`）已在 move 侧追加 `tag<void>` 惰性全特化（不可构造占位）解决。**本分支基于 main `d86bb70`，尚未包含该修复**；建议主线合并 functional 修复时同步该 move 改动，并在 move 契约 §8 记录“`tag<void>` 惰性特化/不可构造”边界。

## 二、已核对且与文档一致的边界（非缺陷）

| 项 | 实测 | 契约 |
|---|---|---|
| 裸临时量/字面量作 move 实参 | cxx14 REJECT / std OK | C 类 #25、§8-2 |
| `rvalue<T&>` 引用载体 | cxx14 REJECT（实例化失败）/ std 无此形态 | C 类 #24 |
| `swap` 标量/指针 | cxx14 无匹配 / std OK | C 类 #27（避免与 std::swap 二义） |
| 纯拷贝类型消费 `move(x)` / union 消费 | cxx14 REJECT（无 tag 入口）/ std OK | B 边界（负向 #8；union 属 class type 同族；建议 §11 表格补一句“消费端需 tag 入口”） |
| `exchange` tag 入口用于纯拷贝类型 | cxx14 REJECT / std OK | B 边界（负向 #9） |
| `move_if_noexcept` 不可拷贝 + `nothrow_move=0` | cxx14 返回 `const T&` 不可消费 / std 返回右值可移动 | B 边界 #18/#32（无拷贝性探测） |
| `move_if_noexcept` 对 `nothrow_move=1` 但无 tag 入口的类型 | 返回 tag，T 自身构造不了 | B 边界 #32（已文档化） |
| 自 `swap`/自 `exchange` 的操作数差异 | std 做 3 移动/1 拷贝，本库 0（值一致） | 文档化优化（自交换保护） |
| 数组 cv 四形态 no-op、32 位、对齐 32/64/256、异常兜底 | 全部与契约一致 | A/B 类 |

## 三、验证矩阵（move 模块 11 个 ctest 目标 = 10 TU + tag_ctor_probe）

| host / 平台 | 编译器 | 优化 / 架构 | 结果 | warnings |
|---|---|---|---|---|
| localhost | g++ 15.2.0 | O2 / 64（模块 11 项） | 11/11 PASS | 0 |
| localhost | g++ 15.2.0 | **O3 / -m32 / -Werror** | 11/11 PASS | **0** |
| localhost | ASan+UBSan | O1 / 64 | **26/26 PASS，0 sanitizer 报告** | — |
| ubuntu16 | g++ 5.4 | O2 / **-m32** | **26/26 PASS** | **0** |
| ubuntu22 | g++ 11 | O2 / 64 | 该机 load≈50（其它任务矩阵并发）排队超时；以 lead 矩阵复核 | — |
| centos6 | g++ 4.4.7 | O2 / 64 | **25/25 PASS**（含跨模块 move 相关目标） | 20（旧 GCC 存量告警，非本模块新增） |
| macOS / win11 | AppleClang / MSVC | — | 本机无；MSVC 静态审查见 §六 | — |

其它证据：
- **负向用例 11/11 PASS**（`tests/negative/move/`，逐条编译必须失败且 NEG-EXPECT 命中；`neg_swap_scalar_rejected`、`neg_swap_nocopy_nomove`、`neg_move_purecopy_consume` 等）。
- **双标准差分探针**（`probe_runtime.cpp`，46 项可观察行为）：除 2 项**文档化自交换优化**（`swap.self.ops` 3 vs 0、`exchange.copy.self_copies` 1 vs 0，交换结果值一致）外 **0 差异**；`probe_extra.cpp`（12 项：addressof 函数、枚举/成员指针/函数指针 move、数组 cv、exchange 链）**0 差异**。
- **接受性编译差分**（74 组）：14 项差异 = 2 组新 P2（#060/#067 swap、#069 exchange）+ 12 组全部落在 §二 已文档化边界；**无其它意外差异**。
- **异常/分配注入**（`probe_exception.cpp`，23 项不变量，含 16 项 ASan 下复跑）：窃取抛（堆壳回收/源保持 live/分配平衡）、`~rvalue`/转移对 destroy 违约兜底（单次 destroy、不二次析构）、`release` 抛时回收堆副本、swap 抛时存活平衡、exchange tag 入口抛时对象不丢/无泄漏——**全部成立**；ASan+UBSan **0 报告**。
- **对齐**：`rvalue<T>` 对 32/64/256 字节对齐类型（GCC `aligned` 扩展）实际地址对齐正确，`make_rvalue_copy` 同样正确。
- **32 位**：`-O3 -m32` 下模块 11/11 PASS、探针输出与 64 位逐行一致（0 diff）。
- 与 functional 修复的关系：本分支基线 main 不含 `tag<void>` 特化（FIND-MOVE-003）；functional 修复分支在 move 侧追加该特化，合并时注意冲突/同步（单文件 move.hpp 尾部插入 13 行，位置在 `tag<T>` 主模板之后、`rvalue<T>` 之前）。

## 四、ASan/UBSan 细节

- 探针（runtime/extra/exception）ASan+UBSan 构建运行：**0 AddressSanitizer / UBSan / LSan 报告**（本机需 `ASAN_OPTIONS=verify_asan_link_order=0`，属本机 ASan 运行时链接顺序环境问题）；
- 模块级 `_hunt/build-asan-move`（`-O1 -g -fsanitize=address,undefined`）：**26/26 ctest PASS，0 sanitizer 报告**。

## 五、结论

- move 模块核心语义（tag/rvalue 载体、move 入口矩阵、swap/exchange、move_if_noexcept、addressof、引用标签归一化、异常兜底、32 位/对齐）与契约及 std 可观察语义高度一致；**未发现 P0/P1**。
- **2 条 P2（同根）**：swap/exchange(tag) 把“有 tag 移动构造”当成“有 tag 移动赋值/可隐式转换”，对 **explicit tag 构造 + 仅拷贝赋值** 的合法类型编译失败（std 等价用法可用）。建议按 §一 的最小修复（`has_tag_assign` 三档分派）修复并补正/负向用例；若不修则需在契约 §20/#23 明确“需同时提供 tag 移动赋值”。
- 1 条 P3 文档：`tag<void>` 硬错误边界 + 与 functional `bind<void>` P0 的跨模块关系（修复已在 `hunt/functional @0de3ff6`，合并时同步）。

## 六、修复闭环（task-35）

### 6.1 FIND-MOVE-001（P2，swap 三档分派）已修

- **实现**：新增模块私有探针 `has_tag_assign<T>`（`T& = const tag<T>&`）与
  `has_copy_assign<T>`（`T& = const T&`；有 `__is_assignable` 时用内建，
  老编译器用表达式探针）。`swap_dispatch` 改三档：
  ①tag 构造 + tag 赋值 → 三次 tag 移动；②仅 tag 构造（无 tag 赋值）→
  `T tmp(move(a)); a = b; b = T(move(tmp));`（拷贝赋值回退）；③无 tag
  构造 → 三次拷贝交换。`swap_one`/`element_swap_dispatch`（pair/tuple
  逐元素 swap 公共实现）同步三档，数组/多维数组递归受益。
- **回归**：`swap_test` 新增 3 例（`TagCtorCopyAssignUsesCopyAssignFallback`、
  `TagCtorTagAssignMoveOnlySwaps`、`ArrayOfTagCtorCopyAssignSwaps`）；
  `_hunt/move/pair_cross_probe.cpp` 交叉验证 utility `pair<ET,int>` 的
  `pair::swap`/自由 `swap`/数组 swap 全绿（g++15 与 g++4.4 `-Werror` 0 告警）。

### 6.2 FIND-MOVE-002（P2，exchange tag 入口赋值分派）已修

- **实现**：`exchange(T&, const tag<T>&)` 新值赋值**惰性两档分派**
  `exchange_tag_apply<has_tag_assign<T>>`：①有 tag 赋值 → `obj = move(new_value)`
  （源 moved-from）；②无 tag 赋值 → 在 false 分支才实例化 `has_copy_assign`，
  可拷贝赋值则 `obj = new_value.get()`（**B 边界**：目标值语义一致、源保持
  原值；与 std::exchange 的源状态差异登记契约 §6.9），否则保持 tag 赋值
  表达式（硬错，与 std 要求 MoveAssignable 的失败面一致）。惰性化避免为
  「私有拷贝赋值 + 公有 tag 赋值」的 move-only 类型实例化 copy 探针
  （GCC 4.4 表达式探针会硬报私有访问错误）。
- **回归**：`exchange_forward_test` 新增 3 例（`TagEntryTagAssignMovesSource`、
  `TagEntryCopyAssignFallbackKeepsSource`、`TagEntrySelfExchangeOnlyMovesOldValue`）；
  pair 交叉探针验证 `exchange(pair<ET,int>, move(pair))` 走拷贝回退可用。

### 6.3 FIND-MOVE-003（P3，tag<void>）已随 functional 修复引入

- cherry-pick functional 修复 commit `0de3ff6` 的 move 侧 hunk：`tag<void>`
  惰性全特化（不可构造占位），使 `bind<void>` 的 `tag<_Func>` 重载族在重载
  决议中因无法转换到 `tag<void>` 被正常淘汰；move 契约 §6.10 登记。
- 与 functional 分支的 bind.hpp 修复（`static_cast<_Result>`）由 lead 合并
  `hunt/functional` 时统一引入；本分支仅含 move 侧特化，无冲突。

### 6.4 矩阵/回归（本轮）

| 配置 | 结果 |
|---|---|
| localhost g++ 15.2 O2 全量 ctest | **335/335 PASS**（见 6.5） |
| localhost g++ 15.2 `-O3 -m32 -Werror` move 模块 | **11/11 PASS，0 告警** |
| localhost ASan+UBSan move 模块 | **11/11 PASS，0 sanitizer 报告** |
| centos6 gcc 4.4.7 O2 64 / `-m32` | **各 25/25 PASS，warns=2**（均来自 `algorithm/algorithm.hpp` 既有告警；move 头 0 告警） |
| ubuntu16 gcc 5.4 O2 64 | **26/26 PASS，0 告警** |
| ubuntu16 clang 3.8 O2 64 | **26/26 PASS，0 告警** |
| ubuntu22 gcc11 / macOS / win11 | 本轮未回填（ubuntu22 远端不可达/超时；macOS/win11 由 lead 矩阵收口） |

### 6.5 全量回归回填

- 本地全量 build **0 warning**；ctest **335/335 PASS**（`ctest -E '^gcc_tests$'` 334/334 + `gcc_tests` 单跑 PASS 39.78s；gcc_tests 写共享 `_wt/build/gcc-tests` 目录，与本机并行 agent 存在目录竞态，故拆分执行但两项均真跑 PASS）；`run_all.py` **14/14 PASS**（violations 0）。
- 负向全量 **238/238 PASS**（含 `neg_exchange_purecopy_tag_entry`：纯拷贝类型 tag 入口
  仍被拒绝；修复引入的“仅 tag 构造类型拷贝赋值回退”不破坏该边界——首轮曾因未加
  tag 构造门控使该负向 COMPILED，已修复并复跑全绿）。
- 修复面：`include/cxx14/move/move.hpp`（has_tag_assign/has_copy_assign 探针、
  swap 三档、exchange 惰性两档、tag<void> 特化）、`tests/unit/move/`（+6 TEST）、
  `docs/test-contract/move.md`、`_hunt/move/*` 探针与 findings 本文件。
