# `functional` —— 1.0.6 API 对照表（A/B/C/D）

> 1.0.6「每模块 API 对照表」· 模块 `functional` · 基线 1.0.5（分支 `feat/106-docs-meta`）。
> **数字口径**：1.0.5 冻结口径 **A 1482 / B 1570 / C 297 / D 652 = 4001 行**（本模块无 1.0.5 升级行）。
> **输入**：分类 [`classification/meta-extensions.csv`](../api-surface/classification/meta-extensions.csv)、1.0.5 处置 [`b-actions/meta-extensions.csv`](../api-surface/b-actions/meta-extensions.csv) / [`.md`](../api-surface/b-actions/meta-extensions.md)、差量 [`diff/differences.csv`](../api-surface/diff/differences.csv)、参考/目标面 [`reference/functional.md`](../api-surface/reference/functional.md) / [`target/functional.md`](../api-surface/target/functional.md)、契约 [`../../test-contract/functional.md`](../../test-contract/functional.md)、1.0.5 口径报告 [`classification-1.0.5.md`](../api-surface/classification-1.0.5.md)。
> **两套账说明**：契约 §1 为 58 行（A38/B16/C2/D2），本篇 A/B/C/D = 200/130/40/65 为**差异行**口径（逐声明），映射见 §6。

## 1. 范围与公开头

| 项 | 内容 |
|---|---|
| 模块 / 公开头 | `functional`；聚合头 `<cxx14/functional/functional.hpp>`；8 个公开头：`functional.hpp`(43)、`bind.hpp`(3872)、`function.hpp`(5388)、`function_objects.hpp`(176)、`invoke.hpp`(1272)、`mem_fn.hpp`(1784)、`reference_wrapper.hpp`(384)、`result_of.hpp`(839)，合计 13758 行 |
| 标准头 / 条款 | `<functional>`：C++14 [func.wrap.func]（20.9.11：function/bad_function_call/[func.wrap.func.con]/[inv]/[mod]/[targ]/[cap]）、[func.bind]（20.9.9）、[func.bind.place]（20.9.9.3）、[func.bind.isbind]/[func.bind.isplace]、[func.memfn]（20.9.10）、[refwrap]（20.9.4）、[func.require]（INVOKE）、[comparisons]（20.9.6 + C++14 透明）、[arithmetic.operations]/[logical.operations]/[bitwise.operations]（20.9.7）、[unord.hash]（20.9.13）、[depr.function.objects] |
| 参考面 | GCC 6.4 `<functional>` 及 `bits/functional_hash.h`、`bits/refwrap.h`、`bits/std_function.h` |
| 1.0.4 A-impl | `std::bit_not<T>` 非透明形态（2 行 A，本模块唯一 1.0.4 实现项）；透明 `bit_not<void>` 等属 C |
| 测试 / 负向 | `tests/unit/functional/`（8 TU / 67 TEST）、`tests/regression/functional/`（4 TU / 14 TEST）、`tests/negative/functional/`（18 条） |
| 1.0.5 计数 | **A 200 / B 130 / C 40 / D 65 = 435**；C++98 inherited 92 / C++14 delta 343 |

## 2. A/B/C/D 对照表（1.0.5 口径，共 435 行）

### 2.1 A —— 语义等价（200 行，含 1.0.4 A-impl 2 行）

| 标准条款（族） | 行数 | 目标状态 | 边界 | 证据 / 契约锚点 |
|---|---:|---|---|---|
| [comparisons]/[logical.operations] 20.9.6 比较/逻辑函数对象族（less/greater/equal_to/logical_* 的 `X`+`operator()`+`is_transparent`） | 40 | 已提供等价 | 透明 `void` 特化另属 C（C++98 无 `decltype`） | 契约 `#1`–`#5`；`unit/functional/function_objects_test.cpp` |
| [unord.hash] 20.9.13 `hash` 主模板与算术/浮点/指针特化 | 35 | 已提供等价 | 由 `detail/container/functional_hash.hpp` 提供、顶层 `using` 公开；抽取口径漏采（artifact） | `meta-extensions.md` §4.3 G2；probe `hash<int>`/`hash<long long>` PASS |
| [func.wrap.func.con] 20.9.11.2 function 构造族（0~8 元定长展开） | 27 | 已提供等价 | 0~8 元定长（>8 元不可用，另属 B） | 契约 `#34`/`#38`–`#39`；`unit/functional/function_lifecycle_test.cpp` |
| [func.wrap.func.targ] 20.9.11.7 `function::target`/`target_type`/`result_type` | 27 | 已提供等价 | 无（定长展开逐档） | 契约 `#46`–`#48`；`function_lifecycle_test.cpp` |
| [arithmetic.operations]/[bitwise.operations] 20.9.7 非透明算术/位运算对象 | 20 | 已提供等价 | 透明特化另属 C；`bit_not<T>` 2 行为 1.0.4 A-impl | 契约 `#58`（bit_not）；`function_objects_test.cpp` |
| [func.wrap.func.mod] 20.9.11.4 function 修改器（赋值/swap） | 18 | 已提供等价 | 无 | 契约 `#42`；`function_lifecycle_test.cpp` |
| [func.wrap.func] 20.9.11 function 类模板/析构 | 17 | 已提供等价 | 0~8 元定长（定长上限另属 B） | 契约 `#33`/`#35`；`function_lifecycle_test.cpp` |
| [comparisons] 20.9.6 p2 比较函数对象（非透明形态族） | 4 | 已提供等价 | — | 契约 `#1`–`#3` |
| [refwrap] 20.9.4 `reference_wrapper`/`ref`/`cref`/`get`/转换 | 3 | 已提供等价 | 构造配对噪声 | 契约 `#15`–`#16`、`#18`–`#19`；`reference_wrapper_test.cpp` |
| [refwrap] 20.9.4 p2 `reference_wrapper` 构造/赋值 | 3 | 已提供等价 | 右值拒绝重载属表示差异 | 契约 `#18`–`#19` |
| [refwrap] 20.9.4 p3-4 `get`/`operator T&` | 2 | 已提供等价 | — | 契约 `#15`–`#16` |
| [func.wrap.func.con] 20.9.11.2 p1 function 默认构造 | 1 | 已提供等价 | 表示差异 | 契约 `#34` |
| [func.wrap.func.con] 20.9.11.2 p4 function 拷贝构造 | 1 | 已提供等价 | 表示差异 | 契约 `#35` |
| [comparisons] 20.9.6 p3 `less<void>::operator()` 透明比较 | 1 | 已提供等价 | 仅比较 `void` 特化按 C++98 能力提供 | 契约 `#2` |
| [func.memfn] 20.9.10 `mem_fn(pmf/pmd)` | 1 | 已提供等价 | `_Mem_fn` 0~8 元/SFINAE 边界另属 B（`#23`） | 契约 `#20`–`#22`；`unit/functional/mem_fn_test.cpp` |

- A 行按 diff_type：reference_only 99、target_only 86、signature_mismatch 13、kind_mismatch 2。A 中 99 行 reference_only 主要是抽取配对 artifact（`using` 类模板/内部链接 const/宏值漏采；§4.3 G1/G2 合计约 95 行覆盖 A 面，另 G3 placeholders 29 行属 B），不是缺面。
- **1.0.4 A 实现项**：`std::bit_not<T>` 类模板 + `operator()` 共 2 行（契约 `#58`，`function_objects.hpp`）；透明 `bit_not<void>` 属 C，不计入 A。

### 2.2 B —— 可复现边界（130 行 / 10 组，全部保留 B、无升级）

| # | 边界组（标准条款） | 行数 | 目标状态 | 可复现边界（C++98） | 契约锚点 / 证据 |
|---:|---|---:|---|---|---|
| 1 | `function(const tag<function>&)` tag 载体移动构造（[func.wrap.func.con]） | 10 | 保留 B | 无移动构造：转移存储且源变空（std 仅要求 moved-from 有效未指定） | `functional.md #36`；`unit/functional/function_lifecycle_test.cpp` |
| 2 | `function` 模板构造 Lvalue-Callable（[func.wrap.func.con] p2/p3） | 10 | 保留 B | `__is_lvalue_callable` SFINAE 近似；残余 cv/实参类型近似已修 | `#37`/`#56`；`function_lifecycle_test.cpp` |
| 3 | `placeholders::_1.._29`（[func.bind.place]） | 29 | 保留 B | 已全部提供（target.csv 变量行漏采属抽取口径）；C++98 bind 调用元数上限 8 → `_9.._29` 仅 trait 可判；namespace-scope const 为内部链接 | `#24`；`unit/functional/bind_test.cpp` |
| 4 | `function<R(Args...)>` 0~8 元类模板 | 9 | 保留 B | C++14 变参类模板 ↔ C++98 0~8 元 9 个偏特化；9 元不完整类型（负向 `neg_functional_function_nine_arguments.cpp`） | `#33`（A→B）；负向 1 条 |
| 5 | `function::operator bool`（[func.wrap.func.cap]） | 9 | 保留 B | 无 `explicit` 转换函数：隐式 `operator bool`，判空语义正确、无 `operator==(nullptr_t)` 本体 | `#43`；`function_lifecycle_test.cpp` |
| 6 | `bind(f, b0..b7)` 0~8 个绑定实参/`tag` 形参族（[func.bind]） | 27 | 保留 B | 定长重载 0~8 个绑定实参（9 个负向拒绝）；调用实参须左值；绑定实参按值 decay；tag 形参返回 `rvalue<_Bind>` 载体 | `#28`/`#29`；`bind_test.cpp`；负向 `neg_functional_bind_nine_args.cpp` |
| 7 | `function` 模板赋值 Lvalue-Callable（[func.wrap.func.mod]） | 9 | 保留 B | 同 #37 约束；临时构造 + swap 强异常安全 | `#40`；`function_lifecycle_test.cpp` |
| 8 | `reference_wrapper<T>::operator()` 0~8 元定长（[refwrap] p2） | 9 | 保留 B | 0~8 元定长（9 元无候选，负向 `neg_functional_refwrap_nine_args.cpp`）；实参须左值；无 `result_type` 目标返回 void（弱结果边界） | `#17`；`reference_wrapper_test.cpp`；负向 1 条 |
| 9 | `function::operator()` 0~8 元定长（[func.wrap.func.inv]） | 9 | 保留 B | 0~8 元定长；>8 元随 `#33` 类模板上限不可用；非引用形参按值转发、引用形参保持引用 | `#44`；`function_call_test.cpp` |
| 10 | `function` tag 载体移动赋值 | 9 | 保留 B | 无移动赋值：源变空（同 #36 源空契约） | `#41`；`function_lifecycle_test.cpp` |

- 1.0.5 复核（`b-actions/meta-extensions.md` §3、§10）：**130 行全部保留 B，无升级**；契约标签修正 `#33` A→B、`#17/#28/#44` A（B 边界注记）；新增负向 2 条（function 9 元/refwrap 9 元）。
- 不升级理由：定长元数上限（C++98 无变参模板）、无右值引用（tag 载体）、无 `explicit`/`noexcept`/`nullptr_t` 语法、内部链接 const 对象身份不可观察等价。

### 2.3 C —— C++98 不可诚实模拟、显式不提供（40 行）

| 族 | 行数 | 标准条款 | 目标状态 | 边界 / 负向证据 |
|---|---:|---|---|---|
| 透明算术/位运算函数对象 10 族 ×3 行（`plus<void>`…`plus`/`operator()`/`is_transparent`） | 30 | C++14 [arithmetic.operations]/[bitwise.operations] 20.9.7 | 不提供 | 透明特化需 `decltype` 推导异构返回类型；probe 实测 `cxx14::plus<void>` 编译失败 |
| `hash<char16_t/char32_t>` | 4 | [unord.hash] 20.9.13 | 不提供 | C++98 无 `char16_t/char32_t` 语法（标准版本分支之外不可拼写） |
| `function` 与 `nullptr_t` 的 `==`/`!=` 比较 | 4 | [func.wrap.func] 20.9.11.6 | 不提供 | C++98 无 `nullptr_t`；空 function 的 C++98 写法是空函数指针/成员指针（`#49`） |
| `function(nullptr_t)` 构造 | 1 | [func.wrap.func.con] + [func.wrap.func.nullptr] | 不提供 | 同上（`#49`，负向固化） |
| `function::operator=(nullptr_t)` | 1 | [func.wrap.func.mod] + [func.wrap.func.nullptr] | 不提供 | 同上（`#49`） |

> 本模块 C 40 行均已在契约 §1 `#49` 与负向用例登记；`__cpp_lib_transparent_operators` 宏按 D 政策不定义（见 2.4）。

### 2.4 D —— 废弃 / 内部名 / 扩展政策 / 宏白名单（65 行）

| 子类 | 行数 | 标准条款 | 目标状态 | 边界/内容 | 契约锚点 |
|---|---:|---|---|---|---|
| D-废弃（C++11 弃用、C++17 移除） | 57 | [depr.function.objects] | 不提供 | `not1/not2/ptr_fun/mem_fun*/mem_fun_ref*`（各型别 typedef）、`pointer_to_unary/binary_function`、`unary_function`/`binary_function` 基类、`unary_negate`/`binary_negate` | 契约 `#50`；`function_objects.hpp:15-17` 注释 |
| D-内部名 | 5 | 无 std 对应（内部辅助名） | 不承诺（建议移 `detail/`） | `functional_contract`（测试钩子）2、`is_reference_wrapper` 2（非 std 公开 trait）、`namespace variadic` 前向声明 1 | 契约 `#27` 建议改内部名；`extra-audit` §5-H5 |
| D-扩展政策 | 1 | 无 C++14 std 对应（[func.invoke] 为 C++17 条款） | 保留但单列 extension，不计 std 兼容面 | `invoke`（本库作为 INVOKE 语义公开扩展） | 契约 `#6`–`#14` |
| D-废弃 | 1 | [meta.trans.other]（TR1 弱结果类型口径；C++17 废弃/C++20 移除） | 不计 std 兼容面（保留供内部/future 消费） | `cxx14::result_of` 公开 `using` | 契约 `#53`；`type_traits.md D03` |
| D-宏白名单/SD-6 | 1 | SD-6 C++14 特性测试宏 | 不提供 | `__cpp_lib_transparent_operators`（C++98 档不定义） | `cxx14.md §7 B-8` |

### 2.5 计数闭合（1.0.5 口径）

| 类 | 行数 | diff_type 构成 | 1.0.3→1.0.5 |
|---|---:|---|---|
| A | 200 | reference_only 99 / target_only 86 / signature_mismatch 13 / kind_mismatch 2 | 不变 |
| B | 130 | reference_only 31 / target_only 90 / signature_mismatch 9 | 不变（130 行保留 B） |
| C | 40 | reference_only 39 / signature_mismatch 1 | 不变 |
| D | 65 | reference_only 54 / target_only 7 / module_mismatch 4 | 不变（F3 修正后口径） |
| **合计** | **435** | ref_only 223 / target_only 183 / sig_mismatch 23 / kind 2 / module 4 | — |

## 3. C++98 inherited vs C++14 delta

| 类 | C++98 inherited | C++14 delta | 行数 | 说明 |
|---|---:|---:|---:|---|
| A | 35 | 165 | 200 | 35 行 inherited = C++98 已存在的非透明比较/算术/位运算函数对象（`less`/`plus`/`equal_to`… 的 `X` 与 `X::operator()`）；其余为 C++11 设施 |
| B | 0 | 130 | 130 | 定长/tag 载体边界全部对应 C++11 设施 |
| C | 0 | 40 | 40 | 透明特化/`nullptr_t`/char16-32 均为 C++11 起设施 |
| D | 57 | 8 | 65 | 57 行 inherited = C++98 时代适配器（C++11 起弃用）；8 行 delta = `invoke`/`result_of`/feature 宏等后 C++98 政策项 |
| **合计** | **92** | **343** | **435** | 全部（含 inherited）只在 C++98 编译档以 C++98 形态提供 |

- 「inherited」含义：该实体在 GCC 6.4 的 C++98 参考面（`reference-cxx98.csv`）中也存在，可直接转发/复用，不需按 C++14 delta 实现；「delta」含义：C++98 参考面无、由本库以 C++98 载体模拟或政策不提供。

## 4. 扩展模块政策说明（与 functional 的边界）

| 扩展模块 | 与 functional 的关系 | 政策 |
|---|---|---|
| `move` | `function`/`bind` 的 tag 载体移动构造/赋值（B 组 #1/#10）依赖 `tag<T>`/`rvalue<T>`；`bind(tag<F>…)` 返回 `rvalue<_Bind>` 载体 | tag/rvalue 载体属 move 的 D-扩展面；functional 侧只登记「源变空/载体交付」B 边界，不把载体写成 std 等价 |
| `variadic` | bind/reference_wrapper/function 的 0~8 元定长展开与 `variadic` 元数政策同源；`_1.._29` 调用上限 8 与 `variadic::construct` 上限 8 一致 | variadic 159 行全 D-扩展政策；functional 定长上限记 B（不升 A） |
| `version` | 无直接依赖 | version 7 行 D-扩展政策 |
| `detail` | 函数对象/hash 实体位于 `include/cxx14/detail/container/functional.hpp`/`functional_hash.hpp`，经顶层 `using` 公开 | 内部实现不承诺兼容；风险提示：抽取器需按 namespace 而非路径识别公开名（`meta-extensions.md` §4.3 G1/G2） |
| 扩展公开名 | `invoke`（C++17 名）、`function_objects` 的 `cxx14::` 名 | D-扩展政策单列，不计 std C++14 兼容面 |

## 5. GCC 6.4 差异摘要

| 指标 | 值 |
|---|---:|
| GCC 6.4 reference 行数 | 279 |
| target 行数 | 235 |
| matched 声明对 | 27 |
| 差异行（本模块） | **435**（reference_only 223 / target_only 183 / signature_mismatch 23 / kind_mismatch 2 / module_mismatch 4） |

- **差异性质**：本模块是差量最大的 meta 模块，reference_only 223 行中约 130 行为**抽取配对 artifact**（`using` 类模板、内部链接 `const` 占位符、宏值/`constexpr` 表示漏采），不是缺面；真正缺面集中在 C 40 行（透明特化/nullptr_t/char16-32）。
- **module_mismatch 4 行**：`std::binary_function` 族 ↔ `cxx14::binary_function`（target 归类 smart_ptr），属跨模块实体配对，不改变 D-废弃判定。
- **标准版本差异**：GCC 6.4 C++14 提供透明 `less<>` 等全套（[comparisons] p3）；本库按 C++98 可表达性只提供非透明形态 + 部分 `void` 特化（A 20 行中 `less<void>::operator()` 1 行），其余透明特化落 C/D。

## 6. 契约/测试锚点与两套账换算

- **契约计数**（`../../test-contract/functional.md`）：§1 共 58 行 = A 38 / B 16 / C 2 / D 2（R2 起 `#27` A→B；1.0.5 `#33` A→B；1.0.4 A-impl 新增 `#58`）。差异行 435 = 契约 58 行的逐声明展开（0~8 元偏特化/重载、`std::`/`cxx14::` 双面、`::type`/`operator()` 成员行）。
- **关键锚点**：`#24` placeholders、`#28`/`#29` bind、`#33`/`#36`/`#37`/`#40`/`#41`/`#43`/`#44` function 定长与 tag 载体、`#17` reference_wrapper 调用、`#58` `bit_not<T>`、`#49` nullptr_t（C）、`#50` 废弃族（D）。
- **测试/负向**：`tests/unit/functional/`（8 TU/67 TEST）、`tests/regression/functional/`（4 TU/14 TEST）、`tests/negative/functional/`（18 条，含 1.0.5 新增 function/refwrap 9 元）；探针 `b-actions/probes/p_functional_boundaries.cpp`；契约对账 `python3 tools/check_contract_refs.py --repo . --module functional`。
- **证据文件**：`b-actions/meta-extensions.md` §3（130 行 / 10 组）+ §6（探针与 8 个负例）。

## 7. 复现

```bash
cd docs/API分析/api-surface
python3 - <<'PY'
import csv
rows=[r for r in csv.DictReader(open('classification/meta-extensions.csv')) if r['module']=='functional']
print('A/B/C/D =', {c: sum(r['class']==c for r in rows) for c in 'ABCD'}, '总', len(rows))
PY
# 期望输出：A/B/C/D = {'A': 200, 'B': 130, 'C': 40, 'D': 65} 总 435
```

> 本篇为 1.0.5 口径的模块切片；全库校验：A1482 + B1570 + C297 + D652 = 4001。1.0.6 文档任务不改源码、不改分类 CSV。
