# 1.0.5 B 类处置：core 组（algorithm / container / iterator / memory / tuple / utility / cstd*）

> 任务：task-26（1.0.5 B-core）；基线：`main@6dab1abb`（1.0.4）＋本 worktree `feat/105-b-core`。
> 输入：`docs/API分析/api-surface/classification/core.csv`（1.0.3 修正后分档，B 行 **852** 条）、`classification-summary.md`、`docs/test-contract/`、`include/`、`tests/`。
> 产物：本文件 + `b-actions/core.csv`（逐 B 行处置，852 数据行）；另更新 6 个模块契约 §9/§1 与缺口测试。
> 口径：**B = 可复现边界**（C++98 语言/宿主平台限制，不得当 A 等价）；**upgrade-A = 1.0.5 核验为语义等价且无调用点差异**（不得用近似冒充 A）；**fix = 边界描述/证据缺口在 1.0.5 修复**（补负向/边界测试、订正契约）；**keep-B = 保留 B 并登记证据**。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| B 行覆盖 | **852 / 852**，行级闭合；模块分布 container 631、tuple 193、utility 14、algorithm 9、iterator 3、memory 2 |
| 处置 | **upgrade-A 5 / fix 37 / keep-B 810** = 852 |
| 升级 A（5 行） | algorithm `min`/`max` 两值形态 4 行（抽取 artifact + 语义等价）；memory `default_delete` 1 行（owner=smart_ptr、同实体转发、runtime.csv 同实体判 A） |
| 修复证据缺口（37 行） | container-transparent 36 行（原用例用可隐式转换的 `long`，无法证明 `is_transparent` 异构路径真实启用 → 补不可转换异构键用例）；algorithm-shuffle 1 行（原用例未锁定「引擎须非 const 左值」→ 补临时引擎负向用例） |
| 保留 B（810 行） | 边界均为 C++98 语言限制（变参→0~8 元定长、右值引用→tag 载体、alias template→struct 载体、pair 不能持引用、无转发引用），逐组写清边界+证据，**不升级、不冒充 A** |
| 新增测试 | **1 个单元 TEST + 3 个负向用例**（见 §5）；全量负向 269 项 PASS、core 六模块单元测试 80/80 PASS |
| 未改 A/C/D | 未改 `classification/*.csv`；未动 1.0.4 A 实现与既有 C/D 负向；未改其它组 include/tests/contracts |

## 1. 复核方法（可复现）

1. **逐行归属**：以 `classification/core.csv` 的 852 条 `class=B` 行为唯一真值，按 `group`（1.0.3 已按同一边界族归组）逐条映射到处置，产物 `b-actions/core.csv` 保留 `core_csv_row`/`ref_source`/`tgt_source` 便于逐行回溯。
2. **边界可复现性核验**：对每组回到 `include/` 实现与 `docs/test-contract/` 契约行，核对「边界是否真实存在 + 是否有正向/负向测试锚点」；缺口进入 §5 补测。
3. **A 升级判定**：仅当 (a) 目标实体与 C++14 std 语义等价、(b) 调用点无差异、(c) B 归类只来自抽取/归属/族级归并时升级 A；否则保留 B。`min/max` 两值与 `default_delete` 满足三条。
4. **不破坏**：所有新增测试只经公开聚合头、纯 C++98；未改 `include/` 源码（B 边界是既有实现形态），全量 ctest/负向回归验证。

## 2. 模块 × 处置

| 模块 | B 行 | upgrade-A | fix | keep-B |
|---|---:|---:|---:|---:|
| algorithm | 9 | 4 | 1 | 4 |
| container | 631 | 0 | 36 | 595 |
| iterator | 3 | 0 | 0 | 3 |
| memory | 2 | 1 | 0 | 1 |
| tuple | 193 | 0 | 0 | 193 |
| utility | 14 | 0 | 0 | 14 |
| **合计** | **852** | **5** | **37** | **810** |

> 注：core 组 9 个模块中 `cstddef` / `cstdint` / `typeindex` 在 1.0.3 分类中 **B 行为 0**（全部 A；typeindex 9 行 A），1.0.5 无需契约 B 更新，本文件不再列 0 行（`cstddef` 仅 2 行 A 含平台对齐 B 备注、`cstdint` 85 行 A 含旧 glibc 宏门控 B 备注，均非 852 B 行成员）。

## 3. B 组边界与处置（852 行）

| 模块 | 组 | B 行 | 处置 | 可复现边界（C++98/平台限制） |
|---|---|---:|---|---|
| algorithm | `algorithm-minmax-value` | 6 | upgrade-A 4 / keep-B 2 | min/max 两值语义等价（升级 A，见 §4）；minmax 两值返回按值 `pair<T,T>`（C++14 为 `pair<const T&,const T&>`，C++98 pair 不能持引用成员） |
| algorithm | `algorithm-move-tag` | 2 | keep-B 2 | 算法版 move/move_backward 经 `tag<T>` 载体搬移；类元素须实现 tag 移动赋值，move-only 经公开 move 入口不可用 |
| algorithm | `algorithm-shuffle` | 1 | fix 1 | 引擎接口 `gen(n)` 返回 [0,n)（非 URBG）；引擎形参为非 const 左值引用（无转发引用），临时/const 引擎不可绑定 |
| container | `container-emplace` | 499 | keep-B 499 | 0~8 元定长展开；9 元起硬错；实参混临时量整组退回 `const&` 档（B8）；非 const 左值按非 const 引用转发 |
| container | `container-kindmix-tag` | 6 | keep-B 6 | C++11 右值入口以 `tag<T>` 载体表达（`insert(value_type&&)` ↔ `insert(const tag<value_type>&)`）；语义等价、语法不同 |
| container | `container-tag-rvalue` | 90 | keep-B 90 | 移动构造/赋值、push/insert/merge/splice/operator[] 等右值入口以 `tag<T>` 载体提供（调用点 `cxx14::move(x)`）；`+alloc` 按运行期 allocator 相等性分派 |
| container | `container-transparent` | 36 | fix 36 | 透明比较器异构查找以成员模板 + `is_transparent` SFINAE 表达；仅有序容器，诊断面依赖编译器成员模板能力（1.0.5 补不可转换异构键证据） |
| iterator | `iterator-tag-carrier` | 3 | keep-B 3 | 插入迭代器 `operator=(value_type&&)` → `operator=(const tag<value_type>&)`；宿主 std 容器不接受 tag 载体（互操作边界） |
| memory | `memory-smartptr-forward` | 2 | upgrade-A 1 / keep-B 1 | default_delete 同实体 using 转发（升级 A）；make_unique 工厂语义 owner=smart_ptr 为 B（0~8 元、非 wrapper 实参 const& 转发），memory 侧继承该边界 |
| tuple | `tuple-arity-b` | 75 | keep-B 75 | tuple 类/构造/赋值/swap/比较变参 → 0~8 元定长；0~8 内逐元素语义一致，9+ 元硬错 |
| tuple | `tuple-tag-move-b` | 17 | keep-B 17 | 移动/转发构造/赋值以 `tag<tuple>` 载体提供；moved-from 源元素被搬空、引用元素须绑定原 referent |
| tuple | `tuple-cat-arity-b` | 55 | keep-B 55 | 源数 ≤2、总元数 ≤8；右值源无 tag 载体重载；>2 源或 >8 元硬错 |
| tuple | `tuple-creation-arity-b` | 27 | keep-B 27 | make_tuple/tie/forward_as_tuple 0~8 元；forward_as_tuple 仅左值、返回 `tuple<T&>` 而非 `tuple<T&&>` |
| tuple | `tuple-pair-rvalue-b` | 12 | keep-B 12 | pair 右值/转发入口以 tag 转发三段形态覆盖（不伪造 T&&）；make_pair 按值形参（move-only 走 tag） |
| tuple | `tuple-element-arity-b` | 2 | keep-B 2 | tuple_element 变参偏特化 → 0~8 元定长特化；9+ 元硬错 |
| tuple | `tuple-swap-arity-b` | 2 | keep-B 2 | tuple 自由 swap 变参 → 0~8 元定长；ADL/成员 swap 语义一致 |
| tuple | `tuple-get-rvalue-b` | 2 | keep-B 2 | 右值 get 以 `get(const tag<tuple>&)` 载体返回元素左值；`get<T>(tuple&&)` 不提供（用 get<I>+move） |
| tuple | `tuple-size-arity-b` | 1 | keep-B 1 | tuple_size 变参偏特化 → 0~8 元定长特化；9+ 元硬错 |
| utility | `utility-exchange-b` | 1 | keep-B 1 | exchange 转发形态以 tag/rvalue 两入口提供；值语义/自交换保护等价 |
| utility | `utility-forward-b` | 4 | keep-B 4 | move/forward/move_if_noexcept 走 `tag<T>`/`rvalue<T>` 与单跳转发；平凡类型 move 为拷贝、无 noexcept 申报 |
| utility | `utility-get-tag-b` | 3 | keep-B 3 | pair 右值 get 以 `get(const tag<pair<...>>&)` 载体提供；左值/const 形态 A |
| utility | `utility-intseq-b` | 1 | keep-B 1 | integer_sequence 值包 → 惰性区间编码 + static const size（O(1) 实例化深度）；类型/长度等价、载体不同 |
| utility | `utility-intseq-carrier-b` | 5 | keep-B 5 | make_*/index_sequence* alias template → struct 载体（`type`/`__type`）；越界/负长度硬错 |

## 4. 升级 A（5 行，逐条）

| # | core.csv 行 | module | qualname | 依据 |
|---|---|---|---|---|
| 7 | `7` | algorithm | `std::max` | docs/test-contract/algorithm.md §1#79/#80（1.0.5 B→A） |
| 8 | `8` | algorithm | `std::max` | docs/test-contract/algorithm.md §1#79/#80（1.0.5 B→A） |
| 9 | `9` | algorithm | `std::min` | docs/test-contract/algorithm.md §1#79/#80（1.0.5 B→A） |
| 10 | `10` | algorithm | `std::min` | docs/test-contract/algorithm.md §1#79/#80（1.0.5 B→A） |
| 1323 | `1323` | memory | `cxx14::default_delete` | docs/test-contract/memory.md §1#41（1.0.5 B→A）+ smart_ptr.md U15 |

**升级理由（完整）**：
- `algorithm` / `std::max`（core.csv:7）：两值 min/max 形态与 C++14 std 语义等价（const T& 返回、比较顺序一致），无调用点差异；1.0.3 的 reference_only 是公开面抽取 artifact（实体定义在算法支撑头，公开头只 include 展开）。B 归类仅来自同族 initializer_list 形态不提供（该形态另判 C，不属本行）。1.0.5 升级 A。
- `algorithm` / `std::max`（core.csv:8）：两值 min/max 形态与 C++14 std 语义等价（const T& 返回、比较顺序一致），无调用点差异；1.0.3 的 reference_only 是公开面抽取 artifact（实体定义在算法支撑头，公开头只 include 展开）。B 归类仅来自同族 initializer_list 形态不提供（该形态另判 C，不属本行）。1.0.5 升级 A。
- `algorithm` / `std::min`（core.csv:9）：两值 min/max 形态与 C++14 std 语义等价（const T& 返回、比较顺序一致），无调用点差异；1.0.3 的 reference_only 是公开面抽取 artifact（实体定义在算法支撑头，公开头只 include 展开）。B 归类仅来自同族 initializer_list 形态不提供（该形态另判 C，不属本行）。1.0.5 升级 A。
- `algorithm` / `std::min`（core.csv:10）：两值 min/max 形态与 C++14 std 语义等价（const T& 返回、比较顺序一致），无调用点差异；1.0.3 的 reference_only 是公开面抽取 artifact（实体定义在算法支撑头，公开头只 include 展开）。B 归类仅来自同族 initializer_list 形态不提供（该形态另判 C，不属本行）。1.0.5 升级 A。
- `memory` / `cxx14::default_delete`（core.csv:1323）：cxx14::default_delete 的唯一实体 owner=smart_ptr（detail::memory::default_delete），memory.hpp 只做同一实体 using 转发；语义与 C++14 [unique.ptr.dltr] 等价（单对象/数组 delete、转换构造），runtime.csv 对同实体判 A、smart_ptr 契约 U15。原 B 只反映模块归属/抽取口径，非语义近似；1.0.5 升级 A。

## 5. 修复证据缺口（37 行）与新增测试

### 5.1 缺口与修复

| 组 | 行数 | 缺口 | 1.0.5 修复 |
|---|---:|---|---|
| `container-transparent` | 36 | 原用例用 `long` 实参——可隐式转 `int`（key_type），即使透明成员模板不存在也能经转换编译，**不能证明 `is_transparent` 异构路径真实启用** | 新增不可隐式转换的异构键类型 `assoc_support::TaggedKey` 与 `TEST(AssocTransparent, HeterogeneousLookupWithoutConversion)`，覆盖 map/multimap/set/multiset 的 find/count/lower_bound/upper_bound/equal_range 及 const 形态 |
| `algorithm-shuffle` | 1 | 原契约只测确定性/调用次数，未锁定「引擎须非 const 左值」边界 | 新增负向用例 `neg_algorithm_shuffle_temporary_engine.cpp`（临时引擎不可绑定非 const 左值引用） |

### 5.2 新增测试清单（只增不改既有断言）

| 类型 | 文件 | 锚定的 B 边界 |
|---|---|---|
| 单元（+1 TEST） | `tests/unit/container/assoc_transparent_lookup_test.cpp`：`TEST(AssocTransparent, HeterogeneousLookupWithoutConversion)` | 透明比较器异构查找**不经 key_type 转换**（不可转换 `TaggedKey` 直接参与比较） |
| 负向 | `tests/negative/algorithm/neg_algorithm_shuffle_temporary_engine.cpp`（PASS） | shuffle 引擎须非 const 左值（C++98 无转发引用） |
| 负向 | `tests/negative/container/neg_sequence_deque_emplace_9_args.cpp`（PASS） | emplace 0~8 元定长上限（序列容器带 position 形态） |
| 负向 | `tests/negative/container/neg_assoc_map_emplace_9_args.cpp`（PASS） | 关联容器 emplace 0~8 元定长上限 |

> 既有证据（未改）：vector emplace_back 9 元负向、emplace 非 const 左值/临时量回退（B8）、seq/assoc allocator 运行期分派、tuple 各元数/源数/右值源/tag move 负向、utility 越界/负长度负向等。

## 6. 契约更新（逐模块，B 行边界/证据/负向锚点）

| 契约文件 | 更新内容 |
|---|---|
| `docs/test-contract/algorithm.md` | 新增 §9「1.0.5 B 类边界复核」；§1 #79/#80 `min`/`max` 由 B 改 **A**（两值语义等价；initializer_list 形态另为 C）；#84 `minmax` B 边界补证据；§0 计数同步 A 89 / B 4 |
| `docs/test-contract/container-sequences.md` | 新增 §9：序列半区 B 行（emplace 176 / tag-rvalue 35）边界、9 元负向锚点、tag allocator 分派证据 |
| `docs/test-contract/container-associative.md` | 新增 §9：关联/无序/适配器半区 B 行（emplace 323 / tag-rvalue 55 / kindmix 6 / transparent 36）边界；透明查找补不可转换异构键证据 |
| `docs/test-contract/iterator.md` | 新增 §9：插入迭代器 tag 载体 3 行边界（`operator=(const tag<T>&)` 载体、宿主 std 容器互操作边界） |
| `docs/test-contract/memory.md` | 新增 §9：`default_delete` 由 B 改 **A**（同实体转发、runtime.csv 同实体 A）、`make_unique` 保留 B（继承 smart_ptr U16/U17）；§0 计数同步 A 33 / B 10 |
| `docs/test-contract/tuple.md` | 新增 §9：193 行 B 行的 8 组边界（0~8 元、tuple_cat 源数/总元数、forward_as_tuple 仅左值、右值 get tag、pair tag 三段）与负向锚点 |
| `docs/test-contract/utility.md` | 新增 §9：14 行 B 行（exchange/forward/get-tag/intseq 载体）边界与证据 |

## 7. 门禁与验证

| 项 | 命令 | 结果 |
|---|---|---|
| 契约覆盖对账 | `python3 tools/check_contract_refs.py --repo .` | 见 §7.1 |
| 负向全量 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2` | 见 §7.1 |
| 工具测试 + 覆盖率 100% | `python3 -m pytest tools/tests --cov=tools --cov-branch --cov-report=term-missing --cov-config=tools/tests/coverage.ini --cov-fail-under=100` | 见 §7.1 |
| tools_audit | `python3 tools/tools_audit.py --repo . --profile tests --gate` | 见 §7.1 |
| 契约/平台/层门禁 | `check_contract_refs / platform_guard / layer_guard / check_layout / test_purity / check_test_includes` | 见 §7.1 |
| ctest（core 六模块） | `ctest --test-dir build -R "cxx14_test_unit_(algorithm|container|iterator|memory|tuple|utility)_" -j2` | 见 §7.1 |

### 7.1 实测（2026-12-15，本机 g++ 15.2.0 / Python 3.14.4）

| 门禁 | 命令 | 实测结果 |
|---|---|---|
| 契约覆盖对账 | `python3 tools/check_contract_refs.py --repo .` | **PASS**：23 项，FAIL 0（A 真实违规 0 / C 客观未验证 0 / B 已按 owner 规则收口 0）；A/B 契约行覆盖、幽灵标记、标记载体全部 PASS |
| 负向全量 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2` | **PASS**：269 项，FAIL 0；新增 3 条均 PASS（deque emplace 9 元 / map emplace 9 元 / shuffle 临时引擎） |
| 工具测试 + 覆盖率 100% | `python3 -m pytest tools/tests -q --cov=tools --cov-branch --cov-config=tools/tests/coverage.ini --cov-fail-under=100` | **PASS**：1309 passed；TOTAL 7894 statements / 2938 branches，行/分支 **100.00%** |
| tools_audit | `python3 tools/tools_audit.py --repo . --profile tests --gate` | **PASS**：PMD-lite 0 违规、jscpd 0 重复块、例外 0 条 |
| 测试纯净度 | `python3 tools/test_purity.py --repo .` | **PASS**：8 项 FAIL 0（新测试纯 C++98、仅公开聚合头、无平台/标准分支） |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | **PASS**：822 条 include 均经伞头/模块聚合头，0 条 detail/细头 |
| 布局 | `python3 tools/check_layout.py --repo .` | **PASS**：158 头，两级公开面完整 |
| 平台层 | `python3 tools/platform_guard.py --repo . --gate` | **PASS**：10 项 FAIL 0 |
| 层依赖 | `python3 tools/layer_guard.py --repo . --gate` | **PASS**：头文件 158，违规 0，悬空 0 |
| 构建 | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug && cmake --build build -j2` | **PASS**（g++ 15.2.0，-std=c++98 被测侧） |
| 全量 ctest | `ctest --test-dir build -j2` | **PASS：241/241，0 failed**（unit/integration/regression/cxx14；含新增透明查找 TEST 与 core 六模块 80/80） |

## 8. 未决 / 风险

- 本组 B 边界均为 C++98 语言限制或既有实现形态，**无「可低风险升级 A」的剩余项**；`minmax` 两值按值 `pair<T,T>` 需 C++98 pair 能持引用才可能等价，不在 1.0.5 范围。
- `container-transparent` 的诊断面（非法实参报错文案/SFINAE 静默）依赖 C++98 编译器成员模板能力，只登记不承诺；语义面已由不可转换异构键证明。
- 本组 `upgrade-A`/`fix` 仅为 core 组处置；全库 B 数变化由 task-7 汇总：1.0.3 的 B=1580 中本组贡献 852，本轮 upgrade-A 5；fix 37 只修证据缺口、分类仍为 B；keep-B 810。故本组 1.0.5 留存 B = 810 + 37 = 847，B 净减 5。
- 未改 `include/` 源码：B 边界是既有实现形态（tag/定长/载体），1.0.5 只做边界可复现化与证据固化。
