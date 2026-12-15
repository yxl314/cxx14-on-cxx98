# 1.0.8 B 收口 · meta/extensions 组（type_traits / functional / move / variadic / version / detail / bitset）

> 任务：task-37「1.0.8 B 收口：meta/extensions 组」· 分支 `feat/108-b-meta`（基线 `main@1f5a4adb`，含 1.0.7 A 复审整合）。
> 输入：`b-actions/meta-extensions.csv`（1.0.5 逐 B 行处置，225 行）、1.0.3 **冻结**分类 CSV（`classification/meta-extensions.csv` 1056 行、`classification/bitset.csv` 18 行）、1.0.7 口径 `classification-1.0.7.md`、`docs/test-contract/`、`include/`、`tests/`、`third_party/gcc-6.4/`。
> 产物：本文件 + `meta-extensions.csv`（**221 数据行**，逐行 disposition/evidence）+ `probes/`（跨标准档差分矩阵与 runner）+ `scripts/check_closure_108_meta.py`（行级闭合校验）。
> 口径：沿用 1.0.3/1.0.5/1.0.7 —— **A 语义等价**；**B 有可复现边界近似**（边界必须写清 C++98/平台限制）；本轮**不新增 A/B 互转**（无 upgrade、无 downgrade），fix 行分类**仍为 B**（修的是实现/平台缺陷，不是把近似冒充 A）。

## 0. 结论速览

| 项 | 结果 |
|---|---|
| B 行闭合 | **221 / 221**（functional 130 / type_traits 77 / move 12 / bitset 2） |
| 处置 | **keep 205 + fix 16 + upgrade 0**；无 downgrade |
| B 类 bug | **2 类，均已修复并加回归**：BUG-108-META-01（弱结果类型 invoke/refwrap 调用路径硬错误，9 行 fix）、BUG-108-META-02（i386 抽象类对齐探针硬错误，7 行 fix） |
| 只登记不修 | `bind` 的弱结果类型边界（C++98 无 decltype，结果类型不可表达）；契约 #28/#29/§7-5 已补登记 |
| 升级 A | **0**：221 行全部落在六类不可升级边界（变参定长 / 右值引用 / explicit+noexcept+constexpr / 编译器内建 / 对齐与平台属性 / 词法类型载体），逐组理由见 §3 |
| 扩展模块政策 | `variadic`（159 行）、`version`（7 行）、`detail`（68 行）在本口径下**全部为 D 类、0 个 B 行**，不进入 B 复核面（§2.3）；`move` 的 12 行 B 为扩展载体的**交付形态边界**（§5.3） |
| 全局口径 | **A 1468 / B 1584 / C 297 / D 652 = 4001 不变**（本轮无互转；1.0.3 冻结 CSV 未改） |
| 测试/契约 | 新增/增补 5 个 TU（functional 2 + type_traits 1 + C++14 标准档 1 + 其它既有 TU 增补），契约 functional/type_traits/move/bitset 各追加 1.0.8 章节 |
| 门禁 | 见 §7（ctest / tools pytest+覆盖率 / tools_audit / 契约 / 平台 / 层 / 安装 / 负向 / 覆盖率门禁 全 PASS） |

**一句话**：meta 组 221 个 B 行逐行闭合；跨标准档差分（LP64 与 `-m32`）证明差异集合**恰好**等于已登记边界，无未登记差异；复核发现并修复 2 个真实缺陷（弱结果类型 void 调用路径、i386 抽象类对齐探针），其余 205 行保留 B；扩展模块政策明确、无 B 行；没有用近似冒充 A。

## 1. 输入、口径与闭合

### 1.1 1.0.7 口径下的 meta 组 B 面

| 来源 | A | B | 说明 |
|---|---:|---:|---|
| `classification/meta-extensions.csv`（1.0.3 冻结） | 326 | 219 | functional 435 / type_traits 251 / detail 68 / move 136 / variadic 159 / version 7 中的 A/B 行 |
| `classification/bitset.csv`（1.0.3 冻结） | 12 | 6 | bitset 18 行 |
| 1.0.5 upgrade-A | +4 | −4 | `hash<bitset<N/0>>` 4 行（b-actions `bitset-1/16/17/18`，`class_1_0_5=A`） |
| 1.0.7 A 复审 | −0 | +0 | meta 组 342 A 行复审：`pass 338 + fixed 4 + 降级 0`（详见 `a-review/meta-extensions.md`） |
| **1.0.7 口径（=本轮输入）** | **342** | **221** | functional 130 / type_traits 77 / move 12 / bitset 2 |

- `b-actions/meta-extensions.csv` 共 **225 行 = 本轮 B 面 221 行 + 1.0.5 已升级 A 的 4 行**（bitset hash，不进入 B 复核）。本目录 CSV 只含 221 个 B 行，行号 `row_id` 保留 1.0.3/1.0.5 定位值，另加 `b_review_seq`（1..221）。
- 1.0.3 冻结分类 CSV **只读**：本轮未改动 `classification/*.csv`、未改动 `b-actions/*.csv`（1.0.5/1.0.7 历史口径保留）；本文件与 CSV 是 1.0.8 的处置记录。1.0.7 §3 对 runtime 组提出的「同步分类表/b-actions」建议属 runtime 与整合任务，不在本组范围。

### 1.2 闭合校验（脚本输出，RESULT: PASS）

```bash
python3 docs/API分析/api-surface/b-review/scripts/check_closure_108_meta.py --repo .
# == 1.0.8 B 收口（meta 组）闭合校验 ==
#   冻结 B 行: meta 219 + bitset 6 = 225
#   b-actions: 225（含 1.0.5 升级 A 4 行）
#   b-review : 221 = keep 205 + fix 16 + upgrade 0
#   模块分布: functional 130 / type_traits 77 / move 12 / bitset 2
#   1.0.7 口径全局 B 复算: 1584（期望 1584）
#   RESULT: PASS
```

校验内容：冻结 B 行集合 ↔ b-actions 225 行 ↔ b-review 221 行（行级 module/diff_type/kind/qualname 四字段一致）；`class_1_0_7` 全为 B；`disposition ∈ {keep,fix,upgrade}`；`boundary/evidence/action_taken` 非空；模块×处置计数闭合；1.0.7 全局 B 1584 复算（core 852−5 + runtime 503−1+14 + meta 219 + bitset 6−4）。

## 2. 逐行处置

### 2.1 CSV 结构

`meta-extensions.csv`（221 行）：`b_review_seq, row_id, module, diff_type, kind, qualname, class_1_0_7, disposition, boundary_group, contract_anchor, boundary, evidence, action_taken`。`disposition` 三值：

- **keep**：边界可复现、证据/契约已登记，1.0.8 复核通过，无源码动作（含 1 处**边界补登记**：bind 弱结果限制，见 §3.3）；
- **fix**：本轮修复了实现/平台缺陷，分类**保持 B**（边界未变；不是升级）；
- **upgrade**：本轮 B→A（**0 行**，理由见 §4）。

### 2.2 模块 × 处置

| 模块 | B 行 | keep | fix | upgrade | 边界组数 |
|---|---:|---:|---:|---:|---:|
| functional | 130 | 121 | 9 | 0 | 10 |
| type_traits | 77 | 70 | 7 | 0 | 37 |
| move | 12 | 12 | 0 | 0 | 8 |
| bitset | 2 | 2 | 0 | 0 | 2 |
| **合计** | **221** | **205** | **16** | **0** | **57** |

> 边界组数说明：1.0.5 记为 59 组（meta 56 + bitset 3）。本轮 bitset 组 1（hash 4 行）已升级 A 不在 B 面，故 B 面 57 组 = type_traits 37 + functional 10 + move 8 + bitset 2。

fix 16 行的分组：

| 边界组 | fix 行 | 缺陷 | 分类 |
|---|---:|---|---|
| `reference_wrapper<T>::operator() 0~8 元定长重载`（functional.md #17） | 9 | BUG-108-META-01 弱结果类型 void 返回路径硬错误 | 仍 B |
| `aligned_union<Len,Types...>::type`（type_traits.md B32） | 2 | BUG-108-META-02 i386 抽象类对齐探针硬错误 | 仍 B |
| `alignment_of<T>::value`（type_traits.md B33） | 5 | 同上 | 仍 B |

### 2.3 扩展模块政策（variadic / version / detail / move）

本库公开面是「**C++98 基线 + C++14 补丁 + 扩展载体**」两层结构：std 兼容面按 A/B/C/D 对齐 GCC 6.4 C++14；扩展模块不冒充 std 公开面。meta 组的扩展模块政策：

| 模块 | 行数 | 分类 | 政策 |
|---|---:|---|---|
| `variadic` | 159 | **D 159 / B 0** | 类型表（`null_type/typelist/concat/contains/index_of/...`）是本库**扩展公开面**、参考面无对应 std 名（`docs/cxx14兼容说明.md` §4、契约 `variadic.md`），按 D 类「扩展政策不提供 std 等价」登记，不进入 B 复核 |
| `version` | 7 | **D 7 / B 0** | `CXX14_VERSION*`/`CXX14_VERSION_ATLEAST`/运行时 `smart_ptr_module_version` 为版本配置面（契约 `cxx14.md` §1 #8），参考面无 version 模块，D 类扩展政策，不进入 B 复核 |
| `detail` | 68 | **D 68 / B 0** | `detail/` 头经公开头传递的内部宏（`CXX14_ABI_*` 等），参考面不含库内部宏（契约 `cxx14.md` §1 #7/§7 B-8 宏白名单），D 类，不进入 B 复核 |
| `move` | 12 | **B 12** | 移动语义载体是本库**扩展设施**（C++98 无 `T&&`/`noexcept`）：12 行 B 是扩展载体相对 C++14 `std::move/forward/exchange/swap/move_if_noexcept` 的**交付形态边界**，逐条登记并复核（§5.3），不可升级 A |

> 结论：**B 复核面 = type_traits 77 + functional 130 + move 12 + bitset 2 = 221**；其余扩展模块 0 个 B 行，政策引用见上表，不把扩展名冒充 std 兼容面。

## 3. 发现与修复

### 3.1 BUG-108-META-01（functional）：弱结果类型 `invoke` / `reference_wrapper::operator()` 调用路径硬错误（9 行 fix）

- **现象**：无 `result_type` 的类可调用体（C++14 中合法的 `Callable`）经 `cxx14::invoke` / `reference_wrapper::operator()` 调用时**编译失败**，报 `return-statement with a value, in function returning void`（`invoke.hpp` 模板体内 `return __f(...)` 落在 void 返回函数里）。`reference_wrapper<T>::operator()` 的 0~8 元全档因此不可用；`bind` 的弱结果路径同样受影响（见 §3.3，本轮只登记）。
- **契约冲突**：`functional.md` #17 与 §7-5 明确写「无 `result_type` 目标**返回 void**（弱结果边界）」，`#13` 写「类函数对象不能作为 invoke 目标」——两处自相矛盾，且实现与 #17/§7-5 不符。
- **根因**：`invoke.hpp` 的 18 个非成员指针重载返回类型为 `_Weak_result_type_or_void<_Fn>::type`；无 `result_type` 时该类型为 `void`，而函数体无条件 `return __f(args...)`。C++98 无 `if constexpr`/`decltype`，无法在同一个函数体里兼写两条返回路径。
- **修复**：`include/cxx14/functional/invoke.hpp` 新增 `detail::functional::_Invoke_weak_return<bool _Void, _Res>` 类模板分派（非 void 档 `call0..call8` 原样返回；void 档 `call0..call8` 只调用、丢弃结果；方法模板的 `_Fn` 按 `_Fn&` 推导，`const _Fn&` 重载由推导得到 `_Fn = const F`，两组重载共用同一组辅助函数）。18 个非成员指针 invoke 重载统一改为
  `typedef ... _Res; return _Invoke_weak_return<is_void<_Res>::value, _Res>::callN(...)`。
  `reference_wrapper::operator()` 经 `invoke` 自动修复，0~8 元全档恢复。
- **行为变化（保持 B）**：此类目标的调用**执行**并返回 `void`（调用发生在 `reference_wrapper`/`invoke` 的弱结果类型上），与契约 #17/§7-5 一致；与 C++14 std 返回真实结果不同 —— 属已登记弱结果边界，**保持 B，不冒充 A**。
- **回归**：
  - `tests/unit/functional/invoke_test.cpp:TEST(FunctionalInvoke, WeakResultVoidTargetInvokesAndDiscards)`（0~8 元全档 + const/临时可调用体，副作用证明调用真实发生）；
  - `tests/unit/functional/reference_wrapper_test.cpp:TEST(FunctionalReferenceWrapper, WeakResultVoidTargetOperatorCall)`（0~8 元全档经 refwrap 调用）；
  - `tests/cxx14/functional/functional_cxx14_a_review_test.cpp:TEST(FunctionalCxx14BReview, WeakResultTargetIsCallableWithVoidResult)`（`decltype` 断言 cxx14 侧返回 void、std 侧返回真实结果，锁定边界差异）。
- **影响 B 行**：functional `reference_wrapper<T>::operator()` 9 行（row 482–488 / 528 / 936），`disposition=fix`、class 仍 B。

### 3.2 BUG-108-META-02（type_traits）：i386 抽象类对齐探针硬错误（7 行 fix）

- **现象**：`-m32`（i386）构建下 `cxx14::alignment_of<抽象类>::value` 与 `cxx14::aligned_union<Len, 抽象类>` 编译失败：
  `cannot declare field 'alignof_abi<Abstract>::probe::__cxx14_alignof_value' to be of abstract type 'Abstract'`。std 的对应写法合法（`-m32` 实测 `std::alignment_of<Abstract>::value == 4`）。
- **根因**：i386 的 `CXX14_ALIGNOF` 用「`char` 前缀 + `T` 数据成员」探针反推 ABI 对齐（GCC/Clang 在 C++98/i386 的 `__alignof__` 是“首选对齐”，8 字节标量会给出 8 而 ABI 是 4）；抽象类不能作数据成员，探针实例化即硬错误。`alignment_of`/`aligned_union` 的 B 边界只登记了「`void` 拒绝」，未覆盖抽象类。
- **修复**：平台层 `include/cxx14/detail/platform/compiler/attributes.hpp` 新增 `CXX14_ALIGNOF_DIRECT(T)`（直接 `__alignof__`/MSVC `__alignof`，不经过 i386 ABI 探针）；`include/cxx14/type_traits/type_traits.hpp` 的 `alignment_of` 改为 `alignment_of_impl<T>` 分派：非类类型（标量/指针/数组/联合——联合/数组成员可作成员，探针有效）仍走 `CXX14_ALIGNOF`，**类类型且抽象**走 `CXX14_ALIGNOF_DIRECT`（类类型上 `__alignof__` 即 ABI 对齐，`-m32` 实测与 std 同值）；`union_align_of` 复用同一分派。
- **验证**：`-m32` 下 `alignment_of<Abstract>=4`（= std）、`aligned_union<0, Abstract>::alignment_value=4`、`sizeof(type)>=sizeof(Abstract)`；`-m64` 同值不变（`alignment_of<Abstract>=8`）。
- **回归**：`tests/unit/type_traits/aligned_test.cpp:TEST(TypeTraitsAligned, AlignmentOfAbstractClass)`（同时覆盖 `alignment_of` 与 `aligned_union`；`-m32` 构建下是回归锁——修复前该 TU 编译失败）。
- **影响 B 行**：type_traits `aligned_union`（B32）2 行 + `alignment_of`（B33）5 行，`disposition=fix`、class 仍 B（定长/桶/对齐口径边界不变）。

### 3.3 只登记不修：`bind` 的弱结果类型边界（保留 B）

- **事实**：`bind` 的结果类型由 `_Bind_result_of<_Functor, _B0, _CallTL>` 直接声明为 `_Weak_result_type_or_void<_Functor>::type`（`bind.hpp`），无 `decltype` 的 C++98 **无法表达**“调用后才可知的结果类型”。因此无 `result_type` 的非 void 类可调用体不能直接 `bind`：`cxx14::bind(NoResultFunctor(), _1)(a)` 在 `bind.hpp` 的 `return this->_M_f(...)` 处编译失败（0~8 元 / const 调用体同）。`bind<R>` **显式结果类型**可用（`bind<int>(...)` 实测 PASS），或为可调用体补 `result_type`。
- **处置**：`disposition=keep`（27 行 bind 边界组），**补登记**到 `docs/test-contract/functional.md` #28/#29/§7-5，明确「不可直接 bind（编译错误，不静默返回错误值），用 `bind<R>` 或补 `result_type`」；不改写为「返回 void」（`bind` 的返回类型若声明为 void、调用体仍要 `return` 非 void 值时同样是硬错误，逐点改 330+ 个调用点风险远大于收益；且返回 void 会静默丢弃用户可见结果，不如诚实失败）。
- **不冒充 A**：该限制是 C++98 无 decltype 的语言边界（TR1 弱结果类型口径），保持 B；本轮修复的是 invoke/refwrap 的**契约承诺路径**（不要再出现“文档写 void、实际硬错误”的不一致），bind 保持诚实的编译失败并登记。

## 4. 为什么 0 行可升级 A（不冒充 A 的统一理由）

221 行逐组复核后，全部落在 1.0.5 已归纳、1.0.8 再次复现的**六类不可升级边界**：

1. **变参定长**（C++98 无变参模板）：`function`/`bind`/`reference_wrapper::operator()` 的 0~8 元、`is_constructible`/`is_nothrow_constructible`/`is_trivially_constructible` 0~8 元、`common_type` 1~8 元、`aligned_union` 0~8 元——>8 元诚实失败（负向用例锁定），接口形态与 std 变参声明不同；
2. **右值引用缺失**（C++98 无 `T&&`/引用折叠）：move 12 行、`add_rvalue_reference` 与左值引用同值、move 族 trait“移动即拷贝”；
3. **`explicit`/`noexcept`/`constexpr` 语法缺失**：`function::operator bool` 隐式、`integral_constant` 的 constexpr 成员、nothrow 族在 g++ C++98 档按异常规格近似（隐式构造/析构无 `throw()` 规格 → 判 false）；
4. **编译器内建能力差异**：构造/转换/trivial/destructible 族在无内建/旧编译器上近似（析构族对非平凡析构类保守判 false）；
5. **对齐/平台属性**：`aligned_storage` 轮桶 1..256 与默认对齐口径（i386 `CXX14_ALIGNOF(long double)`=4/8 vs libstdc++ 16）、`alignment_of` 的 i386 探针（本轮修抽象类）；
6. **词法/类型载体**：bitset `unsigned long long`→`detail::uint64_t`（形参/返回类型拼写与 std 不同型）。

**结论**：`upgrade = 0`。没有把上述近似写成 A；fix 行分类保持 B。若后续版本引入 C++11 模式作为**交付面**（而非仅标准模式补丁）或提供变参替代设施，可重新评估个别组（本轮不做）。

## 5. 复核方法与可复现证据（逐条复核）

### 5.1 跨标准档差分（type_traits 77 行主证据）

同一类型/trait 矩阵分别编译两档：**C++98 档 + cxx14 头（交付档）** vs **C++14 档 + std 头（参考档）**，逐行比较输出：

```bash
bash docs/API分析/api-surface/b-review/probes/run_cross_mode_diff.sh        # LP64
bash docs/API分析/api-surface/b-review/probes/run_cross_mode_diff.sh --m32  # i386 ILP32
```

矩阵覆盖：constructible/assignable/destructible 家族（0/1/2/8 元、私有/删除/抽象/多态/联合/枚举/引用/数组/函数）、trivial/nothrow 族、`is_convertible`、`common_type` 1~8 元、`aligned_storage`（默认/显式 1..256 对齐）、`aligned_union`、`alignment_of`、`underlying_type`、`add_rvalue_reference`、`integral_constant`。

| 档位 | 输出行 | C++14 档 cxx14 vs std | C++98 档 cxx14 vs std | 差异内容 |
|---|---:|---:|---:|---|
| LP64（x86_64） | 1201 | **0** | **34 行（17 对）** | 析构族保守近似 16 行 + nothrow 构造族 16 行 + `add_rvalue_reference` 2 行（全部为登记边界） |
| `-m32`（i386 ILP32） | 1201 | **0** | **30 行（15 对）** | 上述 16 行 + `aligned_storage` 默认对齐 13 行（4/8 vs std 16，登记 B31）+ `add_rvalue_reference` 1 行 |

- C++14 档 cxx14 vs std **0 差异**：标准模式下这些 trait 与 std 精确一致（1.0.7 A 复审矩阵的延伸确认）。
- C++98 档差异集合**恰好**等于登记边界：无未登记差异；`-m32` 额外差异仅为已登记 B31 默认对齐口径。修复 BUG-108-META-02 后，抽象类不再出现在差异/错误集合中（`alignment_of<Abstract>` 与 std 同值）。

> 注：上表 34/30 为本机 g++ 15.2.0 实测（脚本末尾直接打印行数）；换编译器/平台时差异集可能随内建能力宏（`CXX14_TT_*`）变化，判定口径以「差异类别是否属于登记边界」为准，脚本输出用于人工比对。

### 5.2 functional 130 行

| 证据 | 规模 | 结果 |
|---|---|---|
| `function` 0~8 元全档：默认/拷贝/tag 移动构造与赋值/调用/`operator bool`/`target/target_type`/swap | 9 档矩阵 | PASS（tag 移动后源空、目标可调用；判空语义正确） |
| `bind` 0~8 个绑定实参 + 0~8 元调用 + 占位符/`ref`/成员指针/`bind<R>` | 全档真实调用 | PASS；>8 元/9 绑定实参拒绝（负向用例） |
| `function` 模板构造/赋值 SFINAE 与 std 对拍 | **376 例**（cv/ref 形参、转换构造、成员指针/refwrap、templated `operator()`、私有/删除拷贝、抽象/不可调用体、8 元可调用体） | `is_constructible`/`is_assignable` **0 差异**（残余近似未观察到反例；约束形态仍 SFINAE 近似 → 保守保留 B） |
| `reference_wrapper::operator()` / `invoke` 0~8 元（含弱结果类型） | 全档 | 修复 BUG-108-META-01 后 PASS（见 §3.1） |
| placeholders `_1.._29` / 边界探针 | `is_placeholder<N>=N`、8 元调用上限 | PASS（1.0.5 探针输出逐行一致） |

复现：`bash docs/API分析/api-surface/b-actions/probes/run_boundary_probes.sh`（1.0.5 探针，含正/负例；1.0.8 复跑输出与 `probes/probe-output.txt` 一致）+ `bash docs/API分析/api-surface/b-review/probes/run_semantic_diffs.sh [--m32]`（376 例构造/赋值矩阵 + move 语义差分，LP64 与 `-m32` 均 `RESULT: PASS`）+ 上述单元测试。

### 5.3 move 12 行

- 1.0.5 探针 `p_move_boundaries.cpp` 复跑：`move(非平凡左值)` 源未被搬、数组/const/volatile/函数左值引用形态、`exchange` copy/tag 两入口、`move_if_noexcept` 申报分支全部 PASS。
- 与 `std::exchange`/`std::swap` 可观察语义对拍（`probes/move_semantics.cpp`；同实参、copy-only/资源类型、自交换、数组、copy-only 回退）：**对象状态/返回值 0 差异**（副本计数差异属交付形态边界，非语义差异；`run_semantic_diffs.sh [--m32]` 输出 `RESULT: PASS`）。
- 12 行边界（无 `T&&`/无 `noexcept`/无引用折叠/载体交付形态）全部可复现，**不可升级 A**。

### 5.4 bitset 2 行

- LP64 与 `-m32` 两档 `p_bitset_uint64.cpp` 输出与 1.0.5 记录（`probe-output.txt`/`probe-output-m32.txt`）**逐行一致**：64 位低 N 位截断、N>64 高位清零、`to_ullong` 64 位往返、N=65 置 bit64 抛 `overflow_error`、`bitset<0>`=0、返回载体 `sizeof*8==64`。
- B 边界（C++98 无 `unsigned long long` 词法 → `detail::uint64_t` 载体）不变，不可升级 A。

### 5.5 输入数据缺陷修正（traceability）

`b-actions/meta-extensions.csv` 的 `bitset-2`（row 221）`evidence` 单元格被逗号截断（只剩 `测试证据 ambiguous)\`；...`）。本目录 CSV 已按 1.0.5 证据原文补全为「契约 bitset.md §1#3；测试证据 `unit/bitset/bitset_construct_test.cpp:TEST(BitsetConstruct, FromUint64KeepsLowBitsAndHighHalf)`；探针 ...」；1.0.5 的 b-actions CSV 保持只读不改。

## 6. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/functional/invoke.hpp` | +约 110 行：`_Invoke_weak_return<bool,_Res>` 分派（18 个辅助方法）+ 18 个非成员指针 invoke 重载改用其返回（BUG-108-META-01） |
| `include/cxx14/detail/platform/compiler/attributes.hpp` | +`CXX14_ALIGNOF_DIRECT`（MSVC/GNU 两分支）+ 位置约定注释（BUG-108-META-02） |
| `include/cxx14/type_traits/type_traits.hpp` | `alignment_of` 改 `alignment_of_impl` 分派（类且抽象→直接对齐）、`union_align_of` 复用；B32/B33 注释 | 
| `tests/unit/functional/support_functional_fixtures.hpp` | +`NoResultCounter0..8`（无 result_type、带副作用、返回非 void） |
| `tests/unit/functional/invoke_test.cpp` | +`WeakResultVoidTargetInvokesAndDiscards` |
| `tests/unit/functional/reference_wrapper_test.cpp` | +`WeakResultVoidTargetOperatorCall` |
| `tests/cxx14/functional/functional_cxx14_a_review_test.cpp` | +`FunctionalCxx14BReview,WeakResultTargetIsCallableWithVoidResult`（decltype 锁边界） |
| `tests/unit/type_traits/aligned_test.cpp` | +`AlignmentOfAbstractClass`（`alignment_of`/`aligned_union` 抽象类；`-m32` 回归锁） |
| `docs/test-contract/functional.md` | +1.0.8 B 收口章节；#13/#17 边界与证据；#28/#29 bind 弱结果补登记；§7-5 修订 |
| `docs/test-contract/type_traits.md` | +1.0.8 B 收口章节；B32/B33 边界与证据；TU/TEST 计数 |
| `docs/test-contract/move.md` / `bitset.md` | +1.0.8 B 收口章节（复核证据/计数） |
| `docs/API分析/api-surface/b-review/` | 本文件 + `meta-extensions.csv`（221 行）+ `probes/` + `scripts/` |

未改动：`classification/*.csv`、`b-actions/*.csv`（历史只读）、1.0.4/1.0.5/1.0.7 已实现 A 行语义、C/D 类判定。

## 7. 门禁证据（本 worktree 实跑，串行、每条 ≤2 核）

| 门禁 | 命令 | 结果 |
|---|---|---|
| 默认 ctest（strict `-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O2`，INFRA ON） | `ctest --test-dir build -j2 --output-on-failure` | **259/259 PASS**（100% tests passed, 0 failed；含 17 模块单元/集成/回归/负向/契约/平台/层/API/安装/假绿等 infra） |
| 负向用例 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 2 --gate` | **282 项，FAIL 0 项 PASS**（全部负向 FAIL-AS-EXPECTED，含 meta 模块） |
| tools 测试 | `python3 -m pytest tools/tests -q` | **1309 passed** |
| tools 覆盖率 | `python3 -m pytest tools/tests -q --cov=tools --cov-branch --cov-config=tools/tests/coverage.ini --cov-fail-under=100` | **TOTAL 7894 stmts / 2938 branches = 100.00%**（Missing 0） |
| tools 审计 | `python3 tools/tools_audit.py --repo . --gate` / `--profile tests --gate` | **PASS**（PMD-lite 0 违规、CPD 0 重复块、例外 0 条） |
| 契约对账 | `python3 tools/check_contract_refs.py --repo .` | **23 项 FAIL 0 PASS**（新增 TEST 标记无幽灵/未覆盖） |
| 平台/层/纯度/布局/包含/std_deps | `tools/platform_guard.py --gate` / `layer_guard.py --gate` / `test_purity.py --gate` / `check_layout.py` / `check_test_includes.py` / `probe_std_deps.py --repo . --gate` | **PASS**（10/0、158 头 0 违规、8/0、847 条 include 0 违规、16 项 FAIL 0） |
| install/export | `tools/install_export_guard.py --repo . --gate` | **PASS**（violations=0；下游 find_package 真编译/真运行） |
| 反假绿 | `tools/fake_green_guard.py --repo . --build-dir build --cxx g++ --gate` | **PASS**（violations=0，源对账一致） |
| C++ 覆盖率 | `cmake -S . -B build-cov -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON` → build → 全量 ctest → `ctest -R coverage_gate` | 见 §7.1（17 模块 line/branch 100%，本轮新增 invoke/type_traits 行全覆盖） |
| 三机验证 | ubuntu26/win11/macarm | 由 task-14（1.0.8 整合）执行；本组提供 `-m32` / clang 证据（§5.1、§7.2） |

### 7.1 C++ 覆盖率（17 模块 line/branch 100%，本轮新增行全覆盖）

```bash
cmake -S . -B build-cov -DCMAKE_BUILD_TYPE= \
  -DCMAKE_CXX_FLAGS="-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O2" \
  -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON
cmake --build build-cov -j2
ctest --test-dir build-cov -j2 --output-on-failure   # 260 项（含 coverage_gate 并行竞态，单独复跑）
ctest --test-dir build-cov -R coverage_gate          # 1/1 PASS
```

实测（`tools/coverage_report.py --build-dir build-cov --gate`，gcov 后端）：**合计 line 14542/14542 = 100.0%、branch 2603/2603 = 100.0%**；17 模块全部 100%（functional 1228/1228 行、245/245 分支——含本轮 `invoke.hpp` 新增的 `_Invoke_weak_return` 全部行；type_traits 4/4 行，纯编译期头口径；聚合头 memory 0 可执行行已登记）。`ctest -R coverage_gate` 单独复跑 **1/1 PASS**。
> 附带维护：`docs/test-contract/functional.coverage-exceptions` 的 `invoke.hpp:248` EH 锚点随 1.0.8 插入行漂移到 `:358`，已按工具要求人工复核后**重新登记**（sha 不变 `c2b7df6201fd`，仍是同一收尾行 `}` 的 gcov EH 映射伪影），未新增/删除例外。

### 7.2 平台矩阵（i386 修复与本轮改动的跨编译器证据）

| 平台/编译器 | 证据 | 结果 |
|---|---|---|
| Linux x86_64 · g++ 15.2.0 · `-std=c++98` strict | 默认 ctest（259 项） | PASS |
| Linux x86_64 · g++ 15.2.0 | `probes/run_cross_mode_diff.sh`（1201 行，34 行登记边界差异，C++14 档 0 差异）、`run_semantic_diffs.sh`（376 例 + move 语义 0 差异） | PASS |
| Linux **i386 ILP32 `-m32`** · g++ 15.2.0 · `-std=c++98` | `run_cross_mode_diff.sh --m32`（1201 行，30 行登记边界差异；BUG-108-META-02 修复后抽象类不再报错、`alignment_of<Abstract>=4`=std）、`run_semantic_diffs.sh --m32`（0 差异）、`b-actions/probes/p_bitset_uint64.cpp -m32`（与记录一致）、`tests/unit/type_traits/aligned_test.cpp` 的抽象类断言（`-m32` 下为回归锁，修复前编译失败） | PASS |
| Linux x86_64 · clang++ 22.1.2 · `-std=c++98` strict | 伞头 + `invoke`/`refwrap` 弱结果 + `alignment_of<抽象类>`/`aligned_union<抽象类>` 编译并运行 | PASS |
| Linux x86_64 · clang++ 22.1.2 · `-std=c++14` | 新增 `tests/cxx14/functional/functional_cxx14_a_review_test.cpp`（decltype 断言）语法检查 | PASS |
| win11 / macarm | 由 task-14（1.0.8 整合）三机验证执行；本轮改动只含标准 C++98 语法 + 既有平台层宏，MSVC/AppleClang 路径与 1.0.7 相同 | 待整合任务 |

> 说明：§7 表格为 1.0.8 B 收口追加测试/修复后的本机实测；`-m32` 相关证据见 §5.1 与 §7.2（i386 修复的编译/运行复现）。

## 8. 复现命令

```bash
# 1) 行级闭合校验（期望 RESULT: PASS）
python3 docs/API分析/api-surface/b-review/scripts/check_closure_108_meta.py --repo .

# 2) 跨标准档差分（期望：C++14 档 0 差异；C++98 档差异=登记边界集合，34 行 LP64 / 30 行 -m32）
bash docs/API分析/api-surface/b-review/probes/run_cross_mode_diff.sh
bash docs/API分析/api-surface/b-review/probes/run_cross_mode_diff.sh --m32

# 3) 1.0.5 边界探针（正例 + 负例，输出应与 b-actions/probes/probe-output*.txt 一致）
bash docs/API分析/api-surface/b-actions/probes/run_boundary_probes.sh

# 4) 定向单元/标准档测试
ctest --test-dir build -R "functional|type_traits|move|bitset|cxx14" -j2 --output-on-failure

# 5) 严格档全量
cmake -S . -B build -DCMAKE_BUILD_TYPE= \
  -DCMAKE_CXX_FLAGS="-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O2" \
  -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build build -j2 && ctest --test-dir build -j2 --output-on-failure
```

## 9. 行级闭合

```text
冻结 B 行       225（meta 219 + bitset 6）
b-actions       225 = 221 B 行 + 4 行（1.0.5 upgrade-A，bitset hash）
b-review        221 = keep 205 + fix 16 + upgrade 0
模块分布        functional 130 / type_traits 77 / move 12 / bitset 2
1.0.7 全局 B    1584 = core 847 + runtime 516 + meta 219 + bitset 2   ✔
未处置/未知/重复 0 / 0 / 0；class_1_0_7 非 B 0；空列 0
RESULT: PASS
```

## 10. 与历史口径的关系（保留历史，不覆写）

- 1.0.3 冻结分类 CSV（A/B/C/D 1472/1580/297/652）、1.0.5 口径（A/B 1482/1570）、1.0.7 口径（A/B 1468/1584）**均未改动**；本轮无 A/B 互转，1.0.8 全局口径仍为 **A 1468 / B 1584 / C 297 / D 652 = 4001**。
- 1.0.7 `classification-1.0.7.md` §3 的「1.0.8 同步分类表/b-actions」建议针对 runtime 组 14 行降级与 extra-audit 判定，与本组（meta）无关；本组无计数变化，不触碰冻结 CSV。
- 本文件与 CSV 是 1.0.8 对 meta 组 B 面的最终处置记录；后续若升级 C++11 交付面等政策变化，需新开版本重新分类。
