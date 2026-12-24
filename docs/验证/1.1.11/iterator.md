# 1.1.11 负向测试修订 · iterator 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `iterator`（`include/cxx14/iterator/iterator.hpp`，2250 行；公开头 1 个，`detail/iterator/**` 内部辅助） |
| 任务 | task-264 |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5`；工作树 `/home/wpx/桌面/tmp/cxx14-111-base` |
| 参考 | C++14 N4140（`[iterator]` 24：`[iterator.tags]`、`[iterator.traits]`、`[iterator.operations]`、`[reverse.iterator]`、`[istream.iterator]`、`[iterator.range]`）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/`（`stl_iterator_base_types.h`、`stl_iterator_base_funcs.h`、`stl_iterator.h`、`stream_iterator.h`、`streambuf_iterator.h`、`range_access.h`）；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 仅作标准强制可观察语义补充；lead 裁定 m05980 |
| 结论 | 负向 **17 条 → 14 条**；**N1 13 条、N2 1 条、N3 0 条（清零）**；删 3 条 N3（原 #1 `neg_iterator_base_not_provided.cpp` D 政策释放、原 #7 `neg_iterator_detail_not_exported.cpp` 内部名、原 #11 `neg_iterator_stream_private_member_access.cpp` 私有访问形状）；**无新增负向**；库源码/正测/CMake 零改动 |
| 改动 | `tests/negative/iterator/` 17→14（删 3；保留 14 条仅补 N1/N2 依据注释及头部说明，`NEG-STD`/`NEG-EXPECT`/`NEG-LINE` 语义不变）；`docs/test-contract/iterator.md` 476→**508 行**（§0/§1/§3/§6/§7/§12–§15 注记 + 新增 §16）；本报告；**未改** `docs/验证/1.1.11/README.md`（lead/README 维护者回填） |
| 状态 | **完成**（实测回填；共享 `docs/test-contract/cxx14.md` 无本模块增量） |

## 0. 结论摘要

- 按 `docs/1.1.11计划书.md` §3、`接口属性审查范围.md` §8 与 lead 裁定（m05980），对 1.1.10 基线 17 条负向逐条判定：**N1 13 / N2 1 / N3 0**。
- **N3 清零（删 3 条）**：
  - 原 #1 `neg_iterator_base_not_provided.cpp`：锁定 `cxx14::iterator` 基类未提供。C++14 下 `std::iterator` 仍是标准设施（24.4.1；C++17 才弃用、C++20 移除；GCC 6.4 `bits/stl_iterator_base_types.h:118` 仍提供），本库按 P6 红线不实现不转发属 **D 政策**，不是“C++14 明确禁止”的 N1；与 algorithm `random_shuffle` 同口径，按 lead 裁定 **N3 释放**：删除该负向，**D 行 #5 保留、不升 N1**，1.1.12 不实现（如需实现另议）。替代写法：手写五件套 typedef，或继承 `std::iterator`（C++14 可用、C++17 起废弃）。
  - 原 #7 `neg_iterator_detail_not_exported.cpp`：锁定 `cxx14::detail::iterator` 内部名不存在——内部实现细节/非公开 API（R1/R14 口径），不是 C++14 公开语义，N3 删除；公开面收缩事实在契约 §12 与 `docs/验证/1.1.10/iterator.md` 保留。
  - 原 #11 `neg_iterator_stream_private_member_access.cpp`：锁定 `istream_iterator::_M_stream` 私有——访问控制实现形状，非公开契约；公开可观察流语义仍由正测与 over-aligned 流约束负向（新 #9/#10）锁定，N3 删除。
- **N1 保留 13 条**：C++17 新名（`cxx14::size`）、`iterator_traits` 缺 typedef 硬错误、代理引用 `operator->` 取临时地址、成员-only range 缺 `end`、非虚 `base()` 标 `override`、protected `current` 外部访问（C++98/C++14 两条）、over-aligned 流约束（删除拷贝/无 `operator>>`）、`advance(it)` 无默认实参、全局 `std` 名泄漏、按值返回不完整类型不可求值（`begin`/`rbegin` 两条）；均补标准条款 + GCC 6.4 锚点 + std 对拍，逐条见 §3 与契约 §3。
- **N2 保留 1 条**：`neg_initializer_list_range_not_provided.cpp`（原 #5，新 #4）：C++14 合法 `initializer_list` 重载在 C++98 不可表达/未提供；登记 C 类 #34 + 替代写法（数组/容器迭代器，或 C++14 宿主 `std::begin({...})`）；`NEG-STD: c++98`。
- **库源码零改动**（`git diff -- include/cxx14/iterator include/cxx14/detail/iterator` 为空；`iterator.hpp` 仍 2250 行）；未发现“本应支持的 C++14 接口被负向误锁”的实现缺陷，故不触 1.1.11 的库修复分支。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | 标准/实现边界**明确拒绝**：C++14 std 与 GCC 6.4 同样 ill-formed/no matching/deleted，或 C++17 新名在 C++14 明确不提供 | 保留；补 C++14 条款/锚点/真实诊断与替代写法 |
| N2 | C++14 合法但 C++98 不可表达（或仅 C++11+ 标准设施且库明确不提供） | 保留；登记 B/C 行并写清替代写法 + `NEG-STD: c++98` |
| N3 | 锁定内部实现名/访问形状，或锁定“本应支持的 C++14 合法接口/ D 政策不提供” | 删除或改写；本轮 N3 清零 |

- `NEG-STD` 计数：**12 条 `// NEG-STD: c++14` + 2 条 `// NEG-STD: c++98`**（N2 `initializer_list` 与 C++98 档 `neg_iterator_reverse_current_external_access.cpp`）。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点 → 宿主 `std::`（标准强制可观察语义）与真实诊断；`std::` 对拍不把实现定义值当标准要求。
- 负向文件必须真实编译失败，不得以放宽 `NEG-EXPECT` 或删正测断言换通过；本轮仅删 3 条 N3，其余 14 条未改 `NEG-EXPECT`/`NEG-LINE`/断言行，仅补依据注释；两编译器实跑 14/14。

## 2. 17 条分类总表（1.1.10 基线 → 1.1.11）

| 原 # | 负向文件（`tests/negative/iterator/`） | 1.1.10 所锁内容 | 分类 | 处置 | 修订后 # |
|---|---|---|---|---|---|
| 1 | `neg_iterator_base_not_provided.cpp` | `cxx14::iterator` 基类未提供（D 政策） | **N3** | **删**（C++14 仍有 `std::iterator`；D 政策释放，D 行 #5 保留） | — |
| 2 | `neg_range_access_size_not_provided.cpp` | C++17 `cxx14::size` 不提供 | N1 | 保留（补依据） | 1 |
| 3 | `neg_iterator_traits_missing_typedef.cpp` | 缺 `pointer` 等 typedef 时 `iterator_traits` 硬错误 | N1 | 保留（补依据） | 2 |
| 4 | `neg_reverse_iterator_proxy_arrow.cpp` | 代理引用 + 自定义 `operator->` 时 `&(operator*())` 取临时地址失败 | N1 | 保留（补依据） | 3 |
| 5 | `neg_initializer_list_range_not_provided.cpp` | C++98 无 `initializer_list`，8 个 range 重载未提供 | **N2** | 保留（补依据；`NEG-STD: c++98`） | 4 |
| 6 | `neg_range_access_member_only_range.cpp` | 成员-only range 缺 `end` → `cxx14::end` 无匹配 | N1 | 保留（补依据） | 5 |
| 7 | `neg_iterator_detail_not_exported.cpp` | `cxx14::detail::iterator` 内部名不存在 | **N3** | **删**（内部实现细节） | — |
| 8 | `neg_iterator_override_nonvirtual_base.cpp` | 对非虚 `base()` 标 `override` 必须失败 | N1 | 保留（补依据） | 6 |
| 9 | `neg_iterator_reverse_current_external_access.cpp` | 外部访问 protected `current`（C++98 档） | N1 | 保留（补依据；`NEG-STD: c++98`） | 7 |
| 10 | `neg_iterator_reverse_current_external_access_cxx14.cpp` | 外部访问 protected `current`（C++14 档） | N1 | 保留（补依据） | 8 |
| 11 | `neg_iterator_stream_private_member_access.cpp` | `istream_iterator::_M_stream` 私有 | **N3** | **删**（访问控制实现形状） | — |
| 12 | `neg_iterator_overaligned_stream_deleted_copy.cpp` | over-aligned 字面类型删除拷贝 → `istream_iterator` 构造失败 | N1 | 保留（补依据） | 9 |
| 13 | `neg_iterator_overaligned_stream_missing_extract.cpp` | over-aligned 字面类型无 `operator>>` → 流构造失败 | N1 | 保留（补依据） | 10 |
| 14 | `neg_iterator_advance_requires_count.cpp` | `advance(it)` 无默认实参 → 单参调用失败 | N1 | 保留（补依据） | 11 |
| 15 | `neg_iterator_global_std_leak.cpp` | 非限定 `iterator_traits` 不泄漏到全局 | N1 | 保留（补依据） | 12 |
| 16 | `neg_range_access_member_incomplete_begin.cpp` | 成员 `begin()` 按值返回不完整类型 → 不可求值 | N1 | 保留（补依据） | 13 |
| 17 | `neg_range_access_member_incomplete_rbegin.cpp` | 成员 `rbegin()` 按值返回不完整类型 → 不可求值 | N1 | 保留（补依据） | 14 |

旧 → 新映射：原 2/3/4/5/6 → 1/2/3/4/5；原 8/9/10 → 6/7/8；原 12/13 → 9/10；原 14/15 → 11/12；原 16/17 → 13/14；原 1/7/11 删除。

## 3. N3 删除清单

| 原 # | 文件 | 原锁定 | 删除理由 | 契约处置 |
|---|---|---|---|---|
| 1 | `tests/negative/iterator/neg_iterator_base_not_provided.cpp` | `cxx14::iterator` 基类未提供 | C++14 下 `std::iterator` 仍为合法标准设施（[iterator.tags] 24.4.1；C++17 弃用/C++20 移除；GCC 6.4 `bits/stl_iterator_base_types.h:118` 仍提供）；本库按 P6 红线“不实现不转发”属 **D 政策**，非 C++14 明确禁止 → 按 lead 裁定（m05980）与 `random_shuffle` 同口径 N3 释放 | D 行 #5 **保留并注明**“1.1.11 取消负向锁定（N3 释放），P6 政策不转发；不升 N1；1.1.12 不实现（如需实现另议）”；替代写法见 §16.3 |
| 7 | `tests/negative/iterator/neg_iterator_detail_not_exported.cpp` | `cxx14::detail::iterator` 内部名不存在 | 内部实现细节/非公开 API，不是 C++14 公开语义；R1/R14 口径不锁定内部名（公开面收缩事实保留在契约 §12 与 1.1.10 报告） | §12 注记保留并注明原负向已删；§6-4/§6-13 内部名说明不变 |
| 11 | `tests/negative/iterator/neg_iterator_stream_private_member_access.cpp` | `istream_iterator::_M_stream` 私有（外部访问失败） | 访问控制/命名属实现形状，非公开契约；公开可观察的流语义由正测与 over-aligned 约束负向（新 #9/#10）覆盖 | 1.1.7 §12 注记保留并注明原负向已删；替代写法：外部不得依赖私有名 |

- 未新增负向（17→14，仅删 3）；未改写为 N1 的条目（原 #1 不作 N1，D 政策面保留 D 行）。

## 4. 保留的 N1 清单与 C++14 依据

| 新 # | 文件 | 标准/GCC 6.4 依据 | 真实诊断（两编译器） |
|---|---|---|---|
| 1 | `neg_range_access_size_not_provided.cpp` | C++17 新增 `size/empty/data`，C++14 无该名；`[iterator.range]` | `'size' is not a member of 'cxx14'` |
| 2 | `neg_iterator_traits_missing_typedef.cpp` | `[iterator.traits]/1` 要求五件套；GCC 6.4 取 `::pointer` 同样硬错误 | `no type named 'iterator_category' in 'struct SparseIter'` |
| 3 | `neg_reverse_iterator_proxy_arrow.cpp` | `[reverse.iterator]`：`&(operator*())`；GCC 6.4 报 `taking address of rvalue`（DR2188 前） | `cannot bind non-const lvalue reference ... to an rvalue` |
| 5 | `neg_range_access_member_only_range.cpp` | `[iterator.range]`；成员-only range 缺 `end` 时 std/GCC 6.4 同 `no matching function` | `no matching function for call to 'end(BeginOnlyRange&)'` |
| 6 | `neg_iterator_override_nonvirtual_base.cpp` | `[class.virtual]/4`、`[dcl.override]`；对非虚虚函数标 `override` 强制失败 | `marked 'override', but does not override` |
| 7 | `neg_iterator_reverse_current_external_access.cpp` | `[reverse.iterator]`、`[class.access.base]`；`current` 为 protected（GCC 6.4 `bits/stl_iterator.h:97`） | `protected member ... is protected within this context`（C++98 档） |
| 8 | `neg_iterator_reverse_current_external_access_cxx14.cpp` | 同上（C++14 档） | `is protected within this context` |
| 9 | `neg_iterator_overaligned_stream_deleted_copy.cpp` | `[istream.iterator]` 24.6.1（`T` 须可拷贝）；GCC 6.4 同类硬错误 | `use of deleted function` |
| 10 | `neg_iterator_overaligned_stream_missing_extract.cpp` | `[istream.iterator]` 24.6.1（`T` 须可 `operator>>`）；GCC 6.4 同类硬错误 | `no match for 'operator>>'` |
| 11 | `neg_iterator_advance_requires_count.cpp` | `[iterator.operations]` 24.4/1；GCC 6.4 `bits/stl_iterator_base_funcs.h:194` 无默认实参 | `no matching function for call to 'advance(int*&)'` |
| 12 | `neg_iterator_global_std_leak.cpp` | `[basic.lookup.qual]`/`[basic.lookup.unqual]`；仅指定 `using ::std::size_t/ptrdiff_t` 引入 `cxx14` | `was not declared in this scope` |
| 13 | `neg_range_access_member_incomplete_begin.cpp` | `[iterator.range]`、对象完整性；GCC 6.4 同样不可求值 | `invalid use of incomplete type`（`__range_begin_result`） |
| 14 | `neg_range_access_member_incomplete_rbegin.cpp` | 同上（`rbegin()` 对称） | `invalid use of incomplete type ... __range_rbegin_result` |

- 以上 13 条均保留原 `NEG-STD: c++14`（新 #7 为 `c++98` 档特例）与 `NEG-EXPECT`/`NEG-LINE`；只追加头部依据注释（标准条款 + GCC 6.4 锚点 + std 对拍），未放宽/收紧断言语义。
- 负向覆盖的契约行：`#5`（D 政策）、`#6`、`#8`、`#14`、`#23/#24`、`#33`、`#34`（N2）、`#42`、`#43`、`#45`、`#46`；替代写法写入契约 §3 各行与 §16.3。

## 5. N2 登记与替代写法

| 新 # | 文件 | C++14 依据 | N2 原因 | 替代写法 | 契约登记 |
|---|---|---|---|---|---|
| 4 | `neg_initializer_list_range_not_provided.cpp` | `[iterator.range]` 的 `initializer_list` 重载（C++11+；GCC 6.4 C++11+ 提供） | C++98 无 `initializer_list` 类型/花括号实参，8 个重载在 C++98 档不可提供 | 数组/容器迭代器（C++98 可写）；C++14 可用宿主 `std::begin({...})` | C 类 #34；`NEG-STD: c++98` |

- 其余 N2/政策面：`iterator` 基类为 D 政策（不提供，见 §3），不对应负向；`iterator_traits` 主模板 DR2408 SFINAE 边界为既有 B（§6-4），保持不回归。

## 6. 契约更新

本模块契约 `docs/test-contract/iterator.md` 直接更新（476 → **508 行**；共享 `docs/test-contract/cxx14.md` **无本模块增量**，未改）：

- **§0 模块概览**：测试目录负向 `15→14 条（N1 13 / N2 1 / N3 0）`，重排与 N3 删除说明；完成状态追加 1.1.11 负向测试修订复核（task-264，负向 17→14、N3 清零、12 条 `NEG-STD: c++14` + 2 条 `c++98`、库源码零改动、契约行不变）；A/B/C/D 计数说明负向分类；契约行仍 46（A 40/B 3/C 2/D 1）。
- **§1 契约表**：#5 D 行边界改写为 **N3 释放**（D 行保留、不升 N1、1.1.12 不实现、替代写法）；#6 负向编号 #2；#14 代理箭头负向 #3；#33 负向 #1；#34 负向 #4（N2）；#42 负向 #11；#43 负向 #12；#46 负向 #7/#8 与 #2；1.1.10/1.1.9/1.1.8 复核注的负向编号同步重排。
- **§3 负向测试清单**：整表替换为 **14 条**（N1 13 / N2 1 / N3 0；含文件、标准依据、锁定内容、替代写法、编译结果与运行计数）；头部说明 17→14 映射与 lead 裁定。
- **§6 已知差异/边界**：负向编号同步（#2、#3、#5、#11/#12、#13/#14、#16 行等）。
- **§7 验收核对清单**：负向 15/15→14/14 行更新（1.1.11 重分类：N1 13 / N2 1 / N3 0；删 3 N3；旧→新映射）；1.1.10 行注记“负向 17/17 当时基线；1.1.11 复核后 14/14”。
- **§12–§15（历史 1.1.6–1.1.10 章节）**：负向编号/计数加 1.1.11 注记（历史快照不篡改；原 #1/#7/#11 删除/重排说明），如 §§12 访问控制注、§14.2 负向 13→15 条、§15.1/§15.2/§15.4。
- **新增 §16（1.1.11 负向测试修订复核）**：口径与 lead 裁定、17→14 分类结果与映射、负向文本修订、真实验证、未执行声明。
- 契约对账：`python3 tools/check_contract_refs.py --repo . --module iterator` → **5/5 PASS**（A/B 接口契约行 43 条：A 40 / B 3；B 边界行 0；契约标记 208 个 / 18 文件；无幽灵标记）。

## 7. 负向计数与验证（真实执行）

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（分支 `ver1111/integration`，基线 `40de7fe5`；工作树同时含其他 1.1.11 worker 改动）；g++ `15.2.0-16ubuntu1`、clang++ `22.1.2 (1ubuntu1)`；cmake 4.2.3 / ninja 1.13.2。构建与日志目录 `/home/wpx/桌面/tmp/cxx14-1111-build-w118b6/`（`neg_gcc.log`、`neg_clang.log`、`contract.log`、`strict/strict_log.txt`、`gates.log`、`final_gates.log`、`build_check.log`、`ctest.log`）。

| 项 | 命令 | 真实结果 | 日志 |
|---|---|---|---|
| 负向（iterator 14 条，g++） | `python3 tools/run_negative_tests.py --repo . --module iterator --cxx g++` | **14 项，PASS 14，FAIL 0**（rc=0） | `neg_gcc.log` |
| 负向（iterator 14 条，clang++） | `... --module iterator --cxx clang++` | **14 项，PASS 14，FAIL 0**（rc=0） | `neg_clang.log` |
| 契约覆盖 | `python3 tools/check_contract_refs.py --repo . --module iterator` | **5/5 PASS**（A/B 43 行、B 边界 0、标记 208/18 文件），rc=0 | `contract.log` |
| 严格档直编（两编译器） | `strict_run.sh`：C++14 TU `-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests -isystem third_party/googletest/include` + googletest 静态库；C++98 unit 同严格档 `-std=c++98` | **56/56 目标 PASS**（cxx14 10 TU/34 TEST、unit 16 TU/82 TEST、regression 2 TU/6 TEST × 两编译器），`warn_logs=0`；`STRICT_SUMMARY runs=56 pass=56 fail=0` | `strict/strict_log.txt` |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module iterator --gate` | **16/16 PASS**（A 0/C 0/B 0） | `final_gates.log` |
| 测试包含粒度 | `python3 tools/check_test_includes.py --repo .` | **PASS**（1615 条 cxx14 include，允许 21 头；0 细粒度/detail） | `final_gates.log` |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=1280 derived=68 self=1212 bad=0` | `final_gates.log` |
| 平台守卫 | `python3 tools/platform_guard.py --repo . --gate` | **10/10 PASS** | `final_gates.log` |
| 分层守卫 | `python3 tools/layer_guard.py --repo .` | **PASS**（头文件 162、违规 0、悬空 0） | `final_gates.log` |
| 布局守卫 | `python3 tools/check_layout.py --repo .` | 合规（伞头→模块聚合→细头/detail 两级公开面） | `final_gates.log` |
| 独立 ctest | `/home/wpx/桌面/tmp/cxx14-1111-build-w118b6`：`ctest -L cxx14_module_iterator -j2` | **28/28 PASS**（100% tests passed, 0 failed out of 28；cxx14 10 + unit 16 + regression 2） | `ctest.log` |
| 空白检查 | `git diff --check -- docs/test-contract/iterator.md tests/negative/iterator/` | rc=0 | — |

- 负向文件计数：`tests/negative/iterator/` 14 文件（12 条 `NEG-STD: c++14` + 2 条 `NEG-STD: c++98`）；1.1.10 基线 17。
- 库源码/正测零改动：`git diff --stat -- include/cxx14/iterator include/cxx14/detail/iterator` 为空；`include/cxx14/iterator/iterator.hpp` 仍 2250 行；正测（cxx14 10 TU/34 TEST、unit 16 TU/82 TEST、regression 2 TU/6 TEST）未改。
- 说明：`strict_run.sh` 的 56/56 为负向删除前的同工作树正测结果（正测未变）；本轮仅负向文件/契约/报告变更，`ctest` 于删除后复跑 28/28。

## 8. 跨模块登记 / 遗留

- **无共享契约增量**：`docs/test-contract/cxx14.md` 未改、无需合并；本任务仅 `tests/negative/iterator/`、`docs/test-contract/iterator.md`、本报告。
- **README 索引待回填**：`docs/验证/1.1.11/README.md` 中 iterator 行（负向基线 17→14、N1 13/N2 1/N3 0、删 3 N3、报告链接）与汇总计数需 lead/README 维护者按本报告回填（写域未含 README，未改）。
- **D 政策保留面**：`cxx14::iterator` 基类仍不提供（契约 #5 D；P6 红线）；1.1.12 不实现，如需实现另议；替代写法见 §16.3。`iterator_traits` DR2408 SFINAE 边界（#6 B）、`istream_iterator` 拷贝构造差异（1.1.6 B）保持不回归。
- **跨 worker 观察（非本模块写域）**：`git diff --check` 全仓提示 `docs/test-contract/algorithm.md:580: new blank line at EOF`（本轮未改该文件；属并发 worker 文件）；本模块文件 `git diff --check` rc=0。
- **`check_doc_refs.py` 工具不存在**（`tools/` 无此脚本，未执行）；`docs/验证/1.1.11/README.md`、`docs/验证/README.md`、`CHANGELOG.md` 与三机报告不在本任务写域。
- **未发现跨模块 P0/P1**：本轮不涉及 `include/`、`src/`、正测、CMake/profile 或其它模块文件；`docs/验证/1.1.10/iterator.md` 历史报告保持发布快照，1.1.11 修订记录在本报告与契约 §16。

## 9. 未执行声明

- 未执行三机严格验证（Win11/MSVC、macOS clang、CentOS 6 GCC 4.8；lead 统一执行）；未执行 GCC 6.4 实机编译/运行（仅源码对照 + 宿主编译器编 GCC 6.4 头探针，结论引用 1.1.10 既有探针）；未 bump 版本号、未打 tag、未 commit/切分支/push。
- 未执行全仓负向运行器（仅 `--module iterator` 14 条）；未执行全仓 ctest 与多标准头矩阵、i386 `-m32` ABI 探针（本轮库源码/正测零改动，1.1.10 已记录的头矩阵 10/10、i386/64 探针 4/4 未重跑）；独立 ctest 仅 `cxx14_module_iterator` 标签 28/28。
- 未运行 `tools/coverage_report.py --module iterator --gate`（本轮未新增/删除契约行与正测；覆盖率口径以 1.1.10 报告为准）。
- 未改 `docs/验证/1.1.11/README.md`、`docs/验证/README.md`、`CHANGELOG.md`、共享 `docs/test-contract/cxx14.md`、`docs/验证/1.1.10/` 历史报告与任何 `include/`/`src/`/`tests/cxx14/`/`tests/unit/`/`tests/regression/`/CMake 文件。
- 未对原 #1/#7/#11 重新引入负向（按 N3 释放/删除）；未新增负向文件；未新增宿主 `std::` 探针文件（探针为一次性命令执行，结论已写入契约 §16 与本报告，不入库）。
