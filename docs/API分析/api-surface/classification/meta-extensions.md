# meta/extensions 模块 A/B/C/D 深度分类（1.0.3 · task-11）

> 任务：1.0.3 「A/B/C/D 深度分类」task-11，范围 **type_traits / functional / move / variadic / detail / version**。
> 输入：`docs/API分析/api-surface/diff/differences.csv`、`diff/summary.md`、`extra-audit.md`、
> `docs/test-contract/{type_traits,functional,move,variadic,cxx14}.md`、`docs/API分析/{11-functional,14-move,17-type_traits,20-variadic}.md`；必要时查 `include/` 与 GCC6.4 参考头。
> 分支：`feat/103-class-meta`（worktree `103-class-meta`，基线 `main bec4d740`）。
> 产物：本文件 + [`meta-extensions.csv`](meta-extensions.csv)（**逐行** 1056 行 = 本范围 `differences.csv` 全部差异行，覆盖经多重集精确核对 1056/1056）。
> 边界：只做静态分类与证据核对，不改源码/契约/测试/其它分类文件；探针仅用 `-fsyntax-only` 编译检查（不写 repo）。

## 0. 结论摘要

- 范围差异行 **1056**：**A 326 / B 219 / C 70 / D 441**（A 全部为“语义等价/已提供/表示差异”，B 为有边界近似，C 为 C++98 不可诚实模拟且不提供，D 为废弃/内部名/扩展政策/宏白名单）。
- **1.0.4 A 类库实现项：0 项**。本组模块的 A 差异全部为“目标面已等价提供、只是在 CSV 中因表示/抽取口径未配对”。唯一 A 类动作是**修公开面抽取工具**（using-declaration 类模板、内部链接 const 占位符、宏值/`constexpr` 表示等漏采），否则 1.0.4 会做无效实现。
- **1.0.5 B 类：219 行**，集中在 functional 定长/tag 载体边界（130）、type_traits 内建/定长近似（77）、move 载体（12）。全部已有契约边界登记与测试/负向用例，是“登记+门禁”工作，不是新实现。
- **扩展模块政策**：move 136 行（A 3 / B 12 / D 121）、variadic 159 行（D 159）、version 7 行（D 7）必须按“扩展公开面”单列，不能计入 std C++14 兼容面；其中 move `move_detail`（92 行）与 variadic `variadic::detail`（1 行）属内部名暴露，建议后续 detail 化。
- **硬性要求合规（lead 2026-12-15 补充）**：A/B 中 **0 行 C++17+ 设施**；上述扩展 API（move/variadic/version 扩展名、functional `invoke`/`functional_contract`/`is_reference_wrapper`、detail 宏）全部落 **D**；C++17 名字 `invoke` 与已废弃 `result_of` 均落 **D**（见 §13 自检）。
- **detail 模块 68 行 100% 宏**：不必也不应删除；按 `docs/test-contract/cxx14.md` §1 #7 / §7 B-8 宏残留白名单标 `internal`，不计 std 兼容面。
- **契约冲突/口径差异 9 处**（§10）：最关键是 `result_of` 提供与否（type_traits.md D03 vs functional.md #53）、functional 定长上限按 A 还是 B、move 契约自身 A/B 计数自相矛盾；另有 version 元数据陈旧（CSV 采到 1.0.1，当前 1.0.2）。
- **最大风险**：公开面抽取工具对 `using detail::container::plus` 一类“using-declaration 引入类模板”、`cxx14::placeholders::_N` 一类“内部链接 const 对象”、宏值/`constexpr` 表示漏采，导致本组 **约 130 行 reference_only 误报**（hash 35、函数对象 60、placeholders 29 等）；不修工具，1.0.4 会被误导去“补”已存在的接口。

## 1. 输入、范围与覆盖核对

- `differences.csv` 数据行 4001（不含 matched 1705 对）；本范围过滤 `module ∈ {type_traits, functional, move, variadic, detail, version}` 后 **1056** 行。
- 覆盖核对：将 `meta-extensions.csv` 与过滤后的 `differences.csv` 按 `(diff_type, module, kind, qualname, ref_declaration, tgt_declaration)` 多重集比较 → **完全一致（1056/1056）**；CSV `row_id` 1..1056 连续。
- 各模块原始规模（reference/target 行，来自 `diff/summary.md`）：type_traits 197/202、functional 279/235、move 0/136、variadic 0/161、detail 0/68、version 0/7。差异化行全部展开在 CSV。

### 1.1 按模块 × 类

| 模块 | 差异行 | A | B | C | D | diff_type 构成（行） |
|---|---|---|---|---|---|---|
| type_traits | 251 | 123 | 77 | 29 | 22 | kind_mismatch 2, module_mismatch 1, reference_only 70, signature_mismatch 102, target_only 76 |
| functional | 435 | 200 | 130 | 41 | 64 | kind_mismatch 2, module_mismatch 4, reference_only 223, signature_mismatch 23, target_only 183 |
| move | 136 | 3 | 12 | 0 | 121 | target_only 136 |
| variadic | 159 | 0 | 0 | 0 | 159 | target_only 159 |
| detail | 68 | 0 | 0 | 0 | 68 | target_only 68 |
| version | 7 | 0 | 0 | 0 | 7 | target_only 7 |
| **合计** | **1056** | **326** | **219** | **70** | **441** | — |

### 1.2 按 diff_type × 类

| diff_type | 行 | A | B | C | D |
|---|---|---|---|---|---|
| reference_only | 293 | 131 | 32 | 69 | 61 |
| target_only | 629 | 117 | 136 | 0 | 376 |
| signature_mismatch | 125 | 73 | 51 | 1 | 0 |
| kind_mismatch | 4 | 4 | 0 | 0 | 0 |
| module_mismatch | 5 | 1 | 0 | 0 | 4 |
| **合计** | **1056** | **326** | **219** | **70** | **441** |

说明：`reference_only` 是“参考面有、目标面无”的缺口视角（A=应实现到等价/B=边界可接受/C=不提供/D=废弃或不提供）；`target_only` 是“目标面有、参考面无”的多余面视角（A=表示/抽取差异或已等价、B=扩展近似、D=内部名/扩展政策/废弃）；两类同名 A/B/C/D 的判定语义在 §2 统一说明。

## 2. 判定口径（可复现）

### 2.1 四类定义（沿用 `docs/1.0.3计划书.md`）

- **A = 语义等价**：差异只是表示/载体/参数命名/模块归属/抽取配对，公开可观察语义与 C++14 参考设施等价；A 不隐藏已知边界。
- **B = 有边界近似**：语义目标一致，但存在已写明的边界（C++98 定长 0~8 元、tag/rvalue 载体、`const A&` 转发、内建/表达式探针近似、申报制 `nothrow_move`、载体交付形态等），边界有契约行/测试/负向用例。
- **C = C++98 不可诚实模拟且不提供**：语言层不可表达或表示会误导（alias template `_t`、`char16_t/char32_t`、`nullptr_t`、`decltype` 透明异构返回、`final` 判定、C++14 feature-test 宏等），显式不提供并有负向用例/语言边界说明。
- **D = 废弃/政策不提供**：含 4 个子类——**D-废弃**（C++11 弃用/C++17 移除，如 `not1`/`mem_fun*`/`ptr_fun`/`unary_function`/`has_trivial_*`/`is_pod`/`is_literal_type`/`result_of`）；**D-内部名**（内部实现名/命名空间出现在公开面，建议移 detail 或标注 internal）；**D-扩展政策**（本库扩展公开面 move/variadic/version/invoke，保留但单列，不计 std 兼容面）；**D-宏白名单**（宏无法命名空间隔离，白名单登记保留）。

### 2.2 分组与逐行关系

- `differences.csv` 每行在 `meta-extensions.csv` 都有独立一行（`row_id` 对应过滤后顺序）；`family` 列把同族重载/同一实体的派生行归组（便于 md 清单与统计）。
- 同族（如 `cxx14::function` 的 0~8 元展开）在 **CSV 逐行给类**；`class` 一致用于统计，个别行按自身差异细化。

### 2.3 关键规则（尤其“不得把近似写成 A”）

1. **表示 vs 语义**：template_params 仅形参改名的 mismatch、alias-vs-struct、base-class 分派、模块归属、抽取配对噪声 → **A**（无源码动作，标注“已提供/表示差异”）。
2. **C++98 定长化**：C++14 变参 ≠ 0~8 元定长 → **B**（上限即边界），即使契约原行写 A（如 functional #33/#44/#17/#28、move #11），本表按“近似不得写 A”下调为 B 并在 §10 登记口径差异。
3. **载体替换**：`tag<T>`/`rvalue<T>`/`const T&` 替代 `T&&`、`tag` 移动构造/赋值源变空、`exchange` 旧值以载体交付 → **B**。
4. **C++11 独有类型/语法**：`_t` alias、`nullptr_t`、右值引用、`constexpr` 成员、`decltype`、`char16_t/char32_t`、`final`、feature-test 宏 → **C**（不提供；在标准模式有精确分支的按契约说明，如 type_traits A29/B5）。
5. **废弃族**：C++11 弃用/C++17 移除 → **D-废弃**（不模拟；本库源码注释与 analysis 文档明确）。
6. **target_only 扩展面**：move/variadic 扩展模块名（tag/rvalue/move_traits/move_detail/typelist 算法/宏）、version 版本宏、C++17 `invoke` → **D-扩展政策**（保留 + 单列 extension，不计 std 兼容面）。
7. **target_only 内部名**：detail 宏、type_traits 探针、`move_detail`、`variadic::detail`、`functional_contract`、`is_reference_wrapper`、`none`、`aligned_union::size_value` → **D-内部名**（建议移 detail/降可见性或标注 internal）。
8. **std 同名但由扩展模块/其它模块提供**（swap 在 move、uint_least 在 cstdint、hash/函数对象在 `detail/container` 头内定义并在 `cxx14` 顶层 using、placeholders 在 bind.hpp 内部链接 const）→ **A（已等价）**，并在 §4.3 记录“抽取口径漏采”。

9. **lead 1.0.3 硬性要求（2026-12-15 补充）**：**C++17 及更高标准设施严禁记 A/B**（只能 C 或 D）；**超标准 API（本库扩展名/内部名）不得作为本库应提供的公开面**，一律落 D（扩展政策）或 C（不可模拟）。因此 variadic 模块 159 行（含 `tuple_size`/`tuple_element`/`construct`/typelist 算法/宏）全部记 D-扩展政策；契约 variadic.md 中的 A/B 能力分级仅作语义说明、不进本表 A/B。

### 2.4 证据口径

- 每条 CSV 的 `standard_ref` 给 C++14 条款/章节（或“无 std 对应（扩展/内部）”）；`reason` 给判定与边界；`action` 给建议；`evidence` 给 `differences.csv` 行、`ref=文件:行`/`tgt=文件:行`、`mismatch_fields` 与依据（契约行号、extra-audit 条目、探针）。
- 探针（本任务临时编译检查，未提交）：`g++ -std=c++98 -Wall -Wextra -I include -fsyntax-only <probe>`，覆盖 `cxx14::plus<int>`/`greater<void>`/`logical_and<void>`/`bit_and<int>`/`hash<int>`/`hash<long long>`/`result_of` 弱结果类型/`bind`/`ref`/`function`/`mem_fn` 与 type_traits 主要变换/属性 trait；另验证 `cxx14::plus<void>` 编译失败（C 类透明算术/位运算）。

## 3. 统计

### 3.1 A 类动作分布

- A 行 326：**1.0.4 实现项 0 行**；**A-已等价/表示差异 326 行**（均无源码动作）。
- A 行按 diff_type：reference_only 131（全部为“已提供但 CSV 未配对”，见 §4.3）、target_only 117（表示展开）、signature_mismatch 73（形参/载体表示）、kind_mismatch 4、module_mismatch 1。

### 3.2 宏差异

- 本范围宏行 **100**（detail 68 / version 7 / variadic 17 / functional 1 / type_traits 7）。classification 全部为 **D 政策项**（detail 宏白名单、version 扩展配置、variadic 扩展便利宏）或 **C**（type_traits 的 C++14 feature-test 宏 4 行 + functional `__cpp_lib_transparent_operators` 1 行）。

### 3.3 family Top 20（按行数）

| 模块 | 类 | family | 行数 |
|---|---|---|---|
| move | D | move_detail 内部实现 | 92 |
| variadic | D | 扩展面：variadic::construct（C++14 变参构造模拟） | 82 |
| functional | A | hash 特化（算术/浮点/指针/主模板） | 35 |
| functional | B | placeholders::_1.._29 | 29 |
| functional | A | function 构造行（定长展开） | 27 |
| functional | B | bind 定长展开 | 25 |
| type_traits | C | C++14 _t 别名模板 | 23 |
| detail | D | CXX14_COMPILER_*（编译器探测） | 21 |
| functional | A | function::target | 18 |
| variadic | D | 扩展宏 CXX14_TYPELIST*/CXX14_PP_NARG* | 17 |
| detail | D | CXX14_HAS_*（能力探测） | 11 |
| functional | B | function 模板构造（Lvalue-Callable） | 10 |
| type_traits | A | add_lvalue_reference 载体 | 10 |
| type_traits | D | type_traits 内部探针暴露 | 10 |
| functional | B | function tag 移动构造 | 9 |
| functional | B | function::operator bool | 9 |
| functional | A | function 析构（显式声明） | 9 |
| functional | A | function::swap | 9 |
| functional | A | function::target_type | 9 |
| move | D | rvalue<T> 持有式载体 | 9 |

## 4. A 清单

### 4.1 1.0.4 A 实现项：0 项

经逐行核对与探针验证，本范围 **不存在需要新增源码实现的 A 行**：

- type_traits（123 行）：偏特化/`::type`/类外定义/swap/uint_least 均已由 `type_traits.hpp` 的 detail 分派、`move` 模块 swap、`cstdint` 模块提供（§4.3）；说明段与偏特化行均为表示差异；
- functional（200 行）：`less`/比较/逻辑/算术/位运算函数对象由 `detail/container/functional.hpp` + 顶层 `using` 提供，`hash` 主模板与特化由 `detail/container/functional_hash.hpp` 提供，`ref/cref` 右值拒绝由 SFINAE 等价实现，`function()`/拷贝构造已存在；
- move（3 行）：平凡 `move` 与 `swap` 已提供；variadic/detail/version 无 A 行。
**因此 1.0.4 不应在本组模块做“补齐接口”的实现动作；应把动作投到工具/口径（§4.3、§8）**，否则会与已存在实现重复/冲突。

### 4.2 A-已等价/表示差异（按模块分组）

**type_traits**（123 行）

- `add_lvalue_reference 载体` ×10：cxx14::add_lvalue_reference、cxx14::add_lvalue_reference::type
- `remove_pointer 载体` ×9：cxx14::remove_pointer、cxx14::remove_pointer::type
- `integral_constant::value 类外定义` ×4：std::integral_constant::value
- `make_signed 偏特化载体` ×4：cxx14::make_signed、cxx14::make_signed::type
- `make_unsigned 偏特化载体` ×4：cxx14::make_unsigned、cxx14::make_unsigned::type
- `type_traits 表示差异 conditional` ×4：std::conditional、std::conditional::type
- `type_traits 表示差异 remove_const` ×4：std::remove_const、std::remove_const::type
- `type_traits 表示差异 remove_reference` ×4：std::remove_reference、std::remove_reference::type
- `type_traits 表示差异 remove_volatile` ×4：std::remove_volatile、std::remove_volatile::type
- `type_traits 表示差异 enable_if` ×3：std::enable_if、std::enable_if::type
- `type_traits 表示差异 extent` ×3：std::extent
- `type_traits 表示差异 is_array` ×3：std::is_array
- `type_traits 表示差异 is_function` ×3：std::is_function
- `type_traits 表示差异 rank` ×3：std::rank
- `type_traits 表示差异 remove_all_extents` ×3：std::remove_all_extents
- `type_traits 表示差异 remove_extent` ×3：std::remove_extent
- `type_traits 表示差异 add_const` ×2：std::add_const::type、std::add_const
- `type_traits 表示差异 add_volatile` ×2：std::add_volatile::type、std::add_volatile
- `type_traits 表示差异 decay` ×2：std::decay::type、std::decay
- `type_traits 表示差异 is_const` ×2：std::is_const
- `type_traits 表示差异 is_lvalue_reference` ×2：std::is_lvalue_reference
- `type_traits 表示差异 is_rvalue_reference` ×2：std::is_rvalue_reference
- `type_traits 表示差异 is_same` ×2：std::is_same
- `type_traits 表示差异 is_volatile` ×2：std::is_volatile
- `type_traits 表示差异 remove_cv` ×2：std::remove_cv::type、std::remove_cv
- `定宽整型别名` ×2：std::uint_least16_t、std::uint_least32_t
- `数组版 swap` ×2：std::swap
- `common_type::type 模块归属` ×1：std::common_type::type
- `declval` ×1：std::declval
- `is_reference<T&> 偏特化` ×1：cxx14::is_reference
- `make_signed 特化配对噪声` ×1：std::make_signed
- `make_unsigned 特化配对噪声` ×1：std::make_unsigned
- `type_traits 表示差异 add_cv` ×1：std::add_cv
- `type_traits 表示差异 add_lvalue_reference` ×1：std::add_lvalue_reference
- `type_traits 表示差异 add_pointer` ×1：std::add_pointer
- `type_traits 表示差异 has_virtual_destructor` ×1：std::has_virtual_destructor
- `type_traits 表示差异 integral_constant` ×1：std::integral_constant
- `type_traits 表示差异 is_arithmetic` ×1：std::is_arithmetic
- `type_traits 表示差异 is_base_of` ×1：std::is_base_of
- `type_traits 表示差异 is_class` ×1：std::is_class
- `type_traits 表示差异 is_compound` ×1：std::is_compound
- `type_traits 表示差异 is_empty` ×1：std::is_empty
- `type_traits 表示差异 is_enum` ×1：std::is_enum
- `type_traits 表示差异 is_floating_point` ×1：std::is_floating_point
- `type_traits 表示差异 is_fundamental` ×1：std::is_fundamental
- `type_traits 表示差异 is_integral` ×1：std::is_integral
- `type_traits 表示差异 is_member_function_pointer` ×1：std::is_member_function_pointer
- `type_traits 表示差异 is_member_object_pointer` ×1：std::is_member_object_pointer
- `type_traits 表示差异 is_member_pointer` ×1：std::is_member_pointer
- `type_traits 表示差异 is_object` ×1：std::is_object
- `type_traits 表示差异 is_pointer` ×1：std::is_pointer
- `type_traits 表示差异 is_reference` ×1：std::is_reference
- `type_traits 表示差异 is_scalar` ×1：std::is_scalar
- `type_traits 表示差异 is_signed` ×1：std::is_signed
- `type_traits 表示差异 is_union` ×1：std::is_union
- `type_traits 表示差异 is_unsigned` ×1：std::is_unsigned
- `type_traits 表示差异 is_void` ×1：std::is_void
- `type_traits 表示差异 make_signed` ×1：std::make_signed
- `type_traits 表示差异 make_unsigned` ×1：std::make_unsigned
- `type_traits 表示差异 remove_pointer` ×1：std::remove_pointer

**functional**（200 行）

- `hash 特化（算术/浮点/指针/主模板）` ×35：std::hash、std::hash::operator()
- `function 构造行（定长展开）` ×27：cxx14::function::function<type-parameter-0-0 ()>、cxx14::function::function<type-parameter-0-0 (type-parameter-0-1)>、cxx14::function::function<type-parameter-0-0 (type-parameter-0-1, type-parameter-0-2)>
- `function::target` ×18：cxx14::function::target、std::function::target
- `function 析构（显式声明）` ×9：cxx14::function::~function<type-parameter-0-0 ()>、cxx14::function::~function<type-parameter-0-0 (type-parameter-0-1)>、cxx14::function::~function<type-parameter-0-0 (type-parameter-0-1, type-parameter-0-2)>
- `function::swap` ×9：cxx14::function::swap、std::function::swap
- `function::target_type` ×9：cxx14::function::target_type、std::function::target_type
- `function::result_type` ×8：cxx14::function::result_type
- `function 拷贝赋值（定长展开）` ×7：cxx14::function::operator=
- `非透明/透明比较与逻辑函数对象 equal_to` ×5：std::equal_to、std::equal_to::operator()、std::equal_to::is_transparent
- `非透明/透明比较与逻辑函数对象 greater` ×5：std::greater、std::greater::operator()、std::greater::is_transparent
- `非透明/透明比较与逻辑函数对象 greater_equal` ×5：std::greater_equal、std::greater_equal::operator()、std::greater_equal::is_transparent
- `非透明/透明比较与逻辑函数对象 less_equal` ×5：std::less_equal、std::less_equal::operator()、std::less_equal::is_transparent
- `非透明/透明比较与逻辑函数对象 logical_and` ×5：std::logical_and、std::logical_and::operator()、std::logical_and::is_transparent
- `非透明/透明比较与逻辑函数对象 logical_not` ×5：std::logical_not、std::logical_not::operator()、std::logical_not::is_transparent
- `非透明/透明比较与逻辑函数对象 logical_or` ×5：std::logical_or、std::logical_or::operator()、std::logical_or::is_transparent
- `非透明/透明比较与逻辑函数对象 not_equal_to` ×5：std::not_equal_to、std::not_equal_to::operator()、std::not_equal_to::is_transparent
- `less 参数/结果 typedef` ×3：cxx14::less::first_argument_type、cxx14::less::result_type、cxx14::less::second_argument_type
- `ref/cref 右值拒绝重载` ×2：std::cref、std::ref
- `reference_wrapper 构造配对噪声` ×2：std::reference_wrapper::reference_wrapper<_Tp>
- `非透明算术/位运算函数对象 bit_and` ×2：std::bit_and、std::bit_and::operator()
- `非透明算术/位运算函数对象 bit_not` ×2：std::bit_not、std::bit_not::operator()
- `非透明算术/位运算函数对象 bit_or` ×2：std::bit_or、std::bit_or::operator()
- `非透明算术/位运算函数对象 bit_xor` ×2：std::bit_xor、std::bit_xor::operator()
- `非透明算术/位运算函数对象 divides` ×2：std::divides、std::divides::operator()
- `非透明算术/位运算函数对象 minus` ×2：std::minus、std::minus::operator()
- `非透明算术/位运算函数对象 modulus` ×2：std::modulus、std::modulus::operator()
- `非透明算术/位运算函数对象 multiplies` ×2：std::multiplies、std::multiplies::operator()
- `非透明算术/位运算函数对象 negate` ×2：std::negate、std::negate::operator()
- `非透明算术/位运算函数对象 plus` ×2：std::plus、std::plus::operator()
- `function swap 非成员` ×1：std::swap
- `function 拷贝构造` ×1：std::function::function<type-parameter-0-0 (type-parameter-0-1...)>
- `function 默认构造` ×1：std::function::function<type-parameter-0-0 (type-parameter-0-1...)>
- `function::operator=（拷贝赋值）` ×1：std::function::operator=
- `less 主模板（含 =void 默认实参）` ×1：std::less
- `less<void>::operator() 透明比较` ×1：std::less::operator()
- `mem_fn` ×1：std::mem_fn
- `reference_wrapper 构造表示差异` ×1：std::reference_wrapper::reference_wrapper<_Tp>
- `reference_wrapper::get` ×1：std::reference_wrapper::get
- `reference_wrapper::operator T&` ×1：std::reference_wrapper::operator type-parameter-0-0 &
- `reference_wrapper::operator=` ×1：std::reference_wrapper::operator=

**move**（3 行）

- `swap 类/联合与数组` ×2：cxx14::swap
- `move 平凡类型` ×1：cxx14::move

### 4.3 A 类中的“已提供但 CSV 未配对”——抽取口径缺陷（建议 task-1 修工具）

以下 A 行的根因在 `tools/api_surface.py` 抽取/`api_surface_diff.py` 配对口径，不在库实现：

| # | 组 | 行数 | 证据 | 建议 |
|---|---|---:|---|---|
| G1 | `cxx14::plus/minus/.../less` 等函数对象（`using detail::container::NAME;` 顶层公开） | 60 | `include/cxx14/detail/container/functional.hpp:325-345`；probe 实测 `cxx14::plus<int>`/`greater<void>`/`logical_and<void>`/`bit_and<int>` 通过 | 抽取器需把 `using detail::X::Y`（Y 为类模板）记为 `using_declaration` 或展开为实体；否则 reference_only 长期误报 |
| G2 | `hash` 主模板/hash<T*>/整型/浮点特化（定义在 detail 头但命名空间为 `cxx14`） | 35 | `include/cxx14/detail/container/functional_hash.hpp:123-205`；probe 实测 `hash<int>`/`hash<long long>` 通过 | 按“source_file 在 detail/ 但 namespace 为 cxx14”仍应抽取（不能按路径整文件过滤）；宏定义的特化需展开 |
| G3 | `placeholders::_1.._29`（内部链接 `const` 对象） | 29（B 类，非 A） | `include/cxx14/functional/bind.hpp:59-90`；probe `bind(f, cxx14::placeholders::_1)` 通过 | 抽取非 extern const 命名空间对象（至少记录 namespace 声明并展开） |
| G4 | `integral_constant::value` 类外定义（4 行重复声明） | 4 | `include/cxx14/type_traits/type_traits.hpp`；A31 | 重复声明去重/按 USR 配对 |
| G5 | 数组版 `swap`（reference 记在 type_traits 模块，target 在 move 模块） | 2 | move.md #21 | 跨模块同实体配对（或报告按实体归并） |
| G6 | `uint_least16_t/uint_least32_t`（reference 记在 type_traits，target 在 cstdint） | 2 | cxx14.md §1#18 | 同 G5 |
| G7 | type_traits 偏特化/`::type`（target 由 detail 基类/分派提供，未展开） | 24 | type_traits.md A32-A48 | 按“公开实体的 member/base 展开”增强（可选，风险低） |
| G8 | function 默认/拷贝构造、ref/cref 删除重载等表示行 | 4 | functional.md #34/#35/#47 | 已由“定长展开/载体”表示差异解释；配对口径可缓解 |

> 影响评估：G1+G2+G4+G5+G6 合计约 **103 行** reference_only 被误报为“缺失”；若再加 G3（placeholders 29，B）与 G7（24）则共约 **156 行**。若不修，`--strict-extra` 的 A/B 清单无法收敛。

## 5. B 清单（1.0.5 处理项）

B 类共 **219** 行。处理方式统一为“契约边界登记 + 测试/负向锁定 + 门禁允许”，**无新增实现**（C++98 语言边界不可消除）。

### 5.1 type_traits（77 行）

| family | 行数 | 边界/标准依据 | 代表 qualname |
|---|---:|---|---|
| is_constructible（B01） | 9 | 0~8 元定长特化 + detail::none 哨兵实现（C++98 无变参 SFINAE），探针/私有形态边界同 B01（type_traits.md）。 | cxx14::is_constructible、std::is_constructible |
| is_nothrow_constructible（B03） | 9 | 0~8 元定长特化 + detail::none 哨兵实现（C++98 无变参 SFINAE），探针/私有形态边界同 B03（type_traits.md）。 | cxx14::is_nothrow_constructible、std::is_nothrow_constructible |
| is_trivially_constructible（B02） | 9 | 0~8 元定长特化 + detail::none 哨兵实现（C++98 无变参 SFINAE），探针/私有形态边界同 B02（type_traits.md）。 | cxx14::is_trivially_constructible、std::is_trivially_constructible |
| common_type 定长特化（B36） | 5 | C++98 无变参模板：1~8 元定长偏特化 + detail::none 哨兵；超 8 元负向拒绝（type_traits.md A49/B36）。 | cxx14::common_type |
| alignment_of<void> 拒绝形态（B33） | 4 | alignment_of 依赖 CXX14_ALIGNOF；void/cv void 形态以空特化显式拒绝（负向 neg_alignment_of_void_rejected），type_traits.md B33。 | cxx14::alignment_of |
| common_type（B36） | 4 | common_type 变参 vs 1~8 元定长特化；超 8 元拒绝；type_traits.md B36 已登记 B 边界。 | std::common_type |
| integral_constant constexpr 成员 | 3 | C++14 的 constexpr value/operator value_type()/operator()()：C++98 档无 constexpr，仅 static const（B5 政策：仅 C++11/14 标准模式精确）；非整 | std::integral_constant::operator type-parameter-0-0、std::integral_constant::operator() |
| aligned_union（B32） | 2 | C++98 无变参模板：0~8 元定长特化 + detail::none 哨兵；超 8 元负向拒绝（type_traits.md B32）。 | cxx14::aligned_union、std::aligned_union |
| add_rvalue_reference（B34） | 1 | add_rvalue_reference 在 C++98 档与 add_lvalue_reference 同值（无 T&& 语法）；type_traits.md B34 已登记 B 边界。 | std::add_rvalue_reference |
| aligned_storage::type | 1 | 对齐存储块 union 形态：目标以 detail::aligned_storage_impl 提供，默认对齐取 CXX14_ALIGNOF(long double) 而非 GCC __aligned_storage_msa；对齐桶 1.. | std::aligned_storage::type |
| aligned_storage（B31） | 1 | aligned_storage 对齐口径（__alignof__/aligned 属性 vs CXX14_ALIGNOF；超桶拒绝）；type_traits.md B31 已登记 B 边界。 | std::aligned_storage |
| alignment_of（B33） | 1 | alignment_of 依赖 CXX14_ALIGNOF/__alignof__，void 形态显式拒绝；type_traits.md B33 已登记 B 边界。 | std::alignment_of |
| is_abstract（B29） | 1 | is_abstract 基于内建/is_polymorphic 派生近似；type_traits.md B29 已登记 B 边界。 | std::is_abstract |
| is_assignable（B13） | 1 | is_assignable 表达式 SFINAE/内建混合；const/引用成员隐式删除为已知差异；type_traits.md B13 已登记 B 边界。 | std::is_assignable |
| is_convertible（B30） | 1 | is_convertible 内建/表达式 SFINAE 混合，私有/歧义基类边界（无内建时假阳性）；type_traits.md B30 已登记 B 边界。 | std::is_convertible |
| is_copy_assignable（B16） | 1 | is_copy_assignable 同上；type_traits.md B16 已登记 B 边界。 | std::is_copy_assignable |
| is_copy_constructible（B07） | 1 | is_copy_constructible 表达式 SFINAE，私有/删除形态假阳性边界；type_traits.md B07 已登记 B 边界。 | std::is_copy_constructible |
| is_default_constructible（B04） | 1 | is_default_constructible 由 is_constructible 派生，0~8 元/探针边界；type_traits.md B04 已登记 B 边界。 | std::is_default_constructible |
| is_destructible（B22） | 1 | is_destructible C++98 档类按内建/平凡析构保守近似；type_traits.md B22 已登记 B 边界。 | std::is_destructible |
| is_move_assignable（B19） | 1 | is_move_assignable C++98 档与 copy 同值（标准模式按 T&& 精确）；type_traits.md B19 已登记 B 边界。 | std::is_move_assignable |
| is_move_constructible（B10） | 1 | is_move_constructible C++98 档移动即拷贝（标准模式按 T&&）；type_traits.md B10 已登记 B 边界。 | std::is_move_constructible |
| is_nothrow_assignable（B15） | 1 | is_nothrow_assignable 同上；type_traits.md B15 已登记 B 边界。 | std::is_nothrow_assignable |
| is_nothrow_copy_assignable（B18） | 1 | is_nothrow_copy_assignable 同上；type_traits.md B18 已登记 B 边界。 | std::is_nothrow_copy_assignable |
| is_nothrow_copy_constructible（B09） | 1 | is_nothrow_copy_constructible 内建/表达式探针边界；type_traits.md B09 已登记 B 边界。 | std::is_nothrow_copy_constructible |
| is_nothrow_default_constructible（B06） | 1 | is_nothrow_default_constructible 由 is_constructible 派生；type_traits.md B06 已登记 B 边界。 | std::is_nothrow_default_constructible |
| is_nothrow_destructible（B24） | 1 | is_nothrow_destructible C++98 档非平凡 noexcept 析构会误判 false（C++11/14 标准模式精确）；type_traits.md B24 已登记 B 边界。 | std::is_nothrow_destructible |
| is_nothrow_move_assignable（B21） | 1 | is_nothrow_move_assignable C++98 档与 nothrow copy 同值；type_traits.md B21 已登记 B 边界。 | std::is_nothrow_move_assignable |
| is_nothrow_move_constructible（B12） | 1 | is_nothrow_move_constructible C++98 档与 nothrow copy 同值；type_traits.md B12 已登记 B 边界。 | std::is_nothrow_move_constructible |
| is_polymorphic（B28） | 1 | is_polymorphic 依赖 __is_polymorphic，无内建时近似；type_traits.md B28 已登记 B 边界。 | std::is_polymorphic |
| is_standard_layout（B27） | 1 | is_standard_layout 依赖内建，无内建时近似；type_traits.md B27 已登记 B 边界。 | std::is_standard_layout |
| is_trivially_assignable（B14） | 1 | is_trivially_assignable 同上；type_traits.md B14 已登记 B 边界。 | std::is_trivially_assignable |
| is_trivially_copy_assignable（B17） | 1 | is_trivially_copy_assignable 同上；type_traits.md B17 已登记 B 边界。 | std::is_trivially_copy_assignable |
| is_trivially_copy_constructible（B08） | 1 | is_trivially_copy_constructible 内建/表达式探针边界；type_traits.md B08 已登记 B 边界。 | std::is_trivially_copy_constructible |
| is_trivially_copyable（B26） | 1 | is_trivially_copyable 依赖内建，无内建时近似；type_traits.md B26 已登记 B 边界。 | std::is_trivially_copyable |
| is_trivially_default_constructible（B05） | 1 | is_trivially_default_constructible 由 is_trivially_constructible 派生；type_traits.md B05 已登记 B 边界。 | std::is_trivially_default_constructible |
| is_trivially_destructible（B23） | 1 | is_trivially_destructible 私有/删除析构按内建能力近似；type_traits.md B23 已登记 B 边界。 | std::is_trivially_destructible |
| is_trivially_move_assignable（B20） | 1 | is_trivially_move_assignable C++98 档与 trivially copy 同值；type_traits.md B20 已登记 B 边界。 | std::is_trivially_move_assignable |
| is_trivially_move_constructible（B11） | 1 | is_trivially_move_constructible C++98 档与 trivially copy 同值；type_traits.md B11 已登记 B 边界。 | std::is_trivially_move_constructible |
| is_trivial（B25） | 1 | is_trivial 依赖内建，无内建时模板近似；type_traits.md B25 已登记 B 边界。 | std::is_trivial |
| underlying_type（B35） | 1 | underlying_type 依赖 __underlying_type 内建；无内建不提供 ::type；type_traits.md B35 已登记 B 边界。 | std::underlying_type |

代表 evidence：basis=type_traits.md B01; tgt=include/cxx14/type_traits/type_traits.hpp:4218; mismatch_fields=

### 5.2 functional（130 行）

| family | 行数 | 边界/标准依据 | 代表 qualname |
|---|---:|---|---|
| placeholders::_1.._29 | 29 | 目标在 cxx14::placeholders 定义 _1.._29（bind.hpp:59-90）；因 C++98 定长 bind 最多 8 个绑定实参，_9.._29 仅 trait 可判（functional.md #24 B）；ta | std::placeholders::_1、std::placeholders::_10 |
| bind 定长展开 | 25 | C++98 0~8 元定长 bind 重载展开（含 bind<R>）；调用实参须左值、绑定实参 decay、0~8 元上限（functional.md #28/#29 B 边界）。 | cxx14::bind |
| function 模板构造（Lvalue-Callable） | 10 | C++98 以 `__is_lvalue_callable` SFINAE 表达 Lvalue-Callable；实参 cv/转换细节与 std 存在近似（functional.md #37 B；TB-FUNCTIONAL-01 已修）。 | std::function::function<type-parameter-0-0 (type-parameter-0-1...)>、cxx14::function::function<type-parameter-0-0 ()> |
| function tag 移动构造 | 9 | C++98 tag 载体移动构造：转移存储且源变空（C++14 只要求有效未指定，functional.md #36 B）。 | cxx14::function::function<type-parameter-0-0 ()>、cxx14::function::function<type-parameter-0-0 (type-parameter-0-1)> |
| function::operator bool | 9 | C++98 隐式 operator bool（无 explicit 转换函数）；判空语义正确但转换形态近似（functional.md #43 B）。 | cxx14::function::operator bool、std::function::operator bool |
| function 0~8 元偏特化 | 8 | C++98 定长载体：9 个偏特化（0~8 元）实现 C++14 变参类模板；>8 元不可用（functional.md §8-7 定长上限边界；契约 #33 记 A）。 | cxx14::function |
| function tag 移动赋值 | 8 | C++98 tag 载体移动赋值：源变空（C++14 有效未指定，functional.md #41 B）。 | cxx14::function::operator= |
| function::operator()（定长） | 8 | 0~8 元定长调用展开；各元数语义一致、>8 元不可用（定长边界同类 B 行，functional.md #44 A + §8-7）。 | cxx14::function::operator() |
| reference_wrapper::operator() 定长展开 | 8 | C++98 0~8 元定长调用运算符展开；各元数 INVOKE 语义一致、>8 元不可用（functional.md #17 A + 定长边界）。 | cxx14::reference_wrapper::operator() |
| function 模板赋值 | 7 | 模板赋值受 Lvalue-Callable SFINAE 近似（functional.md #40 B）。 | cxx14::function::operator= |
| bind（0~8 个绑定实参） | 2 | C++14 变参/完美转发 vs C++98 0~8 元定长 + const _B& 绑定；调用实参须左值、绑定实参按值 decay（functional.md #28 A + §8-4/#9 B 边界；按“近似不得写 A”本表定 B）。 | std::bind |
| function::operator=（模板/Lvalue-Callable） | 2 | 模板赋值受 Lvalue-Callable SFINAE 近似（functional.md #40 B），临时构造+swap 强异常安全。 | std::function::operator= |
| function 移动构造（tag 载体） | 1 | C++98 无移动构造：以 `function(const tag<function>&)` 载体转移存储，且契约明确移动后源变空（C++14 只要求有效但未指定，functional.md #36 B）。 | std::function::function<type-parameter-0-0 (type-parameter-0-1...)> |
| function 类模板（0~8 元定长） | 1 | C++14 变参类模板 vs C++98 0~8 元 9 个偏特化：0~8 元签名语义一致，>8 元不可用（定长上限边界，functional.md §8-7；契约 #33 记 A）。 | std::function |
| function::operator()（0~8 元定长） | 1 | 变参调用 vs 0~8 元定长重载：各元数语义一致，>8 元不可用（与 function 类同一定长边界；functional.md #44 A + §8-7）。 | std::function::operator() |
| function::operator=（tag 移动赋值） | 1 | C++98 tag 载体移动赋值：源变空（C++14 只要求有效未指定，functional.md #41 B）。 | std::function::operator= |
| reference_wrapper::operator()（0~8 元） | 1 | C++14 变参调用 vs C++98 0~8 元定长展开；各元数语义一致、>8 元不可用（functional.md #17 A + 定长边界）。 | std::reference_wrapper::operator() |

代表 evidence：basis=functional.md #24; include/cxx14/functional/bind.hpp:59-90; ref=third_party/gcc-6.4/include/c++/6/functional:694; mismatch_fields=

### 5.3 move（12 行）

| family | 行数 | 边界/标准依据 | 代表 qualname |
|---|---:|---|---|
| move 数组重载 | 4 | std::move 返回 T(&&)[N]；C++98 无右值引用，返回 T(&)[N]（no-op 引用），四 cv 形态；可观察消费语义一致但类型形态近似（move.md #14 B 类）。 | cxx14::move |
| exchange | 2 | 旧值交付/新值赋值受 C++98 限制：copy 入口要求可访问拷贝构造；tag 入口旧值改 rvalue<T> 载体交付、无 tag 赋值时拷贝赋值回退且源保持原值（std 为 moved-from）。语义目标一致、交付形态有边界（mov | cxx14::exchange |
| move const/volatile 左值 | 2 | C++98 无右值引用：const 左值降级返回 const T&（消费走拷贝）、volatile 左值返回 volatile T&（不可正常消费）；消费路径与 std 等价但返回类型近似（move.md #15/#16 B 类）。 | cxx14::move |
| forward 单跳转发 | 1 | C++98 无引用折叠/完美转发：只提供 tag/rvalue/裸左值单跳入口，不能保持实参 cv/引用组合（move.md #19 B 类边界；#26 C 类不提供完整形态）。 | cxx14::forward |
| move 函数左值 | 1 | std::move(fn) 返回 Fn&&；本库返回 Fn&（no-op，避免 tag<Fn> 二义）；函数无可搬状态，可观察一致但类型形态近似（move.md #17 B 类）。 | cxx14::move |
| move 非平凡资源左值 | 1 | C++98 无 T&&：非平凡左值返回 tag<T> 移动意图载体，转移发生在消费点（T(const tag<T>&)）；调用点协议与 std::move 不同，属有边界近似（move.md #11 A（B：载体替代 T&&）——按“近似不 | cxx14::move |
| move_if_noexcept | 1 | C++98 无 noexcept 运算符/可靠可拷贝性探测：以公开 move_traits<T>::nothrow_move 人工申报代替；默认对违约 tag 移动构造乐观、不探测可拷贝性（move.md #18 B 类）。 | cxx14::move_if_noexcept |

代表 evidence：basis=move.md#14; tgt=include/cxx14/move/move.hpp:700; mismatch_fields=

B 类重点（详见 `meta-extensions.csv` 各行 reason/action）：

- functional `function`/`bind`/`reference_wrapper::operator()` 的 **0~8 元定长上限**（契约 functional.md §8-7 已登记；本表按“近似不得写 A”把契约 #33/#44/#17/#28 的 A 调整为 B，见 §10-X2）；
- functional **tag 载体移动构造/赋值源变空**（#36/#41）、`operator bool` 隐式转换（#43）、模板赋值 Lvalue-Callable 近似（#37/#40）、弱结果类型 `result_of`（#53）；
- type_traits **B01-B36**：0~8 元构造/赋值/公共类型、内建/表达式探针近似、`aligned_*`/`alignment_of` 对齐口径、`underlying_type` 内建依赖、`integral_constant` 非 constexpr 档（B5）；
- move 载体（`tag` 替代 `T&&`、数组/const/volatile/函数左值、`move_if_noexcept` 申报制、`exchange` 载体交付）。

## 6. C 清单（C++98 不可诚实模拟，显式不提供）

C 类共 **70** 行，均有语言边界理由（多数已有负向用例）。

| 模块 | family | 行数 | 不提供理由（摘要） |
|---|---|---|---|
| type_traits | C++14 _t 别名模板 | 23 | C++14 alias template 简写；C++98 无 alias template，显式不提供（type_traits.md C01-C23，23 个负向用例）。 |
| type_traits | feature-test 宏 | 4 | 描述 C++14 constexpr operator()/转换；C++98 档无 constexpr（B5 政策：仅 C++11/14 标准模式提供），C++98 档定义宏不诚实；参考面有该宏行，目标面无。 |
| type_traits | is_final（C25） | 1 | C++11 新增语义；C++98 无 final 语义，无法判定，不提供；type_traits.md C25 已负向固化。 |
| type_traits | is_null_pointer（C24） | 1 | C++11 新增；C++98 无 nullptr_t，恒 false 属误导，不提供；type_traits.md C24 已负向固化。 |
| functional | function 与 nullptr_t 比较 | 4 | 标准提供 function 与 nullptr_t 的 ==/!=；C++98 无 nullptr_t 类型（空 function 等价的 C++98 写法是空函数指针/成员指针，functional.md #49 C 类）。 |
| functional | hash<char16_t/char32_t> | 4 | C++14 参考面提供 char16_t/char32_t 的 hash；C++98 无这两个字符类型语法（type_traits 标准版本分支之外的纯 C++98 档不可拼写）。 |
| functional | 透明算术/位运算函数对象 bit_and | 3 | C++14 `bit_and<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 bit_not | 3 | C++14 `bit_not<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 bit_or | 3 | C++14 `bit_or<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 bit_xor | 3 | C++14 `bit_xor<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 divides | 3 | C++14 `divides<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 minus | 3 | C++14 `minus<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 modulus | 3 | C++14 `modulus<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 multiplies | 3 | C++14 `multiplies<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 negate | 3 | C++14 `negate<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | 透明算术/位运算函数对象 plus | 3 | C++14 `plus<void>` 透明特化需 decltype 推导异构返回类型；C++98 无 decltype，无法诚实模拟（function_objects.hpp 注释明确跳过；probe 实测 cxx14::plus<void> 编译失败）。 |
| functional | feature-test 宏 __cpp_lib_transparent_operators | 1 | 该宏声明 C++14 全套透明函数对象（含算术/位运算透明特化）；算术/位运算透明特化因无 decltype 不可诚实提供，定义宏会误导。 |
| functional | function(nullptr_t) 构造 | 1 | C++98 无 nullptr_t 类型；`function f(0)` 经空函数指针转换为空 function 属等价路径，但 nullptr_t 重载本体不可提供（functional.md #49 C 类，负向固化）。 |
| functional | function::operator=(nullptr_t) | 1 | C++98 无 nullptr_t：该赋值重载本体不可提供；空 function 的 C++98 写法是空函数指针/成员指针（functional.md #49 C，负向固化）。 |

- type_traits：`_t` 别名模板 23 行（C01-C23，C++98 无 alias template，23 个负向用例）+ `is_final`（C25）+ `is_null_pointer`（C24）+ C++14 feature-test 宏 4 行（对应设施为 C 类，不定义宏）。
- functional：透明算术/位运算函数对象 10 族 ×3 行 = 30 行（`plus<void>` 等需 `decltype`；probe 实测 `cxx14::plus<void>` 编译失败）；`function(nullptr_t)` 与 4 个 nullptr 比较重载（C++98 无 `nullptr_t`，functional.md #49）；`hash<char16_t/char32_t>`（C++98 不可拼写）；`__cpp_lib_transparent_operators` 宏。
- move/variadic/detail/version：本表无 C 行（其不可表达面以契约 C 类/负向方式登记在模块契约，但 `differences.csv` 中没有对应差异行，例如 move `rvalue<T&>`、variadic 变参模板语法不产生 target/reference 行）。

## 7. D 清单（废弃 / 内部名 / 扩展政策 / 宏白名单）

D 类共 **441** 行。

| D 子类 | 行数 | 涉及模块（行数） |
|---|---|---|
| D-废弃 | 66 | type_traits 8、functional 58 |
| D-宏白名单 | 70 | type_traits 2、detail 68 |
| D-内部名/内部契约 | 110 | type_traits 12、functional 5、move 92、variadic 1 |
| D-扩展政策 | 195 | functional 1、move 29、variadic 158、version 7 |

### 7.1 D-废弃（C++11 弃用 / C++17 移除，不模拟）

- functional：`not1`/`not2`/`ptr_fun`/`mem_fun*`/`mem_fun_ref*`/`pointer_to_*`/`unary_negate`/`binary_negate`/`unary_function`/`binary_function` 共 **57 行**（reference_only 53 + module_mismatch 4）；另已废弃的 `cxx14::result_of` 公开 using 1 行按 lead 硬性要求也记 D-废弃（见 §10-X1）；`docs/API分析/11-functional.md` §1/§2 明确“C++17 移除项不实现”，源码 `function_objects.hpp:15-17` 注释同。
- type_traits：`is_pod`(D01)/`is_literal_type`(D02)/`result_of`(D03)/`has_trivial_*`(D04-D06) 共 8 行（含 `__cpp_lib_result_of_sfinae` 宏 1 行）；`type_traits.md` D 类负向用例已固化。

### 7.2 D-内部名/内部契约（建议移 detail 或标注 internal）

- move：`move_detail::*` **92 行**（swap/steal/exchange/tag 探针等内部实现；extra-audit §5-H8/Q5 建议独立重构任务）。
- type_traits：内部探针 10 行（`constructible1_*`/`copy_construct_probe`/`is_base_of_access_agnostic`）+ `aligned_union::size_value` 1 行 + `cxx14::none` 1 行（内部跨界契约，保留）。
- variadic：`variadic::detail` 1 行。
- functional：`functional_contract` 2 行（测试钩子 + future.hpp 内部使用）、`is_reference_wrapper` 2 行、`namespace variadic` 前向声明 1 行。
- detail：68 行宏见 §7.4。

### 7.3 D-扩展政策（保留 + 单列 extension，不计 std 兼容面）

- move 扩展名：tag/rvalue/move_traits/is_tag/is_rvalue/make_rvalue/fwd 及 tag/rvalue/forward 扩展入口，共 **29 行**（另 92 行 move_detail 见 §7.2）。
- variadic 扩展名：**158 行**（construct 82 + typelist 算法 42 + 扩展宏 17 + tuple_size/tuple_element 17）+ `variadic::detail` 1 行（内部名）。
- version：7 行版本宏。
- functional：`invoke` 1 行（C++17 名字，公开扩展，analysis 11-functional §1/§2 登记）。

### 7.4 D-宏白名单（detail 68 行 + type_traits 2 行）

- detail 模块 100% 宏，按族：平台/编译器/架构/ABI/异常后端/线程/能力探测/预处理/属性/内建/诊断；`docs/test-contract/cxx14.md` §1 #7 与 §7 B-8 已登记宏残留白名单（g++15 `-std=c++98` 实测 486 = detail 104 + 非 detail guard 74 + 公开能力宏 141 + 已登记内部实现宏 112 + 定宽整型宏 55）；本表 68 行是其中 `detail/` 来源且进入 target.csv 的部分。
- type_traits：`CXX14_STATIC_ASSERT`/`CXX14_STATIC_ASSERT_DEPENDENT` 2 行（C++98 替代 static_assert 的公开能力宏，白名单第③族）。

### 7.5 其余 D（按 family 展开）

**type_traits**（22 行）：`type_traits 内部探针暴露`×10；`result_of（已废弃）`×2；`公开能力宏 CXX14_STATIC_ASSERT*`×2；`aligned_union::size_value 内部成员`×1；`feature-test 宏`×1；`has_trivial_copy_assign（D06）`×1；`has_trivial_copy_constructor（D05）`×1；`has_trivial_default_constructor（D04）`×1；`internal::none 占位类型`×1；`is_literal_type（D02）`×1；`is_pod（D01）`×1

**functional**（64 行）：`C++11 废弃函数对象/适配器 mem_fun`×4；`C++11 废弃函数对象/适配器 mem_fun_ref`×4；`C++11 废弃函数对象/适配器 pointer_to_binary_function`×4；`C++11 废弃函数对象/适配器 pointer_to_unary_function`×4；`binary_function（废弃基类）`×4；`C++11 废弃函数对象/适配器 binary_negate`×3；`C++11 废弃函数对象/适配器 const_mem_fun1_ref_t`×3；`C++11 废弃函数对象/适配器 const_mem_fun1_t`×3；`C++11 废弃函数对象/适配器 const_mem_fun_ref_t`×3；`C++11 废弃函数对象/适配器 const_mem_fun_t`×3；`C++11 废弃函数对象/适配器 mem_fun1_ref_t`×3；`C++11 废弃函数对象/适配器 mem_fun1_t`×3；`C++11 废弃函数对象/适配器 mem_fun_ref_t`×3；`C++11 废弃函数对象/适配器 mem_fun_t`×3；`C++11 废弃函数对象/适配器 unary_function`×3；`C++11 废弃函数对象/适配器 unary_negate`×3；`C++11 废弃函数对象/适配器 ptr_fun`×2；`functional_contract（测试/内部契约公开钩子）`×2；`is_reference_wrapper（内部辅助名暴露）`×2；`C++11 废弃函数对象/适配器 not1`×1；`C++11 废弃函数对象/适配器 not2`×1；`invoke（C++17 名字公开扩展）`×1；`namespace variadic 前向声明`×1；`放弃模式/Deprecated：cxx14::result_of 公开 using`×1

**move**（121 行）：`move_detail 内部实现`×92；`rvalue<T> 持有式载体`×9；`move_traits<T> 定制点`×5；`tag<T> 移动意图载体`×4；`fwd 扩展转发入口`×3；`forward tag/rvalue 扩展入口`×2；`is_tag/is_rvalue traits`×2；`move tag/rvalue 幂等扩展入口`×2；`载体工厂`×2

**variadic**（159 行）：`扩展面：variadic::construct（C++14 变参构造模拟）`×82；`扩展宏 CXX14_TYPELIST*/CXX14_PP_NARG*`×17；`扩展面：typelist 上的 tuple_element（std 同名 trait 实例化）`×9；`扩展面：typelist 上的 tuple_size（std 同名 trait 实例化）`×8；`typelist 扩展算法 contains`×7；`typelist 扩展算法 index_of`×7；`typelist 扩展算法 concat`×3；`typelist 扩展算法 contains::value`×3；`typelist 扩展算法 index_of::npos`×3；`typelist 扩展算法 index_of::value`×3；`typelist 扩展算法 push_back`×3；`typelist 扩展算法 push_front`×3；`typelist 扩展算法 concat::type`×2；`typelist 扩展算法 push_back::type`×2；`typelist 扩展算法 push_front::type`×2；`typelist 扩展算法 null_type`×1；`typelist 扩展算法 typelist`×1；`typelist 扩展算法 typelist::head`×1；`typelist 扩展算法 typelist::tail`×1；`variadic::detail 内部设施`×1

**detail**（68 行）：`CXX14_COMPILER_*（编译器探测）`×21；`CXX14_HAS_*（能力探测）`×11；`CXX14_EP_*（异常后端选择）`×8；`CXX14_PLATFORM_*（平台探测）`×7；`CXX14_ARCH_*（架构探测）`×4；`CXX14_GTHREAD_*（线程后端）`×4；`CXX14_ABI_*（ABI 选择）`×3；`属性宏`×3；`CXX14_LONG_LONG_DIAG_*（诊断）`×2；`CXX14_PP_NARG*（预处理计数）`×2；`EBO 访问宏`×1；`host 头抑制宏`×1；`编译器内建映射宏`×1

**version**（7 行）：`版本宏 CXX14_VERSION`×1；`版本宏 CXX14_VERSION_ATLEAST`×1；`版本宏 CXX14_VERSION_ENCODE`×1；`版本宏 CXX14_VERSION_MAJOR`×1；`版本宏 CXX14_VERSION_MINOR`×1；`版本宏 CXX14_VERSION_PATCH`×1；`版本宏 CXX14_VERSION_STRING`×1

## 8. 扩展模块政策建议（move / variadic / version）

### 8.1 建议政策文本（可直接进 `tools/config/api_inventory.json` / 报告口径）

```json
{
  "extension_modules": ["move", "variadic", "version"],
  "extension_class": "D",
  "extension_policy": "扩展模块公开面一律记 D-扩展政策；不得记 A/B，不计入 std C++14 兼容面",
  "deprecated_whitelist": [
    "functional:unary_function", "functional:binary_function", "functional:not1",
    "functional:not2", "functional:ptr_fun", "functional:mem_fun*",
    "functional:mem_fun_ref*", "functional:pointer_to_*", "functional:const_mem_fun*",
    "functional:unary_negate", "functional:binary_negate",
    "type_traits:is_pod", "type_traits:is_literal_type", "type_traits:has_trivial_*"
  ],
  "internal_prefixes": ["detail/", "move_detail", "variadic::detail", "namespace cxx14::detail"]
}
```

- 报告/门禁：`api_surface_diff` 的“std C++14 兼容面”统计应排除 `extension_modules` 与 `source_file` 位于 `include/cxx14/detail/` 的宏行；`--strict-extra` 需同时允许本清单 D-内部名/D-扩展政策/D-宏白名单，否则永远红。

### 8.2 move（136 行：A 3 / B 12 / D 121）

- **A 3**：平凡类型 `move`（move 即拷贝，可观察等价）+ `swap` 类/联合/数组（[utility.swap] 语义等价）。
- **B 12**：数组/const/volatile/函数左值 `move`、非平凡左值 `tag` 载体、`forward` 单跳、`move_if_noexcept` 申报制、`exchange` 两种入口——均为 move.md #11/#14-#19/#22/#23 已登记边界。
- **D 121**：扩展公开面（tag/rvalue/move_traits/is_*/make_rvalue/fwd 29 行 + move_detail 92 行）；`move_detail` 建议后续迁 `detail::move`（跨 move/容器/智能指针/tuple/utility 引用，独立任务，1.0.3 不动）。
- 结论：move 作为**公开扩展模块保留**；其 std 同名 A 行计入兼容面（3 行），B 行按边界登记，D 行单列 extension。

### 8.3 variadic（159 行：A 0 / B 0 / C 0 / D 159）

- variadic 是**扩展模块**（C++98 对 C++14 变参模板的 scoped 模拟），按 lead 1.0.3 硬性要求（超标准 API 不得作为本库应提供的 A/B 公开面），**159 行全部记 D-扩展政策**；
  - `tuple_size`/`tuple_element`（17）：std 同名 trait 在 typelist 上的实例化，语义等价（variadic.md #3-#6 能力分级 A 留在契约），但属超标准适用面 → D；
  - `variadic::construct`（82）：扩展名（非 std）的 0~8 元变参构造模拟（variadic.md #16 能力分级 B 留在契约）→ D；
  - typelist 算法（42）+ 扩展宏（17）+ `variadic::detail`（1）→ D（宏白名单已由 cxx14.md §7 B-6 登记）。
- 结论：variadic 不得计入 std C++14 兼容面；其能力边界（含裸逗号必须 typedef 中转，C 类边界）继续由模块契约/负向用例承担；本表不再将任何 variadic 行计作 A/B。

### 8.4 version（7 行：D 7）

- 版本宏 `CXX14_VERSION_MAJOR/MINOR/PATCH/ENCODE/VERSION/VERSION_STRING/VERSION_ATLEAST`：扩展配置面，保留、单列 extension（cxx14.md §1#8 登记）。
- **元数据滞后**：`differences.csv`/`target.csv` 采到 PATCH=1、STRING `"1.0.1"`（1.0.1 时点），当前 `include/cxx14/version.hpp` 已是 PATCH=2/`"1.0.2"`；1.0.3 发布须 bump 三元组+STRING+CHANGELOG 并重跑差量引擎（否则 version 行永远处于陈旧口径）。

## 9. detail 宏与内部名暴露政策

1. **不删除**：detail 宏被平台适配/白名单门禁/其它模块实现依赖（cxx14.md §7 B-8；extra-audit §4.4.2 明确删除会破坏平台适配与白名单门禁）。
2. **报告标注 internal**：`source_file ∈ include/cxx14/detail/` 的宏行不计入“std C++14 兼容面”；建议抽取器加 `internal=true` 标记（extra-audit P2）。
3. **迁移优先级**（建议独立于 1.0.3）：`type_traits` 探针（10）> `functional_contract`/`is_reference_wrapper`（4，需同步 future.hpp+3 测试）> `move_detail`（92，跨模块大改）> `variadic::detail`（1）。`aligned_union::size_value` 直接降 private 即可（低风险）。
4. **宏口径**：cxx14.md §1#7 把残留宏登记为 B（宏纪律边界）；本表把 detail 模块 68 行按“非 std 公开面”记 D-宏白名单（政策项）。二者不矛盾（B 是纪律可接受度，D 是公开面归属），但报告需统一：建议“宏 = 内部/政策面（D），门禁白名单用 B 登记”。

## 10. 与契约冲突 / 口径差异（需 lead 裁决）

| # | 冲突/差异 | 两侧证据 | 影响行 | 建议 |
|---|---|---|---:|---|
| X1 | `result_of` 是否公开：type_traits.md **D03 不提供** vs functional.md **#53 cxx14::result_of 公开（B）**；源码实际公开 `cxx14::result_of`（functional.hpp:37 using）。本表按 lead 硬性要求（C++17 已废弃设施不得记 A/B）将两侧均记 D | type_traits.md D03 + `neg_result_of_not_provided.cpp`；functional.md #53 + `unit/functional/result_of_test.cpp` | 3 | 统一为 D；建议修订 functional.md #53 为“已废弃，不计入 std C++14 兼容面（保留供内部/future 消费）”，否则负向用例与公开实现自相矛盾 |
| X2 | functional 定长上限按 A 还是 B：契约 #33/#44/#17/#28 记 A，但 §8-7 明确 0~8 元上限；本表按“近似不得写 A”记 B | functional.md #28/#33/#44/#17 + §8-7 FIFO | 约 30 | 建议契约把这些行改 B（或 A 行显式加“边界 B”注记），与 type_traits B01/B36 体例一致 |
| X3 | move 契约自身 A/B 计数矛盾：§0 行 14 “A 23 / B 7 / C 5”，§7 行 133 “A 18 / B 12 / C 5” | move.md:14 vs move.md:133 | — | 契约维护者统一计数（move.md §1 表实际标注 A 18 行 / B 12 行，与 §0 的 A23/B7 矛盾） |
| X4 | move #11/#22/#23 记 “A（B：载体）” 双标注；本表按载体/交付形态近似记 B | move.md #11/#22/#23 | 3 | 建议单一字母；若保留双标注需在报告口径明确“以括号内 B 为准” |
| X5 | cxx14.md 宏残留登记为 B，本表 detail 68 行记 D-宏白名单 | cxx14.md §1#7/§7 B-8 vs 本文件 §9 | 70 | 报告统一：宏同时具“门禁 B / 公开面 D”两属性，配置里拆 `macro_whitelist` 与 `extension/internal` |
| X6 | functional.md #5 声称非透明函数对象“经聚合头可用”且 A；target.csv 无行 → 差量误报 reference_only | functional.md #5；probe 实测可用；CSV G1 | 60 | 契约正确，修抽取器（G1）；契约补注“经 using-declaration 公开” |
| X7 | version 元数据陈旧：CSV 采到 1.0.1，源码 1.0.2 | target.csv version 行 vs `include/cxx14/version.hpp:21/31` | 7 | 1.0.3 发布 bump 并重跑 diff（否则 version 分类无意义） |
| X8 | `nullptr_t` 公开面：functional.md #49 声明 C 类不提供，但 smart_ptr `shared_ptr_base.hpp:288` 公开 `cxx14::nullptr_t`（extra-audit H1/L10） | functional.md #49；extra-audit §5-H1 | 5 | 与 smart_ptr 模块联合裁决（extra-audit Q3 倾向改名+契约维持 C）；本表 functional 侧按 C 记 |
| X9 | `is_reference_wrapper` 契约 #27 记 B（无 std 对应），extra-audit 建议移 detail；本表记 D-内部名（政策不提供 std 面） | functional.md #27；extra-audit §5-H5 | 2 | 建议契约改“内部辅助名（非公开承诺）”，源码后续移 detail |

## 11. 风险与后续动作（本任务不执行源码修改）

| # | 风险/后续 | 级别 | 建议 |
|---|---|---|---|
| R1 | 抽取工具漏采导致 ~130 行 reference_only 误报（G1-G6） | **高**（会误导 1.0.4 实现计划） | 1.0.4 前修 `api_surface.py`（using-declaration 类模板、内部链接 const 对象、宏值/constexpr 表示）；重跑 `api_surface_diff.py` 后本组 reference_only A 应显著下降 |
| R2 | 扩展模块（move/variadic/version）计入 std 兼容面 → `--strict-extra` 长期红 | **高** | 按 §8.1 增加 `extension_modules` 配置与报告单列（extra-audit P1） |
| R3 | detail 宏 68 行被当公开 API | 中 | 报告标 internal + 白名单（extra-audit P2）；不删除 |
| R4 | type_traits 内部探针/`move_detail`/`functional_contract` 等内部名暴露 | 中 | 独立重构任务（§9 优先级），1.0.3 不改 |
| R5 | 契约冲突 X1/X2 未裁决时 1.0.4/1.0.5 口径摇摆 | 中 | lead 在 1.0.3 收口时裁决并同步契约 |
| R6 | A 实现项为 0 → 1.0.4 可能出现“无 A 可做”的空转 | 低-中 | 1.0.4 应转向“工具口径 + B 类落地 + 契约修订”；本表已给出可执行清单 |

## 12. 复现与核对

```bash
# 0) 本范围规模（1056）
python3 - <<'EOF'
import csv
mods={'type_traits','functional','move','variadic','detail','version'}
rows=list(csv.DictReader(open('docs/API分析/api-surface/diff/differences.csv',encoding='utf-8')))
print(sum(1 for r in rows if r['module'] in mods))
EOF

# 1) 覆盖核对：分类 CSV 行数与多重集 == 过滤后 differences.csv
python3 - <<'EOF'
import csv
mods={'type_traits','functional','move','variadic','detail','version'}
diff=[r for r in csv.DictReader(open('docs/API分析/api-surface/diff/differences.csv',encoding='utf-8')) if r['module'] in mods]
cls=list(csv.DictReader(open('docs/API分析/api-surface/classification/meta-extensions.csv',encoding='utf-8')))
k=lambda r,ref: (r['diff_type'],r['module'],r['kind'],r['qualname'],(r['ref_declaration'] if ref else r['reference_declaration'])[:50],(r['tgt_declaration'] if ref else r['target_declaration'])[:50])
print(len(diff),len(cls),sorted(map(lambda r:k(r,1),diff))==sorted(map(lambda r:k(r,0),cls)))
EOF

# 2) 分类计数
python3 - <<'EOF'
import csv,collections
rows=list(csv.DictReader(open('docs/API分析/api-surface/classification/meta-extensions.csv',encoding='utf-8')))
print(collections.Counter(r['class'] for r in rows))
print(collections.Counter((r['module'],r['class']) for r in rows))
EOF

# 3) 探针（临时编译检查，未提交；用于 A/C 判定证据）
g++ -std=c++98 -Wall -Wextra -I include -fsyntax-only /tmp/probe_func3.cpp   # 函数对象/hash/result_of/bind/ref/function/mem_fn 可用
g++ -std=c++98 -Wall -Wextra -I include -fsyntax-only /tmp/probe_tt.cpp      # type_traits A 行可用
```

> 分类生成器为任务临时脚本（按纪律不提交）；`meta-extensions.csv` 是唯一权威明细，本 md 的统计均由它生成。

## 13. 交付自检（lead 硬性要求）

### 13.1 行数闭合

分配范围 = `differences.csv` 中 6 个模块的全部差异行（所有 diff_type）＝ **1056**；分类 CSV 数据行 = **1056**。

| 模块 | 分配差异行 | A | B | C | D | A+B+C+D | 闭合 |
|---|---:|---:|---:|---:|---:|---:|---|
| type_traits | 251 | 123 | 77 | 29 | 22 | 251 | OK |
| functional | 435 | 200 | 130 | 41 | 64 | 435 | OK |
| move | 136 | 3 | 12 | 0 | 121 | 136 | OK |
| variadic | 159 | 0 | 0 | 0 | 159 | 159 | OK |
| detail | 68 | 0 | 0 | 0 | 68 | 68 | OK |
| version | 7 | 0 | 0 | 0 | 7 | 7 | OK |
| **合计** | **1056** | **326** | **219** | **70** | **441** | **1056** | **OK** |

结论：**A+B+C+D = 1056 = 分配差异行 1056，逐模块闭合全部 OK**；CSV 与过滤后 `differences.csv` 按 `(diff_type,module,kind,qualname,ref/tgt declaration)` 多重集精确一致（§1）。

### 13.2 C++17+ 与超标准设施扫描

- 扫描方法：对 CSV 全部 A/B 行的 `qualname`/`standard_ref`/`reason`/`family` 做 C++17+ 名称与设施关键字扫描（C++17/20 字样、`invoke`、`void_t`、`_v`、`not_fn`、`default_searcher`、`bool_constant`、`is_invocable`、`is_aggregate`、`optional`、`string_view`、`apply`、`clamp`、`gcd/lcm`、`launder`、`as_const`、`uncaught_exceptions` 等）；
- 结果：**A/B 行中 0 行属 C++17+ 设施**（命中项均为“INVOKE”语义字样的误报；`result_of` 为 C++11 设施（C++17 废弃），已按废弃口径记 D，见 §10-X1）。
- C++17+ 名字在本范围仅 **`invoke` 1 行**（target_only），已记 **D-扩展政策**（保留为扩展、不计 std 兼容面）。
- 超标准 API（扩展/内部名）扫描：move 扩展名 29 + move_detail 92、variadic 159、version 7、functional `invoke`/`functional_contract`/`is_reference_wrapper`/`namespace variadic` 6 行、detail 68 宏、type_traits 内部探针/宏/none 14 行 —— **全部落 D**（D-扩展政策/D-内部名/D-宏白名单），无一例记 A/B。
- A/B 行中仅含 C++11/14 标准设施（move/forward/swap/move_if_noexcept/exchange、function/bind/hash/placeholders/mem_fn/reference_wrapper/less/透明比较逻辑、type_traits 族），且均有 C++14 参考面同名设施。

### 13.3 与原任务指导的一致性

- 包含且逐行覆盖了分配模块的全部 diff_type（reference_only/target_only/signature_mismatch/kind_mismatch/module_mismatch）；
- move/variadic/version 非 std 扩展公开面已“明确为 C/D 或政策项”：move 扩展名 D、variadic 全 D、version D；
- detail 宏 68 行 target-only 全部 D-宏白名单（不删除，标 internal）；functional reference_only 大量 C++11 设施中：已实现者 A、定长/载体边界者 B、C++98 不可模拟者 C（已废弃者 D）。

## 附录 A. family → class 全表（269 组，按模块）

### A.1 type_traits

| class | family | 行数 | 代表 qualname |
|---|---|---:|---|
| A | add_lvalue_reference 载体 | 10 | cxx14::add_lvalue_reference |
| A | remove_pointer 载体 | 9 | cxx14::remove_pointer |
| A | integral_constant::value 类外定义 | 4 | std::integral_constant::value |
| A | make_signed 偏特化载体 | 4 | cxx14::make_signed |
| A | make_unsigned 偏特化载体 | 4 | cxx14::make_unsigned |
| A | type_traits 表示差异 conditional | 4 | std::conditional |
| A | type_traits 表示差异 remove_const | 4 | std::remove_const |
| A | type_traits 表示差异 remove_reference | 4 | std::remove_reference |
| A | type_traits 表示差异 remove_volatile | 4 | std::remove_volatile |
| A | type_traits 表示差异 enable_if | 3 | std::enable_if |
| A | type_traits 表示差异 extent | 3 | std::extent |
| A | type_traits 表示差异 is_array | 3 | std::is_array |
| A | type_traits 表示差异 is_function | 3 | std::is_function |
| A | type_traits 表示差异 rank | 3 | std::rank |
| A | type_traits 表示差异 remove_all_extents | 3 | std::remove_all_extents |
| A | type_traits 表示差异 remove_extent | 3 | std::remove_extent |
| A | type_traits 表示差异 add_const | 2 | std::add_const::type |
| A | type_traits 表示差异 add_volatile | 2 | std::add_volatile::type |
| A | type_traits 表示差异 decay | 2 | std::decay::type |
| A | type_traits 表示差异 is_const | 2 | std::is_const |
| A | type_traits 表示差异 is_lvalue_reference | 2 | std::is_lvalue_reference |
| A | type_traits 表示差异 is_rvalue_reference | 2 | std::is_rvalue_reference |
| A | type_traits 表示差异 is_same | 2 | std::is_same |
| A | type_traits 表示差异 is_volatile | 2 | std::is_volatile |
| A | type_traits 表示差异 remove_cv | 2 | std::remove_cv::type |
| A | 定宽整型别名 | 2 | std::uint_least16_t |
| A | 数组版 swap | 2 | std::swap |
| A | common_type::type 模块归属 | 1 | std::common_type::type |
| A | declval | 1 | std::declval |
| A | is_reference<T&> 偏特化 | 1 | cxx14::is_reference |
| A | make_signed 特化配对噪声 | 1 | std::make_signed |
| A | make_unsigned 特化配对噪声 | 1 | std::make_unsigned |
| A | type_traits 表示差异 add_cv | 1 | std::add_cv |
| A | type_traits 表示差异 add_lvalue_reference | 1 | std::add_lvalue_reference |
| A | type_traits 表示差异 add_pointer | 1 | std::add_pointer |
| A | type_traits 表示差异 has_virtual_destructor | 1 | std::has_virtual_destructor |
| A | type_traits 表示差异 integral_constant | 1 | std::integral_constant |
| A | type_traits 表示差异 is_arithmetic | 1 | std::is_arithmetic |
| A | type_traits 表示差异 is_base_of | 1 | std::is_base_of |
| A | type_traits 表示差异 is_class | 1 | std::is_class |
| A | type_traits 表示差异 is_compound | 1 | std::is_compound |
| A | type_traits 表示差异 is_empty | 1 | std::is_empty |
| A | type_traits 表示差异 is_enum | 1 | std::is_enum |
| A | type_traits 表示差异 is_floating_point | 1 | std::is_floating_point |
| A | type_traits 表示差异 is_fundamental | 1 | std::is_fundamental |
| A | type_traits 表示差异 is_integral | 1 | std::is_integral |
| A | type_traits 表示差异 is_member_function_pointer | 1 | std::is_member_function_pointer |
| A | type_traits 表示差异 is_member_object_pointer | 1 | std::is_member_object_pointer |
| A | type_traits 表示差异 is_member_pointer | 1 | std::is_member_pointer |
| A | type_traits 表示差异 is_object | 1 | std::is_object |
| A | type_traits 表示差异 is_pointer | 1 | std::is_pointer |
| A | type_traits 表示差异 is_reference | 1 | std::is_reference |
| A | type_traits 表示差异 is_scalar | 1 | std::is_scalar |
| A | type_traits 表示差异 is_signed | 1 | std::is_signed |
| A | type_traits 表示差异 is_union | 1 | std::is_union |
| A | type_traits 表示差异 is_unsigned | 1 | std::is_unsigned |
| A | type_traits 表示差异 is_void | 1 | std::is_void |
| A | type_traits 表示差异 make_signed | 1 | std::make_signed |
| A | type_traits 表示差异 make_unsigned | 1 | std::make_unsigned |
| A | type_traits 表示差异 remove_pointer | 1 | std::remove_pointer |
| B | is_constructible（B01） | 9 | cxx14::is_constructible |
| B | is_nothrow_constructible（B03） | 9 | cxx14::is_nothrow_constructible |
| B | is_trivially_constructible（B02） | 9 | cxx14::is_trivially_constructible |
| B | common_type 定长特化（B36） | 5 | cxx14::common_type |
| B | alignment_of<void> 拒绝形态（B33） | 4 | cxx14::alignment_of |
| B | common_type（B36） | 4 | std::common_type |
| B | integral_constant constexpr 成员 | 3 | std::integral_constant::operator type-parameter-0-0 |
| B | aligned_union（B32） | 2 | cxx14::aligned_union |
| B | add_rvalue_reference（B34） | 1 | std::add_rvalue_reference |
| B | aligned_storage::type | 1 | std::aligned_storage::type |
| B | aligned_storage（B31） | 1 | std::aligned_storage |
| B | alignment_of（B33） | 1 | std::alignment_of |
| B | is_abstract（B29） | 1 | std::is_abstract |
| B | is_assignable（B13） | 1 | std::is_assignable |
| B | is_convertible（B30） | 1 | std::is_convertible |
| B | is_copy_assignable（B16） | 1 | std::is_copy_assignable |
| B | is_copy_constructible（B07） | 1 | std::is_copy_constructible |
| B | is_default_constructible（B04） | 1 | std::is_default_constructible |
| B | is_destructible（B22） | 1 | std::is_destructible |
| B | is_move_assignable（B19） | 1 | std::is_move_assignable |
| B | is_move_constructible（B10） | 1 | std::is_move_constructible |
| B | is_nothrow_assignable（B15） | 1 | std::is_nothrow_assignable |
| B | is_nothrow_copy_assignable（B18） | 1 | std::is_nothrow_copy_assignable |
| B | is_nothrow_copy_constructible（B09） | 1 | std::is_nothrow_copy_constructible |
| B | is_nothrow_default_constructible（B06） | 1 | std::is_nothrow_default_constructible |
| B | is_nothrow_destructible（B24） | 1 | std::is_nothrow_destructible |
| B | is_nothrow_move_assignable（B21） | 1 | std::is_nothrow_move_assignable |
| B | is_nothrow_move_constructible（B12） | 1 | std::is_nothrow_move_constructible |
| B | is_polymorphic（B28） | 1 | std::is_polymorphic |
| B | is_standard_layout（B27） | 1 | std::is_standard_layout |
| B | is_trivially_assignable（B14） | 1 | std::is_trivially_assignable |
| B | is_trivially_copy_assignable（B17） | 1 | std::is_trivially_copy_assignable |
| B | is_trivially_copy_constructible（B08） | 1 | std::is_trivially_copy_constructible |
| B | is_trivially_copyable（B26） | 1 | std::is_trivially_copyable |
| B | is_trivially_default_constructible（B05） | 1 | std::is_trivially_default_constructible |
| B | is_trivially_destructible（B23） | 1 | std::is_trivially_destructible |
| B | is_trivially_move_assignable（B20） | 1 | std::is_trivially_move_assignable |
| B | is_trivially_move_constructible（B11） | 1 | std::is_trivially_move_constructible |
| B | is_trivial（B25） | 1 | std::is_trivial |
| B | underlying_type（B35） | 1 | std::underlying_type |
| C | C++14 _t 别名模板 | 23 | std::add_const_t |
| C | feature-test 宏 | 4 | __cpp_lib_integral_constant_callable |
| C | is_final（C25） | 1 | std::is_final |
| C | is_null_pointer（C24） | 1 | std::is_null_pointer |
| D | type_traits 内部探针暴露 | 10 | cxx14::is_base_of_access_agnostic |
| D | result_of（已废弃） | 2 | std::result_of |
| D | 公开能力宏 CXX14_STATIC_ASSERT* | 2 | CXX14_STATIC_ASSERT |
| D | aligned_union::size_value 内部成员 | 1 | cxx14::aligned_union::size_value |
| D | feature-test 宏 | 1 | __cpp_lib_result_of_sfinae |
| D | has_trivial_copy_assign（D06） | 1 | std::has_trivial_copy_assign |
| D | has_trivial_copy_constructor（D05） | 1 | std::has_trivial_copy_constructor |
| D | has_trivial_default_constructor（D04） | 1 | std::has_trivial_default_constructor |
| D | internal::none 占位类型 | 1 | cxx14::none |
| D | is_literal_type（D02） | 1 | std::is_literal_type |
| D | is_pod（D01） | 1 | std::is_pod |

### A.2 functional

| class | family | 行数 | 代表 qualname |
|---|---|---:|---|
| A | hash 特化（算术/浮点/指针/主模板） | 35 | std::hash |
| A | function 构造行（定长展开） | 27 | cxx14::function::function<type-parameter-0-0 ()> |
| A | function::target | 18 | cxx14::function::target |
| A | function 析构（显式声明） | 9 | cxx14::function::~function<type-parameter-0-0 ()> |
| A | function::swap | 9 | cxx14::function::swap |
| A | function::target_type | 9 | cxx14::function::target_type |
| A | function::result_type | 8 | cxx14::function::result_type |
| A | function 拷贝赋值（定长展开） | 7 | cxx14::function::operator= |
| A | 非透明/透明比较与逻辑函数对象 equal_to | 5 | std::equal_to |
| A | 非透明/透明比较与逻辑函数对象 greater | 5 | std::greater |
| A | 非透明/透明比较与逻辑函数对象 greater_equal | 5 | std::greater_equal |
| A | 非透明/透明比较与逻辑函数对象 less_equal | 5 | std::less_equal |
| A | 非透明/透明比较与逻辑函数对象 logical_and | 5 | std::logical_and |
| A | 非透明/透明比较与逻辑函数对象 logical_not | 5 | std::logical_not |
| A | 非透明/透明比较与逻辑函数对象 logical_or | 5 | std::logical_or |
| A | 非透明/透明比较与逻辑函数对象 not_equal_to | 5 | std::not_equal_to |
| A | less 参数/结果 typedef | 3 | cxx14::less::first_argument_type |
| A | ref/cref 右值拒绝重载 | 2 | std::cref |
| A | reference_wrapper 构造配对噪声 | 2 | std::reference_wrapper::reference_wrapper<_Tp> |
| A | 非透明算术/位运算函数对象 bit_and | 2 | std::bit_and |
| A | 非透明算术/位运算函数对象 bit_not | 2 | std::bit_not |
| A | 非透明算术/位运算函数对象 bit_or | 2 | std::bit_or |
| A | 非透明算术/位运算函数对象 bit_xor | 2 | std::bit_xor |
| A | 非透明算术/位运算函数对象 divides | 2 | std::divides |
| A | 非透明算术/位运算函数对象 minus | 2 | std::minus |
| A | 非透明算术/位运算函数对象 modulus | 2 | std::modulus |
| A | 非透明算术/位运算函数对象 multiplies | 2 | std::multiplies |
| A | 非透明算术/位运算函数对象 negate | 2 | std::negate |
| A | 非透明算术/位运算函数对象 plus | 2 | std::plus |
| A | function swap 非成员 | 1 | std::swap |
| A | function 拷贝构造 | 1 | std::function::function<type-parameter-0-0 (type-parameter-0-1...)> |
| A | function 默认构造 | 1 | std::function::function<type-parameter-0-0 (type-parameter-0-1...)> |
| A | function::operator=（拷贝赋值） | 1 | std::function::operator= |
| A | less 主模板（含 =void 默认实参） | 1 | std::less |
| A | less<void>::operator() 透明比较 | 1 | std::less::operator() |
| A | mem_fn | 1 | std::mem_fn |
| A | reference_wrapper 构造表示差异 | 1 | std::reference_wrapper::reference_wrapper<_Tp> |
| A | reference_wrapper::get | 1 | std::reference_wrapper::get |
| A | reference_wrapper::operator T& | 1 | std::reference_wrapper::operator type-parameter-0-0 & |
| A | reference_wrapper::operator= | 1 | std::reference_wrapper::operator= |
| B | placeholders::_1.._29 | 29 | std::placeholders::_1 |
| B | bind 定长展开 | 25 | cxx14::bind |
| B | function 模板构造（Lvalue-Callable） | 10 | std::function::function<type-parameter-0-0 (type-parameter-0-1...)> |
| B | function tag 移动构造 | 9 | cxx14::function::function<type-parameter-0-0 ()> |
| B | function::operator bool | 9 | cxx14::function::operator bool |
| B | function 0~8 元偏特化 | 8 | cxx14::function |
| B | function tag 移动赋值 | 8 | cxx14::function::operator= |
| B | function::operator()（定长） | 8 | cxx14::function::operator() |
| B | reference_wrapper::operator() 定长展开 | 8 | cxx14::reference_wrapper::operator() |
| B | function 模板赋值 | 7 | cxx14::function::operator= |
| B | bind（0~8 个绑定实参） | 2 | std::bind |
| B | function::operator=（模板/Lvalue-Callable） | 2 | std::function::operator= |
| B | function 移动构造（tag 载体） | 1 | std::function::function<type-parameter-0-0 (type-parameter-0-1...)> |
| B | function 类模板（0~8 元定长） | 1 | std::function |
| B | function::operator()（0~8 元定长） | 1 | std::function::operator() |
| B | function::operator=（tag 移动赋值） | 1 | std::function::operator= |
| B | reference_wrapper::operator()（0~8 元） | 1 | std::reference_wrapper::operator() |
| C | function 与 nullptr_t 比较 | 4 | std::operator!= |
| C | hash<char16_t/char32_t> | 4 | std::hash::operator() |
| C | 透明算术/位运算函数对象 bit_and | 3 | std::bit_and::operator() |
| C | 透明算术/位运算函数对象 bit_not | 3 | std::bit_not::operator() |
| C | 透明算术/位运算函数对象 bit_or | 3 | std::bit_or::operator() |
| C | 透明算术/位运算函数对象 bit_xor | 3 | std::bit_xor::operator() |
| C | 透明算术/位运算函数对象 divides | 3 | std::divides::operator() |
| C | 透明算术/位运算函数对象 minus | 3 | std::minus::operator() |
| C | 透明算术/位运算函数对象 modulus | 3 | std::modulus::operator() |
| C | 透明算术/位运算函数对象 multiplies | 3 | std::multiplies::operator() |
| C | 透明算术/位运算函数对象 negate | 3 | std::negate::operator() |
| C | 透明算术/位运算函数对象 plus | 3 | std::plus::operator() |
| C | feature-test 宏 __cpp_lib_transparent_operators | 1 | __cpp_lib_transparent_operators |
| C | function(nullptr_t) 构造 | 1 | std::function::function<type-parameter-0-0 (type-parameter-0-1...)> |
| C | function::operator=(nullptr_t) | 1 | std::function::operator= |
| D | C++11 废弃函数对象/适配器 mem_fun | 4 | std::mem_fun |
| D | C++11 废弃函数对象/适配器 mem_fun_ref | 4 | std::mem_fun_ref |
| D | C++11 废弃函数对象/适配器 pointer_to_binary_function | 4 | std::pointer_to_binary_function |
| D | C++11 废弃函数对象/适配器 pointer_to_unary_function | 4 | std::pointer_to_unary_function |
| D | binary_function（废弃基类） | 4 | std::binary_function |
| D | C++11 废弃函数对象/适配器 binary_negate | 3 | std::binary_negate |
| D | C++11 废弃函数对象/适配器 const_mem_fun1_ref_t | 3 | std::const_mem_fun1_ref_t |
| D | C++11 废弃函数对象/适配器 const_mem_fun1_t | 3 | std::const_mem_fun1_t |
| D | C++11 废弃函数对象/适配器 const_mem_fun_ref_t | 3 | std::const_mem_fun_ref_t |
| D | C++11 废弃函数对象/适配器 const_mem_fun_t | 3 | std::const_mem_fun_t |
| D | C++11 废弃函数对象/适配器 mem_fun1_ref_t | 3 | std::mem_fun1_ref_t |
| D | C++11 废弃函数对象/适配器 mem_fun1_t | 3 | std::mem_fun1_t |
| D | C++11 废弃函数对象/适配器 mem_fun_ref_t | 3 | std::mem_fun_ref_t |
| D | C++11 废弃函数对象/适配器 mem_fun_t | 3 | std::mem_fun_t |
| D | C++11 废弃函数对象/适配器 unary_function | 3 | std::unary_function |
| D | C++11 废弃函数对象/适配器 unary_negate | 3 | std::unary_negate |
| D | C++11 废弃函数对象/适配器 ptr_fun | 2 | std::ptr_fun |
| D | functional_contract（测试/内部契约公开钩子） | 2 | cxx14::functional_contract |
| D | is_reference_wrapper（内部辅助名暴露） | 2 | cxx14::is_reference_wrapper |
| D | C++11 废弃函数对象/适配器 not1 | 1 | std::not1 |
| D | C++11 废弃函数对象/适配器 not2 | 1 | std::not2 |
| D | invoke（C++17 名字公开扩展） | 1 | cxx14::invoke |
| D | namespace variadic 前向声明 | 1 | cxx14::variadic |
| D | 放弃模式/Deprecated：cxx14::result_of 公开 using | 1 | cxx14::result_of |

### A.3 move

| class | family | 行数 | 代表 qualname |
|---|---|---:|---|
| A | swap 类/联合与数组 | 2 | cxx14::swap |
| A | move 平凡类型 | 1 | cxx14::move |
| B | move 数组重载 | 4 | cxx14::move |
| B | exchange | 2 | cxx14::exchange |
| B | move const/volatile 左值 | 2 | cxx14::move |
| B | forward 单跳转发 | 1 | cxx14::forward |
| B | move 函数左值 | 1 | cxx14::move |
| B | move 非平凡资源左值 | 1 | cxx14::move |
| B | move_if_noexcept | 1 | cxx14::move_if_noexcept |
| D | move_detail 内部实现 | 92 | cxx14::move_detail::element_swap_dispatch |
| D | rvalue<T> 持有式载体 | 9 | cxx14::rvalue |
| D | move_traits<T> 定制点 | 5 | cxx14::move_traits |
| D | tag<T> 移动意图载体 | 4 | cxx14::tag |
| D | fwd 扩展转发入口 | 3 | cxx14::fwd |
| D | forward tag/rvalue 扩展入口 | 2 | cxx14::forward |
| D | is_tag/is_rvalue traits | 2 | cxx14::is_rvalue |
| D | move tag/rvalue 幂等扩展入口 | 2 | cxx14::move |
| D | 载体工厂 | 2 | cxx14::make_rvalue |

### A.4 variadic

| class | family | 行数 | 代表 qualname |
|---|---|---:|---|
| D | 扩展面：variadic::construct（C++14 变参构造模拟） | 82 | cxx14::variadic::construct |
| D | 扩展宏 CXX14_TYPELIST*/CXX14_PP_NARG* | 17 | CXX14_TYPELIST |
| D | 扩展面：typelist 上的 tuple_element（std 同名 trait 实例化） | 9 | cxx14::tuple_element |
| D | 扩展面：typelist 上的 tuple_size（std 同名 trait 实例化） | 8 | cxx14::tuple_size |
| D | typelist 扩展算法 contains | 7 | cxx14::contains |
| D | typelist 扩展算法 index_of | 7 | cxx14::index_of |
| D | typelist 扩展算法 concat | 3 | cxx14::concat |
| D | typelist 扩展算法 contains::value | 3 | cxx14::contains::value |
| D | typelist 扩展算法 index_of::npos | 3 | cxx14::index_of::npos |
| D | typelist 扩展算法 index_of::value | 3 | cxx14::index_of::value |
| D | typelist 扩展算法 push_back | 3 | cxx14::push_back |
| D | typelist 扩展算法 push_front | 3 | cxx14::push_front |
| D | typelist 扩展算法 concat::type | 2 | cxx14::concat::type |
| D | typelist 扩展算法 push_back::type | 2 | cxx14::push_back::type |
| D | typelist 扩展算法 push_front::type | 2 | cxx14::push_front::type |
| D | typelist 扩展算法 null_type | 1 | cxx14::null_type |
| D | typelist 扩展算法 typelist | 1 | cxx14::typelist |
| D | typelist 扩展算法 typelist::head | 1 | cxx14::typelist::head |
| D | typelist 扩展算法 typelist::tail | 1 | cxx14::typelist::tail |
| D | variadic::detail 内部设施 | 1 | cxx14::variadic::detail |

### A.5 detail

| class | family | 行数 | 代表 qualname |
|---|---|---:|---|
| D | CXX14_COMPILER_*（编译器探测） | 21 | CXX14_COMPILER_CLANG |
| D | CXX14_HAS_*（能力探测） | 11 | CXX14_HAS_ALWAYS_LOCK_FREE |
| D | CXX14_EP_*（异常后端选择） | 8 | CXX14_EP_BACKEND_HOST_LIBSTDCXX |
| D | CXX14_PLATFORM_*（平台探测） | 7 | CXX14_PLATFORM_HAS_CLOCK_GETTIME |
| D | CXX14_ARCH_*（架构探测） | 4 | CXX14_ARCH_ARM |
| D | CXX14_GTHREAD_*（线程后端） | 4 | CXX14_GTHREAD_HAS_RWLOCK_TIMED |
| D | CXX14_ABI_*（ABI 选择） | 3 | CXX14_ABI_ITANIUM |
| D | 属性宏 | 3 | CXX14_FORCE_INLINE |
| D | CXX14_LONG_LONG_DIAG_*（诊断） | 2 | CXX14_LONG_LONG_DIAG_POP |
| D | CXX14_PP_NARG*（预处理计数） | 2 | CXX14_PP_NARG |
| D | EBO 访问宏 | 1 | CXX14_HASHTABLE_EBO_ACCESS |
| D | host 头抑制宏 | 1 | CXX14_SYSTEM_HEADER |
| D | 编译器内建映射宏 | 1 | CXX14_TYPEOF |

### A.6 version

| class | family | 行数 | 代表 qualname |
|---|---|---:|---|
| D | 版本宏 CXX14_VERSION | 1 | CXX14_VERSION |
| D | 版本宏 CXX14_VERSION_ATLEAST | 1 | CXX14_VERSION_ATLEAST |
| D | 版本宏 CXX14_VERSION_ENCODE | 1 | CXX14_VERSION_ENCODE |
| D | 版本宏 CXX14_VERSION_MAJOR | 1 | CXX14_VERSION_MAJOR |
| D | 版本宏 CXX14_VERSION_MINOR | 1 | CXX14_VERSION_MINOR |
| D | 版本宏 CXX14_VERSION_PATCH | 1 | CXX14_VERSION_PATCH |
| D | 版本宏 CXX14_VERSION_STRING | 1 | CXX14_VERSION_STRING |


## 复核修正（2026-12-15，独立审核后）

- F1：`std::bit_not` 不是“已提供”，本库未实现；row_id 4/92 保持 **A（A-impl）**，1.0.4 增加 2 项实现；row_id 53/140/176 的 action 改为“不声称已提供”。
- F3：5 条 `__cpp_lib_*` 由 C→D（政策不定义，不满足 C++98 不可模拟）。
- 修正后本组分类：**A 326 / B 219 / C 65 / D 446 = 1056**。
