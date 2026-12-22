# algorithm 模块 1.1.7 审查报告（virtual / override / final 接口属性族）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.7 / **virtual / override / final（含异常规范/访问控制/内部类）** |
| 模块 | `algorithm`（`include/cxx14/algorithm/algorithm.hpp`、`numeric.hpp`；`tests/**/algorithm/**`；`docs/test-contract/algorithm.md`） |
| 任务 | `task-167`（owner worker-2；顺序 task-167 algorithm → task-168 iterator → task-180 utility） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-base` / `ver117/integration` @ `e282d19b5fba33c2fce4a8ba4a09daaf740e40f1`（只读基线；未 commit / 未切分支 / 未建 worktree） |
| 参考 | `接口属性审查范围.md` §4（1.1.7 行与 §4.2 模块映射 algorithm 行）、`docs/1.1.7计划书.md`（§1 algorithm 行：N/A，仅契约/门禁/负向/审计/报告）、`docs/铁面测试规范.md`、`tests/cxx14/README.md`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/stl_algo.h`、`bits/stl_tempbuf.h`、`bits/stl_algobase.h`、`bits/stl_numeric.h`（C++14 分支） |
| 编译器 / 矩阵 | 本机 `g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`clang++ 22.1.2`；严格档 `-O2 -Wall -Wextra -Werror -pedantic-errors`（`-std=c++14` / `-std=c++98`）；`-Wsuggest-override` 仅作探针；全量 `ctest` 由 lead 最终轮统一执行 |
| 结论 | **P0 = 0；P1 = 0；P1-B = 0；B 类边界 0 新增；C 类 1（`initializer_list` 极值重载，沿用既有 C 类不提供）；P2 = 2**（内部类 `_Temporary_buffer` 拷贝私有访问控制补 C++98/C++14 双档负向锁定；契约/1.1.7 复核节与本报告同步）。`algorithm.hpp`/`numeric.hpp` **未改**；零 `override`/`final` 关键字、零可覆盖虚函数面、`-Wsuggest-override` 探针 0 告警；GCC 6.4 算法头亦无 `noexcept` 标签；1.1.6 constexpr/返回类型族修复不回退。 |
| 测试 | 新增 `tests/cxx14/algorithm/algorithm_cxx14_virtual_final_test.cpp`（596 行、4 TEST、34 处 `static_assert` + 97 处 `EXPECT_*`、13 条 `// CONTRACT: algorithm:<row>` 标记）；新增负向 2 条（`neg_algorithm_temporary_buffer_copy.cpp` C++98、`neg_algorithm_temporary_buffer_copy_cxx14.cpp` `NEG-STD: c++14`）；既有 `tests/cxx14/algorithm/` 2 TU/17 TEST 回归 |
| 源码改动 | `include/cxx14/algorithm/**` **未改**（1.1.6 的 `CXX14_DETAIL_CONSTEXPR` 与 `minmax` 返回 `pair<const T&,const T&>` 原样保持）；共享平台头/`tests/CMakeLists.txt`/根文档 **未改** |
| 结果 | 严格档：新 cxx14 测试 **4/4 PASS**（g++/clang++ 均编译 0 警告）；既有 cxx14 回归 **5/5 + 12/12 PASS**（两编译器）；负向 **13/13 PASS**（g++ 与 clang++，含新 2 条）；纯度门禁 16/16 PASS；契约对账 5/5 PASS（A/B 行 93、366 标记/27 文件）；单元抽样 `sort_test`/`merge_set_test`/`unique_partition_test` 各 7/7 PASS；多标准头检查 g++ c++98/11/14/17/20 + clang++ c++98/11/14/17 全 OK；`-Wsuggest-override` 探针 0 告警。独立路径 `/tmp/cxx14-117-worker2`，未跑全量 `build-1.1.7`/ctest。 |

## 0. 结论摘要

| 严重级 | 数量 | 处理 |
|---|---|---|
| **P0** | **0** | 公开接口全为自由函数模板，无公开多态类/虚析构/纯虚/override 站点；无库头硬错误；C++98/C++14 严格档与 1.1.6 回归全绿 |
| **P1 / P1-B** | **0** | 无 C++98 可近似未做项；1.1.7 无新增 `CXX14_DETAIL_OVERRIDE/FINAL` 使用点（无虚覆盖/派生面） |
| **P2** | **2** | ① 内部类 `_Temporary_buffer`（`algorithm.hpp:363`）拷贝构造/赋值私有访问控制补 C++98 与 C++14 双档负向锁定（A 类访问控制，不承诺公开接口）；② 契约/报告同步（概览计数、§3 11→13 条、§7.2 内部类句、§8 清单、新增 §12） |
| **B 类边界** | **0 新增** | C++98 无 `override`/`final` 关键字属既有 B 口径（本模块无使用点）；GCC 6.4 算法头无 `noexcept` 标签与实现一致 |
| **C 类（明确不提供）** | 1（沿用） | `min/max/minmax(initializer_list)` 等 C++11/17 语法形态不提供（§3 负向 10 锁定） |

- **范围对照**：`接口属性审查范围.md` §4.2 algorithm 行"无 virtual/override/final 代码"；`docs/1.1.7计划书.md` §1 algorithm 行 1.1.7 工作为"契约/门禁/负向/审计；报告"，定级 N/A。本次只读审计确认无 P0，工作集中在契约/负向/门禁与 1.1.6 不回退验证。
- **验证概览**：见上表"结果"与 §4。

## 1. 审计口径与范围

### 1.1 P 级与判定口径（1.1.7）

- **P0**：公开多态类虚析构缺失；`override` 未生效/覆盖签名、返回型、异常规范不匹配；纯虚未实现；final 类被库内部继承或用户 final 类型触发库头硬错误；`CXX14_DETAIL_OVERRIDE/FINAL` 在 C++14 被清空或在 C++98/严格档破坏构建；C++98/严格档回归。
- **P1 / B**：C++98 无 `override`/`final` 关键字、无 `__is_final`（宏空展开，行为退化到 1.1.6 基线）；C++98 载体边界；不把 B 写成 A。
- **P2**：访问控制/内部类锁定缺口、测试缺口、契约/文档计数订正、跨模块移交登记。
- **C**：明确不提供（如 `initializer_list` 极值重载），负向证明。
- 属性基线：GCC 6.4 `third_party/gcc-6.4` C++14 分支为统一基准；宿主 `std` 仅作标准强制可观察语义补充，不做实现定义差异断言。

### 1.2 检查面与结构扫描

| 面 | 位置（当前行号） | 现状 | 判定与处置 |
|---|---|---|---|
| 公开类/多态类 | `include/cxx14/algorithm/**` | 无公开类：`algorithm.hpp`/`numeric.hpp` 全为函数模板；唯一 `class _Temporary_buffer`（`algorithm.hpp:363-399`）为归并缓冲内部类 | **A**：无虚析构/虚函数/纯虚；内部类无派生面 |
| `virtual` 关键字 | 两算法头全文 | 0 处；仅 `detail/` 下 container 写域文件含 `virtual`（heap 族委托，见 §5） | **A**：无可覆盖虚函数面 |
| `override` / `final` 关键字 | 两算法头全文 | 0 处（`grep -nE '\b(override\|final)\b'` 无命中；注释亦无使用点） | **A**：无需 `CXX14_DETAIL_OVERRIDE/FINAL` 标记 |
| `-Wsuggest-override` 探针 | 严格档 `-Wsuggest-override -fsyntax-only` 同时 include 两算法头 | **0 告警**（exit 0） | **A**：无 override 缺口 |
| 异常规范（`noexcept`/`throw`） | 两算法头全文 | 0 处显式 `noexcept`/`throw` 说明；GCC 6.4 算法头亦无 `noexcept` 标签 | **A**：与 GCC 6.4 一致；1.1.6 noexcept 族测试 12/12 不回退 |
| 访问控制 | `_Temporary_buffer`（`algorithm.hpp:363-399`） | 拷贝构造/赋值 `private` 未定义（`_Temporary_buffer(const _Temporary_buffer&); _Temporary_buffer& operator=(const _Temporary_buffer&);`），C++98/C++14 同形 | **P2**：补双档负向锁定（§3） |
| 内部类 final 候选 | `_Temporary_buffer` | 无派生、无虚覆盖、不承诺公开接口；GCC 6.4 `bits/stl_tempbuf.h` 同样不加 `final` | **A**：不加 `final`（避免锁定内部实现细节） |
| 互操作/外部类继承 | 算法只要求标准迭代器/元素概念（`operator<`/`==`、copy/assign、函数对象可调用） | 无 `is_base_of`/`enable_shared_from_this` 等继承假设 | **A**：不限制用户类层次；`final` 元素类/`final` 比较器/`final` 访问者可用（新测试覆盖） |
| 1.1.6 修复不回退 | `algorithm.hpp` constexpr 极值 6 族（`CXX14_DETAIL_CONSTEXPR`）；`minmax` 返回 `pair<const T&,const T&>`；`numeric.hpp` 无 constexpr | 未改库代码 | **A**：既有 cxx14 `constexpr_return` 5/5、`noexcept` 12/12 PASS；`back_insert_iterator` 等 iterator 修复属 iterator 模块，未触及 |
| 堆族归属 | `make_heap`/`push_heap`/`pop_heap`/`sort_heap` 定义于 `include/cxx14/detail/container/algorithm.hpp`（container 写域） | 经 container 头可见；1.1.7 由 container 任务（task-163）审查 | **跨模块**：本次不测试、不改动；登记见 §5 |

### 1.3 与 GCC 6.4 对照摘要

- `bits/stl_algo.h` / `bits/stl_tempbuf.h` / `bits/stl_algobase.h` / `bits/stl_numeric.h`：无 `override`/`final` 关键字；无 `virtual` 类层次；无 `noexcept` 标签；`_Temporary_buffer` 拷贝封印同形（`private` 未定义）。
- GCC 6.4 算法头 `bits/stl_algo.h` 中的 `struct _Temporary_buffer`（tempbuf）为 class template，拷贝私有；本库实现语义一致。
- 本库 `algorithm.hpp` 与 `numeric.hpp` 的 1.1.6 constexpr/返回类型改动不属于本属性族，原样保持并由回归测试锁定。

## 2. 新增/修改文件清单

- **新增** `tests/cxx14/algorithm/algorithm_cxx14_virtual_final_test.cpp`（596 行；4 TEST；34 `static_assert`；97 `EXPECT_*`；13 条 `// CONTRACT: algorithm:<row>` 标记）：
  - `AlgorithmCxx14VirtualFinal.PolymorphicBasesRespectVirtualDispatch`：多态基类 `Form`（虚析构、虚 `name()`/`score()`、存活计数 `alive()`）与 `FinalOrder final`（`~FinalOrder() override`、`name() override`、`score() override`、tag 搬移载体）；基类/const 基类引用虚派发；`is_polymorphic`/`has_virtual_destructor`/`is_final`/`is_abstract` 属性断言；`new FinalOrder` 经 `Form*` 删除后存活计数归零。
  - `AlgorithmCxx14VirtualFinal.FinalElementTypesThroughStableAlgorithms`：6 个 `FinalOrder` 经 `stable_sort`（稳定性）、`stable_partition`（返回分隔点）、`inplace_merge`（两有序半区稳定合并）；全程存活计数 6→6→6→0；经 `const Form&` 验证虚派发。
  - `AlgorithmCxx14VirtualFinal.FinalCallableObjectsAndExtrema`：`final` 比较器 `FinalOrderCompare` 具 `operator()` `override`；纯虚 `ScoreOp`/`KeepPredicate`/`FormVisitor` 与 `final` 实现；`for_each`（返回访问者、调用次数可观察）、`min`/`max`/`minmax` 引用身份、`min_element`/`max_element`/`minmax_element`（`cxx14::pair`）、`remove`/`remove_if`/`unique` 结果与存活计数。
  - `AlgorithmCxx14VirtualFinal.ReturnTypesAndAutoDeductionKeepElementTypes`：`static_assert` 锁定 `stable_sort`/`inplace_merge` 返回 `void`、迭代器族返回 `FinalOrder*`、`for_each` 返回访问者类型、`minmax_element` 返回 `cxx14::pair<FinalOrder*, FinalOrder*>`、`min`/`max` 返回 `const FinalOrder&`、`minmax` 返回 `cxx14::pair<const FinalOrder&, const FinalOrder&>`；`auto`/`decltype(auto)`/尾置返回推导；极值引用身份 `ref_min`/`ref_max`。
  - 覆盖契约行：#4 for_each、#34 remove、#35 remove_if、#48 unique、#51 stable_partition、#56 stable_sort、#67 inplace_merge、#79/#80 min/max、#81/#82 min_element/max_element、#83/#84 minmax_element/minmax。
- **新增** `tests/negative/algorithm/neg_algorithm_temporary_buffer_copy.cpp`（C++98；A 类访问控制）：锁定 `_Temporary_buffer` 拷贝构造/赋值私有。
- **新增** `tests/negative/algorithm/neg_algorithm_temporary_buffer_copy_cxx14.cpp`（`// NEG-STD: c++14`；A 类访问控制）：同形拷贝在 C++14 模式仍编译失败（访问控制不回退）。
- **修改** `docs/test-contract/algorithm.md`（+约 55 行）：概览（cxx14 3 TU/21 TEST、负向 13 条、1.1.7 复核与报告路径）、§3（11→13 条 + 两条 A 类行）、§7.2（`_Temporary_buffer` 内部类句）、§8 清单、新增 §12。
- **未改** `include/cxx14/algorithm/**`、共享平台头、`tests/CMakeLists.txt`、根文档、`version.hpp`。
- **新增**本报告 `docs/验证/1.1.7/algorithm.md`。

## 3. 负向测试（新增 2 条，A 类访问控制）

| # | 契约点 | 用例文件 | NEG-EXPECT | 期望 |
|---|---|---|---|---|
| 12 | 内部类 `_Temporary_buffer` 拷贝私有（C++98） | `tests/negative/algorithm/neg_algorithm_temporary_buffer_copy.cpp` | `is private\|within this context\|private constructor\|cannot access` | 编译失败（`NEG-LINE` 定位） |
| 13 | 内部类 `_Temporary_buffer` 拷贝私有（C++14，`NEG-STD: c++14`） | `tests/negative/algorithm/neg_algorithm_temporary_buffer_copy_cxx14.cpp` | 同上 | 编译失败（`NEG-LINE` 定位；C++14 访问控制不回退） |

运行：`python3 tools/run_negative_tests.py --repo . --module algorithm --jobs 2` → **13/13 PASS**（g++）；`--cxx clang++` → **13/13 PASS**。

## 4. 真实轻量验证（2026-12-21，worker-2 独立路径 `/tmp/cxx14-117-worker2`）

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 新 cxx14 测试 g++ | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include tests/cxx14/algorithm/algorithm_cxx14_virtual_final_test.cpp /tmp/cxx14-117-worker2/gtest_build/libgtest117w2.a -lpthread` | 编译 0 警告，**4/4 PASS** |
| 新 cxx14 测试 clang++ | 同上，`clang++` | 编译 0 警告，**4/4 PASS** |
| 既有 cxx14 回归 | `algorithm_cxx14_constexpr_return_test.cpp`（g++/clang++）与 `algorithm_cxx14_noexcept_test.cpp`（g++/clang++），同严格档 | **5/5 PASS**、**12/12 PASS** |
| 负向测试 | `python3 tools/run_negative_tests.py --repo . --module algorithm --jobs 2`；`--cxx clang++` | **13/13 PASS**（g++）、**13/13 PASS**（clang++） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module algorithm --gate` | 16 项 FAIL 0（EXIT 0） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module algorithm` | 5/5 PASS（A/B 行 93、标记 366 个/27 文件） |
| 单元抽样（C++98 严格档） | `sort_test` / `merge_set_test` / `unique_partition_test`：`g++ -std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include -isystem third_party/googletest ...` | 7/7、7/7、7/7 PASS（共 21/21） |
| 多标准头检查 | `/tmp/cxx14-117-worker2/algo_headers.cpp` include 两算法头；g++ c++98/11/14/17/20、clang++ c++98/11/14/17，严格档 `-fsyntax-only` | 全部 exit 0 |
| override 建议探针 | `g++ -std=c++14 -O2 -Wall -Wextra -Wsuggest-override -pedantic-errors -Iinclude -fsyntax-only`（两算法头） | **0 告警**，exit 0 |

> 注：未跑全量 `build-1.1.7`/ctest（遵守独立构建约束，由 lead 最终轮执行）；上表为独立路径真实验证。gtest 库为本 worker 独立路径构建（`/tmp/cxx14-117-worker2/gtest_build/libgtest117w2.a`），以 `-isystem` 引入 gtest 头避免严格档被 gtest 头污染。

## 5. 跨模块登记与残余风险

- **跨模块登记（无 P0 移交）**：
  - 堆族 `make_heap`/`push_heap`/`pop_heap`/`sort_heap` 定义在 `include/cxx14/detail/container/algorithm.hpp`（container 写域），1.1.7 归 task-163 container 审查；本模块未改、未测（避免跨写域）。
  - 1.1.6 `back_insert_iterator` 等修复属 iterator 模块（task-168 即将审查）；本模块算法入口经 `detail/container/algorithm.hpp` 间接使用相关迭代器，多标准头/回归测试通过。
  - `-Wsuggest-override` 全伞头起始 37 告警来自 smart_ptr/error/concurrency/functional 写域，本模块算法头 0 告警。
- **残余风险**：
  - 内部类 `_Temporary_buffer` 仅以负向锁定拷贝私有与公开算法行为；其内部实现（`__uninitialized_construct_buf` 等）不承诺稳定，未加 `final`。
  - 负向诊断措辞随编译器变化，已用措辞无关正则并在 g++/clang++ 双编译器实测；其他编译器/平台未实测（由 lead 三机矩阵覆盖）。
  - 单元回归仅抽样 3 个 TU（21 个用例），非全量 22 TU/266 TEST；1.1.6 报告的全量/抽样历史记录保留在 `docs/验证/1.1.6/algorithm.md`，本轮按轻量验证约束不重复全量。
  - `-Wsuggest-override` 仅在 GCC 15 实测；Clang 22 无等价 suggest-override，探针 0 告警即结论。
