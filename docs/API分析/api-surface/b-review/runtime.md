# 1.0.8 B 类收口 · runtime 组（atomic / chrono / concurrency / error / smart_ptr）

> 任务：task-36「1.0.8 B 收口：runtime 组（含 1.0.7 降级 14）」；分支 `feat/108-b-runtime`（基线 `main@1f5a4adb`，1.0.7 完成态）。
> 输入：1.0.5 B 处置 `docs/API分析/api-surface/b-actions/runtime.csv`（503 行，其中 row 1126 已升级 A）、1.0.7 降 B 登记 `classification-1.0.7.md` §3 / `a-review/runtime.csv`（14 行），以及契约、`include/`、`tests/`。
> 产物：本文件 + 逐行处置 [`runtime.csv`](runtime.csv)（**516 行**，一行一条 B：`row_id,…,disposition,final_class,…,evidence,change_ref`）+ `scripts/gen_runtime_review.py`（生成/闭合校验）+ `scripts/remap_coverage_anchors.py`（覆盖率例外锚点重映射）+ `probes/`（双编译对拍与 std 负向编译证据）+ `logs/closure-108-runtime.json`。
> 口径（不变）：A = 语义等价（含表示差异）；B = 有可复现边界的近似（C++98 语言/载体/宿主平台限制）；C = C++98 不可诚实模拟且不提供；D = 废弃/政策不提供。**不得把近似写成 A**。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| runtime B 全集（1.0.7 口径） | **516 = 1.0.5 keep-B 502（503 − 已升级 row 1126）+ 1.0.7 降 B 14** |
| disposition | **keep-b 510 / fix-b 3 / upgrade-a 3** |
| 处置后类 | **B 513 / A 3**（3 行 `future` 拷贝赋值升级 A：row 311/312/1103） |
| 14 行 1.0.7 降 B 处置 | **upgrade-a 3**（future 拷贝赋值）· **keep-b 11**（future 拷贝构造 3、tag 分配器移动 4、扩展 swap 2、packaged_task arity 1、duration 默认构造 1） |
| B 类 bug 修复 | **2 类实现/边界 bug**：① future 拷贝赋值未封印（开放转移赋值，与 std deleted 不符）→ 封印并升级 A；② `promise` 三形态纯 tag 移动构造缺 `throw()`（std 为 noexcept）→ 补齐（边界收窄，保留 B）。另：契约/分类文档 2 处更正 + 覆盖率例外去重/锚点重映射（见 §4.3） |
| 代码改动 | `include/cxx14/concurrency/future.hpp`（+3 行净：copy 赋值封印 + 3 处 `throw()`）；**chrono/atomic/error/smart_ptr 无代码改动** |
| 测试 | 新增负向 1 条（`neg_future_copy_assign.cpp`）；`future_test/promise_test/packaged_task_test/shared_future_test` 适配封印与契约标记；C++98 全量 ctest 全绿 |
| 门禁 | tools pytest + 覆盖率 100% + tools_audit ×2 + 契约/平台/层/布局/纯度/标准依赖/安装导出/api 清单 + 全量 ctest（含 infra）全部 PASS（§6） |
| commit | `feat(api): 1.0.8 B 收口 runtime`（不 push、不 tag；三机验证与 push/tag 由 lead 在 task-14 统一执行） |

## 1. 方法与闭合

1. **B 全集唯一来源**：`classification/runtime.csv` 的 `class=B` 行（503）+ 1.0.5 `b-actions` 的 upgrade 行扣除（1）→ 502；再并入 1.0.7 `a-review/runtime.csv` 的 `class=B` 14 行 → **516**。`row_id` 统一为 `classification/runtime.csv` 1-based 数据行号（与 1.0.5/1.0.7 约定一致）。
2. **逐行处置**：每行给出 `family`（边界族）、`disposition`、`final_class`、可复现边界（`boundary/cxx98_limit/platform_limit`）、契约/测试锚点、`evidence`、`change_ref`（仅 fix/upgrade 非“无”）。
3. **升级/修复判定**：只对能在 C++98 范围内**消除可观察差异**且不改变 1.0.4/1.0.5/1.0.7 已实现 A 语义的行升级；任何残留 C++98/平台边界 → 保留 B。发现真实实现缺陷但仍有不可消除边界 → `fix-b`（边界收窄、不得冒充 A）。
4. **闭合校验**（可复现，见 §8）：`scripts/gen_runtime_review.py --check` 断言 502/14/516 行数、row_id 唯一、14 行冻结类为 A、升级/修复行互斥、每行字段非空、upgrade-a 必须有 change/test 证据。结果：**RESULT: PASS**（`logs/closure-108-runtime.json`）。

| 来源 | 行数 | 说明 |
|---|---:|---|
| 1.0.5 `b-actions/runtime.csv` disposition=保留 B | 502 | 1.0.3 B 503 − 1.0.5 升级 A（row 1126 `is_error_condition_enum`） |
| 1.0.7 `a-review/runtime.csv` class=B（降 B） | 14 | concurrency 13 + chrono 1，`classification-1.0.7.md` §3 |
| **合计** | **516** | keep-b 510 / fix-b 3 / upgrade-a 3 |

## 2. 分布（module × disposition）

| 模块 | B 行 | keep-b | fix-b | upgrade-a | 处置后 A 新增 |
|---|---:|---:|---:|---:|---:|
| atomic | 98 | 98 | 0 | 0 | 0 |
| chrono | 15 | 15 | 0 | 0 | 0 |
| concurrency | 246 | 240 | 3 | 3 | 3 |
| error | 86 | 86 | 0 | 0 | 0 |
| smart_ptr | 71 | 71 | 0 | 0 | 0 |
| **合计** | **516** | **510** | **3** | **3** | **3** |

> error 86 = 1.0.3 B 87 − 1.0.5 已升级 A 的 row 1126。chrono 15 = 1.0.5 keep-B 14 + 1.0.7 降 B 1。concurrency 246 = 233 + 13。

边界族（逐行在 `runtime.csv.family`）：1.0.5 既有 19 族（concurrency-arity 131、error-errc-枚举值 78、concurrency-tag移动 71、atomic-公开基类 43、atomic-宏白名单 37、smart_ptr-工厂arity 36、smart_ptr-tag移动 31、concurrency-enum模拟 23、atomic-兼容设施 18、chrono-能力宏 8、concurrency-安全bool 7、error-安全bool 4、smart_ptr-安全bool 4、chrono-ratio-alias 4、error-exception_ptr-ABI 2、chrono-mod-assign 2、concurrency-线程退出钩子 1、error-throw_with_nested 1、error-errc-类型 1；另 error-trait 1 行已升级 A 不在集合）＋ 1.0.7 降 B 新增 4 族（concurrency-future-copy-ctor 3、concurrency-future-copy-assign 3、concurrency-ext-swap 2、chrono-duration-default-ctor 1）。

## 3. 重点复核（task 指定的 5 个高风险面）

> 复核方式：以 C++14 标准 + GCC 6.4 参考头（`third_party/gcc-6.4`）为口径，用「C++98/C++14 双编译探针 + std 负向编译对拍 + 全量 CTest」三层证据。探针见 `probes/`，双编译命令见 §8。

### 3.1 future 拷贝/赋值（6 行 1.0.7 降 B + 3 行 1.0.5 keep-B 移动赋值）

| 行 | 对象 | 处置 | 结论与证据 |
|---:|---|---|---|
| 249 / 252 / 1065 | `future(const future&) = delete`（reference） | **keep-b** | C++98 return-by-value（`future<int> f = p.get_future()`、`async` 返回）要求拷贝构造可访问；编译器实测：`struct X { private: X(const X&); X(int); }; X f(){ return X(1); }` 在 `g++ -std=c++98 -pedantic-errors` **硬错**“X::X(const X&) is private” → 只能保留公开 auto_ptr 风格转移构造（源变 invalid）。探针 `future.copy-ctor.transfers/value` PASS；std 侧对应 `future<int> b(a); a=b;` 编译失败（`probes/probe_std_negative.sh`）。契约 #15 B。 |
| 311 / 312 / 1103 | `future& operator=(const future&) = delete`（reference） | **upgrade-a** | **修复 BUG-108-RUNTIME-01**：原公开“转移赋值”使 `a = b` 可编译并转移共享状态（与 std deleted 不符）→ 改 private 未定义声明封印，编译期拒绝与 std `= delete` 等价（同 promise/packaged_task/unique_lock 的 A 处置先例）。转移改写 tag 赋值 `f = cxx14::move(g)`；`cxx14::swap`（tag 移动泛型）与成员 `swap` 扩展不受影响。证据：`tests/negative/concurrency/neg_future_copy_assign.cpp`（编译拒绝）+ `unit/concurrency/future_test.cpp:TEST(Future, CopyTransfersStateForCxx98Return)`（tag 转移）。 |
| 313 / 314 / 1104 | `future& operator=(future&&) noexcept`（reference） | **keep-b** | tag 移动赋值 `operator=(const tag<future>&) throw()` 承载：语义=状态转移、源 invalid、`throw()` 对齐 noexcept；形参类型/源级拼写（`cxx14::move`）差异保留 B。 |

### 3.2 promise / packaged_task tag 移动（4 行 1.0.7 降 B + tag 族 71 行）

| 行 | 对象 | 处置 | 结论与证据 |
|---:|---|---|---|
| 294 / 298 / 300 / 302 | allocator-extended 移动构造（reference 形参 `&&`） | **keep-b** | C++98 无右值引用 → `const tag<T>&` 载体承载；源级需 `cxx14::move`、allocator 不参与（LWG 2095 “a is not used”，GCC 同形）；promise `<T&>`/`<void>` 三形态同形。测试 `unit/concurrency/allocator_aware_test.cpp:TEST(PromiseAllocator/PackagedTaskAllocator, MoveConstructorTransfersStateAndIgnoresAllocator)`。 |
| 260 / 261 / 262 | `promise(promise&&) noexcept`（reference） | **fix-b** | **修复 BUG-108-RUNTIME-02**：三形态纯 tag 移动构造缺异常规范 → 补 `throw()`，与 std `noexcept` 对齐（边界收窄，tag 形参/拼写差异仍在 → 保留 B）。 |
| 259 / 297 等 | `packaged_task(packaged_task&&) noexcept` / 构造约束 | **keep-b** | tag ctor 已 `throw()`；`__constrain_pkgdtask` 约束在 C++98 用显式 `_Fn` 重载近似（arity 族 B）。 |
| 移动后状态机 | — | 对拍一致 | 探针双编译：`promise.move.transfers-state` PASS；moved-from `promise::set_value` 抛 `future_error` 且 `future_errc` 值 **3（no_state）**—cxx14 与 std 一致；`packaged_task` 移动后 `operator()` 经新状态正常执行、future 取值一致。 |

### 3.3 future / shared_future swap（2 行 1.0.7 降 B）

| 行 | 处置 | 结论与证据 |
|---:|---|---|
| 888 | **keep-b** | `future::swap` 是**非标准扩展**：C++14 `[futures.unique_future]` 无成员 swap（GCC 6.4 `future` 类无公开 swap，仅私有 `_M_swap`）；本机 `g++ -std=c++14` 编译 `std::future<int> a,b; a.swap(b);` → **error: no member named 'swap'**。本库语义=共享状态交换、自交换无操作；探针 `future.swap-extension` PASS；`cxx14::swap` 泛型（tag 移动）亦可交换。契约新增 #30（B）。 |
| 897 | **keep-b** | `shared_future::swap` 同为非标准扩展：GCC 6.4/本机 libstdc++ 15 均无成员 swap（`shared_future` 可拷贝，标准未提供成员 swap）；std 侧编译失败证据同上。探针 `shared_future.swap-extension` PASS。 |

> **文档更正（extra-audit）**：`extra-audit.md` 原表把 `future::swap`/`shared_future::swap` 判为“标准成员（libc++ 明确声明 ...）”，经 1.0.7 与 1.0.8 双重实测为**有误**（libc++ 同位置为私有 `_M_swap`/`promise::swap`）→ 按非标准扩展保留 B；`extra-audit.md` 不在本任务写作用域，交 lead 决定是否同步更正。

### 3.4 duration 默认构造（1 行 1.0.7 降 B）

- 行 **1025**（`constexpr duration() = default`）：**keep-b（复核不升级）**。1.0.7 建议“删除零初始化升 A”，1.0.8 复核发现该修复会引入反向不等价：`= default` 使 `duration<int>` **平凡默认构造** → `duration<int> d;` 默认初始化**不写值**（不确定），而 `duration<int> d{};`/`duration<int>()` 值初始化**先零初始化**（`count()==0`）。
- 探针双编译实测：`duration.int.default-init.writes` → **cxx14=1 / std=0**（本库零初始化 = 已登记 B 边界）；`duration.int.value-init.zero` → **两侧均 PASS**（本库零初始化与 std 值初始化一致）。
- C++98 无法写 `= default`，且 converting 构造模板会抑制隐式默认构造（实测 `struct D { template<class T> explicit D(const T&, int* = 0); int r; }; D d;` → `no matching function for call to D::D()`）→ 任何用户构造只能二选一：**保留零初始化**（value-init 等价、default-init 差异登记 B）是诚实选择；删除零初始化或 `= default` 均不可行。→ 行 1025 保留 B（原拟 upgrade-a 撤回）。
- 契约 chrono.md #11 保持 B，并补充 value-init/default-init 双侧语义。

### 3.5 ratio / chrono 边界（8 + 4 + 2 = 14 行，另 duration 1 行见 §3.4）

| 族 | 行 | 处置 | 结论与证据 |
|---|---:|---|---|
| `chrono-ratio-alias`（`ratio_add/subtract/multiply/divide`） | 4 | **keep-b** | C++14 为 alias template（类型身份=归一化 `ratio`）；C++98 只有类模板 → `::type/num/den` 用法等价但 `is_same<ratio_add<A,B>, ratio<...>>` 不可复现。探针 `ratio.add.type-usable` PASS（`ratio_add<1/3,1/6>::type` = 1/2）。测试 `unit/chrono/ratio_test.cpp:TEST(ChronoRatio, AliasTemplateIdentityBoundary)`。 |
| `chrono-mod-assign`（`duration::operator%=`） | 2 | **keep-b** | GCC 6.4 成员模板 `template<typename _Rep2 = rep> enable_if<!treat_as_floating_point<_Rep2>::value>` 的作用是**类级 SFINAE**（浮点 rep 时该成员整体不存在）；C++98 禁止函数模板默认实参。本库普通成员在**内建侧接受集合/语义与 std 一致**（探针 `duration.mod-assign.int-rep-float-rhs`：`duration<int> d; d %= 3.7` 两侧均编译且得 1 = 隐式转 int），唯一差异是浮点 rep 调用的**拒绝形态**（std=无匹配软失败 / 本库=函数体硬错误，均编译失败）。负向 `neg_duration_mod_float_rep.cpp`、正向 `unit/chrono/duration_test.cpp:TEST(ChronoDuration, ModAssignRepBoundary)`。 |
| `chrono-能力宏`（`CXX14_CHRONO_HAS_*`/`CXX14_CLOCK_SOURCE_*`） | 8 | **keep-b** | 非标准公开名；C++98 无平台能力探测设施，宏是条件编译唯一通道；值随 OS 后端变化（契约 #52/#56）。 |

## 4. 修复/升级清单

### 4.1 升级 A（3 行，均为 future 拷贝赋值）

- **BUG-108-RUNTIME-01**：`future` 只把“auto_ptr 风格转移”做成公开拷贝构造+拷贝赋值；std 中拷贝赋值 `= delete`，故 1.0.7 将 row 311/312/1103 降 B。1.0.8 修法：拷贝构造保留公开转移（C++98 return-by-value 不可消除，见 §3.1），**拷贝赋值改 private 未定义声明封印** → `a = b` 编译期拒绝，与 `= delete` 等价；类型内转移改用 tag 赋值。
- 代码：`include/cxx14/concurrency/future.hpp`（+3 行净）；
- 测试：`tests/negative/concurrency/neg_future_copy_assign.cpp`（新增，NEG-EXPECT `private|cannot be copied|deleted`）+ 4 个既有 TU 的转移写法适配（future/promise/packaged_task）；
- 契约：concurrency.md #15 边界收窄（拷贝构造 B / 拷贝赋值 A）、§3 负向清单 25→26 条、新增 §11。

### 4.2 修复保留 B（3 行）

- **BUG-108-RUNTIME-02**：`promise<T>/<T&>/<void>` 纯 tag 移动构造缺 `throw()`（std 为 `noexcept`）→ 三处补 `throw()`（allocator-extended tag 移动构造在 std 中本就无 noexcept，保持无规格）。边界收窄但 tag 载体/拼写差异仍在 → row 260/261/262 `fix-b`。

### 4.3 文档/门禁卫生（无分类行变化）

- 契约 concurrency.md #26 拆清：标准自由 `swap`（thread/promise/packaged_task/unique_lock/shared_lock）为 A，`future`/`shared_future` 成员 swap 为非标准扩展 B（新增 #30）；`cxx14::swap` 泛型说明。
- 契约 concurrency.md/chrono.md/atomic.md/error.md/smart_ptr.md 追加 1.0.8 B 收口节（逐族结论/边界/证据）。
- `docs/test-contract/concurrency.coverage-exceptions`：future.hpp 行插入导致 116 条锚点漂移 → `remap_coverage_anchors.py` 以 difflib equal 块重映射并逐条复核 sha 不变；删除被删函数（旧 future 拷贝赋值签名行）的 1 条失效锚点；清理 1 条历史重复登记（旧 4501 → 4537 两次）；文件头条数 188 → **200**（1.0.7 报告遗留项）。
- `docs/API分析/api-inventory-report.md`：`future::operator=` 公开面收缩（拷贝赋值转 private）导致清单签名偏差列表变化 → 以 `tools/api_inventory.py + api_diff.py --report` 刷新（**diff 仅 1 行**：target 列表去掉 `future<_Res> &(const future<_Res> &)`），api_inventory_guard `--check-report` 恢复 PASS。该文件为生成产物，core/meta 并行组如有同类公开面变化由 lead 在 task-14 整合后统一重生成。
- `extra-audit.md` 的 `future::swap/shared_future::swap` “标准成员”误判以本文件 §3.3 记录更正（该文件不在写作用域，交 lead 同步）。

## 5. 测试与契约

| 项 | 变化 |
|---|---|
| 新增负向 | `tests/negative/concurrency/neg_future_copy_assign.cpp`（future 拷贝赋值必须编译期拒绝） |
| 适配（封印/契约标记） | `unit/concurrency/future_test.cpp`（CopyTransfersStateForCxx98Return 改 tag 转移；TagMoveSwapForms + CONTRACT:30）、`promise_test.cpp`（5 处 `f = p.get_future()` → 命名临时 + tag 赋值）、`packaged_task_test.cpp`（1 处）、`shared_future_test.cpp`（TagMoveAndSwapForms + CONTRACT:30） |
| 未改 | `tests/unit/chrono/`（duration 测试保持零初始化语义=已登记 B 边界）、atomic/error/smart_ptr 全部测试 |
| 契约 | `concurrency.md`（#15/#17/#26/#30、§3、§11）、`chrono.md`（#11 边界复核、§1.0.8）、`atomic.md`/`error.md`/`smart_ptr.md`（§1.0.8/§10/§13 收口节） |

## 6. 门禁（本轮实测）

> 机器：Linux x86_64（8 核，按纪律每条命令 ≤2 核、严格串行）· g++ 15.2.0 · clang++ 22.1 · Python 3.14.4。
> 构建：`cmake -S . -B <tmp>/108b-build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON`。

| 门禁 | 命令 | 结果 |
|---|---|---|
| 编译 | `cmake --build /home/wpx/桌面/tmp/108b-build -j2` | **全量构建 533/533 步 + 改头后受影响目标 200/200 重建，0 warning / 0 error** |
| 全量 ctest（非时序） | `ctest -j2 -LE cxx14_timing -E '^coverage_gate$'` | **255/255 PASS，0 failed**（53.7s；含 negative_tests/contract_refs/platform/layer/layout/purity/std_deps/install_export/api_inventory/fake_green 等 infra） |
| 时序用例（单线程） | `ctest -j1 -L cxx14_timing` | **4/4 PASS**（4.5s，`cxx14_timing`） |
| coverage_gate | `ctest -j2 -R '^coverage_gate$'` | **PASS**：17 模块 line/branch 100%（**14490/14490 行、2603/2603 分支**），例外登记 **366 条**（concurrency 203 / chrono 3 / 其余 160）；耗时 88.4s |
| tools pytest | `python3 -m pytest tools/tests -q` | **1309 passed** |
| tools 覆盖率 100% | `pytest --cov=tools --cov-branch --cov-config=tools/tests/coverage.ini --cov-fail-under=100` | **TOTAL 7894/7894 语句、2938/2938 分支 = 100.00%**，Missing 0 |
| tools_audit | `python3 tools/tools_audit.py --repo . --gate`；`--profile tests --gate` | **PASS ×2**（PMD-lite 0 违规、CPD 0 重复块、例外 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo .` | **PASS**（23 项，FAIL 0；新增 #30 标记已落 `future_test`/`shared_future_test`） |
| 负向用例 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --gate` | **283 项 PASS，FAIL 0**（含新增 `neg_future_copy_assign.cpp`） |
| 平台/层/布局/包含/纯度 | `platform_guard --gate`、`layer_guard --gate`、`check_layout`、`check_test_includes`、`test_purity --gate` | **全部 PASS**（平台 10 项 FAIL 0；头文件 158 违规 0/悬空 0；848 条 include 0 细粒度；纯度 8 项 FAIL 0） |
| 安装导出 | `python3 tools/install_export_guard.py --repo . --gate` | **PASS**（41 项，violations=0；install 树 + find_package 下游真编译/真运行） |
| API 清单 | `python3 tools/api_inventory_gate.py --repo . --out-dir <tmp>` | **GATE PASS**（报告已随 `future::operator=` 公开面变化刷新，diff 仅 1 行，见 §4.3） |

> 说明：本轮 `ctest` 使用 1.0.7 同口径的 `Debug + CXX14_ENABLE_INFRA_TESTS=ON + CXX14_ENABLE_COVERAGE=ON` 构建；`SKIP` 不计 PASS（api inventory 在本机有 clang/libclang，真实运行非 SKIP）。

## 7. 与 1.0.7 / 1.0.4 A 的关系

- 未改 atomic/chrono/error/smart_ptr 已实现 A 语义；concurrency 只做「拷贝赋值封印 + tag ctor 异常规范」，1.0.4 A-3 allocator-aware 构造/uses_allocator、1.0.5 升级 A 的 error trait、1.0.7 修复的 copy 封印与 `hash`/`logical_*`/`get<T>` 全部未动（见 §6 全量 ctest）。
- 1.0.3 冻结 classification CSV、1.0.5 b-actions、1.0.7 a-review 均未改动；1.0.8 runtime 结论以本目录为准（分类表/b-actions 同步建议交 lead 在 task-14 整合时执行）。
- 1.0.7 遗留项「coverage-exceptions 重复登记 + 头计数」已在 §4.3 清理。

## 8. 复现

```bash
# 0) 构建（覆盖率+infra）
cmake -S . -B /home/wpx/桌面/tmp/108b-build -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON
cmake --build /home/wpx/桌面/tmp/108b-build -j2

# 1) B 行处置生成 + 闭合校验
python3 docs/API分析/api-surface/b-review/scripts/gen_runtime_review.py --repo .
python3 docs/API分析/api-surface/b-review/scripts/gen_runtime_review.py --repo . --check

# 2) 双编译对拍探针（B 边界证据）
g++ -std=c++98 -pedantic-errors -I include -DPROBE_CXX14 \
    docs/API分析/api-surface/b-review/probes/probe_runtime_boundary.cpp \
    -o /home/wpx/桌面/tmp/probe_cxx14 -lpthread && /home/wpx/桌面/tmp/probe_cxx14
g++ -std=c++14 -DPROBE_STD \
    docs/API分析/api-surface/b-review/probes/probe_runtime_boundary.cpp \
    -o /home/wpx/桌面/tmp/probe_std -lpthread && /home/wpx/桌面/tmp/probe_std
bash docs/API分析/api-surface/b-review/probes/probe_std_negative.sh .

# 3) 测试/门禁
ctest --test-dir /home/wpx/桌面/tmp/108b-build -j2 -LE cxx14_timing   # 非时序
ctest --test-dir /home/wpx/桌面/tmp/108b-build -j1 -L cxx14_timing   # 时序（单线程）
ctest --test-dir /home/wpx/桌面/tmp/108b-build -j2 -L cxx14_infra    # infra 门禁
ctest --test-dir /home/wpx/桌面/tmp/108b-build -j2 -R '^coverage_gate$'
python3 -m pytest tools/tests -q
python3 -m pytest tools/tests --cov=tools --cov-branch \
        --cov-config=tools/tests/coverage.ini --cov-fail-under=100
python3 tools/tools_audit.py --repo . --gate
python3 tools/tools_audit.py --repo . --profile tests --gate
python3 tools/check_contract_refs.py --repo .
python3 tools/platform_guard.py --repo . --gate
python3 tools/layer_guard.py --repo . --gate
python3 tools/install_export_guard.py --repo . --gate
python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --gate

# 4) 覆盖率例外锚点重映射（仅在头文件行变化后）
python3 docs/API分析/api-surface/b-review/scripts/remap_coverage_anchors.py --repo . \
    --exceptions docs/test-contract/concurrency.coverage-exceptions \
    --exceptions docs/test-contract/chrono.coverage-exceptions \
    --drop 'cxx14/concurrency/future.hpp:2428' --dedup
```

## 9. 结论

- runtime 组 516 条 B 行全部有处置结论与可复现证据；**3 行升级 A**（future 拷贝赋值，编译期拒绝等价）、**3 行修复保留 B**（promise tag 移动异常规范）、**510 行复核 keep-B**。
- 发现并修复 2 类 B 类 bug；未把任何近似冒充 A（duration 默认构造、ratio 类型身份、`%=` 拒绝形态、tag 移动、扩展 swap、arity/枚举模拟均诚实保留 B）。
- 1.0.7 降 B 14 行的复核结论：**3 升级（future 拷贝赋值）/ 11 保留 B（其中 duration 默认构造经复核撤回“删零初始化升 A”，理由见 §3.4）**。
- 门禁与全量测试见 §6；未改 1.0.4/1.0.5/1.0.7 已实现 A 语义；commit（不 push、不 tag）见 §0。
