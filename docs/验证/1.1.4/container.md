# 1.1.4 container：explicit / safe-bool / 隐式转换 / move-only 审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.4 第一轮（explicit、safe-bool、隐式转换、move-only） |
| 模块 | container（公开头 17 个：聚合头 `container.hpp` + 14 容器 + 3 适配器） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/container` / `ver114/container`（基于 1.1.3 集成 `4a0f6002` 新建 worktree） |
| 对照参考 | vendored GCC 6.4 libstdc++（`-nostdinc++` 双编译，列 `std64`，取 **C++11+ 分支**签名）；C++14 [vector.cons]/[vector.bool]/[list.cons]/[deque.cons]/[forwardlist.cons]/[associative.reqmts]/[unord.req]/[stack.defn]/[queue.defn]/[priority.queue]；宿主 C++14 标准库辅助 oracle |
| 审计维度 | 构造函数 `explicit` 对拍（单参 copy-init / 多参 copy-list-init）；safe-bool 与隐式 bool 转换；迭代器/代理/容器隐式转换；move-only 元素的 tag 移动入口与拷贝拒绝 |
| 结论 | **P0 = 3 类（5 处，已修复）**：① `vector`/`vector<bool>` 的 `(size_type, const allocator_type&)` 缺 `explicit`（C++14 拒绝 `= {n, alloc}`，cxx14 接受）；② `vector`/`vector<bool>` 的 fill 构造**误标 explicit**（C++14 允许 `= {n, value, alloc}`，cxx14 拒绝）；③ `priority_queue(const Compare&, const Sequence&)` 缺 `explicit`（C++14 拒绝 `= {cmp, seq}`，cxx14 接受）。修复后 C++14 模式对拍仅余 C 类 initializer_list 与 B 类 C++98 载体边界（§5，已登记） |
| 源码改动 | `include/cxx14/container/vector.hpp`（4 处：`explicit` 增/删）；`include/cxx14/container/priority_queue.hpp`（1 处：`explicit` 增） |
| 测试 | 新增 `tests/unit/container/explicit_moveonly_test.cpp`（4 TEST）；新增负向用例 6 个 |
| 结果 | container 单元 **35/35 PASS**（新增 TU 4/4）；全量 ctest **308/308 PASS**；container 负向 **37/37 PASS**（新增 6/6）；purity 8/8、契约 6/6、include 粒度/license/layer/layout 全绿；新 TU 与改动头在 g++4.8/15、clang++ `-std=c++98 -Wall -Wextra -Werror` 下 0 告警 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：`explicit` 属性与 C++14 标准 / GCC 6.4 C++14 分支不一致，且产生可观察的隐式转换差异（C++14 拒绝而 cxx14 接受，或 C++14 允许而 cxx14 拒绝）；safe-bool/隐式转换方向错误；move-only 元素被隐式拷贝或合法移动入口缺失。
  - **P1/B**：C++98 语言载体边界（无右值引用/无 move ctor/无 initializer_list）导致的形态差异，已有移植写法；登记不改。
  - **P2**：文档化边界、诊断差异、测试/契约缺口。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 一致；B = C++98 载体边界；C = 既有 C 类不提供（initializer_list）；N/A = C++14 公开面无此属性。
- **对照方式（四轨）**
  1. **explicit 接受度矩阵（C++14 语言模式，copy-init / copy-list-init）**：std64 vs cxx14，4 组探针共 **207 case**（`run_explicit_matrix.py` 109 + `run_probe2.py` 57 + `run_probe3.py` 29 + `run_probe4.py` 12）；「修复前」基线用 1.1.3 worktree（`4a0f6002`）；
  2. **C++98 目标档**：单参 copy-init / 显式构造 / 迭代器转换 / bool 转换在 `g++-4.8`、`g++-15`、`clang++` `-std=c++98` 三档验证；
  3. **负向用例**：`tests/negative/container/` 新增 6 项，锁定 C++98 可表达的 explicit 拒绝、move-only 临时量 B 边界、容器无 bool 转换；
  4. **运行期/行为**：新单元测试验证显式构造直接初始化、非 explicit 隐式转换（copy-init、iterator、array 聚合、`vector<bool>::reference` bool 转换）、move-only tag 移动入口。
- **探针位置**（桌面 tmp，只读审计资产，不入库）：
  - `/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-container/`
    - `run_explicit_matrix.py` + `cases/` + `results.json`（109 case：explicit 单参/多参、bool、迭代器、move-only）
    - `run_probe2.py` + `cases2/` + `results2.json`（57 case：fill explicit、initializer_list 回退、整数 range、move-only 真实场景）
    - `run_probe3.py` + `cases3/` + `results3.json`（29 case：priority_queue / 适配器 / allocator-extended copy、range）
    - `run_probe4.py`（12 case：适配器 copy+alloc、range、copy-init）
    - `build.log` / `ctest.log`

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **3 类 / 5 处（已修复）** | ① `vector`/`vector<bool>` `(size_type, const allocator_type&)` 补 `explicit`；② `vector`/`vector<bool>` fill 构造去 `explicit`；③ `priority_queue(const Compare&, const Sequence&)` 补 `explicit`（§4） |
| P1 | 0 | 本轮无「可修属性缺失」；C++14 模式下剩余差异均为 C 类 initializer_list 或 B 类 C++98 载体边界（§5） |
| P2 | 1 | explicit/隐式转换/move-only 专项测试缺口 → **本轮补**（§6） |
| B 边界（保持） | 5 类 | ① 裸临时量不能打 tag 移动（move-only 临时量 push/insert 退回拷贝→失败）；② `make_pair` 按值形参 → move-only 右值不可经 make_pair；③ move-only 容器 copy-init `C b = cxx14::move(a)` 不可用（无语言级 move ctor；用直接初始化）；④ `map::operator[](tag<key>)` 为 C++17 `operator[](key_type&&)` 载体扩展（C++14 只允许可拷贝 key）；⑤ `array` 无隐式逐元素移动构造载体（1.1.2 B） |
| C 边界（既有） | 1 类 | initializer_list 不提供（C 类）：C++11+ 语言模式下 `{n, value}` 的 `vector/list/deque/forward_list` 落到 fill/整数 range 构造（语义与 std 不同）；`{one}` 合法 initializer_list 形式被拒绝；`{3, true}` 窄化在 std 为硬错、cxx14 走 fill 接受。C++98 目标档花括号对非聚合类为语法错误，不触发（§5.2） |
| N/A | 3 类 | safe-bool（容器无 `operator bool`；`vector<bool>::reference` 的 `operator bool` 在 C++14 std 中即为**隐式**，不应用 safe-bool 取代）；容器级 ref 限定；move-only 容器类型（容器本身皆可拷贝） |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**P0** = 本轮修复；**B** = C++98 载体边界；**C** = initializer_list C 类；**N/A** = C++14 面无此属性。

### 3.1 explicit 构造对拍（C++14 模式）

**修复前**（1.1.3 基线）差异：

| # | 表达式 | C++14（std64） | 修复前 cxx14 | 修复后 cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `vector<int> v = {3, alloc};` | REJECT（`explicit vector(size_type, alloc = ...)`） | **ACCEPT**（`(size_type, alloc)` 缺 explicit） | REJECT | **P0→A** | `cases/listinit_vec_n_alloc.cpp`；§4.1 |
| 2 | `vector<bool> v = {3, alloc};` | REJECT | **ACCEPT** | REJECT | **P0→A** | `cases/listinit_vbool_n_alloc.cpp`；§4.1 |
| 3 | `vector<int> v = {3, 7, alloc};` | ACCEPT（fill 非 explicit） | ACCEPT（经整数 range 构造） | ACCEPT（fill） | A | `listinit_vec_n_value_alloc` |
| 4 | `vector<bool> v = {3, true, alloc};` | ACCEPT（fill 非 explicit） | **REJECT**（fill 被误标 explicit） | ACCEPT | **P0→A** | `cases2/fill_vec_bool_alloc.cpp`；§4.2 |
| 5 | `vector<bool> v = {3, false, alloc};` | ACCEPT | **REJECT** | ACCEPT | **P0→A** | `cases2/fill_vec_bool_false_alloc.cpp`；§4.2 |
| 6 | `priority_queue<int, deque<int>, ProbeLess> p = {ProbeLess(), seq};` | REJECT（`explicit priority_queue(const Compare&, const Sequence&)`） | **ACCEPT**（该重载缺 explicit） | REJECT | **P0→A** | `cases3/pq_copyinit_comp_seq.cpp`；§4.3 |

**修复后 C++14 模式全部对齐**（下列代表性条目均 `std64 == cxx14`，来源 `results*.json`）：

| # | 场景 | 结果（std64 = cxx14） | 等级 | 证据 |
|---|---|---|---|---|
| 7 | `vector<int> v = 3;` / `= allocator_type();` / `vector<bool>` 同形 | REJECT（REJECT） | A | `expl_vec_size/alloc`、`expl_vbool_*` |
| 8 | `deque/list/forward_list v = 3;` / `= alloc;` / `= {n, alloc}` | REJECT | A | `expl_{deque,list,fwd}_*` |
| 9 | `deque/list/forward_list v = {n, value, alloc};` | ACCEPT（fill 非 explicit） | A | `fill_{deque,list,fwd}_alloc` |
| 10 | `map/set/multimap/multiset = comp; = alloc; = {comp, alloc};` | REJECT / REJECT / REJECT | A | `expl_map/set/multi*`、`listinit_map_comp_alloc` |
| 11 | `unordered_* = n; = alloc; = {n, hash}; = {alloc}; = {n, hash, eq};` | REJECT；`{n, hash, eq, alloc}` ACCEPT | A | `expl_umap/uset_*`、`listinit_umap/uset_*`、`unordered_n_hash_eq*` |
| 12 | `stack/queue = seq; = {seq}; = alloc; = {alloc};` | REJECT；`{seq, alloc}` / `{copy, alloc}` / `{}` ACCEPT | A | `expl_stack/queue_seq`、`listinit_stack/queue_*`、`stack_*_alloc_listinit` |
| 13 | `priority_queue = comp; = seq; = {comp}; = {comp, seq}; = {alloc}` | REJECT；`{comp, seq, alloc}` / `{comp, alloc}` / `{}` / range copy-init ACCEPT | A | `expl_pqueue_*`、`pq_*`、`pqueue_*` |
| 14 | `array<int,3> = {{1,2,3}}; = {1,2,3}; = {};` | ACCEPT；`= 3` REJECT | A | `expl_array_aggregate*`、`array_from_int` |
| 15 | 构造直接初始化（显式 ctor 正常可用）：`vector(3)`、`vector(3, alloc)`、`vector(3, 7)`、`vector(3, 7, alloc)`、`map(cmp)`、`stack(seq)` 等 | 全部 ACCEPT（测试 TU 运行期验证） | A | `ExplicitConstructorsRequireDirectInitialization` |

> 注：`priority_queue::value_compare` 在 cxx14 与 C++14 标准中为 public typedef；vendored GCC 6.4
> 头未公开该 typedef（GCC 6.4 自身偏差，宿主 GCC 15 有）。跨侧比较统一改用自定义 `ProbeLess`。
> 该偏差不属本库缺陷（cxx14 与标准/宿主一致）。

### 3.2 隐式转换（非 explicit，必须保持可用）

| # | 场景 | 结果 | 等级 | 证据 |
|---|---|---|---|---|
| 16 | 容器同型 copy-init：`vector/list/map/set/unordered/stack/array b = a;` | ACCEPT（两侧） | A | `expl_*_from_other`、`umap/uset_from_other`、`map_copyinit`、`ImplicitConversionsStayAvailable` |
| 17 | `iterator → const_iterator` 隐式（vector/list/map/unordered/vector<bool>） | ACCEPT | A | `iter_*_to_const` |
| 18 | `const_iterator → iterator` | REJECT | A | `iter_const_to_iter`；既有 `neg_sequence_cbegin_const_iterator.cpp` |
| 19 | `iterator = &v[0]`（`__normal_iterator` 显式指针构造） | REJECT | A | `iter_iter_from_ptr` |
| 20 | `reverse_iterator r(v.end());`（iterator 构造非 explicit） | ACCEPT | A | `iter_reverse_from_iter`、`ImplicitConversionsStayAvailable` |
| 21 | `array` 聚合初始化 / copy-init / `vector<bool>::reference` 赋值 | ACCEPT | A | `iter_vbool_ref_*`、`bool_*`、测试 TU |
| 22 | `vector<bool>::reference` 隐式 bool（`bool b = v[0]`、`int i = v[0]`、`if`、`!`、`==`、`static_cast`） | 全部 ACCEPT（与 std64 一致） | A | `bool_vbool_*`；`VectorBoolReferenceImplicitBoolConversions` |
| 23 | 容器/适配器本身布尔上下文 `if (v)` / `if (m)` / `if (s)` / `if (a)` | REJECT（无 `operator bool`） | A | `bool_vec/map/stack/array_bool_ctx`；负向 `neg_container_no_bool_conversion.cpp` |
| 24 | `vector<bool>::reference` 自 bool 隐式构造 `reference r = true;` | REJECT | A | `iter_vbool_ref_from_bool` |
| 25 | `NodePtr` 之类无关类型 → 容器/迭代器 | REJECT（无隐式转换） | A | `expl_set/map_from_int`、`expl_array_from_int` |

> **safe-bool 判定**：容器公开面没有 `operator bool`/safe-bool 载体；`vector<bool>::reference` 的
> `operator bool()` 在 C++14 `std::_Bit_reference` 中**本身即隐式**（非 `explicit`），故 cxx14 保持
> 隐式 bool 转换（`bool b = v[0]`、`int i = v[0]` 均合法）才是对齐；不应按 smart_ptr 的
> safe-bool 模板处理。容器自身布尔上下文由负向用例锁定为不可用。

### 3.3 move-only 元素与 tag 移动入口

| # | 场景 | C++14（std64） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 26 | `vector<unique_ptr> v; unique_ptr p; v.push_back(cxx14::move(p));` | ACCEPT | ACCEPT | A/B | `mo_vec_moveonly_push_move`、`MoveOnlyTagEntries` |
| 27 | `v.emplace_back(cxx14::move(p))`；`list/deque/forward_list` push(tag)；`stack/queue` push(tag)；`map<int,MoveOnly> m.emplace(k, tag)`、`set<MoveOnly>::insert(tag)` | ACCEPT（std 同形移动入口） | ACCEPT（tag 载体重载） | A/B | `mo_vec_emplace_tag`、`mo_set_insert_tag`、`mo_map_emplace_tag`、`MoveOnlyTagEntries` |
| 28 | 容器 tag 移动构造（直接初始化）：`vector<unique_ptr> b(cxx14::move(a));`（含非空源） | ACCEPT | ACCEPT | A/B | `mo_vec_move_empty/nonempty`、`mo_map_move_ctor` |
| 29 | move-only 左值拷贝：`v.push_back(p)`；`vector<unique_ptr> b(a)`；`array<unique_ptr,2> b(a)` | REJECT | REJECT | A | `mo_vec_push_lvalue`、`mo_vec_copy`、`mo_array_copy`；既有负向 `neg_sequence_move_only_element.cpp`、`neg_container_move_only_element_copy.cpp`、`neg_container_array_move_only_copy.cpp` |
| 30 | const 右值 move-only：`v.push_back(NS::move(const_p))` | REJECT | REJECT | A | `mo_vec_push_constmove` |
| 31 | **裸临时量 move-only**：`v.push_back(unique_ptr(new int(1)))`；list/deque/fwd/stack/queue 同形；`m[1] = unique_ptr(...)`；`s.insert(unique_ptr(...))` | ACCEPT（`T&&` 移动） | **REJECT**（临时量不能打 tag → 退回拷贝） | **B** | `mo_*_temp`（8 case）；负向 `neg_container_move_only_temporary.cpp` |
| 32 | **`make_pair` 传 move-only 右值**：`m.insert(NS::make_pair(1, unique_ptr(new int(1))))` | ACCEPT | **REJECT**（`make_pair` 按值形参 → 复制 move-only） | **B** | `mo_map_moveonly_insert`（`cases2`）；替代：`emplace(k, cxx14::move(p))` 或 `make_pair(1, cxx14::move(p))`（具名左值）ACCEPT |
| 33 | **move-only 容器 copy-init**：`vector<unique_ptr> b = NS::move(a);` | ACCEPT（move ctor） | **REJECT**（tag→vector 转换 + copy-init 的省略拷贝要求可拷贝元素；直接初始化 `b(NS::move(a))` 可用） | **B** | `mo_vec_move_copyinit` |
| 34 | `array<unique_ptr,2>` 移动构造 | ACCEPT（隐式逐元素 move） | REJECT（保聚合性，1.1.2 B） | B（既有） | 1.1.2 报告 §3.3/§5 B2 |
| 35 | `map<move-only key,int> m; m[cxx14::move(k)]` | C++14：`operator[]` 需可拷贝 key → 不可用 | 提供 `operator[](tag<key>)`（C++17 `operator[](key_type&&)` 载体扩展） | B（既有扩展） | 采样 `mo_map_emplace_tag` 等；1.0 契约 assoc #9 |
| 36 | `vector<unique_ptr>` push/emplace 后 `vector` 扩容/析构/tag 移动 | 可用 | 可用（单元测试 + 既有 regression） | A/B | `MoveOnlyTagEntries`；既有 `seq_*`/`regression/container/*` |

### 3.4 C 类 initializer_list 边界（既有政策，不修）

| # | 表达式 | C++14（std64） | cxx14 | 等级 | 说明 |
|---|---|---|---|---|---|
| 37 | `vector/list/deque/forward_list<int> v = {3};`、`set = {1}`、`map = {{1,2}}` | ACCEPT（initializer_list） | REJECT | C（既有） | initializer_list 不提供（`neg_sequence_vector_initializer_list.cpp`） |
| 38 | `vector/list/deque/forward_list<int> v = {5, 7};` | ACCEPT（2 元素） | ACCEPT（fill/整数 range → 5 个 7） | C（既有） | 语义不同：C++14 走 initializer_list；cxx14 无该构造，落到 fill/range（C++98 目标档花括号对非聚合类为语法错误，仅 C++11+ 语言模式可见） |
| 39 | `vector<bool> v = {3, true};` | REJECT（initializer_list 窄化错误） | ACCEPT（fill 非 explicit：3 个 true） | C（既有） | 仅因缺失 initializer_list 的窄化检查；非 explicit 属性本身与 GCC C++14 分支一致 |
| 40 | `vector<int> v = {3, 7};` | ACCEPT（2 元素） | ACCEPT（fill：3 个 7） | C（既有） | 同 #38；`{n, value, alloc}` 三参形两侧一致（3 个 value） |

## 4. P0 修复详情

### 4.1 P0-1：`vector` / `vector<bool>` 的 `(size_type, const allocator_type&)` 补 `explicit`

- **差异**：`vector<int> v = {3, alloc};`：std64 **REJECT**（`explicit vector(size_type, const allocator_type& = ...)`），
  修复前 cxx14 **ACCEPT**（该重载非 explicit）。`vector<bool>` 同形。
- **根因**：GCC 6.4 C++14 分支用**单参带默认 allocator** 的 `explicit vector(size_type, const allocator_type& = allocator_type())`
  承担 size/allocator 拒绝；cxx14 把它拆成 `explicit vector(size_type)` + 非 explicit `(size_type, const allocator_type&)`，
  漏标后者。
- **修复**（`vector.hpp` 主模板与 `vector<bool>` 特化各 1 处）：`(size_type, const allocator_type&)` 加 `explicit`。
- **证据**：§3.1 #1/#2；`cases/listinit_vec_n_alloc.cpp`、`cases/listinit_vbool_n_alloc.cpp`（1.1.3 基线 ACCEPT → 1.1.4 REJECT = std64）。

### 4.2 P0-2：`vector` / `vector<bool>` 的 fill 构造去 `explicit`

- **差异**：`vector<bool> v = {3, true, alloc};` / `{3, false, alloc}`：std64 **ACCEPT**（C++14 fill 非 explicit），
  修复前 cxx14 **REJECT**（fill 被标 `explicit`，且无 initializer_list 可兜底）。
- **根因**：GCC 6.4 **C++98 分支**的 fill 构造带 `explicit`，C++14 分支与 C++14 [vector.cons]/[vector.bool]
  均为**非 explicit**；cxx14 沿用了 C++98 分支标记。`vector<int>` 的 3 参形态因整数 range 构造兜底而未暴露，
  `vector<bool>` 无兜底故暴露。
- **修复**：`vector` 主模板与 `vector<bool>` 特化的 fill 构造去掉 `explicit`；单参 `vector(n)` 仍由
  `explicit vector(size_type)` 拒绝。
- **证据**：§3.1 #4/#5；`cases2/fill_vec_bool_alloc.cpp`、`cases2/fill_vec_bool_false_alloc.cpp`（1.1.3 REJECT → 1.1.4 ACCEPT = std64）。

### 4.3 P0-3：`priority_queue(const Compare&, const Sequence&)` 补 `explicit`

- **差异**：`priority_queue<int, deque<int>, ProbeLess> p = {ProbeLess(), seq};`：std64 **REJECT**
  （`explicit priority_queue(const _Compare&, const _Sequence&)`），修复前 cxx14 **ACCEPT**（该重载非 explicit）。
- **根因**：GCC 6.4 C++14 分支把 `(comp, seq)` 与 `(comp = ..., seq&& = ...)` 均标 `explicit`；cxx14 把
  `(comp)` 标了 explicit，但 `(comp, seq)` 漏标。
- **修复**：`priority_queue.hpp` 的 `priority_queue(const _Compare&, const _Sequence&)` 加 `explicit`。
- **证据**：§3.1 #6；`cases3/pq_copyinit_comp_seq.cpp`（1.1.3 ACCEPT → 1.1.4 REJECT = std64）；修复后
  `pq_listinit_comp`/`pq_copyinit_comp_seq`/`pq_alloc` 均 REJECT、`pq_copyinit_comp_seq_alloc`/`pq_copyinit_comp_alloc`/`pq_range_copyinit`/`pq_copyinit_empty` 均 ACCEPT，与 std64 逐项一致。

> 修复后 C++14 模式对拍：109 + 57 + 29 + 12 = **207 case**，`std64 vs cxx14` 差异仅剩 C 类 initializer_list
> （§3.4）与 B 类 C++98 载体边界（§3.3 #31–#34）。

## 5. P1/B/C 登记（本轮不修）

### 5.1 B 类（C++98 语言载体边界，已有移植写法）

| 编号 | 边界 | C++14（std64） | cxx14 载体 | 移植写法 / 证据 |
|---|---|---|---|---|
| B1 | 裸临时量 move-only 元素 | `v.push_back(T())` 移动 | tag 构造 explicit，临时量退回 `const T&` 拷贝 → move-only 失败 | 先具名左值再 `v.push_back(cxx14::move(x))`；`mo_*_temp` 8 case；负向 `neg_container_move_only_temporary.cpp` |
| B2 | `make_pair` 传 move-only 右值 | 移动/构造 pair | `make_pair` 按值形参（C++98）→ 复制 move-only 失败 | `emplace(k, cxx14::move(p))` 或先具名再 `make_pair(k, cxx14::move(p))`；`mo_map_moveonly_insert` |
| B3 | move-only 容器 copy-init `C b = cxx14::move(a)` | 合法（move ctor） | tag→C 转换 + copy-init 省略拷贝要求元素可拷贝 → 失败 | 直接初始化 `C b(cxx14::move(a))`；`mo_vec_move_copyinit` |
| B4 | `array<move-only,N>` 移动构造 | 隐式逐元素 move | 保聚合性无 tag 移动构造（1.1.2 B） | 逐元素 tag 构造 / 先构造再聚合；1.1.2 报告 §5 B2 |
| B5 | `map::operator[](tag<key>)` | C++14 `operator[]` 仅 `const key&`（需可拷贝 key；`key&&` 重载为 C++17） | 提供 tag 重载以支持 move-only key（既有 B 扩展） | 既有契约 assoc #9；非本轮新增 |

### 5.2 C 类（initializer_list，既有政策）

`initializer_list` 按既有 C 类政策不提供（`neg_sequence_vector_initializer_list.cpp` /
`neg_assoc_no_initializer_list.cpp` 固化）。C++11+ 语言模式下由 initializer_list 承担的形态会落到
fill/range 构造：`{n, value}` 语义不同（§3.4 #38/#40）、`{one}` 被拒（#37）、`{3, true}` 窄化检查缺失
（#39）。C++98 目标档花括号对非聚合类为语法错误，不触发；MSVC `/std:c++14` 等 C++11+ 语言模式可见此
C 类行为（既有文档化边界，本轮不改）。

### 5.3 参考侧观察

- `priority_queue::value_compare`：cxx14 与 C++14 标准提供 public typedef；vendored GCC 6.4 未公开
  （宿主 GCC 15 有）。跨侧探针改用 `ProbeLess`；非本库缺陷。
- `vector<bool>` 的 `operator bool` 隐式性：C++14 std 即隐式（非 explicit/safe-bool），cxx14 对齐；
  容器无边界的 bool 转换由负向用例锁定。

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | explicit / 隐式转换 / move-only 专项测试缺口：既有容器测试未成组覆盖「显式构造直接初始化可用」「非 explicit 隐式转换（copy-init/iterator/array/reference bool）」「move-only tag 入口（push/emplace/insert/tag 移动构造）」；负向缺单参 explicit copy-init、容器无 bool 转换、move-only 临时量 B 边界 | **本轮修复**：新增 `tests/unit/container/explicit_moveonly_test.cpp`（4 TEST）+ 6 个负向用例（§7） |
| P2-2 | 多参 copy-list-init（如 `{n, alloc}`）只能 C++11+ 语法表达，无法写成 C++98 负向用例 | 以 207 case 探针矩阵 + 报告固化（§3.1/§9）；单参 explicit 拒绝由 C++98 负向用例锁定 |
| P2-3 | 契约文档 `container-sequences` 未逐条记录 vector fill/n+alloc 的 explicit 属性 | 写范围外（`docs/test-contract/`），记录于 §3.1/§4 供后续契约修订 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/container/vector.hpp` | 修改 | `(size_type, const allocator_type&)` 补 explicit（主模板 + `vector<bool>`）；fill 构造去 explicit（主模板 + `vector<bool>`）；注释同步 GCC 6.4 C++14 分支依据 |
| `include/cxx14/container/priority_queue.hpp` | 修改 | `priority_queue(const _Compare&, const _Sequence&)` 补 explicit |
| `tests/unit/container/explicit_moveonly_test.cpp` | 新增 | 4 TEST：显式构造直接初始化全族；非 explicit 隐式转换（copy-init/iterator/reverse_iterator/array）；`vector<bool>::reference` 隐式 bool（非 safe-bool）；move-only tag 入口（vector/list/deque/forward_list/map/set/stack/queue + tag 移动构造） |
| `tests/negative/container/neg_container_vector_size_copyinit.cpp` | 新增 | `vector<int> v = 3;` 必须失败（size 构造 explicit） |
| `tests/negative/container/neg_container_vector_alloc_copyinit.cpp` | 新增 | `vector<int> v = alloc;` 必须失败 |
| `tests/negative/container/neg_container_map_comp_copyinit.cpp` | 新增 | `map m = key_compare();` 必须失败 |
| `tests/negative/container/neg_container_stack_seq_copyinit.cpp` | 新增 | `stack s = deque();` 必须失败 |
| `tests/negative/container/neg_container_move_only_temporary.cpp` | 新增 | 临时量 move-only 元素 `push_back(T())` 必须失败（B1 边界） |
| `tests/negative/container/neg_container_no_bool_conversion.cpp` | 新增 | `if (v)` 必须失败（容器无 bool 转换） |
| `docs/验证/1.1.4/container.md` | 新增 | 本报告 |

## 8. 测试与门禁结果

构建目录：`/home/wpx/桌面/tmp/cxx14-114-container-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，`cmake --build . -j3`，测试串行）。

| 项 | 命令 | 结果 |
|---|---|---|
| container 单元 | `ctest -R unit_container --output-on-failure` | **35/35 PASS**（新增 TU 4/4） |
| 全量单元+集成+回归+std14 | `ctest` | **308/308 PASS** |
| container 负向 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --module container --jobs 4` | **37/37 PASS**（新增 6/6） |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module container --gate` | 8 项，FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module container` | 6 项，FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（992 条 cxx14 include，0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=833 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（158 头，违规 0，悬空 0） |
| 布局 | `python3 tools/check_layout.py --repo .` | PASS |
| 严格档（新 TU，g++-4.8/15、clang++ C++98 `-Wall -Wextra -Werror`） | `g++ -std=c++98 -Wall -Wextra -Werror -fsyntax-only …` | 0 告警 |

## 9. 复现（关键探针）

```sh
P=/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-container
REPO=/home/wpx/桌面/tmp/cxx14-114-worktrees/container
OLD=/home/wpx/桌面/tmp/cxx14-113-worktrees/container/include    # 1.1.3 基线（修复前对照）

# 1) explicit/隐式转换/move-only 矩阵（C++14 语言模式；std64 = vendored GCC 6.4）
python3 $P/run_explicit_matrix.py      # 109 case
python3 $P/run_probe2.py               # 57 case
python3 $P/run_probe3.py               # 29 case
python3 $P/run_probe4.py               # 12 case

# 2) 修复前后对照（1.1.3 基线 vs 1.1.4）
for f in cases/listinit_vec_n_alloc.cpp cases/listinit_vbool_n_alloc.cpp \
         cases2/fill_vec_bool_alloc.cpp cases2/fill_vec_bool_false_alloc.cpp \
         cases3/pq_copyinit_comp_seq.cpp; do
  printf 'old: '; g++-15 -std=c++14 -w -fsyntax-only -I $OLD -DCXX14_SIDE $P/$f && echo ACCEPT || echo REJECT
  printf 'new: '; g++-15 -std=c++14 -w -fsyntax-only -I $REPO/include -DCXX14_SIDE $P/$f && echo ACCEPT || echo REJECT
done
# 预期：old ACCEPT→new REJECT ×3（P0-1/#1,#2；P0-3）；old REJECT→new ACCEPT ×2（P0-2/#4,#5）

# 3) C++98 目标档负向（37 项）
python3 $REPO/tools/run_negative_tests.py --repo $REPO --cxx g++ --module container --jobs 4
```
