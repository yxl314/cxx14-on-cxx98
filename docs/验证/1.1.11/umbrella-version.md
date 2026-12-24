# 1.1.11 umbrella-version 负向测试修订报告（task-278）

> 分支 `ver1111/integration`（基线 `40de7fe5`，工作树 `/home/wpx/桌面/tmp/cxx14-111-base`）；状态：**完成**（2026-12-24，已实测回填；工作树改动，未 commit）。本报告为 `docs/验证/1.1.11/` 9 节模块报告之一；共享契约 `docs/test-contract/cxx14.md` 由本任务**串行收口**（合并 cstddef task-271、cstdint task-272 的精确增量建议）。

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 / 任务 | umbrella-version / **task-278**（1.1.11 负向测试修订） |
| 负向基线 | 18 条 = `tests/negative/cxx14/` 池内非 `neg_cstddef_*`/`neg_cstdint_*` 前缀文件（1.1.10 发布基线） |
| 分类结果 | **N1 14 / N2 3 / N3 1**；N3 已清零（删 1 条） |
| 负向计数 | 18 → **17**（删 1）；`tests/negative/cxx14/` 全池 30 → **28**（umbrella 18→17 + cstddef 7→6 + cstdint 5→5） |
| 写域 | `tests/negative/cxx14/`（排除 `neg_cstddef_*`/`neg_cstdint_*`）、`docs/test-contract/cxx14.md`、`docs/验证/1.1.11/umbrella-version.md` |
| 库 / 正测 | **0 改动**（`include/`、`tests/cxx14/`、`tests/unit/` 未改；`cxx14.hpp` 54 行、`version.hpp` 51 行保持 1.1.10 未 bump） |
| 契约合并 | `cxx14.md` 314 → **357 行**：合入 cstddef/cstdint 增量 + umbrella 修订；A/B/C/D 行数不变（27 行：A 15 / B 3 / C 6 / D 3；A/B 行 18 条），负向 30→28，新增 §18 与 B-19 |
| 报告位置 | 本文件；增量来源 `docs/验证/1.1.11/cstddef.md` §6、`docs/验证/1.1.11/cstdint.md` §6 |

## 1. 口径与分类规则

- 规则（`docs/1.1.11计划书.md` §3、`接口属性审查范围.md` §8.3）：**N1** = C++14 明确禁止/明确不提供（ill-formed/deleted/无匹配/公开面契约剥除），保留并补 C++14 依据；**N2** = C++98 语言边界（C++14 合法但纯 C++98 不可表达，库明确不提供），保留为 B/C 并写替代写法；**N3** = 实现假设/实现形状推导，非标准要求且可能阻止合法演进，**删除或改写**，N3 清零。每条负向仅属一类。
- 参照：`third_party/gcc-6.4/`（唯一统一基准）+ C++14 标准条款；宿主 `std::` 仅作标准强制语义的补充。
- 共享契约：cstddef/cstdint worker 不改 `docs/test-contract/cxx14.md`，仅在各自报告 §6 给精确增量；本任务在其增量落盘后串行合并，并在本报告 §6 记录。
- 本轮不改库源码；确需库改动（如透明算术/位运算/`bit_not<void>` 缺失）不在本模块，属 functional 任务释放条目。

## 2. 逐条分类总表（18 → 17）

| 15 旧# | 文件（`tests/negative/cxx14/`） | 1.1.11 新# | 分类 | 契约点 | 判定摘要 |
|---|---|---|---|---|---|
| 1 | `neg_detail_name_not_exported.cpp` | 1 | **N1** | §1 #10 A | `_Rb_tree` 属 detail/内部契约面，公开顶层不 alias（契约负向） |
| 2 | `neg_cxx17_names_not_exported.cpp` | 2 | **N1** | §1 #11 D | `optional` 为 C++17 名，C++14 不提供 |
| 3 | `neg_initializer_list_not_provided.cpp` | 3 | **N2** | §1 #12 C | C++98 无 initializer_list 语义；替代写法见 §5 |
| 4 | `neg_apply_not_provided.cpp` | 4 | **N1** | §1 #11 D | C++17 `apply` 不提供 |
| 5 | `neg_gnu_namespace_not_exported.cpp` | 5 | **N1** | §1 #13 D | 零 GNU 专有扩展，不导出 `__gnu_cxx::new_allocator` |
| 6 | `neg_module_head_cross_export.cpp` | 6 | **N1** | §1 #14 A | 公开面契约：move 聚合头不越界聚合 vector |
| 9 | `neg_override_bad_function_call_missing_const.cpp` | 9 | **N1** | §1 #4 A | [class.virtual]/12：`override` 未覆盖基类虚函数缺 `const` |
| 10 | `neg_override_system_error_wrong_return.cpp` | 10 | **N1** | §1 #4 A | [class.virtual]/7：`override` 返回型不协变 |
| 11 | `neg_final_nested_exception_derivation.cpp` | 11 | **N1** | §1 #4 A | [class.derived]/1：`final` 类不得再派生 |
| 14 | `neg_cxx14_aligned_storage_alias_not_provided.cpp` | 14 | **N2** | §1 #25 C | `_t` 别名模板仅 C++14 起；库不提供 |
| 15 | `neg_umbrella_abi_primitive_not_exported.cpp` | 15 | **N1** | §1 #26 / B-15 | `exception_ptr_abi_*` 为 detail 名，公开命名空间不导出 |
| 16 | `neg_umbrella_placeholder_not_toplevel.cpp` | 16 | **N1** | §1 #8/#26 | `_1` 仅在 `cxx14::placeholders`，顶层不导出 |
| 26 | `neg_version_macro_not_member.cpp` | 25 | **N1** | §1 #8/#27 | 预处理宏非命名空间成员（[cpp.replace]） |
| 27 | `neg_version_function_returns_const_char.cpp` | 26 | **N1** | §1 #8 | 返回只读 `const char*`，不可隐式转 `char*`（const 正确性） |
| 28 | `neg_version_function_takes_no_arguments.cpp` | 27 | **N1** | §1 #8/#27 | 版本函数零参（无默认实参），传 1 实参无匹配 |
| 29 | `neg_version_function_not_global.cpp` | 28 | **N1** | §1 #8/#27 | 版本函数归属 `cxx14`，`::smart_ptr_module_version` 不可用 |
| 30 | `neg_version_function_not_noexcept.cpp` | —（删除） | **N3 → 删除** | §1 #27 / B-18 | 未声明 `noexcept` 属实现形状，非 C++14 强制；释放见 §3/§6 |

> 旧 #7/#8/#13/#17–#25/#30 中的 cstddef/cstdint 文件（#7/#8/#13/#17/#18/#19/#20–#25 旧编号）由 task-271/272 负责，见 `docs/验证/1.1.11/cstddef.md`、`cstdint.md`；本表仅列 umbrella/version 18 条。

## 3. 删除 / 改写清单

| 文件 | 动作 | 理由 |
|---|---|---|
| `tests/negative/cxx14/neg_version_function_not_noexcept.cpp` | **删除**（N3；`NEG-STD: c++14`，`static_assert(noexcept(cxx14::smart_ptr_module_version()), ...)` 期望失败） | C++14 异常规格不属函数类型（[dcl.fct]/3 注：`noexcept` 非函数类型一部分）；未声明 `noexcept` 是 1.1.10 当前实现的声明形状，不是 C++14 强制属性；用负向锁定其缺失会阻止合法的 `noexcept` 演进（`noexcept` 为可加性改进）。释放为 1.1.12 P0 候选（不计 A/B/C/D）。契约 §1 #27/B-18 改为“当前实现形状（未 `noexcept`）”，不再由负向固化；见 §6 与 B-19。 |

- 无改写（无 N3 → N1/N2 改写）；其余 17 条均保留，文件内容未改（仅本任务未动 cstddef/cstdint 负向注释改动）。

## 4. N1 依据（14 条）

| 新# | 用例 | 条款/依据 | GCC 6.4 锚点 / 诊断 |
|---|---|---|---|
| 1 | `neg_detail_name_not_exported.cpp` | 公开面契约（`cxx14.md` §1 #10）：`_Rb_tree` 等内部名只在 `detail::container` 与文档化内部契约面，不 alias 顶层 | GCC 6.4 公开面 `std::_Rb_tree` 亦为 libstdc++ 内部名（`bits/stl_tree.h`）；诊断 `_Rb_tree` 非 `cxx14` 成员 |
| 2 | `neg_cxx17_names_not_exported.cpp` | C++17 才新增 `optional/any/variant/string_view/filesystem`；C++14 无这些设施 | GCC 6.4 `-std=c++14` 下宿主 `std::optional` 不存在；诊断 `optional` 非 `cxx14` 成员 |
| 4 | `neg_apply_not_provided.cpp` | C++17 `std::apply`（[tuple.apply]）；C++14 无 `apply` | GCC 6.4 `<tuple>` 无 `apply` 定义；诊断 `apply` 非 `cxx14` 成员 |
| 5 | `neg_gnu_namespace_not_exported.cpp` | 零 GNU 专有扩展（README）；公开分配器为 `cxx14::allocator`，不导出 `__gnu_cxx::new_allocator` | GCC 6.4 `__gnu_cxx::new_allocator` 为 GNU 内部名（`ext/new_allocator.h`）；诊断 `__gnu_cxx` 非 `cxx14` 成员 |
| 6 | `neg_module_head_cross_export.cpp` | README 两层公开面 + `cxx14.md` §1 #14 A：模块名须由本模块聚合头自足，不靠别模块聚合头导出 | GCC 6.4 `move` 头不聚合 `vector`；诊断 `vector` 非 `cxx14` 成员（仅 include move） |
| 9 | `neg_override_bad_function_call_missing_const.cpp` | [class.virtual]/12（C++11 起）：`override` 函数须覆盖基类虚函数；`bad_function_call::what()` 基类签名 `const char* what() const`，缺 `const` 不覆盖 | GCC 6.4 `exception:what()` 与 `bits/stl_function.h` `bad_function_call`；预期诊断 `marked override / does not override` |
| 10 | `neg_override_system_error_wrong_return.cpp` | [class.virtual]/7：覆盖函数返回型须相同或协变；`system_error::what()` 为 `const char*`，`int` 不协变 | GCC 6.4 `system_error.h` `what()` 返回 `const char*`；预期诊断 `conflicting return type / not covariant` |
| 11 | `neg_final_nested_exception_derivation.cpp` | [class.derived]/1：`final` 类不得作为基类；C++14 档 `nested_exception` 以 `CXX14_DETAIL_FINAL`（`final`）声明 | GCC 6.4 `bits/nested_exception.h` `class nested_exception`（`final` 相关 1.1.7 审计）；预期 `cannot derive from 'final'` |
| 15 | `neg_umbrella_abi_primitive_not_exported.cpp` | `cxx14.md` §1 #26 / B-15：`exception_ptr_abi_*` 为 detail ABI 原语，只在后端路径可见，不属公开 API（1.1.9 负向延续） | 1.1.9 审计：`abi/eh.hpp` 归位后公开面不声明；诊断 `exception_ptr_abi_create` 非 `cxx14` 成员 |
| 16 | `neg_umbrella_placeholder_not_toplevel.cpp` | `cxx14.md` §1 #8/#26：占位符只在 `cxx14::placeholders` 公开，`cxx14::_1` 不在顶层（1.1.9 负向延续） | `functional` 占位符命名空间契约；诊断 `_1` 非 `cxx14` 成员 |
| 25 | `neg_version_macro_not_member.cpp` | [cpp.replace]：`CXX14_VERSION_ATLEAST` 为预处理宏，不是命名空间实体；`&::cxx14::CXX14_VERSION_ATLEAST` 预处理后为非法 | 契约 §1 #8/#27；GCC 6.4 `version.hpp` 宏形态；预期诊断 `is not a member of / no member named` |
| 26 | `neg_version_function_returns_const_char.cpp` | 版本函数声明为 `const char* (*)()`；C++ const 正确性（[conv.qual]）：`const char*` 不可隐式去除底层 const 转 `char*` | `version.hpp` 声明 + `src/libs.cpp` 定义；预期 `invalid conversion / cannot initialize` |
| 27 | `neg_version_function_takes_no_arguments.cpp` | 版本函数零参（无默认实参）；C++14 [over.match] 无匹配函数 | 契约 §1 #8/#27；`smart_ptr_module_version(1)` 预期 `too many arguments` |
| 28 | `neg_version_function_not_global.cpp` | 版本函数归属 `cxx14` 命名空间，非成员、非全局；未限定 `::smart_ptr_module_version` 未声明 | 契约 §1 #8/#27；预期 `has not been declared / no member named` |

> 说明：本模块无自有类/类模板，N1 依据以「公开面/命名空间契约（README、`cxx14.md` §1）+ C++14 语言条款 + GCC 6.4 源码/行为锚点 + 真实诊断」组合；`neg_version_*` 5 条中 4 条保留 N1、1 条 N3 删除（见 §3）。所有 `NEG-EXPECT`/`NEG-LINE` 与真实诊断对应（负向 28/28 实测，§7）。

## 5. N2 登记与替代写法（3 条）

| 新# | 用例 | 契约行 | C++98 边界 | 替代写法 |
|---|---|---|---|---|
| 3 | `neg_initializer_list_not_provided.cpp` | §1 #12 C | C++98 无 `initializer_list` 语义；`cxx14::initializer_list` 不提供 | C++98 用 `const T* + size_t` 迭代器对/数组 + 宿主容器构造；不伪造 `cxx14::initializer_list`；C++11+ 用户用宿主 `std::initializer_list` |
| 14 | `neg_cxx14_aligned_storage_alias_not_provided.cpp` | §1 #25 C | `_t` 别名模板仅 C++14 起；`aligned_storage_t`/`aligned_union_t` 不导出 | 用本库类模板 `cxx14::aligned_storage<Len, Align>`/`aligned_union<Len, T...>`；C++14 用户亦可用宿主 `std::aligned_storage_t`/`std::aligned_union_t` |

## 6. 契约合并（cxx14.md，串行收口）

- **来源**：cstddef §6（`docs/验证/1.1.11/cstddef.md`）、cstdint §6（`docs/验证/1.1.11/cstdint.md`）+ 本模块修订；`docs/test-contract/cxx14.md` 314→**357 行**；`git diff --stat` 见 §7。
- **§0**：测试目录负向 `tests/negative/cxx14/` 30→**28**（删 2 条 N3：cstddef `no_parenthesized_ctor` 旧 #19、umbrella/version `version_function_not_noexcept` 旧 #30；目录 28 = umbrella/version 17 + cstddef 6 + cstdint 5）；契约维护/完成状态计数同步；新增“1.1.11 负向测试修订”小节（库 0 改动、未 bump、分类与验证口径）。
- **§1 行注记**：`#18 cstdint` 追加“12 条负向复核全 N1（N2 0/N3 0；补 C++14/C99 依据与宿主 `std` 对拍，断言未改）”；`#19 cstddef` 追加口径拆分（标准强制 = [support.types]/8 POD+对齐不弱于标量、/1/4 `offsetof` 宏、/5/6 `size_t`/`ptrdiff_t` 实现定义整型且与宿主同型、/9 `nullptr_t` C 类；4 成员聚合/无用户 4 参构造/`sizeof`/`alignof` 属 GCC 6.4 实现形状 B-16，旧负向按 N3 删，形状由正测锁定）；`#27` 追加 `neg_version_function_not_noexcept` 按 N3 删除与 1.1.12 P0 候选、正测 `:138` 跨模块遗留。A/B/C/D 行数不变（A 15/B 3/C 6/D 3=27；A/B 18 行）。
- **§4**：负向清单 30→**28**（删旧 #19、#30；旧 #20–#29 顺延为 #19–#28），逐条补契约点/分类注记（N2 标于 #3/#8/#12/#14；`byte` 补 `NEG-STD: c++14`）；说明段重写为 1.1.11 口径。
- **§7**：新增 **B-19**（1.1.11 负向修订边界：负向 30→28、`max_align_t` 实现形状非标准强制、版本函数未 `noexcept` 释放并取代 B-18 中“负向以 `noexcept(...)` 锁”、cstdint 全 N1/cstddef/umbrella 分类与替代写法汇总、库 0 改动）；B-10/B-11/B-13/B-16/B-18 的 1.1.11 注记在 B-19 与 §18.1/§18.3 记录（历史行正文不改写，保持 1.1.10 快照可回溯）。
- **§8**：新增 1.1.11 核对清单条目。
- **新增 §18**：18.1 cstddef（10→9；N1 8/N2 1/N3 1 删；`max_align_t` 口径拆分、`byte` 补 `NEG-STD: c++14`、`nullptr_t` N2）；18.2 cstdint（12→12；全 N1；注释补依据、断言未改、宿主 std 12/12 对拍）；18.3 umbrella/version（18→17；N1 14/N2 3/N3 1 删；逐条映射）；18.4 验证与未执行声明。
- **契约对账**：`python3 tools/check_contract_refs.py --repo . --module cxx14` → **5/5 PASS**（契约文件 1、A/B 接口契约行 18 条、契约标记 173 个/41 文件、无幽灵标记）。

## 7. 负向计数与验证（真实执行，2026-12-24，工作树 `/home/wpx/桌面/tmp/cxx14-111-base`）

| 项 | 命令 | 结果 | 日志 |
|---|---|---|---|
| 负向（g++ 15.2.0） | `python3 tools/run_negative_tests.py --repo . --module cxx14 --cxx g++` | **28/28 PASS，FAIL 0**（cxx14 池 28；含 `neg_version_*` 4 条保留） | `/tmp/w118b7-10/logs/neg_cxx14_gpp_1111.log` |
| 负向（clang++ 22.1.2） | `python3 tools/run_negative_tests.py --repo . --module cxx14 --cxx clang++` | **28/28 PASS，FAIL 0** | `/tmp/w118b7-10/logs/neg_cxx14_clang_1111.log` |
| 契约 | `python3 tools/check_contract_refs.py --repo . --module cxx14` | **5/5 PASS**（A/B 18 行；173 标记/41 文件；无幽灵） | 终端输出 |
| 纯度 | `python3 tools/test_purity.py --repo . --module cxx14 --gate` | **16/16 PASS**（R1–R16 全 0；负向 28 个、gtest TU 31、辅助 29、helper 7，合计 95 源文件） | 终端输出 |
| 包含守卫 | `python3 tools/check_test_includes.py --repo .` | **PASS**（1601 条 cxx14 include，允许 21 头；0 条 detail include） | 终端输出 |
| `git diff --check` | `git diff --check -- docs/test-contract/cxx14.md tests/negative/cxx14/` | **rc=0**（无告警） | 终端输出 |
| ctest 回归 | `ctest --test-dir /tmp/w118b7-11-build -R '^cxx14_test_(unit_cxx14_|cxx14_cxx14_|cxx14_cstddef_|cxx14_cstdint_|regression_cxx14_)'` | **44/44 PASS**（`cxx14_module_cxx14` 31、`cxx14_public` 44、`cxx14_regression` 3、`cxx14_std14` 16；0.37 s） | `/tmp/w118b7-10/logs/ctest_cxx14_1111.log` |

- 改动统计：`tests/negative/cxx14/` 删除 `neg_version_function_not_noexcept.cpp`（-19 行）+ cstddef/cstdint 负向注释改动（task-271/272）；`docs/test-contract/cxx14.md` 314→357 行；`git diff --stat`（含他人 cstddef/cstdint 负向）：14 files changed, 140 insertions(+), 96 deletions(-)（其中本任务删除 1 文件、改契约 1 文件）。
- 未改：`include/**`、`tests/cxx14/**`、`tests/unit/**`、`CMakeLists.txt`、`version.hpp`；未 commit、未切分支、未 push。
- 未重跑其余模块 ctest（其他 worker 写域内改动中）；共享池 28 条仅本模块与 cstddef/cstdint 相关。

## 8. 跨模块 / 遗留

1. **正测仍锁 `!noexcept`（跨模块遗留）**：`tests/cxx14/umbrella/umbrella_cxx14_type_member_template_test.cpp:138` 有 `static_assert(!noexcept(::cxx14::smart_ptr_module_version()), ...)`（1.1.10 加入；不在 task-278 写域，未改）。负向 `neg_version_function_not_noexcept` 已删、契约已改“实现形状/释放”，但正测仍把当前未 `noexcept` 形态锁死；若 1.1.12 实施 `noexcept` P0，需同步放宽该正测断言（或本轮由 lead 决定是否在 1.1.11 预放宽）。已写入契约 §18.3/B-19 并回报 lead。
2. **版本 bump / 索引**：1.1.11 版本 bump（`version.hpp`、硬编码断言、API 快照）与 `docs/验证/1.1.11/README.md` 汇总由 lead/T1 收口；本任务未改 README/index。
3. **cstddef/cstdint 合并说明**：两模块报告 §6 增量已全部合入（§0 计数、§1 #18/#19、§4 表格删除/重编号、§7 B-19、§18.1/18.2）；cstdint 报告 §6 提到的“全仓 350 条”为笔误（1.1.10 基线 527），合并时未采用该数字，按 527 基线 + 各模块真实删除量由 lead 在索引汇总。
4. **负向总数**：本契约范围 30→28（-2）；全仓 527 基线与各模块删除量由 lead 汇总，不在本模块报告固化全仓总数。
5. **EOF 空行**：`git diff --check` 全仓其他文件（如 `algorithm.md`）可能存在 EOF 空行告警，lead 已说明统一清理，非本任务写域。

## 9. 结论与未执行声明

- **结论**：umbrella/version 18 条负向完成 N1/N2/N3 复核（N1 14 / N2 3 / N3 1）；N3 清零（删除 `neg_version_function_not_noexcept.cpp`，释放 `noexcept` 演进）；保留 17 条并补齐契约依据/替代写法；共享 `cxx14.md` 串行合并 cstddef/cstdint 增量并新增 §18/B-19；负向 28/28（g++/clang++）、契约 5/5、纯度 16/16、包含 PASS、ctest 44/44 全通过；库与正测 0 改动。
- **未执行声明**：MSVC/Win32/macOS/GCC 6.4/4.4–5.4 未实机；未重跑六机/三机矩阵；未打 tag `1.1.11`；未 bump `version.hpp`；未更新 `九机验证报告.md`；未更新 `docs/验证/1.1.11/README.md` 索引与根 README/CHANGELOG（lead/T1 收口）；未重跑全量 509 项 ctest（仅 cxx14/cstddef/cstdint/umbrella 相关 44 项及负向 28 条）；本报告为工作树快照，最终以 lead 提交与发布记录为准。
