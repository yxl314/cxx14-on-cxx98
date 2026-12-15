# 1.0.7 core 组 A 类复审报告（A=701：696 冻结 + 5 升级）

> 任务：task-32「1.0.7 A 复审：core 组（701 行）」· 分支 `feat/107-a-core`（基线 `main@42e4c40e`）。
> 输入：1.0.3 冻结 `classification/core.csv`（A=696）+ 1.0.5 `b-actions/core.csv` 的 upgrade-A 5 行 = **701 行**。
> 范围：algorithm / container / iterator / memory / tuple / utility / cstddef / cstdint / typeindex。
> 产物：`a-review/core.csv`（701 行逐行记录）、本文件、`probes/`（可复现探针）、`scripts/review_core.py`（生成/运行/汇总引擎）、`logs/`（`review-stats.json` 入库；`*.log` 原始日志按仓库 `.gitignore` 不入库，可复现生成）。

## 0. 结论速览

| 项 | 数值 |
|---|---:|
| 复审 A 行 | **701**（696 冻结 + 5 upgrade-A） |
| `pass`（核验一致，保留 A） | **697** |
| `fixed`（发现 bug 并修复后等价） | **4**（BUG-107-CORE-01 的 4 条 A 行） |
| `downgraded`（不能等价，降 B） | **0** |
| 独立探针 key | **538**（生成式 283 + 手写行为 255），**0 fail** |
| 有直接探针证据的 A 行 | **701/701** |
| 行为缺陷 | 1 项（已修复：`get<T>(pair)` 缺面） |
| 1.0.4/1.0.5 已实现 A 破坏 | 0 |

> 口径纪律：A = 语义等价（允许已登记的表示/拼写/载体差异）；B = 有可复现边界的近似。本次**没有**把近似当 A，也没有降级——唯一的判定修正（`get<T>(pair)` 缺面）按「先修复到等价」处理而非降 B；1 条表示差异族（container `std::swap` 的 `_Rb_tree` 配对 artifact）复核为抽取口径问题，保留 A 并在 §3 登记。

## 1. 复审方法与可执行证据

### 1.1 引擎

`scripts/review_core.py` 一条命令完成：装载 701 行 → 生成/编译/运行探针 → 逐行映射探针 key → 声明/契约/测试锚点静态核对 → 输出 `core.csv` 与 `logs/`。复现：

```bash
python3 docs/API分析/api-surface/a-review/scripts/review_core.py
# 输出：a-review/core.csv、logs/probe-results.log、logs/review-stats.json
```

探针编译口径：`g++ -std=c++98`（宏/类型/成员签名）+ `g++ -std=c++14`（与 GCC C++14 std 参考实现对拍），统一 `-pedantic-errors -Wall -Wextra -Werror -O0 -I include`。

### 1.2 探针族（`a-review/probes/`）

| 探针 | 覆盖 A 行 | 检查内容 |
|---|---:|---|
| `generated/probe_cstdint.cpp`（生成） | 85 | 57 宏在**只包含 `<cxx14/cstdint.hpp>`** 时可用 + MIN/MAX/常量宏值正确；28 类型与宿主 `<stdint.h>` typedef 同型 |
| `generated/probe_cstddef.cpp`（生成） | 6 | `size_t/ptrdiff_t` 与宿主同型、`NULL/offsetof` 可用、`max_align_t` 对齐 >= long double/指针/浮点 |
| `generated/probe_sig_*.cpp`（生成） | 193 | pointer-to-member 显式类型：逐行核验成员函数的返回类型/参数类型/const 限定（C++98；`noexcept/throw()` 表示差异按分类登记） |
| `probe_algorithm.cpp` | 116 | 74 个算法族同输入分别调 `cxx14::` 与 `std::`，比较返回位置/结果序列/布尔/返回引用身份/不变量（partition/nth_element 按标准允许的排列不确定口径比较） |
| `probe_iterator.cpp` | 72 | `iterator_traits`/9 类适配器五件套与 std 对照（类别按类别序）、begin/end/rbegin/.../valarray 互操作、reverse/move_iterator 差、流迭代器读写与 `failed()` |
| `probe_memory.cpp` | 100 | allocator/allocator_traits/pointer_traits 类型表与 std 对照、allocate/deallocate/construct/destroy/max_size/select 运行时、uninitialized_* 效果、align 成功/失败、pointer_safety 枚举与钩子、using 转发**同一实体**（函数地址相等）、`get_allocator`/`default_delete` |
| `probe_tuple_utility.cpp` | 49 | pair 构造/赋值/swap/比较/get<T>/get<I>、tuple_size/tuple_element（pair/array/tuple/cv）、tuple get、piecewise_construct_t、addressof |
| `probe_typeindex.cpp` | 9 | type_index name/hash_code/六比较与 std 一致、`hash<type_index>` 跟随 hash_code、严格弱序 |
| `probe_container.cpp` | 264 | uses_allocator 偏特化、allocator-extended 构造 19 行运行时（带 id 计数分配器验证分配器确实传入）、构造表示差异、input-iterator 约束族合法调用、双形态 insert/erase/resize、tag 载体构造/赋值、array tuple 接口、hash<vector<bool>>、swap(priority_queue)、模板默认参数 |
| `probe_container_diff.cpp` | 264 | 确定性随机操作序列（120~200 步）对 vector/deque/list/map/set/multimap/multiset/unordered_*/queue/stack/priority_queue 与 std 逐操作对拍 |

### 1.3 静态核对（每行均执行）

1. **ref_source/tgt_source 锚点**存在且行号在文件内（缺失/越界即 FAIL）；
2. **target 声明**（CSV `target_declaration` 归一化后）在 `include/**` 中逐字存在（96.7% 逐字命中，其余为换行/宏展开差异按名称+首段回退）；
3. **契约行**：按 qualname 匹配 `docs/test-contract/*.md` §1 的行号与 A/B/C/D（get/swap/operator 族按引用声明形态与容器族消歧）；13 处初判冲突经消歧后 0 冲突；
4. **测试锚点**：契约行的 `// CONTRACT: <stem>:<row>` 标记（`check_contract_refs.py` 同口径）→ 记录真实 TEST 路径。

> 分层证据：193 行仅表示差异（参数名/noexcept/载体）由「成员签名探针 + 声明核对 + 契约行 + 测试锚点」闭环；508 行另有与 std 的运行时对拍。

## 2. Bug 清单

### BUG-107-CORE-01（fixed）`get<T>(pair&)` / `get<T>(const pair&)` 按类型取元素缺面

- **分类行**：`classification/core.csv` 1598/1599/1600（reference_only A）与 1610（signature_mismatch A；1.0.3 抽取把它错配到 `get<Int>` 行）。1.0.3 分类理由为「实体已由 target 等价提供（抽取口径）」，但 target `utility.hpp` 只提供 `get<Int>(pair&/const pair&)`，C++14 [pair.astuple]/4-7 的按类型形态 **实际不存在**。
- **可复现证据（修前）**：`-std=c++14 -I include` 编译 `cxx14::get<int>(cxx14::pair<int,long>)` → `error: no matching function for call to 'get<int>(cxx14::pair<int, long int>&)'`；同一程序 `std::get<int>(std::pair<int,long>)` 通过。探针 `probe_tuple_utility.cpp` 的 `utility:get:pair_by_type` 修前 FAIL。
- **修复**：`include/cxx14/utility/utility.hpp` 补 4 个重载（C++14 签名；C++98 无 alias/rvalue，返回类型用 `detail::__pair_lref/__pair_param` 折叠引用元素，因此 `pair<T&,U>` 的 `get<T&>` 仍返回 `T&`）：
  - `get<T>(pair<T,U>&)` / `get<T>(const pair<T,U>&)`（first）
  - `get<T>(pair<U,T>&)` / `get<T>(const pair<U,T>&)`（second）
  - `T` 在 pair 中出现两次 → 两形态都匹配 → 与 std 同为二义（编译期错误）。
- **测试**：`tests/unit/utility/get_test.cpp:TEST(UtilityGet, ByTypePairForms)`（引用身份/const/顺序无关/引用元素写穿）；负向 `tests/negative/utility/get_type_ambiguous_pair.cpp`（NEG-EXPECT `ambiguous`，g++ 15.2 实测命中）。
- **契约**：`docs/test-contract/utility.md` 追加 #41（A，含 C++98 载体边界与二义约束），§0 计数/负向清单同步（A 18→19、负向 11→12）。
- **修后**：探针 PASS；`get<T>(pair&)` 在 `-std=c++98` 与 `-std=c++14` 均可用；`check_contract_refs.py --module utility` PASS。

### 复核为零缺陷的模块（说明覆盖，而非"没查"）

- **algorithm（116）**：74 族全部与 std 对拍（含空区间/重复值/谓词/比较器/堆/排列/集合运算/二分/`partition` 无序性口径），未发现语义偏差。
- **cstdint（85）/cstddef（6）**：宏/类型来源为宿主 C 库转发（B13 设计），逐项与宿主同型/同值；`WINT_MIN/MAX` 在只含公开头时可用。
- **container（264）**：19 条 allocator-extended 构造用 id 计数分配器实测「传入分配器确实用于容器」；264 行中 158 行 noexcept 表示差异用显式成员签名 + 契约/测试锚点闭环，其余构造/重载/tag 载体/适配器行为与 std 对拍 + 随机操作序列对拍，未发现语义缺陷。
- **iterator（72）/memory（100）/tuple（28）/utility（21）/typeindex（9）**：见 §1.2 探针对拍，除 BUG-107-CORE-01 外未发现偏差。

## 3. 已知表示差异 / 边界（保留 A 的依据，非 bug）

| # | 行/族 | 差异 | 处置 |
|---|---|---|---|
| R1 | container-representation `std::swap`（signature_mismatch A） | 1.0.3 diff 把 reference 的 `std::swap(_Rb_tree&,_Rb_tree&)`（libstdc++ 内部类型）与 target 的 `swap(priority_queue&,priority_queue&)` 配对；属公开面抽取配对 artifact，公开容器 swap 由成员/ADL 形态提供 | 保留 A；`core.csv` 该行 evidence 记 `contract=none`（契约族为各容器 swap A 行） |
| R2 | memory `pointer_traits::rebind` 2 行 | C++98 载体为 `rebind<U>::other`，std C++14 为 alias `rebind<U>=U*`；结果类型一致 | 保留 A；契约 memory #26/#27 已登记载体差异；探针按 `::other` 核验并记录 std alias 对照 |
| R3 | memory `allocator::construct` 1 行 | C++14 变参 construct，C++98 成员为单参；多参由 `allocator_traits::construct` 0~8 元承载 | 保留 A；契约 memory #6 边界已登记；探针验证 traits 多参路径与 std 等价 |
| R4 | memory `allocator::max_size`/`allocator_traits::max_size` | 参考为 GCC 6.4 口径 `SIZE_MAX/sizeof(T)`；宿主 GCC15 std 已按 LWG3190 改 `PTRDIFF_MAX/sizeof`（契约 K1 登记） | 保留 A；探针按 GCC 6.4 公式 + 成员透传核验，不与 GCC15 std 数值直接比较 |
| R5 | container `std::swap`/`tuple` piecewise 等 13 处契约初判冲突 | 均为 qualname→契约行匹配的粒度问题（如 `get`/`swap`/`operator=` 族多行同名），已按引用声明形态/容器族消歧 | 消歧后 0 冲突；见 `logs/probe-results.log` 与 `scripts/review_core.py` 匹配规则 |
| R6 | **观察（非语义）**：C++14 消费方严格档编译容器 tag 赋值路径 | `include/cxx14/detail/container/allocator.hpp` 用户声明拷贝构造但未声明拷贝赋值 → `-Werror=deprecated-copy`；库自身 C++98 测试档不触发 | 本次探针以 `-Wno-deprecated-copy` 关闭该诊断以聚焦语义；登记为 1.0.8 消费方告警面候选（未改源码） |

## 4. 测试与门禁

### 4.1 新增/修改测试

- 新增 `tests/unit/utility/get_test.cpp:TEST(UtilityGet, ByTypePairForms)`（GLOB 自动注册，C++98、只用公开头）。
- 新增 `tests/negative/utility/get_type_ambiguous_pair.cpp`（run_negative_tests 驱动，NEG-EXPECT 命中）。
- 契约 `docs/test-contract/utility.md`：#41 新行 + 负向 #12 + §0 计数同步；`check_contract_refs.py --repo . --module utility` PASS。

### 4.2 门禁结果（本机：Linux x86_64 / g++ 15.2.0 / Python 3.14.4；构建目录 `build-ci`）

- 构建：`cmake -S . -B build-ci -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON`；`cmake --build build-ci -j2`（523/523 步，0 warning/0 error）。
- **ctest：251/251 PASS**（含 INFRA 门禁与 coverage_gate；`-LE cxx14_timing` 并行套件 251 项）+ 时序标签 `cxx14_timing` 4/4 PASS（`-j1`），合计 255 项 0 FAIL（本机 g++ 15.2.0，日志 `logs/` 外 `/tmp` 临时链，关键行见 §4.3）。
- **覆盖率门禁 PASS**：17 个模块 line/branch 全 100%，合计 **14497/14497 行、2603/2603 分支**；utility 100%（30/30 行，新增 `get<T>(pair)` 重载被 `UtilityGet.ByTypePairForms` 覆盖）；memory 聚合头 0 可执行行按例外登记。
- **tools 单测**：`python3 -m pytest tools/tests -q` → **1309 passed**。
- **tools_audit**：`--gate` PASS（PMD-lite 0 违规、CPD 0 重复块、例外 0 条）。
- **契约对账**：`check_contract_refs.py --repo .` → 23 项 0 FAIL（utility 新行 #41 有真实 TEST 标记）。
- **平台/层/测试纪律**：`platform_guard` PASS（10 项 0 FAIL）、`layer_guard` PASS（158 头 0 违规）、`test_purity` PASS（8 项 0 FAIL）、`check_layout` PASS、`check_test_includes` PASS（831 条 include 0 违规）、`probe_std_deps` PASS（16 项 0 FAIL，B 类 4 项按 owner 收口）。
- **API 清单门禁**：`api_inventory_guard` PASS（api_inventory/api_diff 重新生成 `docs/API分析/api-inventory-report.md` 后一致；新增的 4 个 `get<T>(pair)` 模板进入 utility target 清单）。
- **负向用例**：`negative_tests` PASS（全量 `tests/negative/**`；新增 `get_type_ambiguous_pair.cpp` 命中 NEG-EXPECT `ambiguous`；utility 子集 12/12 PASS）。
- **1.0.4/1.0.5 已实现 A 回归**：全量 ctest 0 FAIL；utility 修改为**只新增重载**（未改既有 `get<I>`/tag get/`pair` 语义），container/memory/tuple 等既有 A 测试全绿。

> 说明：coverage_gate 的首次 ctest 失败是**运行口径**问题（`-LE cxx14_timing` 排除了 4 个时序用例，导致 concurrency/thread.hpp 1 行 1 分支未覆盖），按仓库规定补跑 `ctest -L cxx14_timing -j1` 后 coverage_gate PASS；与本轮代码改动无关（utility 首次即 100%）。

## 5. 复现

```bash
cd <repo>
python3 docs/API分析/api-surface/a-review/scripts/review_core.py    # 探针 + core.csv + logs
python3 tools/check_contract_refs.py --repo .                        # 契约对账
python3 tools/tools_audit.py --repo . --gate                          # tools 审计
python3 -m pytest tools/tests -q                                      # tools 单测
cmake -S . -B build-ci -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON
cmake --build build-ci -j2 && ctest --test-dir build-ci -j2 -LE cxx14_timing
python3 tools/coverage_report.py --repo . --build-dir build-ci --gate
```
