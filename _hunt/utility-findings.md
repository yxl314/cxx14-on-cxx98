# utility 模块缺陷狩猎报告（task-44）

- 模块：`utility`（聚合头 `include/cxx14/utility/utility.hpp` 196 行 + `index_sequence.hpp` 218 行；pair 实现位于容器支撑层 `include/cxx14/detail/container/pair.hpp` 560 行 + 平台 `detail/platform/support/pair_traits.hpp`）
- 工作树：`/home/wpx/桌面/tmp/main-project/_wt/fix-code-utility`（分支 `hunt/utility`，基于 main `d86bb70`）
- 方法：双标准差分（cxx14 C++98 vs std C++17）、60 组接受性编译差分、异常/泄漏注入、ASan+UBSan、32 位、`-O3 -Werror`、gcc 4.4.7/5.4/11/15 + clang 3.4/3.8/18/22 矩阵、负向契约（11 条）
- 代码只读（本任务为狩猎；两条 P2 归属 move 模块修复，见 §归属）

## 一、缺陷清单（P0 在前）

### P0：无

### P1：无

### P2 FIND-UTILITY-001（同 move FIND-MOVE-001，utility 侧复现）：`pair::swap` / 自由 `swap(pair&,pair&)` 对「元素 explicit tag 移动构造 + 仅拷贝赋值」不可用

**现象**（`accept_matrix.py` #029）：`pair<ExplicitTagCopyAssign, int>`（元素提供 `explicit ET(const cxx14::tag<ET>&)` + 常规拷贝赋值，无 `operator=(const tag<ET>&)`）时 `a.swap(b)` **编译失败**（`no match for operator=` @ move.hpp swap 三交换）；`std::pair::swap` 对等价类型（真实移动构造 + 拷贝赋值）**编译通过**。数组/嵌套 pair 同（经 `__pair_swap_one` → `move_detail::element_swap_dispatch`）。

**根因/归属**：`move_detail::element_swap_dispatch` 只探测 `has_tag_ctor<T>`，不探测 tag 移动赋值/可赋值性（与 move 狩猎 FIND-MOVE-001 同根）。**修复应落在 move 模块**（新增 `has_tag_assign` 三档分派：tag ctor+tag assign → 现三交换；仅 ctor → `T tmp(move(a)); a=b; b=T(move(tmp));`；否则拷贝三交换），pair 的 `__pair_swap_one` 自动受益；utility 契约 #13 建议补边界说明。

### P2 FIND-UTILITY-002（同 move FIND-MOVE-002，utility 侧更严重）：`exchange(pair&, const tag<pair>&)` 对 **pair 完全不可用**，含 move-only 元素 pair

**现象**（`accept_matrix.py` #043/#044）：
- `cxx14::exchange(pair<Widget,int>&, cxx14::move(pair<Widget,int>))` **编译失败**（`obj = cxx14::move(new_value)` 需要 `pair::operator=(const tag<pair>&)`，pair 仅有转换赋值 `operator=(const pair<U1,U2>&)`）；
- `pair<MoveOnly,int>`（move-only 元素）**无法 exchange**：拷贝入口不可用（元素不可拷贝），tag 入口又缺赋值 → 两条入口都失败；`std::exchange` 对等价类型（真实移动构造/赋值）可用。
- 与契约 **#24/#25 矛盾**：契约声称「move-only 类型用入口 2（tag 载体）」可用，实际 pair 的 tag 入口不可用（pair 未提供 tag 移动赋值）。

**根因/归属**：`exchange(T&, const tag<T>&)` 假定 `T` 有 tag 移动赋值（与 move FIND-MOVE-002 同根）。**修复建议**（move 模块）：`has_tag_assign` 分支；缺 tag 赋值时用 `obj = T(cxx14::move(new_value));`（显式构造临时 + 拷贝赋值，pair 可拷贝时可用），move-only pair 需 pair 提供 tag 赋值（或在 utility pair 层补 `pair& operator=(const tag<pair>&)` 转发逐元素 tag 赋值）。契约 #25 边界需同步。

### P3（文档/边界确认，无新语义缺陷）

- **K1 复核**：`is_default_constructible<pair<NoDef,int>>` 本库=1 / std=0（C++98 无函数模板默认实参约束），与契约 §7 K1 一致（独立探针复测 1/0）。
- **K2–K5 确认**：make_pair move-only 按值不可用（负向 #6）、标量 `swap` 不重载（负向 #11）、`declval<T>()` 返回 `T&`（K4）、`integer_sequence` 族 struct+`type`/`__type`+`size` 静态成员（K5）——差分/负向逐项命中。
- **C/D 类**：piecewise 构造不提供（负向 #9，std C++17 亦无 pair piecewise 可用形态）、`rel_ops` 命名空间不存在（负向 #10；std C++17 提供、C++20 移除，属 D 类登记差异）。
- **MSVC**：`pair.hpp`/`utility.hpp`/`index_sequence.hpp` 无任何 `_MSC_VER` 分支（纯平台 traits 复用），静态审查无 MSVC 专属风险；未实机验证（win11 矩阵交 lead）。

## 二、方法/证据

- **双标准差分**（`_hunt/utility/probe_runtime.cpp`）：pair 元素/引用折叠/构造/赋值/swap/比较、make_pair decay+reference_wrapper、exchange、declval 形态、integer_sequence/index_sequence 值域、序列编码自定义 offset——**可观察差异 0**（20 条 `X ` 行全部为 cxx14 专属扩展：tag get/typelist/seq_at/`size` 静态成员，已与契约 K4/K5 对齐）。
- **接受性编译差分**（`accept_matrix.py`，60 组）：5 项差异 = 2 组新 P2（#029 swap、#043/#044 exchange）+ 3 项登记边界（标量 swap K3、rel_ops D、K1 traits）。
- **负向契约**：`tests/negative/utility/` **11/11 PASS**（get/seq 越界、make_integer_sequence 负长度/越界、make_pair move-only、const 元素赋值、noncopy 拷贝构造、piecewise 不提供、tag 构造约束、rel_ops 不提供、标量 swap 边界）。
- **异常/泄漏注入**（`probe_exception.cpp`，24 项不变量）：pair 拷贝构造/赋值抛、make_pair 抛、exchange 抛（旧值已交付、无泄漏、无双重析构）、swap 抛（tag 移动构造抛，基本保证）、引用成员 pair 无所有权/写穿、32 位 `size_t`/大 N（4096）——**全部成立**；ASan+UBSan **0 报告**。
- **32 位**：`-m32` 差分输出与 64 位仅 `sizeof(pointer)`（8 vs 4，ABI 预期）；大 N 序列 4096 在 32 位可用。
- **矩阵**（utility 10 个 ctest 目标）：

| 平台/编译器 | 优化/架构 | 结果 | 告警 |
|---|---|---|---|
| localhost g++ 15.2 | O2 / 64 | 10/10 PASS | 0 |
| localhost g++ 15.2 | **O3 / -m32 / -Werror** | **10/10 PASS** | **0** |
| ubuntu16 g++ 5.4 | O2 / 64 | **10/10 PASS** | **0** |
| ubuntu16 clang 3.8 | O2 / 64 | **10/10 PASS** | **0** |
| centos6 g++ 4.4.7 | O2 / 64 | 进行中（回填 §四） | — |
| centos6 clang 3.4 / ubuntu22 gcc11 / macOS / win11 | — | 未回填，交 lead 6 平台矩阵 | — |

## 三、结论

- **P0/P1：无**；**P2 两条**（FIND-UTILITY-001/002）均为 move 模块 P2 家族在 utility 面的复现，**修复归属 move 模块**（`has_tag_assign` 三档分派 + exchange 混合路径；pair 侧可选补 tag 赋值转发），utility 契约 #13/#24/#25 需补边界。
- 其余 utility 语义（pair 引用折叠/转换/比较/get、make_pair decay+ref、index_sequence 惰性编码、exchange 拷贝入口、declval 近似）与契约及 std 可观察语义一致，未发现新语义缺陷（含 K1–K5 登记项复核）。
- 与 move 修复的关系：move 狩猎分支 `hunt/move @71d959a` 已记录同根；合并 move 修复（FIND-MOVE-001/002）后 utility 侧自动修复，无需重复改 pair 实现。
