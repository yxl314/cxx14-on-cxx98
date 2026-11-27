# 跨模块 / 工程级 adversarial 探测报告（el6 单机复核版，F3–F8 修复；现为三端）

> 任务：task-21「跨模块工程级 adversarial 探测」+ lead 追加的 F3–F8 修复。
> 分支：`feat/bughunt-cross`，已 `git rebase main` 到 **main = b6a0a70**（含其余 6 个分支的修复）；
> 工程约束：不 push、不动 main、不合并；只改 `src/tools/`、`src/tests/cross/`、本报告（F3–F8 的库侧
> 必要改动在 `include/` 的宏/防护层，属本任务明确要求）。
> **流程（历史：当时 pad 与开发机本机都不编译/运行，全部编译/运行/测试在 el6 完成；
> 现为三端：本机 g++15.2 + Windows g++16.2 + el6 双编译器）。**
> el6：CentOS 6.10 x86_64，4 核；**g++ 4.4.7（默认） + **/usr/local/bin/g++-9（GCC 9.1.1）；
> Python 3.11（/usr/local/bin/python3.11）；无 CMake；valgrind 3.8.1（无 ASAN/UBSAN/TSAN 运行库）；
> 清理 `/tmp` 后运行。

## 0. 结论摘要

| 项 | el6 双编译器结果 |
|---|---|
| `el6_ci.py` 全量门禁（代替 ctest） | **PASS**（g++4.4.7 与 g++-9 各 1 次）：38/39 自测、0 警告、negative 57/57、layout、port_audit、gcc_tests gate 全绿 |
| GCC 6.4 原生套件运行器 | **PASS 72 / FAIL-LIB 0 / SKIP-TESTCXX11 32 / SKIP-HARD 33**（137，两编译器一致） |
| 原生套件重放（replay） | **72/72 PASS**（两编译器） |
| 探测矩阵 | 头自足 38/38；包含顺序 769 项 0 FAIL；ODR 30 项 0 FAIL；模式矩阵 195 项 0 FAIL；平台 61 项 0 FAIL；GCC SKIP 挖掘 0 假 SKIP / 0 负向缺口；`--no-auto-skip` 生效 |
| 消毒器 | el6 无 ASAN/UBSAN/TSAN 运行库 → 用 valgrind 3.8.1 代替；33 个可跑用例中 32 PASS、**1 个真实发现（F13，见 §6）、7 个 N/A（压测超时/运行库缺失） |
| F3–F8 | 全部修复并 el6 复验（详见 §2） |
| F1/F2/F9 | F1（shared_ptr void 负向缺口）、F2（move 分配计数）、F9（文档漂移）由其它 owner/lead 在 main 中修复或统一处理，本报告不再重复 |

## 1. F3–F8 修复明细（el6 复验）

### F3 —— `shared_ptr/misc/io` 假硬 SKIP（运行器分类过期）

- 现象（修复前）：`shared_ptr/misc/io` 被 `lib-feature-absent` 硬 SKIP，理由是「shared_ptr 缺 operator<<」；
  实际库已有 `operator<<`（`src/include/cxx14/smart_ptr/shared_ptr.hpp:129`），测试经运行器强制运行 **PASS**。
- 修复（`src/tools/run_gcc_tests.py`）：删除 `SSTREAM_RE + "<<"` 的硬 SKIP 分支；`lib-feature-absent`
  分类文本去掉过时例子。
- el6 复验：该测试在 g++4.4.7 与 g++-9 下均 **PASS**；SKIP-HARD 34→33。

### F4 —— `shared_ptr/unique_ptr` 与 nullptr 关系比较（2 个假软 SKIP + 适配器 bug）

- 现象：`shared_ptr/comparison/dr1401`、`unique_ptr/comparison/dr1401` 被 `NULLPTR_REL_RE` 判
  `test-cxx11-nullptr-t` 跳过；但库已提供 `nullptr_t` 的 `< <= > >=` 重载，强制运行二者均 PASS。
- 修复：删除 `NULLPTR_REL_RE` 分支；同时修复适配器 `_NULLPTR_EXPR` 会把宏调用整体吞进表达式的问题
  （el6 GCC4.4 暴露：`VERIFY(b->a != nullptr)` 被改写成 `(bool)(VERIFY(b->a))`，导致
  `unique_ptr/54351` 编译失败并误判 FAIL-LIB）。
- el6 复验：dr1401 ×2 均 **PASS**（两编译器）；`unique_ptr/54351` **FAIL-LIB → PASS**；
  SKIP-TESTCXX11 35→32（F4 放行 2 个 dr1401，适配器修复使 54351 由编译派生 SKIP 变 PASS），
  SKIP-HARD 34→33（F3）；F5 的 77990 仍为软 SKIP、只改原因（数量不变）。

### F5 —— `unique_ptr/cons/77990` 的 `= delete`（三端一致策略）

- 现象：g++ 9/15 在 `-std=c++98` 下把 `= default/= delete` 当 GNU 扩展接受（测试可编译并通过），
  但 **GCC 4.4.7 直接拒绝**；若放行会出现「el6 4.4.7 红、9 绿」的分裂结果。
- 修复（策略固定）：明确判为 `test-cxx11-syntax` SKIP，原因写入「GCC 4.4.7 拒绝、GCC 9/15 仅 GNU 扩展
  接受——三端不一致，固定 SKIP 并记录（非假 SKIP）」；适配器不改写 `= delete`（避免改变测试语义）。
- el6 复验：两编译器均 SKIP（原因一致）；`--no-auto-skip` 可强制运行（PASS，作为调试能力保留）。

### F6 —— `--no-auto-skip` 完全无效

- 根因：`classify()` 的全部 SKIP 分支（含 `test-cxx11-syntax`）都在函数末尾的放行逻辑之前 `return`，
  放行代码不可达；因此 `--list --no-auto-skip` 与默认 `--list` 逐字节相同、强制运行也无效。
- 修复：`main()` 中先 `classify(case, auto_skip=True)` 完成分类，再统一对 `SOFT_SKIP_CATEGORIES`
  清空 `skip_category/skip_reason`。
- el6 复验（g++4.4.7）：
  - 默认 `--list`：**可执行 74，SKIP-TESTCXX11 30，SKIP-HARD 33**；
  - `--list --no-auto-skip`：**可执行 104，SKIP-TESTCXX11 0，SKIP-HARD 33**；diff 非空；
  - `probe_gcc_tests.py` 复核输出「`--no-auto-skip` 生效」。

### F7 —— 内部宏泄漏（低，宏 hygiene）

- 修复（风险最小方案：统一内部前缀 + 局部清理）：
  - `CXX14_PP_*`/`CXX14_DIAG_*`/`CXX14_MOVE_ALIGNOF`/`CXX14_CPU_RELAX`/`CXX14_COMPILER_*` 统一改名为
    `CXX14_DETAIL_*` 前缀；
  - 仅在本头内展开的宏在头末尾 `#undef`（`CXX14_DETAIL_ALIGNED_STORAGE_SPEC`、
    `CXX14_DETAIL_LONG_LONG_PUSH/POP`、`CXX14_DETAIL_MOVE_ALIGNOF`、`CXX14_DETAIL_CPU_RELAX`）；
  - **保留文档化公开入口 `CXX14_PP_NARG`（及辅助 `CXX14_PP_NARG_`）：main 的
    `variadic_bug_macro_matrix_test` 与 README/docs 把它当公开写法，不能破坏；
  - ext_shim 的 push/pop 宏簿记不受影响（`CXX14_EXT_SHIM_ACTIVE` 在公开头结束后仍未定义，包含顺序矩阵通过）。
- el6 复验（伞头宏 dump）：旧式无前缀内部宏仅剩 2 个公开入口（NARG 对），其余内部宏均为
  `CXX14_DETAIL_*` 前缀（45 个，文档化「实现细节、不承诺兼容」）；包含顺序/重复包含/宏恢复矩阵 **0 FAIL**。

### F8 —— `detail/ext_shim.hpp` 不成对使用的边界（防护 + 文档）

- 现象：单独 include `detail/ext_shim.hpp` 后 `nullptr` 被定义成 `0`，再 include 公开头会以
  「expected unqualified-id before numeric constant」等难懂错误失败。
- 修复：在 `cxx14.hpp`、`smart_ptr/smart_ptr.hpp`、`smart_ptr/unique_ptr.hpp` 顶部加防护：
  ```cpp
  #if defined(CXX14_EXT_SHIM_ACTIVE)
  # error "cxx14: 检测到 <cxx14/detail/ext_shim.hpp> 未与 <cxx14/detail/ext_shim_end.hpp> 成对使用；..."
  #endif
  ```
  并在 `cxx14.hpp`/`ext_shim` 注释强化宏纪律（detail 不承诺兼容、必须成对）。契约不变，只把难懂错误变明确。
- el6 复验：
  - 不成对使用 → 明确 `#error`（g++4.4.7 中文诊断前缀 + 我们的英文 `#error`）；
  - `ext_shim.hpp + ext_shim_end.hpp + unique_ptr.hpp` 成对使用 → 编译通过（rc=0）。

## 2. el6 验证方法

```bash
# 在 el6 上，源码从 pad 分支导出同步（历史流程：开发机不编译）
ssh el6
cd /tmp/wt-bughunt-cross     # el6 侧工作副本
export LC_ALL=C LANG=C       # 编译诊断统一英文（GCC4.4.7 默认中文 locale 会破坏错误特征匹配）

# 1) 统一门禁（代替 ctest：39 自测 + negative + layout + port_audit + gcc_tests gate）
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2

# 2) GCC 6.4 原生套件（两个编译器分别跑）+ 适配副本重放
python3.11 src/tools/run_gcc_tests.py --profile cxx98 --jobs 2 \
    --build-dir /tmp/run44 --json /tmp/r44.json
python3.11 src/tools/run_gcc_tests.py --profile cxx98 --jobs 2 \
    --cxx /usr/local/bin/g++-9 --build-dir /tmp/run9 --json /tmp/r9.json
# replay 需要 <adapted>/cxx98/report.json + tests/
cp /tmp/r44.json /tmp/run44/cxx98/report.json
python3.11 src/tools/replay_adapted_tests.py --repo . --adapted /tmp/run44 --cxx g++ --jobs 2
cp /tmp/r9.json /tmp/run9/cxx98/report.json
python3.11 src/tools/replay_adapted_tests.py --repo . --adapted /tmp/run9 --cxx /usr/local/bin/g++-9 --jobs 2

# 3) 探测脚本（历史：当时全部在 el6 运行；现为三端）
python3.11 src/tools/probe/probe_headers.py --repo src
python3.11 src/tools/probe/probe_include_order.py --repo src --jobs 4
python3.11 src/tools/probe/probe_odr.py --repo src
python3.11 src/tools/probe/probe_modes.py --repo src
python3.11 src/tools/probe/probe_sanitizers.py --repo src     # el6 上自动降级为 valgrind
python3.11 src/tools/probe/probe_platform.py --repo src
python3.11 src/tools/probe/probe_gcc_tests.py --repo src --report /tmp/r44.json --runner-cxx g++
python3.11 src/tools/probe/probe_docs.py --repo src --gcc-report /tmp/r44.json
```

## 3. 探测矩阵结果（全部 el6 实测）

| # | 探测项 | 规模 | el6 结果 |
|---|---|---|---|
| 1 | 头文件自足性 | 19 头 × 2 编译器 = 38 | **39/39 PASS**，0 错误 0 告警 |
| 2 | 包含顺序 + 宏作用域/宏污染 | 769 项（两两双向、全序、5! 全排列、重复/混合包含、宏恢复/宿主宏/宏泄漏） | **0 FAIL**；仅记录 1 个文档化边界（ext_shim 不成对使用，F8 已加明确 #error） |
| 3 | 多 TU ODR | 2/3/4 TU × -O0..-O3 × g++4.4.7/g++-9 + g++-9 LTO `-Wodr` + static 局部变量 = 30 | **30/30 PASS**，无重复符号/ODR 告警 |
| 4 | 编译模式矩阵 | 伞头 + 39 自测 × C++98/11/14/17（4.4.7 仅 C++98；g++-9 全部）= 195 | **0 FAIL**；C++98 两编译器 **0 告警**；C++11+ 无库头告警（main 已修 `binary_function`），仅测试源码 `throw()`/sized-dealloc 告警（g++-9 c++11 6 条、c++14 12 条，测试侧） |
| 5 | 消毒器 | valgrind memcheck（ASAN/UBSAN/TSAN N/A：el6 无运行库） | 33 个可跑用例 32 PASS、**1 真实发现 F13**、7 N/A（压测超时/运行库缺失） |
| 6 | 平台矩阵（GCC4.4.7） | 头 19 + 自测 38 + 历史快照 57 负向 + 原生重放 72 + 32 位探测 = 61 | **61/61 PASS**；32 位 **N/A**（缺 multilib：`gnu/stubs-32.h`/`crt1.o` 不存在） |
| 7 | GCC 原生 SKIP 边界挖掘 | 强制运行全部静态 SKIP（两编译器策略一致） | **0 假 SKIP**（io/dr1401 已修复；77990 为策略性 SKIP）、**0 负向缺口**（`shared_ptr/cons/void_neg` 已由 main 的 F1 修复正确拒绝）、`--no-auto-skip` 生效 |
| 8 | 命名空间/宏污染 | 符号表 + 宏 dump | 无全局符号污染；旧式无前缀内部宏仅剩公开 `CXX14_PP_NARG` 对；其余内部宏统一 `CXX14_DETAIL_*` |
| 9 | 文档-实现一致性 | 13 项机器校验 | 8 项 FAIL 均为 **README/对齐文档未随 main 合并更新（F9，lead 统一处理）；本报告数据已同步为 el6 实测 |

## 4. 回归基线与新增发现

### 4.1 回归（el6 双编译器，均不变）

| 门禁 | g++4.4.7 | GCC 9.1.1 |
|---|---|---|
| 自测（38 个 .cpp） | 39/39 PASS、0 警告 | 39/39 PASS、0 警告 |
| negative_tests | 57/57 PASS | 57/57 PASS |
| layout_guard | PASS | PASS |
| port_audit | PASS | PASS |
| GCC 原生套件（runner gate） | PASS（72/0/32/33） | PASS（72/0/32/33） |

### 4.2 F13（本轮新发现，原子模块 owner）

**lock 路 `atomic_generic_ops<T>::compare_exchange` 对含 padding 的类型按 `memcmp(sizeof(T))` 比较，
把 padding 字节也纳入 CAS 比较，并且读取未初始化 padding（UB）。**

- 证据（el6 valgrind 3.8.1，g++4.4.7 -O0 -g，`--track-origins=yes`）：

  ```
  Conditional jump or move depends on uninitialised value(s)
     at bcmp
     by cxx14::detail::atomic_generic_ops<long double>::compare_exchange(...)  atomic.hpp:1128
     by cxx14::atomic<long double>::compare_exchange_strong(...)               atomic.hpp:1352/1359
     by main                                                                   bug_atomic_generic_cas.cpp:170
  Uninitialised value was created by a stack allocation
     at cxx14::detail::atomic_generic_ops<long double>::compare_exchange(...)  atomic.hpp:1118
  ```

  测试自身同时打印：`info: padded CAS(value-equal, padding-diff) = 0`（值相等、padding 不同 → CAS 返回失败），
  即 **CAS 语义被 padding 影响**（测试用 `CHECK(ld_ok || !HAS_CLEAR_PADDING)` 记录了这个限制，但 valgrind 证明
  还有未初始化读 UB）。
- 影响：`atomic<long double>`（x86_64 16 字节含 6 字节 padding）等带 padding 类型的 CAS 可能值相等却失败；
  读取未初始化字节是 UB。memcheck 之外的 sanitizer 在 el6 不可用，valgrind 是唯一证据。
- 建议归属：atomic 模块 owner。修复方向（不改 API）：锁内比较前把 `address` 内容拷到临时对象并和
  `expected` 副本一起做「值比较」（对可平凡拷贝 T 用逐字段/`operator==` 不可行时，至少把两边 padding
  都清零后再 memcmp，或对带 padding 类型改用锁内「拷贝-比较-写回」并用类型感知相等）；或对已知
  padding 类型在编译期拒绝并文档化。
- 复现：`g++ -std=c++98 -O0 -g -pthread -I src/include src/tests/bug_atomic_generic_cas.cpp src/src/libs.cpp -o /tmp/cas && valgrind --track-origins=yes /tmp/cas`

## 5. 与旧（开发机）数据的差异

- 旧报告的 g++15/clang22 矩阵数据按新流程**作废**，不再作为最终依据；本报告全部使用 el6 数据。
- main 合并后：头文件 18→**19**（新增 `detail/nullptr_obj.hpp`）；自测 14→**38**；负向 48→**57**；
  ctest 17→**41**（39 自测 + 3 gate）。README/对齐文档中的旧横向量仍待 lead 统一刷新（F9）。
- `binary_function` 弃用告警已由 main（shared-dev）修复；C++11+ 模式矩阵中库头 **0 告警**。

## 6. 局限 / 未覆盖

- el6 无 ASAN/UBSAN/TSAN 运行库，消毒器矩阵用 valgrind 3.8.1 代替（memcheck 不覆盖 UB/数据竞争）；
  压测型用例（diamond/stress/atomic compat）在 4 核 el6 的 valgrind 下超时，标 N/A（非缺陷）。
- `-m32` N/A：el6 未装 32 位 multilib（`gnu/stubs-32.h`、`crt1.o` 缺失），32 位 atomic 8 字节/对齐未验证。
- 未测试 `-fno-rtti`/`-fno-exceptions` 等开关矩阵。
- 探测脚本中的“三端”措辞已按新流程改为 el6 双编译器（4.4.7 + 9.1.1）；开发机 g++15/clang22 数据仅作历史参考。

## 7. 交付物

| 路径 | 说明 |
|---|---|
| `src/tools/probe/common.py` | 编译器发现（el6 g++/g++-9）、编译/宏转储/结果汇总 |
| `src/tools/probe/probe_headers.py` | 19 头 × 双编译器自足性 |
| `src/tools/probe/probe_include_order.py` | 包含顺序/宏恢复/宏泄漏（F7/F8 验证） |
| `src/tools/probe/probe_odr.py` | 多 TU ODR（LTO 自动选择支持 `-flto -Wodr` 的 g++-9） |
| `src/tools/probe/probe_modes.py` | C++98/11/14/17 双编译器告警矩阵（测试源码告警分类） |
| `src/tools/probe/probe_sanitizers.py` | el6 自动降级：valgrind memcheck（ASAN/TSAN N/A、慢用例 N/A） |
| `src/tools/probe/probe_platform.py` | GCC4.4.7 平台矩阵 + 原生重放 + 32 位探测 |
| `src/tools/probe/probe_gcc_tests.py` | SKIP 强制挖掘/假 SKIP/负向缺口/`--no-auto-skip` 复核 |
| `src/tools/probe/probe_docs.py` | 文档-实现一致性（README 旧数字记为 F9） |
| `src/tests/cross/` | ODR 探针 + F2/F7/F8/假 SKIP 最小复现（不参与 ctest auto-glob） |
