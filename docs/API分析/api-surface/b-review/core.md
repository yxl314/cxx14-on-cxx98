# 1.0.8 core 组 B 类收口复核（B=847）

> 任务：task-35「1.0.8 B 收口：core 组（含既有 847）」· 分支 `feat/108-b-core`（基线 `main@1f5a4adb`）。
> 输入：1.0.3 冻结 `classification/core.csv`（B=852）、1.0.5 处置 `b-actions/core.csv`（upgrade-A 5 / fix 37 / keep-B 810）、1.0.7 口径 `classification-1.0.7.md`（A/B/C/D=1468/1584/297/652）、契约与 include/tests。
> 产物：本文件 + `b-review/core.csv`（847 行逐行处置）+ `probes/`（C++98 正向探针 / 负向编译失败片段 / C++14 严格档消费方探针）+ `scripts/review_b_core.py`（生成/校验引擎）+ `logs/`。

## 0. 结论速览

| 项 | 数值 |
|---|---|
| core B 行（1584 口径） | **847** = 1.0.5 B 852 − upgrade-A 5 |
| 处置 | **keep 831 / upgrade 0 / fix 16** = 847 |
| 升级 A | **0** 行（逐族复核结论见 §6：剩余 B 均为 C++98 语言限制/载体/元数边界，无可诚实升级项；不冒充 A） |
| 修复 B 类 bug | **1 类**（BUG-108-B-CORE-01：allocator 缺拷贝赋值 → C++14 消费方严格档 tag 移动赋值路径 `-Werror=deprecated-copy`；影响 16 个 tag 赋值入口行） |
| 正向边界探针 | **25 key**（`probe_b_boundaries.cpp`，C++98 严格档） |
| 负向边界片段 | **12** 条编译失败锁定（9 元 emplace/tuple、3 源 tuple_cat、临时引擎、无 tag move 元素、forward_as_tuple 右值、intseq 越界/负长度等） |
| C++14 严格档消费方探针 | **PASS**（`consumer_cxx14_strict.cpp`，修复前 5 处 deprecated-copy 错误） |
| 行级闭合 | PASS（keep+upgrade+fix = 847；ref/tgt 锚点、契约/测试回链逐行校验） |
| 未改 A/C/D | 未改 `classification/*.csv`；未触碰 1.0.7 A 实现与 A 复审记录；C++98 forwarded 结构未动 |

## 1. 复核方法（可复现）

1. **行级真值**：以 `classification/core.csv` 的 852 条 `class=B` 为唯一全集，减 1.0.5 `b-actions/core.csv` 的 5 条 `upgrade-A` 得 **847** 条；逐行保留 `core_csv_row`（classification 物理行号）可回溯。
2. **边界可复现**：`probes/probe_b_boundaries.cpp` 把 23 个 B 族的「边界内语义」变成可执行断言（C++98 严格档编译），逐族 key 见 §3；边界本身由 `probes/negative/` 的编译失败片段锁定（不是 SKIP）。
3. **契约/测试锚点回链**：逐行解析 1.0.5 证据中的 `docs/test-contract/<stem>.md #N` 与 `unit/...:TEST(Suite,Name)`，校验文件/行/TEST 真实存在（`stale_test_rows=0`、`bad_anchor_rows=0`）。
4. **bug 修复**：1.0.7 core A 复审 R6 登记的「C++14 消费方严格档 tag 赋值路径 deprecated-copy」在 1.0.8 修复并以 `probes/consumer_cxx14_strict.cpp` 回归（修复前 FAIL / 修复后 PASS）。
5. **不破坏 1.0.7 A**：不升级、不降级任何行；只改 `include/cxx14/detail/container/allocator.hpp`（B 族 tag 路径的支撑层），A 行分类与 A 复审记录未动。

## 2. 模块 × 处置

| 模块 | B 行 | keep | upgrade | fix |
|---|---:|---:|---:|---:|
| algorithm | 5 | 5 | 0 | 0 |
| container | 631 | 615 | 0 | 16 |
| iterator | 3 | 3 | 0 | 0 |
| memory | 1 | 1 | 0 | 0 |
| tuple | 193 | 193 | 0 | 0 |
| utility | 14 | 14 | 0 | 0 |
| **合计** | **847** | **831** | **0** | **16** |

> `cstddef`/`cstdint`/`typeindex` 在 1.0.3 分类中 core B 行为 0（全 A），不在 847 内。

## 3. 分组边界与处置（23 组）

| 模块 | 组 | 行数 | 处置 | 可复现边界（C++98/平台限制） | 探针/负向证据 |
|---|---|---:|---|---|---|
| algorithm | `algorithm-minmax-value` | 2 | keep-B 2 | 两值 minmax 按值返回 cxx14::pair<T,T>（C++14 为 pair<const T&,const T&>；C++98 pair 不能持引用成员） | probe=algorithm:minmax_value |
| algorithm | `algorithm-move-tag` | 2 | keep-B 2 | 算法版 move/move_backward 经 cxx14::tag<T> 载体逐元素搬移；类元素须实现 tag 移动赋值，无 tag 入口的类/经公开 move 的 move-only 编译失败 | probe=algorithm:move_tag<br>neg=neg_algorithm_move_requires_tag.cpp |
| algorithm | `algorithm-shuffle` | 1 | keep-B 1 | 引擎接口 gen(n) 返回 [0,n)（非 URBG）；引擎形参为非 const 左值引用，临时/const 引擎不可绑定（C++98 无转发引用） | probe=algorithm:shuffle_engine<br>neg=neg_shuffle_temporary_engine.cpp |
| container | `container-kindmix-tag` | 6 | keep-B 6 | 适配器 tag 移动构造 / unordered insert(value_type&&) ↔ insert(const tag<value_type>&) 载体；C++98 无右值引用，语义等价、语法不同 | probe=container:kindmix_tag |
| container | `container-tag-rvalue` | 90 | keep-B 74 / fix 16 | 移动构造/赋值、push/insert/merge/splice/operator[] 等右值入口以 tag<T> 载体提供（调用点 cxx14::move(x)）；+alloc 按运行期 allocator 相等性分派 | probe=container:tag_move |
| container | `container-emplace` | 499 | keep-B 499 | emplace/emplace_back/emplace_front/emplace_after 0~8 元定长展开；9 元起硬错；实参混临时量整组退回 const& 档；非 const 左值按非 const 引用转发 | probe=container:emplace_seq|container:emplace_assoc|container:emplace_forwarding<br>neg=neg_emplace_9_args_vector.cpp<br>neg=neg_emplace_9_args_map.cpp |
| container | `container-transparent` | 36 | keep-B 36 | 透明比较器异构查找以成员模板 + __assoc_is_transparent SFINAE 表达；仅有序容器提供，诊断面依赖编译器成员模板能力（契约登记 B） | probe=container:transparent |
| iterator | `iterator-tag-carrier` | 3 | keep-B 3 | back/front/insert_insert_iterator 的 operator=(value_type&&) → operator=(const tag<value_type>&) 载体；宿主 std 容器不接受 tag 载体（互操作边界） | probe=iterator:tag_carrier |
| memory | `memory-smartptr-forward` | 1 | keep-B 1 | make_unique 工厂语义 owner=smart_ptr 判 B（0~8 元、非 wrapper 实参 const& 转发、tag 载体透传）；memory 聚合头同名公开面继承该边界 | probe=memory:make_unique_forward |
| tuple | `tuple-arity-b` | 75 | keep-B 75 | tuple 类/构造/赋值/swap/比较变参 → 0~8 元定长；0~8 内逐元素语义一致，9+ 元硬错 | probe=tuple:arity<br>neg=neg_tuple_arity9.cpp |
| tuple | `tuple-tag-move-b` | 17 | keep-B 17 | 移动/转换移动构造/赋值以 tag<tuple> 载体提供；moved-from 源元素被搬空、引用元素须绑定原 referent | probe=tuple:tag_move |
| tuple | `tuple-element-arity-b` | 2 | keep-B 2 | tuple_element 变参偏特化 → 0~8 元定长特化；固定索引语义一致，9+ 元硬错 | probe=tuple:element<br>neg=neg_tuple_arity9.cpp |
| tuple | `tuple-pair-rvalue-b` | 12 | keep-B 12 | pair 右值/转发入口以 tag 转发三段形态覆盖（不伪造 T&&）；make_pair 按值形参（move-only 走 tag） | probe=tuple:pair_rvalue |
| tuple | `tuple-swap-arity-b` | 2 | keep-B 2 | tuple 自由 swap 变参 → 0~8 元定长；ADL/成员 swap 语义一致 | probe=tuple:swap |
| tuple | `tuple-cat-arity-b` | 55 | keep-B 55 | tuple_cat 源数 ≤2、总元数 ≤8；右值源无 tag 载体重载；>2 源或 >8 元硬错 | probe=tuple:cat_arity<br>neg=neg_tuple_cat_three_sources.cpp |
| tuple | `tuple-creation-arity-b` | 27 | keep-B 27 | make_tuple/tie/forward_as_tuple 0~8 元；forward_as_tuple 仅左值、返回 tuple<T&> 而非 tuple<T&&> | probe=tuple:creation_arity<br>neg=neg_make_tuple_9.cpp<br>neg=neg_forward_as_tuple_rvalue.cpp |
| tuple | `tuple-get-rvalue-b` | 2 | keep-B 2 | 右值 get 以 get(const tag<tuple>&) 载体返回元素左值；get<T>(tuple&&) 不提供（用 get<I>+move） | probe=tuple:get_tag<br>neg=neg_tuple_get_type_rvalue.cpp |
| tuple | `tuple-size-arity-b` | 1 | keep-B 1 | tuple_size 变参偏特化 → 0~8 元定长特化；固定元数语义一致，9+ 元硬错 | probe=tuple:size<br>neg=neg_tuple_arity9.cpp |
| utility | `utility-intseq-carrier-b` | 5 | keep-B 5 | make_*/index_sequence* alias template → struct 载体（type/__type）；越界/负长度硬错 | probe=utility:intseq_carrier<br>neg=neg_index_sequence_out_of_range.cpp<br>neg=neg_make_integer_sequence_negative_length.cpp |
| utility | `utility-exchange-b` | 1 | keep-B 1 | exchange 转发形态以 tag/rvalue 两入口提供；值语义/自交换保护等价 | probe=utility:exchange |
| utility | `utility-forward-b` | 4 | keep-B 4 | move/forward/move_if_noexcept 走 tag<T>/rvalue<T> 与单跳转发；平凡类型 move 为拷贝、无 noexcept 申报 | probe=utility:forward |
| utility | `utility-get-tag-b` | 3 | keep-B 3 | pair 右值 get 以 get(const tag<pair<...>>&) 载体提供（C++98 无右值引用）；左值/const 形态 A | probe=utility:get_tag |
| utility | `utility-intseq-b` | 1 | keep-B 1 | integer_sequence 值包 → 惰性区间编码 + static const size（O(1) 实例化深度）；类型/长度等价、载体不同 | probe=utility:intseq |

## 4. 修复登记（fix，16 行）

### BUG-108-B-CORE-01（fixed）allocator 缺拷贝赋值 → C++14 消费方严格档 tag 赋值路径告警

- **来源**：1.0.7 core A 复审报告 R6（“观察（非语义）…登记为 1.0.8 消费方告警面候选”）。
- **缺陷**：`include/cxx14/detail/container/allocator.hpp` 的 `new_allocator` / `__allocator_base` / `allocator` 只声明用户拷贝构造、未声明同型拷贝赋值。GCC 9+ 在 C++11 及以上模式对「有用户拷贝构造却使用隐式拷贝赋值」报 `-Wdeprecated-copy`；C++14 消费方以 `-Werror` 编译容器 tag 移动赋值路径（`__do_alloc_on_move` 的 `__one = __two`）时直接失败——B 族 tag 入口在C++14 严格档消费方不可用。
- **复现（修前）**：`g++ -std=c++14 -pedantic-errors -Wall -Wextra -Werror -I include docs/API分析/api-surface/b-review/probes/consumer_cxx14_strict.cpp` → 5 处 `error: implicitly-declared ... operator=(const allocator&) is deprecated [-Werror=deprecated-copy]`（list / Rb_tree / hash 节点 allocator）。
- **修复**：三个分配器类补同型拷贝赋值（无状态，语义 = 隐式逐成员赋值），随行注释标注「cxx14 适配（非 GCC 原文）」与 bug 号；修复范围只在 `detail/` 支撑层，公开面/签名/行为不变。
- **回归**：`consumer_cxx14_strict.cpp` 修后 **PASS**（`-std=c++14` 严格档编译并运行 tag 移动构造/赋值：vector/deque/list/forward_list/map/set/unordered_map/unordered_set/queue/stack/priority_queue/tuple/pair）。
- **影响行**：各容器/适配器 `operator=(const tag<...>&)` 入口共 **16 行**（`core.csv`：221-230、369、374、399、1107-1109），处置 = fix；该入口的 B 边界（tag 载体、allocator 运行期相等性分派）保持不变。

| core.csv 行 | 模块 | 入口 | 组 |
|---:|---|---|---|
| 221 | container | `std::list::operator=` | `container-tag-rvalue` |
| 222 | container | `std::map::operator=` | `container-tag-rvalue` |
| 223 | container | `std::multimap::operator=` | `container-tag-rvalue` |
| 224 | container | `std::multiset::operator=` | `container-tag-rvalue` |
| 225 | container | `std::set::operator=` | `container-tag-rvalue` |
| 226 | container | `std::unordered_map::operator=` | `container-tag-rvalue` |
| 227 | container | `std::unordered_multimap::operator=` | `container-tag-rvalue` |
| 228 | container | `std::unordered_multiset::operator=` | `container-tag-rvalue` |
| 229 | container | `std::unordered_set::operator=` | `container-tag-rvalue` |
| 230 | container | `std::vector::operator=` | `container-tag-rvalue` |
| 369 | container | `std::deque::operator=` | `container-tag-rvalue` |
| 374 | container | `std::forward_list::operator=` | `container-tag-rvalue` |
| 399 | container | `std::vector::operator=` | `container-tag-rvalue` |
| 1107 | container | `cxx14::priority_queue::operator=` | `container-tag-rvalue` |
| 1108 | container | `cxx14::queue::operator=` | `container-tag-rvalue` |
| 1109 | container | `cxx14::stack::operator=` | `container-tag-rvalue` |

## 5. 测试 / 契约 / 门禁

### 5.1 本任务新增/更新的证据资产

| 类型 | 路径 | 作用 |
|---|---|---|
| 引擎 | `docs/API分析/api-surface/b-review/scripts/review_b_core.py` | 生成 core.csv / core.md / logs；逐行锚点与探针校验 |
| 正向探针 | `probes/probe_b_boundaries.cpp` | 25 族 B 边界内语义断言（C++98 严格档） |
| 负向片段 | `probes/negative/*.cpp`（12 条） | B 边界编译失败锁定 |
| C++14 消费方 | `probes/consumer_cxx14_strict.cpp` | BUG-108-B-CORE-01 回归（严格档） |
| 测试 | `tests/unit/container/allocator_copy_assign_test.cpp` | 分配器同型拷贝赋值 API 的永久 C++98 回归（detail 修复的可编译性锚点） |
| 契约 | `docs/test-contract/{algorithm,container-sequences,container-associative,iterator,memory,tuple,utility}.md` §10 | 1.0.8 B 收口复核：847 行处置、BUG-108-B-CORE-01、探针/负向锚点 |

### 5.2 门禁（本轮实测）

| 门禁 | 命令 | 结果 |
|---|---|---|
| 引擎/探针 | `python3 docs/API分析/api-surface/b-review/scripts/review_b_core.py` | RESULT: **PASS**（847 行闭合、正向探针 25 PASS、负向 12 编译失败、C++14 消费方 PASS） |
| 构建 | `cmake -S . -B <tmp> -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON`；`cmake --build <tmp> -j2` | 见 §7（0 warning / 0 error） |
| 全量 ctest | `ctest -j2 -LE cxx14_timing` + `ctest -j1 -L cxx14_timing` | 见 §7，0 failed |
| 覆盖率 | `ctest -R '^coverage_gate$'` | 见 §7，17 模块 line/branch 100% |
| tools | `python3 -m pytest tools/tests -q`；覆盖率 100%；`tools_audit.py --gate` / `--profile tests --gate` | 见 §7 |
| 契约/负向/平台/层/安装 | `check_contract_refs`、`run_negative_tests`、`platform_guard`、`layer_guard`、`install_export_guard` 等 infra ctest | 见 §7 |

## 6. 升级 A 复核结论（0 行，逐族理由）

| 组 | 是否可升 A | 理由 |
|---|---|---|
| `algorithm-minmax-value` | 否 | minmax 两值返回按值 pair<T,T>，C++14 为 pair<const T&,const T&>；C++98 pair 不能持引用成员，可观察返回形态不同（契约 #84 B）。 |
| `algorithm-move-tag` | 否 | 类元素须实现 tag 移动赋值；无 tag 入口的类在 std 可用（copy-assign）而本库硬错（契约 #25/#26 B）。 |
| `algorithm-shuffle` | 否 | 引擎接口 gen(n) 非 URBG、须非 const 左值；契约 #46 B。 |
| `container-emplace` | 否 | 0~8 元定长上限（9 元硬错）与「混临时量退回 const& 档」是源码级可观察边界，不得当 A。 |
| `container-kindmix-tag` | 否 | 右值入口以 tag 载体表达（调用点须 cxx14::move），调用点形态与 std 不同。 |
| `container-tag-rvalue` | 否 | tag 载体 + 运行期 allocator 相等性分派；POCMA/is_always_equal 语义为文档化近似。 |
| `container-transparent` | 否 | 契约 #7 已把透明重载登记为 B（诊断/SFINAE 面对编译器成员模板能力敏感）；1.0.5 已补不可转换异构键证据，1.0.8 复核语义路径一致但**保持 B**，不因「有效程序等价」而把诊断面边界抹掉（不冒充 A）。 |
| `iterator-tag-carrier` | 否 | 宿主 std 容器不接受 tag 载体（互操作边界）。 |
| `memory-smartptr-forward` | 否 | make_unique 工厂语义 owner=smart_ptr 判 B（0~8 元/非 wrapper 实参 const& 转发），memory 侧继承该边界。 |
| `tuple-arity-b` | 否 | 0~8 元定长上限（9 元硬错）；tuple 类/构造/赋值/比较全部受该族边界约束。 |
| `tuple-tag-move-b` | 否 | tag<tuple> 载体、moved-from 源搬空为文档化契约；C++98 无右值引用。 |
| `tuple-cat-arity-b` | 否 | 源数 ≤2、总元数 ≤8；右值源无载体重载。 |
| `tuple-creation-arity-b` | 否 | make/tie/forward_as_tuple 0~8 元；forward_as_tuple 仅左值返回 tuple<T&>（C++14 为 tuple<T&&>）。 |
| `tuple-element-arity-b` | 否 | 变参偏特化 → 0~8 元定长；9+ 元硬错（与 tuple 族边界同源）。 |
| `tuple-get-rvalue-b` | 否 | get(tag<tuple>) 返回元素左值、get<T>(tuple&&) 不提供。 |
| `tuple-pair-rvalue-b` | 否 | pair 右值入口 tag 三段形态；make_pair 按值形参。 |
| `tuple-size-arity-b` | 否 | 变参偏特化 → 0~8 元定长；9+ 元硬错（与 tuple 族边界同源）。 |
| `tuple-swap-arity-b` | 否 | 自由 swap 变参 → 0~8 元定长。 |
| `utility-exchange-b` | 否 | exchange 转发形态 tag/rvalue 两入口；move-only 按值返回不可行（返回载体）。 |
| `utility-forward-b` | 否 | move/forward/move_if_noexcept 走 tag/rvalue 载体；无引用折叠/完美转发、无 noexcept 申报。 |
| `utility-get-tag-b` | 否 | pair 右值 get 以 tag 载体提供（契约 #19 B）。 |
| `utility-intseq-b` | 否 | 值包 → 惰性区间编码；size 读取形态不同。 |
| `utility-intseq-carrier-b` | 否 | alias template → struct 载体；越界/负长度硬错。 |

结论：847 行 **0 升级**。这是复核后的判定，不是漏判——1.0.5 已把 5 条纯抽取artifact（min/max 两值 4 + default_delete 1）升级 A；剩余边界均为 C++98 语言限制或载体/元数形态，按「不得近似冒充 A」保留 B。

## 7. 门禁实测（本机，2026-12-15）

> 机器：Linux x86_64（8 核；本任务命令串行、每条 ≤2 核）· g++ 15.2.0 · Python 3.14.4 · Ninja。

见 `logs/probe-results.log`（探针原始输出；`*.log` 按仓库 `.gitignore` 不入库，由引擎复现生成）与 `logs/review-stats.json`（统计 JSON，入库）。门禁命令与结果：

```bash
# 1) 引擎：探针 + 847 行 CSV/MD + 锚点校验
python3 docs/API分析/api-surface/b-review/scripts/review_b_core.py
# 2) 构建（Debug + INFRA + COVERAGE）
cmake -S . -B <tmp> -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON
cmake --build <tmp> -j2
# 3) ctest 全量（非时序 + 时序 + coverage_gate）
ctest --test-dir <tmp> -j2 -LE cxx14_timing
ctest --test-dir <tmp> -j1 -L cxx14_timing
ctest --test-dir <tmp> -R '^coverage_gate$'
# 4) tools / 契约 / 负向 / 平台 / 层 / 安装门禁
python3 -m pytest tools/tests -q
python3 -m pytest tools/tests -q --cov=tools --cov-branch --cov-config=tools/tests/coverage.ini --cov-fail-under=100
python3 tools/tools_audit.py --repo . --gate
python3 tools/tools_audit.py --repo . --profile tests --gate
python3 tools/check_contract_refs.py --repo .
python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2
python3 tools/platform_guard.py --repo . --gate
python3 tools/layer_guard.py --repo . --gate
python3 tools/install_export_guard.py --repo . --gate
```

### 7.1 实测结果（2026-12-15，Linux x86_64 / g++ 15.2.0 / Python 3.14.4）

| 门禁 | 实测结果 |
|---|---|
| 构建 | `cmake --build <tmp> -j2`：**0 warning / 0 error**（首轮 533 步 + 头文件修复后增量 335 步） |
| 全量 ctest | **261/261 PASS、0 FAIL**：非时序 257 项（256 PASS；`coverage_gate` 在时序用例未跑时首跑 FAIL 属既有运行口径，按要求先跑 `ctest -j1 -L cxx14_timing` 后 PASS）；时序 4/4 PASS；`coverage_gate` PASS |
| 覆盖率 | **17 个模块 line/branch 100%**：合计 **14497/14497 行、2603/2603 分支**（memory 聚合头 0 可执行行按既有例外登记） |
| tools 单测 + 覆盖率 | `pytest tools/tests`：**1309 passed**；TOTAL **7894 statements / 2938 branches = 100.00%**（Missing 0） |
| tools_audit | `--gate` 与 `--profile tests --gate` 均 **PASS**：PMD-lite 0 违规、CPD 0 重复块、例外 0 条 |
| 契约对账 | `check_contract_refs.py --repo .`：**23 项 0 FAIL**（含本任务 §10 新增/更新的 7 篇契约） |
| 负向用例 | `run_negative_tests.py --repo . --cxx g++ --jobs 2`：**282 项 PASS、0 FAIL**（本任务 12 条 B 边界负向片段在 `b-review/probes/negative/`，由引擎单独验证） |
| 平台/层/安装 | `platform_guard` 10 项 PASS；`layer_guard` PASS（158 头、违规 0、悬空 0）；`install_export_guard` 41 项 PASS（find_package 下游真编译/真运行） |
| 其它 infra ctest | `api_inventory_guard`、`contract_refs`、`test_purity_guard`、`fake_green_guard`、`layout_guard`、`test_include_guard`、`std_deps_guard`、`tools_audit_guard`、`tools_tests_audit_guard` 全部 PASS |

## 8. 未决 / 风险

- `container-transparent` 36 行：语义路径与 C++14 一致（不可转换异构键已证），但契约 #7 明确把「诊断面/SFINAE 对编译器成员模板能力的依赖」登记为 B；本任务**不擅自升 A**。若 lead 后续判定诊断面不属于边界，可一次性升级 36 行并同步契约 #7。
- tuple 元数族（75+55+27+2+2+2+1+2 行）的「9+ 元硬错」是族级边界，逐行判定仍以族为准；单独把 `tuple_size`/`tuple_element` 的偏特化行升 A 会与族边界口径冲突，故保持 B。
- 本组 1.0.8 只改 `detail/container/allocator.hpp`（+3 个同型拷贝赋值），未改公开头/公开签名；A 行与 A 复审记录零改动，回归由全量 ctest + coverage_gate 覆盖。
