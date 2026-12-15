# 1.0.7 A 类复审 · meta/extensions 组（342 行）

> 任务：task-34「1.0.7 A 复审：meta 组（342 行）」· 分支 `feat/107-a-meta`（基线 `main@42e4c40e`）
> 范围：`type_traits` / `functional` / `move` / `variadic` / `version` / `detail` / `bitset`
> 逐行记录：`meta-extensions.csv`（342 数据行，一行一条 A 行）
> 口径：A = **语义等价**（允许表示/拼写差异，不允许可观察语义差异）；发现不准确/bug
> 修复实现/契约/测试；无法等价则降 B 并记录——本轮**无降级**。

## 0. 结论速览

| 项 | 数值 |
|---|---:|
| A 行总数（本组） | **342** |
| 复审 PASS（无动作） | 338 |
| 复审 FIXED（A 面缺陷已修复） | **4 行 / 2 个缺陷** |
| 降级 B/C/D | **0** |
| 新增/修改测试 | 4 个 C++14 标准模式 TU + 1 个 C++98 单元 TU + 1 个单元 TU 增补 |
| 契约更新 | `type_traits.md` / `functional.md` / `bitset.md` / `move.md` 各追加「1.0.7 A 复审」章节 |
| 门禁 | 严格档 ctest 全绿、tools 覆盖率 100%、tools_audit 0 例外、契约/API/平台/层/安装门禁全 PASS（见 §5） |

A 行按模块分布（`meta-extensions.csv` 的 A + `bitset.csv` 的 A/1.0.5 升级行）：

| 模块 | A 行 | 来源 |
|---|---:|---|
| functional | 200 | `classification/meta-extensions.csv`（A 列） |
| type_traits | 123 | 同上 |
| bitset | 16 | `classification/bitset.csv`：12 个 A + 1.0.5 B→A 的 4 行（row 1/16/17/18） |
| move | 3 | `classification/meta-extensions.csv`（row 612/636/637） |
| variadic / version / detail | 0 | 本组无 A 行（扩展载体行均为 B/C/D/政策项，不属本轮 A 面） |
| **合计** | **342** | 与 1.0.7 计划 A1482 = core701 + runtime439 + meta342 自洽 |

## 1. 复审方法与证据链

复审不是“看声明”，而是**同一实参/同一表达式下与 C++14 std（或 GCC 6.4 参考实现）逐值对拍**。
因交付主体是纯 C++98 头，证据分两条独立链：

### 1.1 C++98 交付档广矩阵对拍（type_traits 主证据）

同机同编译器两套程序：`-std=c++98` 编译 `cxx14` 头 vs `-std=c++14` 编译 `std::` 参考，
对同一矩阵逐行输出后比较，要求 **diff = 0**：

| 矩阵 | 规模 | 结果 |
|---|---|---|
| 值类 A 行（A01–A28/A50/A51：类别/复合属性/关系/rank/extent） | **27 trait × 48 类型 = 1296 行** | diff = 0 |
| 变换类 A 行（A32–A49：`remove/add/make/decay`） | **13 trait × 48 类型 + 2 符号 trait × 12 = 648 行** | diff = 0 |
| 关系/载体（`is_same/is_base_of` 含私有/歧义基类、2 元 `common_type`、`conditional`、`enable_if`、`integral_constant`/`true_type`/`false_type`、`extent` 维度） | **108 行** | diff = 0 |

类型矩阵覆盖：`void`/cv、整型/浮点/宽字符、类/联合/枚举、空类/非空类/多态/抽象/虚析构、
函数类型/函数指针/成员函数指针/成员数据指针、引用/`const` 引用/数组/多维数组/不完整数组、
`const`/`volatile` 及其指针顶层 cv。**A 行在 C++98 档的语义与 C++14 std 逐值一致**。

### 1.2 C++14 标准模式精对拍（四类设施，提交为测试）

`tests/cxx14/` 新增 4 个 TU（源文件级 `-std=c++14`，与 `std` 直接对拍）：

- `tests/cxx14/type_traits/type_traits_cxx14_a_review_test.cpp`：A 行全矩阵
  `static_assert`（26 值类 trait × 52 类型、14 变换 trait × 52 类型、`rank/extent`、
  `make_signed/make_unsigned` 合法域、`is_same/is_base_of` 对（含私有/歧义基类）、
  2 元 `common_type`、`conditional/enable_if`、`integral_constant` 别名、
  `add_lvalue_reference<int()>`、`remove_pointer<int* const>`、`declval` 近似形态）。
- `tests/cxx14/functional/functional_cxx14_a_review_test.cpp`：函数对象（非透明 19 族
  值 + C++14 公开 typedef；透明比较/逻辑 `<>` 拼写/混合类型/短路）、
  `reference_wrapper`/`ref`/`cref`、`mem_fn`（成员函数/成员数据/指针/ref_wrapper/
  `shared_ptr`/`unique_ptr`）、`function`（空态/`bad_function_call`/`target`/
  `target_type`/深拷贝/赋值/成员与非成员 swap/0 与 8 元面）、`hash`（主模板可用域 +
  整型/浮点/指针特化的相等→同值/0 与 -0 同值）。
- `tests/cxx14/bitset/bitset_cxx14_a_review_test.cpp`：位宽
  0/1/7/8/31/32/33/63/64/65/100/129 逐位对拍 `std::bitset`（成员/代理/位运算/移位/
  比较/构造/流 IO/hash 可移植语义）。
- `tests/cxx14/move/move_cxx14_a_review_test.cpp`：平凡类型 `move`（独立副本/源不变）、
  一维/二维数组 `swap`、类 `swap`（结果 + **移动次数** + 自交换 + move-only）、
  与 `std::move`/`std::swap` 对拍。

### 1.3 纯 C++98 单元测试（交付档回归）

- `tests/unit/functional/function_objects_test.cpp`：#4 增补 `logical_and<>/or<>/not<>`
  空实参拼写、`<>` 与 `<void>` 类型同一、`is_transparent` 断言（C++98 档锁定修复）。
- `tests/unit/functional/function_hash_test.cpp`（新增 TU）：hash 主模板可用域
  （枚举/整型可调用，非枚举类类型不可调用——与 GCC 6.4 `__hash_enum` 语义一致）、
  整型/浮点/指针/字符串特化的相等→同值、0/-0 同值、`result_type/argument_type` 别名、
  可拷贝/赋值。

## 2. 复审发现与修复（2 个缺陷 / 4 个 A 行）

### 2.1 BUG-A-META-01：逻辑函数对象主模板缺 `= void` 默认实参（3 行：17/18/19）

- **现象**：C++14 [logical.operations] 的主模板为 `template<class T = void>`，
  `std::logical_and<>`、`std::logical_or<>`、`std::logical_not<>` 合法；本库三个主模板
  缺默认实参，同类拼写编译失败（只能写 `<void>`）。比较族（`greater/less/equal_to/...`）
  已带 `= void`，属族内不一致，且与 C++14 公开面不一致。
- **根因**：`include/cxx14/detail/container/functional.hpp` 主模板声明遗漏默认实参；
  `function_objects.hpp` 的 `<void>` 透明特化本身存在。
- **修复**：三个主模板补 `= void`（C++98 合法的类模板默认实参），空实参选择既有
  `<void>` 透明特化；无其它语义改动。
- **证据**：`unit/functional/function_objects_test.cpp`
  （`TEST(FunctionalFunctionObjects, TransparentLogicalAndShortCircuit)` 增补断言，C++98 档）；
  `tests/cxx14/functional/functional_cxx14_a_review_test.cpp`
  （`TEST(FunctionalCxx14AReview, TransparentSpecializationsMatchStd)`，与 `std::logical_*<>` 对拍）。

### 2.2 BUG-A-META-02：`hash` 主模板可调用面过宽（1 行：15）

- **现象**：GCC 6.4 `std::hash<_Tp>` 主模板 = `hash : __hash_enum<_Tp>`，其中
  `__hash_enum` 对**非枚举类型 SFINAE-毒化**（无 `operator()`）；本库主模板对任意可
  `static_cast<size_t>` 的类型（如 `struct X { operator size_t() const; }`）可调用，
  std 会拒绝——属**超范围的可调用面**（头注释“类类型在实例化 operator() 时编译失败”
  对可转换类不成立）。
- **根因**：`include/cxx14/detail/container/functional_hash.hpp` 主模板无条件提供
  `operator()`。
- **修复**：主模板按 `is_enum<T> || is_integral<T>` 门控 `operator()`
  （`detail::container::__hash_primary<T, bool>` 分派；复用 `type_traits`，属既有
  detail/container 依赖模式）。枚举/整型（含 C++98 无法拼写、由主模板承接的
  `long long`/`unsigned long long`）仍可用且与 std 显式特化同值；非枚举/非整型类类型
  不再提供 `operator()`，与 std 主模板语义一致；`result_type/argument_type` 仍由
  `__hash_base` 提供（同 GCC `__hash_enum` 非枚举基类形态）。
- **回归确认**：容器/智能指针/`bitset`/`typeindex` 的全部 hash 显式特化不受影响；
  受影响的 1 个负向用例 `tests/negative/error/neg_hash_error_code.cpp` 的诊断期望更新为
  `no match for call`（原为 `static_cast` 报错——正是本缺陷的表现）。
- **证据**：`unit/functional/function_hash_test.cpp`（C++98 档可调用面探测）；
  `tests/cxx14/functional/functional_cxx14_a_review_test.cpp`
  （`TEST(FunctionalCxx14AReview, HashUsabilityAndSemanticsMatchStd)`：`is_callable`
  与 `std::hash` 逐类型一致）。

### 2.3 无降级

342 行**无一行降级 B/C/D**：两个缺陷均可等价修复；其余 A 行在两条证据链下语义等价。

## 3. 分模块结论

| 模块 | A 行 | 结论 | 关键证据 |
|---|---:|---|---|
| type_traits | 123 | **PASS，0 bug**（C++98 档 2052 行对拍 diff=0；C++14 标准模式矩阵 PASS） | 契约 §10；`tests/cxx14/type_traits/type_traits_cxx14_a_review_test.cpp` |
| functional | 200 | **PASS，2 bug（4 行已修复）**；函数对象/ref/mem_fn/function/hash 对拍 PASS | 契约 §9；§2.1/§2.2；C++98 单元 TU + std14 对拍 TU |
| bitset | 16 | **PASS，0 bug**（12 位宽逐位 std 对拍；hash 4 行可移植语义 PASS） | 契约 §9；`tests/cxx14/bitset/bitset_cxx14_a_review_test.cpp` |
| move | 3 | **PASS，0 bug**（平凡 move / 数组 swap / 类 swap + 移动次数对拍） | 契约 §9；`tests/cxx14/move/move_cxx14_a_review_test.cpp` |
| variadic / version / detail | 0 | 本组无 A 行；扩展载体政策沿用既有 B/C/D 登记，不属 A 面 | `classification/meta-extensions.md` |

## 4. 已登记边界（不改变 A 判定、不判缺陷）

1. **noexcept/constexpr 未表达**（项目 A 口径既有权：noexcept→文档化不抛保证）：
   bitset 的 `all/any/count/none/==/!=/</>>/~/reference::operator bool`、functional 的
   `function::swap/target_type`、`reference_wrapper::get/operator T&` 等行按表示差异判 A。
2. **哈希具体数值不规定**（[unord.hash] 只要求相等→同值、程序期内稳定）：
   FNV-1a（本库）与 libstdc++ Murmur 的数值差异、`hash<bitset<N>>` 具体值属表示差异；
   `hash<bitset<0>>==0`、相等→同值（含跨构造历史/位宽）已测（bitset 契约 §1#52）。
3. **`bit_not<bool>` 的 GCC `-Wbool-operation`**：告警来自用户 TU 的模板实例化点
   （std 的 `~bool` 在 system header 内不告警）；`std::bit_not<bool>` 与本库值语义相同
   （`~false`/`~true` 转回 bool 均为 true），属工具链告警面差异，不判 A 面语义缺陷。
4. **type_traits 的 C++98 档语言边界**（契约 §2/§7 既有登记）：`is_rvalue_reference`
   恒 false、`add_rvalue_reference` 与左值引用同值、noexcept/trivial/可构造族近似、
   `_t` 别名模板/`is_final`/`is_null_pointer` 等 C 类不提供、`declval` 左值近似；
   本矩阵只在“C++98 可拼写类型空间”内比较，未把 C++11 独有形态混入 A 证据。
5. **扩展载体**（`move`/`variadic`/`version`/`detail`）：本库非 std 面，按
   `docs/cxx14兼容说明.md` §3/§4 与各契约登记；本轮只对 `move` 的 3 个 A 行做 std 可观察
   行为对拍，不把 tag/rvalue 载体形态与 `T&&` 做类型级等同。

## 5. 门禁与测试结果

> 严格旗标 `-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O2`，
> `-DCXX14_ENABLE_INFRA_TESTS=ON`；命令串行、`-j2`。

| 门禁/验证 | 命令 | 结果 |
|---|---|---|
| 严格档全量 ctest（含 unit/integration/regression/negative/std14/infra） | `ctest --test-dir build -j2` | **259/259 PASS**（基线 254 + 新增 5：4 个 std14 TU + 1 个 C++98 单元 TU） |
| 覆盖率 100% | `ctest --test-dir build-cov -R coverage_gate`（全量测试后单独跑，避开并行数据竞争） | **PASS：17 模块 line/branch 100%**（14489/14489 行、2603/2603 分支；聚合头 memory 0 可执行行已登记） |
| tools pytest | `python3 -m pytest tools/tests -q` | **1309 passed** |
| tools 覆盖率 | `pytest --cov=tools --cov-branch --cov-fail-under=100` | **100.00%**（7894 statements / 2938 branches，0 miss） |
| tools_audit | `python3 tools/tools_audit.py --repo . --gate` | **PASS**（PMD 0 违规、CPD 0 重复块、例外 0 条） |
| 负向用例 | CTest `negative_tests` | **277 项 PASS**（含本次更新诊断期望的 `error/neg_hash_error_code`） |
| 契约/API/平台/层/安装/纯净度/假绿门禁 | CTest `contract_refs`/`api_inventory_guard`/`platform_guard`/`layer_guard`/`install_export_guard`/`test_purity_guard`/`fake_green_guard` 等 13 项 infra | **全部 PASS** |

说明：1.0.4/1.0.5 的既有 A/B/C/D 契约与测试未改动语义（仅追加复审章节/新 TU），
全量 ctest 一并回归通过。

## 6. 复现命令

```bash
# 1) 严格档构建 + 全部测试/门禁（含新增 A 复审测试）
cmake -S . -B build -DCMAKE_BUILD_TYPE= \
  -DCMAKE_CXX_FLAGS="-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O2" \
  -DCXX14_ENABLE_INFRA_TESTS=ON
cmake --build build -j2
ctest --test-dir build -j2 --output-on-failure

# 2) 覆盖率门禁（100%）
cmake -S . -B build-cov -DCMAKE_BUILD_TYPE= \
  -DCMAKE_CXX_FLAGS="-std=c++98 -pedantic-errors -Wall -Wextra -Werror -g -O2" \
  -DCXX14_ENABLE_INFRA_TESTS=ON -DCXX14_ENABLE_COVERAGE=ON
cmake --build build-cov -j2
ctest --test-dir build-cov -L cxx14_coverage --output-on-failure

# 3) tools 测试/覆盖率/审计
python3 -m pytest tools/tests -q
python3 tools/tools_audit.py --repo . --gate
```

## 7. 交付清单（本轮变更）

- `include/cxx14/detail/container/functional.hpp`：3 个逻辑函数对象主模板补 `= void`。
- `include/cxx14/detail/container/functional_hash.hpp`：hash 主模板 operator() 按
  enum/integral 门控（+ type_traits 依赖注释）。
- `tests/cxx14/{type_traits,functional,bitset,move}/*_cxx14_a_review_test.cpp`：新增 4 TU。
- `tests/unit/functional/function_hash_test.cpp`：新增 C++98 单元 TU。
- `tests/unit/functional/function_objects_test.cpp`：逻辑 `<>` 拼写断言增补。
- `tests/negative/error/neg_hash_error_code.cpp`：诊断期望随 hash 门控修正。
- `tests/cxx14/README.md`：登记新增对拍类别。
- `docs/test-contract/{type_traits,functional,bitset,move}.md`：各追加 1.0.7 A 复审章节。
- `docs/API分析/api-surface/a-review/meta-extensions.{csv,md}`：本报告。
- `docs/API分析/api-inventory-report.md`：生成物刷新（hash 主模板 operator() 从 target
  签名偏差列表移除，2 行；api_inventory_guard 要求报告与当前清单一致）。
