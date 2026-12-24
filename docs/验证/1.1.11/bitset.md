# 1.1.11 负向测试修订 · bitset 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类） |
| 模块 | `bitset`（`include/cxx14/bitset/bitset.hpp`，1494 行；公开单头） |
| 任务 | task-270（owner w118b-5） |
| 分支 / 基线 | `ver1111/integration`，1.1.10 发布后基线 `40de7fe5`；工作树 `/home/wpx/桌面/tmp/cxx14-111-base` |
| 参考 | C++14 N4140（`[template.bitset]` 20.6、`[bitset.cons]`、`[bitset.members]`、`[bitset.reference]`、`[bitset.operators]`、`[member.functions]/1`、`[expr.dynamic.cast]/6`、`[dcl.init.aggr]/1`、`[dcl.init]/17`、`[over.match.copy]`）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bitset`（唯一实现基准）；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 仅作标准强制语义补充对照 |
| 结论 | 负向 **14 条 → 8 条**；**N1 = 8、N2 = 0、N3 = 6（N3 清零）**；删除 6 条实现形状/内部细节 N3（旧 #6/#7/#8/#10/#13/#14），保留 8 条 N1 并补 C++14 条款/GCC 6.4 锚点/宿主诊断（旧 #1–#5/#9/#11/#12 → 现行 #1–#8）；**库实现与既有正测零改动**；未发现被负向误锁的 C++14 合法接口 |
| 改动 | `tests/negative/bitset/` 14→8（删 6、8 条补依据/`NEG-STD: c++14`；无新增/改写）；`docs/test-contract/bitset.md`（547→603 行；§0/§1.2 B1/§3/§7 #12/#13/§8/§15/新增 §16）；本报告；**未改** `docs/验证/1.1.11/README.md`（由 lead/README 维护者回填）、未改共享 `docs/test-contract/cxx14.md`（无本模块增量） |
| 状态 | **完成**（2026-12-24，实测回填；task-270 complete） |

## 0. 结论摘要

- 按 `docs/1.1.11计划书.md` §3 与 `docs/验证/1.1.11/README.md` 口径，对 1.1.10 基线 14 条负向逐条作 N1/N2/N3 判定：**N1 = 8 条（原 8 条保留并补依据）、N2 = 0 条、N3 = 6 条（全部删除）**。
- **N3 清零（删 6 条）**：
  - 对齐/布局形状 3 条：旧 #6 `neg_bitset_align_not_weaker_than_word.cpp`、#7 `neg_bitset_not_overaligned.cpp`、#8 `neg_bitset_reference_align_not_weaker_than_pointer.cpp`。`bitset` 内存布局/对齐属实现定义（标准不规定），本工程锁 GCC 6.4 形状（§1.2 B1），已由既有正测 `bitset_cxx14_align_attr_tls_test.cpp`（`LayoutAndAlignmentMatchGcc64Baseline`、`ReferenceAndHashLayoutFollowGcc64Baseline`、`AlignasAlignedStorageAndOperatorNewKeepAlignment`）与 `PublicTypeTraitsFollowGcc64Baseline` 承担；负向静态断言锁的是实现假设而非 C++14 可观察语义，故删。
  - `_Find_next` 缺参 1 条（旧 #10 `neg_bitset_find_next_requires_position.cpp`）：`_Find_next(size_t)` 是 SGI 扩展（非 C++14 标准接口），缺 `prev` 实参的拒绝属扩展签名形状；由 §1.2 B1、§7 #5 说明与正测 `FindNext`/2-TU 链接核对承接，故删。
  - 私有基类 1 条（旧 #13 `neg_bitset_base_is_private.cpp`）：私有继承 `_Base_bitset` 属 GCC 6.4 实现形状（§1.2 B1、§7 #13）；由正测类型属性/成员访问与布局断言承接，故删。
  - `reference` 私有构造 1 条（旧 #14 `neg_bitset_reference_private_ctor.cpp`）：`reference(bitset&, size_t)` 私有属 1.1.3 P0 实现形状（GCC 6.4 `bitset:809-814` 历史 public、宿主 private）；由正测 `!is_constructible<reference,...>`（`bitset_cxx14_special_members_test.cpp`）与 §15.3 承接，故删。
- **N1 保留并补依据（8 条 → 现行 #1–#8）**：
  - 现行 #1 `implicit_charptr`（`[bitset.cons]` explicit 构造）＋补 `NEG-STD: c++14`；
  - 现行 #2 `reference_default_ctor`（`[bitset.reference]` 无公开默认构造、`[member.functions]/1`）＋补 `NEG-STD: c++14`；
  - 现行 #3 `assign_charptr`（`[bitset.members]` 无 `operator=(const CharT*)`）＋补 `NEG-STD: c++14`；
  - 现行 #4 `not_polymorphic`、#5 `reference_not_polymorphic`（`[bitset]`/`[bitset.reference]` 无虚成员 + `[expr.dynamic.cast]/6`）；
  - 现行 #6 `npos_not_member`（旧 #9；`[bitset]` 无 `npos` + `[member.functions]/1`）；
  - 现行 #7 `not_aggregate_cxx14`（旧 #11；`[bitset.cons]` 用户提供构造 + `[dcl.init.aggr]/1`）；
  - 现行 #8 `template_argument_required`（旧 #12；`[bitset]` `template<size_t N>` 形参无默认实参）。
  - 每条均核对 GCC 6.4 行号锚点与宿主 `std::bitset` 同拒诊断（§4）。
- **N2 = 0**：无 C++98 语言边界/C++11+ 设施不提供的负向条目；over-aligned 与 `reference` 形状已归实现边界（B1/§7），不属 N2（详见 §5）。
- 库实现 `include/cxx14/bitset/**` 与既有正测零改动；仅负向目录、本模块契约、本报告变更。N3 清零，负向文件均由 `run_negative_tests.py` 真实编译失败验证（8/8 ×2 编译器）。
- 未发现“本应支持的 C++14 公开接口被负向误锁”：删除 6 条均为实现假设；保留 8 条均为 C++14 强制约束。契约 56 行接口行与 4 行 B 边界不变（负向文件不参与契约标记计数，标记数仍 223 个/17 文件）。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| **N1** | C++14 标准明确禁止（ill-formed / deleted / 无匹配 / 明确不提供），GCC 6.4 与宿主 `std` 同样拒绝 | **保留**，补 C++14 条款 + GCC 6.4 源码/行号/测试锚点 + 宿主诊断或正测对拍；C++14 文件头必须 `// NEG-STD: c++14` |
| **N2** | C++98 语言边界（C++14 合法但纯 C++98 不可表达/本库明确不提供） | 保留为 B/C 登记，写明替代写法；不能以 N2 冒充 N1 |
| **N3** | 实现假设（旧契约/旧分类/实现细节/实现形状推导；非标准可观察语义） | **删除**或改为正测/边界说明；N3 必须清零，不得保留“锁形状”的负向 |
| 负向文件规范 | `tests/negative/bitset/*.cpp`；每条恰 1 条 `NEG-EXPECT` + 1 条 `NEG-LINE`，措辞无关；C++14 用例 `// NEG-STD: c++14` | 真实编译失败；不得放宽期望或删正测断言换取通过；本轮未改 NEG-EXPECT/NEG-LINE 与出错语句 |

## 2. 14 条分类总表（1.1.10 基线 → 1.1.11）

| 旧 # | 文件名（`tests/negative/bitset/`） | 类 | 1.1.11 处置 | 现行 # | 依据要点 |
|---|---|---|---|---|---|
| 1 | `neg_bitset_implicit_charptr.cpp` | N1 | 保留 + 补 `NEG-STD: c++14` 与依据 | 1 | `[bitset.cons]` explicit 构造；GCC 6.4 `bitset:937-938` |
| 2 | `neg_bitset_reference_default_ctor.cpp` | N1 | 保留 + 补 `NEG-STD: c++14` 与依据 | 2 | `[bitset.reference]` 无公开默认构造；`[member.functions]/1`；GCC `bitset:806-807` |
| 3 | `neg_bitset_assign_charptr.cpp` | N1 | 保留 + 补 `NEG-STD: c++14` 与依据 | 3 | `[bitset.members]` 无 `operator=(const CharT*)`；GCC bitset 无此 `operator=` |
| 4 | `neg_bitset_not_polymorphic.cpp` | N1 | 保留 + 补依据 | 4 | `[bitset]` 无虚成员；`[expr.dynamic.cast]/6`；GCC `bitset:746-748` |
| 5 | `neg_bitset_reference_not_polymorphic.cpp` | N1 | 保留 + 补依据 | 5 | `[bitset.reference]` 无虚成员；GCC `bitset:798-806` |
| 6 | `neg_bitset_align_not_weaker_than_word.cpp` | N3 | **删除** | — | 布局/对齐形状 → §1.2 B1 + 正测 `LayoutAndAlignmentMatchGcc64Baseline` |
| 7 | `neg_bitset_not_overaligned.cpp` | N3 | **删除** | — | over-aligned 边界 → §1.2 B1/§7 #11 + 正测 `ReferenceAndHashLayoutFollowGcc64Baseline`、`AlignasAlignedStorageAndOperatorNewKeepAlignment` |
| 8 | `neg_bitset_reference_align_not_weaker_than_pointer.cpp` | N3 | **删除** | — | 代理布局形状 → §1.2 B1 + 正测 `ReferenceAndHashLayoutFollowGcc64Baseline` |
| 9 | `neg_bitset_npos_not_member.cpp` | N1 | 保留 + 补依据 | 6 | `[bitset]` 无 `npos`；`[member.functions]/1`；GCC 6.4 无 `npos` |
| 10 | `neg_bitset_find_next_requires_position.cpp` | N3 | **删除** | — | SGI 扩展签名形状 → §1.2 B1/§7 #5 + 正测 `FindNext`、2-TU `_Find_*` 核对 |
| 11 | `neg_bitset_not_aggregate_cxx14.cpp` | N1 | 保留 + 补依据 | 7 | `[bitset.cons]` 用户提供构造 + `[dcl.init.aggr]/1`；GCC `bitset:746-752`/`:861/:866` |
| 12 | `neg_bitset_template_argument_required.cpp` | N1 | 保留 + 补依据 | 8 | `[bitset]` 形参无默认实参；GCC `bitset:746-748` |
| 13 | `neg_bitset_base_is_private.cpp` | N3 | **删除** | — | 私有基类实现形状 → §1.2 B1/§7 #13 + 正测类型属性/成员访问 |
| 14 | `neg_bitset_reference_private_ctor.cpp` | N3 | **删除** | — | 1.1.3 P0 `reference` 私有构造形状 → 正测 `!is_constructible` + §15.3 |

汇总：**N1 = 8（全部保留）、N2 = 0、N3 = 6（全部删除）**；无新增、无改写；删除/保留后目录 **8 个 TU**。

## 3. 删除 / 改写清单

### 3.1 删除 6 条（N3，实现假设/形状）

| 旧 # | 删除文件 | 删除理由 | 承接（正测/契约，库与正测 0 改动） |
|---|---|---|---|
| 6 | `neg_bitset_align_not_weaker_than_word.cpp` | 布局/对齐非标准可观察语义 | §1.2 B1 + `bitset_cxx14_align_attr_tls_test.cpp:TEST(BitsetCxx14AlignAttrTls, LayoutAndAlignmentMatchGcc64Baseline)` |
| 7 | `neg_bitset_not_overaligned.cpp` | over-aligned 为实现/ABI 边界 | §1.2 B1、§7 #11 + 正测 `ReferenceAndHashLayoutFollowGcc64Baseline`、`AlignasAlignedStorageAndOperatorNewKeepAlignment` |
| 8 | `neg_bitset_reference_align_not_weaker_than_pointer.cpp` | 代理布局/对齐非标准可观察语义 | §1.2 B1 + 正测 `ReferenceAndHashLayoutFollowGcc64Baseline` |
| 10 | `neg_bitset_find_next_requires_position.cpp` | `_Find_next(size_t)` 为 SGI 扩展，缺省参属扩展签名形状 | §1.2 B1/§7 #5 + `unit/bitset/bitset_members_test.cpp:TEST(BitsetMembers, FindNext)`、`cxx14/bitset/bitset_cxx14_linkage_test.cpp` 地址/调用核对 |
| 13 | `neg_bitset_base_is_private.cpp` | 私有基类 `_Base_bitset` 为实现继承形状 | §1.2 B1/§7 #13 + 正测 `PublicTypeTraitsFollowGcc64Baseline`、`MemberTypesCvQualificationAndSignatures` |
| 14 | `neg_bitset_reference_private_ctor.cpp` | `reference(bitset&, size_t)` 私有属 1.1.3 P0 形状（GCC 6.4 `:809-814` public、宿主 private） | §15.3 + 正测 `bitset_cxx14_special_members_test.cpp`（`!is_constructible<reference,...>` 等） |

### 3.2 保留并补依据 8 条（N1）

- 逐条补：`NEG-STD: c++14`（旧 #1/#2/#3 原缺，补齐；8/8 均带）、C++14 条款/规则说明、GCC 6.4 行号、宿主 `std::bitset` 同拒诊断；**未改** `NEG-EXPECT`、`NEG-LINE` 与出错语句。
- 文件与现行编号：`neg_bitset_implicit_charptr.cpp` → #1、`neg_bitset_reference_default_ctor.cpp` → #2、`neg_bitset_assign_charptr.cpp` → #3、`neg_bitset_not_polymorphic.cpp` → #4、`neg_bitset_reference_not_polymorphic.cpp` → #5、`neg_bitset_npos_not_member.cpp` → #6、`neg_bitset_not_aggregate_cxx14.cpp` → #7、`neg_bitset_template_argument_required.cpp` → #8。

### 3.3 新增 / 改写 / N2 改写

- 新增：0 条；改写（N2 或 N3 改 N1）：0 条。

## 4. 保留的 N1 清单与 C++14 依据

> 宿主诊断来自探针 `/home/wpx/桌面/tmp/cxx14-1111-probe-w118b-5/bitset_neg_evidence/host_diag.cpp`（g++ 15.2.0 / clang++ 22.1.2 `-std=c++14 -fsyntax-only`，日志 `host_diag.log`）；GCC 6.4 锚点为 `third_party/gcc-6.4/include/c++/6/bitset` 行号。

| 现行 # | 被拒绝用法 | C++14 依据（N4140） | GCC 6.4 锚点 | 宿主 std 诊断（g++ / clang++） | NEG-EXPECT（文件） |
|---|---|---|---|---|---|
| 1 | `bitset<8> b = "10101010";` 隐式 `const char*` 转换 | `[bitset.cons]` `explicit bitset(const charT*, ...)`；`[over.match.copy]`、`[dcl.init]/17` | `bitset:937-938`（`explicit` + 构造声明） | `conversion from 'const char [9]' to non-scalar type` / `no viable conversion from 'const char[9]'` | `implicit_charptr` |
| 2 | `bitset<8>::reference r;` 默认构造 | `[bitset.reference]` 公开成员无默认构造；`[member.functions]/1` 不允许新增构造函数 | `bitset:806-807`（`reference()` 在 `private:`） | `no matching function for call to 'std::bitset<8>::reference::reference()'` / `no matching constructor for initialization` | `reference_default_ctor` |
| 3 | `b = "10101010";` 字符串赋值 | `[bitset.members]` 无 `operator=(const CharT*)`（仅拷贝/移动赋值） | GCC 6.4 bitset 无 `operator=`（`operator=` 仅命中 `reference:820/:831`、`operator==:1298`） | `no match for 'operator='` / `no viable overloaded '='` | `assign_charptr` |
| 4 | `dynamic_cast<void*>(&b)`，`b` 为 `bitset<8>` | `[bitset]` 无虚函数/虚基类（`[member.functions]/1` 不允许新增虚函数）；`[expr.dynamic.cast]/6` 源类型须多态 | `bitset:746-748`（仅私有继承 `_Base_bitset`，无虚成员） | `cannot 'dynamic_cast' ... (source type is not polymorphic)` / `'std::bitset<8>' is not polymorphic` | `not_polymorphic`（`not polymorphic`） |
| 5 | `dynamic_cast<void*>(&b[0])`，代理为 `reference` | `[bitset.reference]` 无虚成员；`[expr.dynamic.cast]/6` | `bitset:798-806`（成员仅 `_M_wp`/`_M_bpos` + 非虚成员） | `source type is not polymorphic` / `'std::bitset<8>::reference' is not polymorphic` | `reference_not_polymorphic`（`not polymorphic`） |
| 6 | `cxx14::bitset<8>::npos` | `[bitset]` 不声明 `npos` 静态成员；`[member.functions]/1` 不允许新增静态数据成员 | GCC 6.4 bitset 全文无 `npos`；默认实参用 `basic_string<_CharT>::npos` | `'npos' is not a member of 'std::bitset<8>'` / `no member named 'npos'` | `npos_not_member` |
| 7 | `bitset<8> b = {1UL, 2UL};` 聚合初始化 | `[bitset.cons]` 用户提供构造；`[dcl.init.aggr]/1` 聚合要求无用户提供构造、无私有/保护基类与非静态成员 | `bitset:746-752`（私有继承 + `private:` 成员）、`:861/:866`（用户声明构造） | `could not convert '{1, 2}' ... to 'std::bitset<8>'` / `no matching constructor for initialization` | `not_aggregate_cxx14` |
| 8 | `cxx14::bitset<> b;` 缺模板实参 | `[bitset]` `template<size_t N> class bitset`：`N` 无默认实参 | `bitset:746-748`（`template<size_t _Nb> class bitset`） | `wrong number of template arguments (0, should be 1)` / `too few template arguments for class template 'bitset'` | `template_argument_required` |

说明：现行 #4/#5 对应 `dynamic_cast<void*>` 的目标类型为指针转换（`&b`/`&b[0]` 为指针，经多态源转 `void*`）；探针中 `&b[0]` 在宿主 `std` 上额外触发 `taking address of rvalue`（代理为 prvalue），与 `not polymorphic` 同时出现；`cxx14::bitset` 的 `operator[]` 同样只返回代理值，负向仅断言 `not polymorphic`，不依赖该附加诊断。

## 5. N2 登记与替代写法

- **N2 = 0**：14 条旧负向中没有“C++98 语言边界但 C++14 合法/本库明确不提供”的条目。
- 边界归属说明（不登记为 N2，避免把实现形状误升为语言边界）：
  - 旧 #6/#7/#8 对齐/布局与 over-aligned、`reference` 布局属实现定义/ABI 边界 → §1.2 B1、§7 #6/#11；负向删除而非保留为 N2。
  - 旧 #10 `_Find_next` 为 SGI 扩展、旧 #13 私有基类、旧 #14 `reference` 私有 ctor 属实现形状/1.1.3 P0 约定 → §7 #5/#13 与 §15.3；非 C++98 边界。
- 无替代写法需要新增；C++98 档既有正测（`tests/unit/bitset/` 12 TU/99 TEST）与 C++14 档 `tests/cxx14/bitset/`（11 TU/42 TEST）未改动。

## 6. 契约更新（`docs/test-contract/bitset.md`，547→603 行）

| 位置 | 更新 |
|---|---|
| §0 概览 | 测试目录负向 14→8（1.1.11 修订后）；完成状态追加 1.1.11 交付摘要（14→8、N1=8/N2=0/N3=6、删 6、库/正测 0 改动、契约 56 行不变、B 边界 4 行不变） |
| §1.2 B1 | 移除“负向 §3 #6/#7/#8”证据引用，改为“旧负向 #6/#7/#8 于 1.1.11 删除；形状由上述正测锁定，见 §16” |
| §3 负向清单 | 重写为 8 条（现行 #1–#8，旧编号括注）；新增 1.1.11 修订说明、N3 删除承接说明、运行器证据（8/8 ×2）与历史计数（1.1.7 5、1.1.8 8、1.1.9 10、1.1.10 14） |
| §7 #12 | `npos` 不存在 → 负向 #6 锁定；`_Find_next` 无默认实参 → 正测/旧负向 #10 锁（旧负向已删，见 §16） |
| §7 #13 | `_Nb` 无默认实参负向编号 #12→#8 |
| §8 验收清单 | 追加 1.1.11 负向修订条目 |
| §15.2–§15.6 | 旧编号引用更新（#11→#7、#12→#8、#2 保留；旧 #13/#14 删除改为正测/§16 说明）；§15.6 注记 1.1.11 修订 |
| §15.9 | 文件清单补 1.1.11 修订注记 |
| 新增 §16 | 1.1.11 负向测试修订：16.1 口径与结论、16.2 逐条处置（旧 1–14 → 保留/删除 + 依据）、16.3 删除清单与承接、16.4 真实验证、16.5 文件清单 |

契约计数：**A/B 接口行 56（A51/B5/C0/D0）不变；B 边界 4 行（B1–B4）不变；契约标记 223 个 / 17 文件不变**（负向文件不参与 `// CONTRACT:` 标记计数；`check_contract_refs.py --module bitset` 实测 5/5 PASS）。

## 7. 负向计数与验证（真实执行）

环境：Linux x86_64，g++ 15.2.0、clang++ 22.1.2、cmake 4.2.3、ninja；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`（`ver1111/integration`，含其他 worker 并行改动）；构建目录 `/home/wpx/桌面/tmp/cxx14-1111-build-w118b-5`；探针目录 `/home/wpx/桌面/tmp/cxx14-1111-probe-w118b-5/bitset_neg_evidence`。执行时间 2026-12-24 20:50–21:05。

| 项 | 命令（要点） | 结果 |
|---|---|---|
| 负向（g++） | `python3 tools/run_negative_tests.py --repo . --module bitset --cxx g++` | **8 项，FAIL 0 项**（PASS 8/8；全部 `NEG-STD: c++14`） |
| 负向（clang++） | `python3 tools/run_negative_tests.py --repo . --module bitset --cxx clang++` | **8 项，FAIL 0 项**（PASS 8/8） |
| N1 宿主对拍探针 | `host_diag.cpp` × g++/clang++ `-std=c++14 -fsyntax-only` | 8 种用法均被宿主 `std::bitset` 拒绝；诊断见 §4（`host_diag.log`） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module bitset` | **5/5 PASS**；A/B 56 行、B 边界 4 行、标记 223 个/17 文件 |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module bitset --gate` | **16/16 PASS**（R1–R16 违规 0；R7 负向格式 PASS） |
| 测试 include / 许可 | `python3 tools/check_test_includes.py --repo .`；`python3 tools/check_license_headers.py --repo .` | include **PASS**（1603 条 cxx14 include，允许 21 头，0 detail）；license `total=1280 derived=68 self=1212 bad=0` |
| 全量构建 + ctest（当前树） | 在构建目录 `ninja -C cmake -j2`（增量 2/2，仅他模块 functional 测试重编）；`ctest --test-dir cmake -j2` | 构建 **RC=0**；**509/509 PASS**（5.09 s）；bitset 模块 **21/21 PASS** |
| 单跑 bitset ctest | `ctest --test-dir cmake -R bitset -j2` | **21/21 PASS**（0.07 s；`cxx14_module_bitset=21`、`cxx14_public=21`、`cxx14_std14=9`） |
| 差异卫生 | `git diff --check -- tests/negative/bitset docs/test-contract/bitset.md`；`git diff -- include/cxx14/bitset` | rc=0；库源码 0 改动；既有正测 0 改动（`git status` 仅见负向 14→8 与契约/README 等他人改动） |
| 日志 | 构建/ctest：`/home/wpx/桌面/tmp/cxx14-1111-build-w118b-5/logs/verify_task270.log`、`ctest_1111_full_rerun.log`、`ctest_bitset_1111.log`；宿主诊断：`.../cxx14-1111-probe-w118b-5/bitset_neg_evidence/host_diag.log` | 已落盘 |

历史验证对照：1.1.8 负向 8 条、1.1.9 10 条、1.1.10 14 条均曾 g++/clang++ 全 PASS（见 `docs/验证/1.1.8/bitset.md`、`1.1.9`、`1.1.10`）；本轮 14→8 后 8/8 ×2 PASS。正测二进制未改，bitset ctest 21/21 与 1.1.10 一致。

## 8. 跨模块登记 / 遗留

- **共享 `docs/test-contract/cxx14.md`**：本模块无增量（未改该文件）；由 umbrella-version（task-278）按 cstddef/cstdint/umbrella 增量串行合并。
- **`docs/验证/1.1.11/README.md`**：bitset 行仍为“待处理/14/待回填”，报告与计数已就绪（14→8；N1=8、N2=0、N3=6；删 6；报告 `docs/验证/1.1.11/bitset.md`）；按写域约束未改 README，请 lead/README 维护者回填。
- **库源码/正测**：0 改动；未发现库缺陷或“负向误锁 C++14 合法接口”，无需跨模块修复。
- **其他 worker 并行改动**：当前工作树含 container/functional/algorithm 等模块的未提交修改；本次全量 ctest 509/509 在该工作树基线（21:05）上通过，不构成对他人模块的验证结论。
- **残留风险**：负向仅由宿主 g++/clang++ 实测；MSVC/Windows 的 `std::bitset` 诊断措辞与 GCC 6.4 实机未测（由三机矩阵覆盖）；`_Find_next`/`reference` 私有构造/布局形状的“非标准可观察语义”定性以 §1.2 B1 与既有正测为准，若未来改变布局或 `reference` 设计需同步 §1.2/§7 与正测。
- **无 N2 登记、无替代写法新增、无新增负向**。

## 9. 未执行声明

- 未跑三机矩阵（Windows/Microsoft STL、macOS/libc++、Linux 三机 × AppleClang/Homebrew GCC 等配置）——按计划留待打 tag 前统一执行；本轮仅本机 Linux x86_64 g++ 15.2.0 / clang++ 22.1.2 实测。
- 未在 MSVC/Windows、GCC 6.4 / 4.4–5.4、macOS、ARM 实机运行；`-m32` 仅继承既有 ABI/属性探针，未跑完整 `-m32` gtest 套件。
- 未跑 mutation、ASan、覆盖率 gate（库源码与正测未改，无新增库行）；未重跑 C++98/C++14 全量正测矩阵（正测 0 改动；全量 ctest 509/509 已覆盖当前树）。
- 未改 `docs/验证/1.1.11/README.md`、`docs/test-contract/cxx14.md`、库源码、共享平台头、`tests/CMakeLists.txt` 或其他模块文件；未 commit/push/切分支。
