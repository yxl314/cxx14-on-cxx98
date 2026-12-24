# 1.1.11 负向测试修订 · typeindex 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `typeindex`（`cxx14/typeindex/typeindex.hpp`） |
| 任务 | task-275（原 w118b-1，QUOTA 后由 lead 收口） |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5` |
| 参考 | C++14 N4140 `[type.index]`/`[type.index.hash]`/`[type.info]`/`[unord.hash]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/typeindex`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` |
| 结论 | 负向 **12 条 → 10 条**；N1 **10 条**、N2 **0 条**、**N3 2 条删除（清零）**；库/正测/CMake 零改动 |
| 改动 | 删 2 条 N3；保留 10 条仅补 `1.1.11 N1 依据` 注释；`docs/test-contract/typeindex.md` §0/§3/§7/§12；本报告 |
| 状态 | **完成**（已实测回填） |

## 0. 结论摘要

- 对 typeindex 全部 12 条负向逐条作 N1/N2/N3 判定（`docs/1.1.11计划书.md` §3）：**N1 = 10，N2 = 0，N3 = 2 删除**。
- **N3 删除（形状锁）**：`neg_typeindex_private_member_not_accessible.cpp`（锁 `_M_target` 私有访问形状）、`neg_typeindex_not_overaligned.cpp`（锁 `alignof/ABI` 非 over-aligned 形状）。二者不是 C++14 公开契约，按 1.1.11 规则删除并清零；其原 1.1.7/1.1.8 的接口面语义（非多态、TLS 无默认构造等）仍由保留负向、正测与历史报告承担。
- **N1 保留（10 条）**：`before`、`operator<<`、`raw_name`、默认构造（C1/C2/D1/D2）；非多态 `dynamic_cast`（1.1.7）；TLS 无默认构造（1.1.8）；花括号指针构造、两参构造、`hash<const type_index>` 主模板、volatile 成员调用（1.1.10）。
- **N2 = 0**：全部保留项均为 C++14 明确不提供/不合法、GCC 6.4 与宿主 std 同样拒绝，或直接 deleted/incomplete 行为；无 C++98 不可表达项。
- 负向空池：typeindex 不依赖共享 `tests/negative/cxx14/` 池；契约 A/B 30 行（A18/B8/C2/D2）不变。
- 库源码/正测/CMake 0 改动；`git diff --check` rc=0；仅动负向、契约与本报告。
- 说明：task-275 原 owner 在 QUOTA 中断前已完成 10 条注释/2 条删除；lead 接续完成契约、报告与验证。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止/不提供；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款/源码锚点 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达，或仅 C++11+ 设施且库明确不提供 | 保留；登记替代写法 |
| N3 | 旧契约/实现细节形状锁，不是标准要求 | 删除或改写 |

- `NEG-STD`：10 条保留项均带 `NEG-STD: c++14`（逐文件核对）；C++98 无负向项。
- 依据顺序：C++14 条款 → GCC 6.4 源码锚点/公开面 → 宿主 std 探针 → 真实编译诊断（措辞无关正则）。

## 2. 12 条分类总表

| # | 用例文件 | 原契约点 | 判定 | 依据 / 处理 |
|---|---|---|---|---|
| 1 | `neg_before_member_not_provided.cpp` | C1 | **N1** | `before` 是 `type_info` 成员（C++11 起弃用、C++20 移除），`type_index` 从未提供；GCC 6.4 `typeindex:52-105` 无；宿主 std 无；诊断 `no member named .before.`。保留 |
| 2 | `neg_operator_stream_not_provided.cpp` | C2 | **N1** | `[type.index]` 无 `operator<<`；GCC 6.4/宿主 std 同无；诊断 `no match for .operator<<` 等。保留 |
| 3 | `neg_raw_name_not_provided.cpp` | D1 | **N1** | `raw_name()` 为 libstdc++ `type_info` 扩展、非 `type_index` 成员；GCC 6.4/宿主 std 无；诊断 `no member named .raw_name.`。保留 |
| 4 | `neg_default_constructor_not_provided.cpp` | D2 | **N1** | `[type.index]` 仅 `type_index(const type_info&)`，无默认构造；GCC 6.4/宿主 std 同无；诊断 `no matching function` 等。保留 |
| 5 | `neg_typeindex_not_polymorphic.cpp` | 1.1.7 非多态 | **N1** | `[expr.dynamic.cast]/6` 源类型须多态；`type_index` 无虚函数；GCC 6.4 同；诊断 `not polymorphic`。保留 |
| 6 | `neg_typeindex_private_member_not_accessible.cpp` | 1.1.7 私有访问 | **N3 → 删除** | 锁唯一成员 `_M_target` 为 private 的实现形状；标准只约束公开成员函数，不规定成员名/访问形状；私有数据成员可从公开行为/封装面验证，不应作为标准负向。删 |
| 7 | `neg_typeindex_thread_local_no_default_ctor.cpp` | 1.1.8 TLS | **N1** | `thread_local` 不豁免无默认构造；GCC 6.4/宿主 std 同拒；诊断 `no matching function`/`no default constructor`。保留 |
| 8 | `neg_typeindex_not_overaligned.cpp` | 1.1.8 对齐 | **N3 → 删除** | 锁 `alignof(type_index) <= alignof(probe32)` 的实现/ABI 形状，且 `static_assert` 断言非标准强制；`type_index` 的自然对齐/尺寸属实现边界（B6，正测 parity 已覆盖）。删 |
| 9 | `neg_typeindex_brace_init_from_pointer.cpp` | 1.1.10 构造面 | **N1** | `type_index` 非聚合、无 `const type_info*` 构造；`{ &typeid(int) }` 无可行构造；GCC 6.4/宿主 std 同拒；诊断 `could not convert`/`no matching constructor`。保留 |
| 10 | `neg_typeindex_two_arg_constructor.cpp` | 1.1.10 构造面 | **N1** | `[type.index]` 仅单参构造，无两参/转接构造；GCC 6.4/宿主 std 同拒；诊断 `no matching function`。保留 |
| 11 | `neg_typeindex_hash_const_not_default_constructible.cpp` | 1.1.10 B8 | **N1** | `[type.index.hash]` 仅特化 `hash<type_index>`；`hash<const type_index>` 落主模板，默认构造 deleted/无 `operator()`；GCC 6.4 主模板前向声明/宿主 std deleted，两实现均不可用；诊断 `deleted function`/`implicitly-deleted`。保留 |
| 12 | `neg_typeindex_volatile_member_not_callable.cpp` | 1.1.10 cv 限定 | **N1** | `name()`/`hash_code()` 为 const 非 volatile；`[dcl.type.cv]` 下 volatile 对象不可调用；GCC 6.4 同；诊断 `discards qualifiers`/`not marked volatile`。保留 |

小计：12 = N1 10（#1–#5、#7、#9–#12）+ N3 2（#6、#8）；N2 0。删除后 10 条全部 N1；目录分布：`tests/negative/typeindex/` 10 条（无共享池）。

## 3. N3 删除清单

| 文件 | 处置 | 理由 | 契约同步 |
|---|---|---|---|
| `tests/negative/typeindex/neg_typeindex_private_member_not_accessible.cpp` | **删除** | 锁 `_M_target` 成员名及 private 访问形状；标准 `[type.index]` 不规定数据成员名/访问控制形状，属 1.1.7 实现边界证据（报告）；不能作为 C++14 负向。 | §3 删原 #6；§0/§3/§7 计数 12→10；§12 记录 |
| `tests/negative/typeindex/neg_typeindex_not_overaligned.cpp` | **删除** | 锁 `alignof/尺寸` 非 over-aligned 的实现形状；标准不要求 `type_index` 对齐上限/尺寸，属 ABI/B6 边界，正测 parity 保留；负向无独立标准依据。 | §3 删原 #8；§0/§3/§7 计数；§12 记录 |

无改写（N3 直接删除）；删后无幽灵 `CONTRACT:` 标记（该两文件无 A/B 标记；契约工具 5/5 PASS）。

## 4. 保留的 N1 清单与依据

| # | 文件 | C++14 条款 / 依据 | GCC 6.4 / 宿主 std 锚点 | 本轮诊断（g++ 15.2.0，`-std=c++14`；clang++ 同命中） |
|---|---|---|---|---|
| 1 | `neg_before_member_not_provided.cpp` | `[type.index]` 无 `before`；`before` 属 `type_info` 且 C++11 起弃用 | `typeindex:52-105` 无；宿主 std 无（探针 s01） | `no member named ‘before’ in ‘cxx14::type_index’` |
| 2 | `neg_operator_stream_not_provided.cpp` | `[type.index]` 无流输出运算符 | GCC 6.4/宿主 std 无（s03） | `no match for ‘operator<<’` |
| 3 | `neg_raw_name_not_provided.cpp` | `[type.info]` 仅 `name()`；`raw_name()` 为 libstdc++ 扩展 | GCC 6.4/宿主 std 无（s04） | `no member named ‘raw_name’` |
| 4 | `neg_default_constructor_not_provided.cpp` | `[type.index]` 仅 `type_index(const type_info&)` | `typeindex:52-55`；宿主 std 无（s02） | `no matching function for call to ‘type_index::type_index()’` |
| 5 | `neg_typeindex_not_polymorphic.cpp` | `[expr.dynamic.cast]/6` 源须多态；`[type.index]` 不要求虚函数 | 无虚函数（s05） | `source type is not polymorphic` |
| 6 | `neg_typeindex_thread_local_no_default_ctor.cpp` | `[type.index]` 无默认构造；`thread_local` 不豁免 | 同 #4（s07） | `no matching function`/`no default constructor` |
| 7 | `neg_typeindex_brace_init_from_pointer.cpp` | 仅 `const type_info&` 构造、非聚合；`[dcl.init.list]` 无可行构造 | 同 #4（s09） | `could not convert ‘{& typeid(int)}’`/`no matching constructor` |
| 8 | `neg_typeindex_two_arg_constructor.cpp` | 仅单参构造 | 同 #4（s10） | `no matching function for call` |
| 9 | `neg_typeindex_hash_const_not_default_constructible.cpp` | `[type.index.hash]` 仅特化 `hash<type_index>`；cv 落主模板 | `typeindex:98` 前置主模板；宿主 std 主模板 deleted（s11/s11b） | `use of deleted function`/`implicitly-deleted` |
| 10 | `neg_typeindex_volatile_member_not_callable.cpp` | `name()`/`hash_code()` 为 const 非 volatile；`[dcl.type.cv]` | `typeindex:88-95` 同；宿主 std 同（s12） | `passing ‘const volatile cxx14::type_index’ as ‘this’ argument discards qualifiers` |

- 标准文本核对来源：N4140 草案页 `[type.index]`、`[type.index.hash]`、`[type.info]`、`[unord.hash]`；`[expr.dynamic.cast]/6`、`[dcl.type.cv]` 为 C++14 常规条款（1.1.7/1.1.8/1.1.10 报告同口径）。
- 所有保留项均有 C++14 条款或 "标准仅规定该公开面、不提供扩展名" 的 N1 依据；无 N2。

## 5. N2 登记与替代写法

无。typeindex 负向不涉及 C++98 不可表达的 C++11/14 设施（TLS 负向在 C++14 档运行，`thread_local` 与默认构造均为 C++14 可观察）；无共享 `cxx14.md` 池条目。

## 6. 契约更新

`docs/test-contract/typeindex.md` 已同步：

1. **§0 测试目录**：`tests/negative/typeindex/` 12 条 → **10 条**（4 C++98 + 6 C++14 = 1.1.7 非多态 1 + 1.1.8 TLS 1 + 1.1.10 4；N3 删 private/over-aligned 2 条）。
2. **§0 完成状态**：新增 1.1.11 负向修订轮摘要（10/10 PASS，库/正测/CMake 0 改动）；1.1.10 及历史状态保留。
3. **§3**：标题 12→10、结果 12/12→10/10；删除原 #6 private、#8 over-aligned 行；其余行重编号 #1–#10（原 #1–#5、#7、#9–#12）；说明更新为 1.1.11 分类。
4. **§7**：负向核对 12/12→10/10，注明 N3 删除与保留构成；其余历史行保留。
5. **§12（新增）**：「1.1.11 负向测试修订章节（lead，task-275）」：口径/分类、改动清单、验证证据、未执行声明。
6. **A/B 契约面**：A18/B8/C2/D2 共 30 行、§1 证据列、`// CONTRACT:` 标记均未改；`check_contract_refs.py --module typeindex` 5/5 PASS。

## 7. 负向计数与验证（真实执行）

环境：`/home/wpx/桌面/tmp/cxx14-111-base`（`ver1111/integration`，baseline `40de7fe5`）；g++ `15.2.0-16ubuntu1`、clang++ `22.1.2 (1ubuntu1)`。命令在本机直接执行（该时段无并行重编译）。

| 项 | 命令 | 真实结果 |
|---|---|---|
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx g++` | **10 项，PASS 10，FAIL 0**（A 0/C 0/B 0），rc=0 |
| 负向（clang++） | `python3 tools/run_negative_tests.py --repo . --module typeindex --cxx clang++` | **10 项，PASS 10，FAIL 0**，rc=0 |
| 契约覆盖 | `python3 tools/check_contract_refs.py --repo . --module typeindex` | **5/5 PASS**（A/B 30 行；标记/文件按工具输出） |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module typeindex --gate` | **16/16 PASS**（R1–R16 全 0） |
| ctest typeindex | `ctest --test-dir /home/wpx/桌面/tmp/cxx14-1111-build-w118b-3 -R typeindex --output-on-failure` | **11/11 PASS**（unit 6 + cxx14 5；0.09 s；复用 w118b-3 独立 1029 目标构建，正测/库未改） |
| 空白 | `git diff --check` | rc=0 |
| 改动范围 | `git diff --stat -- include tests/unit tests/cxx14 tests/integration tests/CMakeLists.txt` | 空（仅负向/契约/报告） |

- 负向 10/10 ×2 编译器、契约 5/5、purity 16/16 均 rc=0；10 条均 `NEG-STD: c++14`，逐条诊断命中 `NEG-EXPECT`。
- ctest 11/11 证明保留正测未回退（库/正测/CMake 0 改动；构建为 w118b-3 的全量 1029 目标树，1.1.11 期间只改负向/契约/报告）。

## 8. 跨模块登记 / 遗留

- **README 回填**：`docs/验证/1.1.11/README.md` typeindex 行由 lead 回填（状态/10 条/N1 10/N2 0/N3 2 删/报告链接）；本报告不改 README。
- **负向全仓回归**：本模块 10/10 已过；全仓负向与三机 8 配置由 lead 在 1.1.11 集成验证统一执行。
- **原 owner 中断**：w118b-1 在 QUOTA 前已完成 10 条注释与 2 条 N3 删除；lead 接续契约/报告/验证；无未落盘改动。
- **N3 语义去向**：私有访问/非 over-aligned 的接口面证据保留在 1.1.7/1.1.8 正测/报告（A/B 契约面），不再作为 C++14 负向；不影响 1.1.10/1.1.8 结论。
- 未发现本应支持的 C++14 接口被负向误锁：全部保留项均为不提供/不合法面；`hash<const type_index>` 为 B8 主模板边界，正确行为是编译失败。

## 9. 未执行声明

- 未执行三机 8 配置严格验证（发布前由 lead 统一执行）；未 bump 版本、未 commit/push/tag；未改 `include/`、`tests/unit/**`、`tests/cxx14/**`、`tests/integration/**`、`tests/CMakeLists.txt`、其它模块契约或根文档。
- 未重跑本机全仓 ctest（仅 `ctest -R typeindex` 11/11 复用既有构建）；未重跑全仓负向（仅 `--module typeindex` 10 条 ×2）。
- 未执行覆盖率门禁（1.1.11 为负向修订，无库/正测改动）；未更新 `九机验证报告.md`。
