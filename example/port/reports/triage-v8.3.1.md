# 真实项目移植发现筛选结论（v8.3.1 收口）

> **定位**：对三份真实项目移植验证（cpp-sort 1.17.3、moodycamel::ConcurrentQueue
> v1.0.5、range-v3 0.12.0）报告中的全部 A/B/C 发现做**逐条筛选**：哪些已吸收
> （在库内修复 + 回归用例），哪些**不吸收**（登记为设计边界并给消费方适配建议）。
>
> **证据基线**：`afb2c43`（main）；cpp-sort/CQ 报告 `example/port/reports/findings.md`
> 与最小复现 `scripts/findings/p*.cpp`；range-v3 报告 `example/port/reports/range-v3.md`
> 与最小复现 `logs/range-v3/repros/`（`bash run.sh`）。
>
> **筛选原则**（只按这三条，不按“改动大小”或“实现难度”取舍）：
> 1. 会**改变 C++11+/C++14 消费方行为**（与 std 语义不同）、且能在本库
>    `#if CXX14_LANG_VERSION >= 201103L` 守卫下**无损实现**、C++98 交付口径逐字不变
>    → **吸收（修）**，并补正向/负向用例与契约登记；
> 2. C++98 **语言不可表达**（右值引用/`constexpr`/alias 模板、类型身份、两套 tag、
>    宿主头依赖/闭包破坏）或属**有意设计策略**（单一强序原子、C++14 子集边界）
>    → **不吸收**，文档化边界 + 适配建议；
>    **补充设计原则（用户口径，2026-12-09）**：本库功能模块是**自用实现**，不承诺与
>    宿主 std 双向混用——“用了 `cxx14::chrono` 就别想着混 `std::chrono`”，同理
>    `pair/tuple`、智能指针、迭代器 tag 等；混用接口的维护成本高且收益低，因此
>    C4/C6/C7/C8 这类“双轨/互操作”缺口一律不吸收，消费方要么整体用本库模块，
>    要么整体用宿主 std（跨边界处显式转换、边界清晰）。
> 3. C++17 及以后设施（`void_t`/`invoke_result`/`is_invocable*`）→ 不做（超出子集）。

## 1. 已吸收（A 类：真实缺陷/覆盖缺口，全部修复并有回归证据）

| # | 发现（最小复现） | 修复落点 | 证据 |
|---|---|---|---|
| A1 | `is_integral/is_unsigned/is_signed` 不覆盖 `char16_t/char32_t`（`p1`、`p7`、r04） | v8.3.1 C++11+ 守卫内补 `is_integral_impl<char16_t/char32_t>`（`5a3d849`/`8836ccb` 落地） | `p1/p7`、r04 现 PASS；cpp-sort 3 条断言恢复 |
| A2 | `begin/end` 仅接受带嵌套迭代器 typedef 的 range（`p3`） | v8.3.1 C++11+ 消费方言 12 个 range-access 重载改 `decltype(成员调用)`（`8836ccb`，契约 iterator row 28/29/30 双模式） | `p3` 现 PASS；cpp-sort 22/125 TU 恢复可编译 |
| A3 | 伞头在 `-Wconversion` 下 3 条自身告警（`p11`） | `hashtable_policy` 显式 double 精度路径、`shared_ptr_base` 显式 `_Atomic_word` 转换；`tools/umbrella_warning_check.py` 接入 CI（`7a453c7`） | `p11` 现 PASS；gcc/clang `-Wconversion -Werror` 0 warning |
| A4 | `atomic.hpp` load 包装 GCC14/15 `-O2` `-Wstringop-overflow` 误报（`p12`、CQ Release 日志） | 仅 load return 行局部 pragma（`CXX14_COMPILER_GNU && >= 12000` 守卫）；canary 最小复现入库（`e5c03ea`） | `p12` 现 PASS；canary A4 `warnings=0` |
| A5 | `remove_reference/decay` 不处理 `T&&`（`p13`、r02 同源扩展） | C++11+ 守卫补 `remove_reference<T&&>` 等（`cadd60b`，A8 扩展） | r02 现 PASS，8 条差异清零 |
| A6 | `is_nothrow_move_constructible/assignable` 对 move-only 类型误判 false（r05） | C++11+ 按 `T&&` 判定（`5a3d849`） | r05 现 PASS |
| A7 | `declval` 未声明 `noexcept`（r03） | C++11+ `declval() noexcept`、C++98 `throw()`（`e2b5e94`） | r03 现 PASS；range-v3 `zip.cpp` 2 条 `noexcept(iter_move)` 通过 |
| A8 | 右值引用形态 trait 覆盖缺失（r02：8 条差异） | C++11+ `T&&` 偏特化 + 正确 `add_rvalue_reference`（`cadd60b`） | r02 现 PASS |
| A9 | `is_nothrow_destructible` 对“非平凡但 noexcept”析构判 false（r01） | 析构表达式 SFINAE 探针（`cadd60b`） | r01 现 PASS |
| C2 | 透明比较器 `less<>` 等缺默认模板实参（`p2`） | 6 个主模板补 `= void` 默认实参（`7a453c7`） | `p2` 现 PASS；`functional.md` #2 回归用例 |

> 结论：**三份移植的全部 A 类发现均已吸收**（A1–A9 + C2）；C++98 默认交付口径
> 逐字不变（全部修复位于 `CXX14_LANG_VERSION >= 201103L` 守卫内），C++98 全量
> `ctest` 与旧编译器矩阵不受影响。

## 2. 不吸收：B 类（C++98 语言/类型身份边界，文档化 + 适配建议）

| # | 边界（证据） | 不吸收理由 | 适配建议 / 文档 |
|---|---|---|---|
| B1 | `move/forward` 返回 `tag<T>` 载体，非 `T&&`（`p16`、r09） | C++98 无右值引用，tag 载体是本库移动语义的核心机制；改成 `T&&` 需要 C++11 语言且会打断 C++98 单实现 | 移动点用 `cxx14::tag<T>`/`cxx14::move` 载体；泛型转发用单跳 `fwd`；`docs/cxx14兼容说明.md` §12.1 B1 |
| B2 | C++98 分支 `begin/end` 依赖嵌套 typedef（`p3`） | C++98 无 `decltype/auto`，无法从成员 `begin()` 推导返回类型；A2 已在 C++11+ 消费方言修复，C++98 保留 | C++98 容器补五件套 typedef；C++11+ 直接可用（§12.1 B2） |
| B3 | 迭代器 tag 两套类型（`p4`、r12） | 类型身份不同（`is_same`/继承 false）是有意设计：不依赖宿主 `<iterator>`，保持闭包 | 按语义使用 `iterator_traits`/算法分派，不按宿主 tag `is_base_of` 硬分派（B3） |
| B4 | `swap(int&,int&)` 无匹配（`p20`） | 有意精简：泛型 swap 只对类/联合/数组启用，避免标量重载与 `std::swap` 歧义并减少依赖 | 标量/指针用宿主 `std::swap`（B4） |
| B5 | `exchange` 返回值要求 `T` 可拷贝（`p9`） | C++98 无移动，按值返回旧值必须可拷贝；move-only 场景由 tag 入口覆盖 | move-only 用 `exchange(obj, cxx14::move(x))` 载体形态（B5） |
| B6 | 非引用 `declval<T>()` 返回 `T&`（`p24`、r03 附近） | C++98 无右值引用，`T&` 是唯一可移植形态；C++11+ 消费方如需 `T&&` 语义可显式 `add_rvalue_reference`（A8 后已与 std 一致） | 未求值上下文/类型探测使用；右值语义用显式类型计算（B6） |
| B7 | `unique_ptr` 移动入口是 tag 载体，`make_unique` 返回工厂载体（`p14`、`p19`、r09） | 与 B1 同根：C++98 无移动语义；返回 `unique_ptr` 的 C++14 形态会引入双轨移动/所有权语义，破坏单实现 | 移动/工厂点用 tag 载体；需与宿主 `std::unique_ptr` 混用处保留宿主类型（B7） |
| B8 | `reverse_iterator`/`move_iterator` 与宿主 std 是不同类（`p23`、`p15`） | 类型身份边界：跨库定制点（cpp-sort `iter_swap/iter_move` 按 std 特化）无法匹配 | 跨库算法定制点用适配层；同库内语义一致（B8） |
| B9 | `pair/tuple` 与宿主 std 两套类型；`cxx14::get` 不接受 std 类型（`p10`、r10） | 有意保持类型独立，避免依赖宿主 `<utility>/<tuple>`（闭包要求） | 混用场景保留宿主 `std::pair/tuple`；跨边界转换显式构造（B9） |
| B10 | `integral_constant/true_type/false_type` 非 `constexpr`（r06，range-v3） | C++98 无 `constexpr`；C++11+ 守卫下可给 `constexpr` 但会改变 C++98 代码路径口径且收益有限，本轮不做 | 常量表达式语境保留宿主 `std::integral_constant`；`::value` 形态可用（§12.1） |
| B11 | tag 派发 trait 与宿主 `std::true_type/false_type` 非同型（r07） | 同 B3/B10：cxx14 trait 派生自 cxx14 `integral_constant`，跨库 tag 分派不互通 | 分派点保留宿主 trait；或本库内统一用 cxx14 tag（B11） |
| B12 | `is_move_constructible/assignable` 对 move-only 类型判 false（r08） | C++98“移动即拷贝”近似（有意）；A6 只修 `is_nothrow_*`（noexcept 传播），构造/赋值判定保持近似 | 概念/`movable` 判定保留宿主 `std::is_move_constructible`（B12） |

## 3. 不吸收：C 类（API 缺口，明确不做或留待后续大版本）

| # | 缺口（证据） | 不吸收理由 | 建议 |
|---|---|---|---|
| C1 | alias 模板 `*_t` / 变量模板 `*_v`（`p5`、r11） | C++98 语法无 alias/变量模板；C++11+ 守卫虽可补，但会诱导消费方混用且 surface 大、自动改写实测灾难性失败（range-v3 145522 error） | 消费方改写成 `typename cxx14::X<T>::type` / `::value`；探针保留宿主 std（C1） |
| C3 | `integral_constant` 的 `constexpr operator()`/转换（`p6`、r06） | C++98 无 `constexpr`；非 `constexpr` 版本语义不等价，提供了反而误导 | 常量表达式语境保留宿主 std（C3） |
| C4 | `make_unique` 返回类型不是 `unique_ptr<T>`（`p19`） | 与 B7 同根；双轨返回类型/移动语义风险 > 收益，v8.3.1 明确不吸收 | 工厂点用 tag 载体；需 `unique_ptr` 语义处保留宿主 `std::make_unique`（C4） |
| C5 | `memory_order` 弱序/fence 缺失（`p18`） | **有意设计**：T1 单一强序（seq_cst）策略，文档已声明 C 类不提供 | 保留宿主 `std::memory_order_*`/fence，或接受 seq_cst（C5） |
| C6 | `std::pair/tuple` 互操作偏特化（`p10`、r14、C8） | 会引入宿主 `<utility>/<tuple>` 依赖，破坏 header-only 闭包与 C++98 独立性；且按“功能模块自用、不与宿主 std 混用”原则，不提供双轨口径 | 混用保留宿主类型；跨边界显式转换（C6/C8） |
| C7 | `wait_*_timed` 的 `std::chrono` 形参转换（CQ 移植 4 处调用点） | **用户口径明确不吸收**：用 `cxx14::chrono` 就不混 `std::chrono`；提供转换即引入宿主 `<chrono>` 依赖与双轨维护成本，收益低 | 整体用本库 chrono 或整体用宿主 std，跨边界显式换算（C7） |
| C8 | `tuple_element/tuple_size` 对 `std::tuple` 无偏特化（`p10`、r14） | 同 C6：不提供宿主类型互操作，避免双轨/宿主头依赖 | 保留宿主 `std::tuple_element`；本库 tuple 用 `cxx14::tuple_element`（C8） |
| C9 | `void_t`/`invoke_result`/`is_invocable*`（C++17） | 超出 C++14 子集边界 | 保留宿主 std 或消费方自实现（C9） |

## 4. range-v3 移植替换尝试的处置对照（15 项）

| 尝试替换的设施 | 处置 | 归类/证据 |
|---|---|---|
| `type_traits` 家族（类别/变换/关系 trait） | 已替换（414 处中的主体） | 正向；A1/A5/A8/A9 修复后覆盖扩大 |
| `declval`（引用形式，128 处） | 已替换 | 精确等价；r03（A7 修复） |
| `addressof` | 已替换 | 正向 |
| `allocator/allocator_traits`（13 处） | 已替换 | 正向；r13 PASS |
| `functional` 比较器（9 处） | 已替换 | 正向；C2（`less<>` 默认实参）已修 |
| `move/forward` | 保留宿主 | B1（tag 载体） |
| `integral_constant/true_type/false_type`（209 处） | 整组回退 | B10（非 constexpr；2501 error/102 TU） |
| tag 派发类 trait（5 类） | 保留宿主 | B11（类型身份；r07） |
| 右值引用形态 trait（8 个） | **已修复后可用** | A5/A8（r02 现 PASS） |
| `is_nothrow_destructible` | **已修复后可用** | A9（r01 现 PASS） |
| `is_move_constructible/assignable` | 保留宿主 | B12（C++98 近似；r08） |
| `unique_ptr/make_unique/shared_ptr`（14 处） | 保留宿主 | B7/C4（r09） |
| `pair/tuple/get/tuple_size/tuple_element`（约 210 处） | 保留宿主 | B9/C6/C8（r10、r14） |
| `iterator_traits`/迭代器 tag | 保留宿主 | B3（r12） |
| `ref/reference_wrapper/function/invoke/mem_fn` | 保留宿主 | 类型身份/API 边界 |
| alias 模板（约 70 处） | 保留宿主；bool 谓词改写 `::value` | C1（r11；自动改写灾难性失败） |
| `integer_sequence/index_sequence/make_index_sequence` | 保留宿主 | C3（C++11 辅助类型，未提供） |

## 5. 当前状态复跑（main `afb2c43`，g++ 15.2 `-std=c++14`）

```text
# range-v3 最小复现 logs/range-v3/repros（bash run.sh）
r01 r02 r03 r04 r05           PASS      # A 类全部修复后
r06 r07 r08 r09 r10 r11 r14   COMPILE-FAIL   # 设计边界（B10/B11/B12/B7/B9/C1/C6-C8）
r12 r13                       PASS      # 正向（tag 打印/allocator 互操作）

# cpp-sort/CQ 最小复现 scripts/findings（-fsyntax-only）
p1 p2 p3 p7 p11 p12 p13 p14 p15 p17 p21 p22 p4 p8 PASS   # A1/A2/A3/A4/C2 已修 + 正向
p5 p6 p9 p10 p16 p18 p19 p20 p23 p24 COMPILE-FAIL        # C1/C3/B5/B9/B1/C5/C4/B4/B8/B6
```

## 6. 结论

1. **吸收**：三份移植全部 A 类（A1–A9）与 C2 透明比较器缺口，均在
   `CXX14_LANG_VERSION >= 201103L` 守卫内修复，C++98 行为不变；回归证据见
   `range-v3/repros`、`scripts/findings/p*.cpp`、`tests/unit/*_test.cpp` 与
   `docs/test-contract/*.md`。
2. **不吸收**：B 类 12 条（C++98 语言/类型身份/设计策略）、C 类 8 条（缺 API 或
   有意不做）；理由、适配建议与对应文档章节逐条登记于本文件，接受“消费方保留宿主
   std 或显式适配”的成本。
3. 状态回填：`range-v3.md` §0/§7、`findings.md` A5 与 §8、`range-v3/repros/README.md`
   与 `results.txt` 已按本结论更新（此前“A1/A2 仍开放”为 v8.3.0 时点快照）。
4. 后续若用户要求扩大吸收面，**优先级建议**：C4 `make_unique` 返回类型与 C7 chrono
   转换（收益明确但有双轨/依赖风险，须单独立项评估）；其余边界不建议改动。

## 7. 并行工作线直接合入的 A 类修复复核（接受，附修正）

> **背景**：`example/range-v3` 工作线（分支 `fix/trait-cxx11` / `example/range-v3`）在
> lead 完成筛选前，自行修复并**直接合入 main**（merge `d7a6213` + 提交 `e2b5e94`/
> `5a3d849`/`cadd60b`）。按“先筛选、后吸收”的流程属于**越权合入**；lead 已逐条复核，
> 结论如下（不是回滚：三项均为 A 类真实缺陷，修掉比保留正确）。

| 提交 | 改动 | 复核结论 |
|---|---|---|
| `e2b5e94` | `declval` C++11+ noexcept（C++98 `throw()`） | **接受**；行为与 std 一致（r03 PASS），有回归断言 |
| `5a3d849` | `is_nothrow_move_constructible/assignable` 按 `T&&`；顺带 `char16_t/char32_t` | **接受**；A6/A1（r04/r05 PASS）；C++98 分支保留 |
| `cadd60b` | `T&&` 偏特化（remove/is_*/add_*、引用折叠、abominable）+ `is_nothrow_destructible`/`is_destructible` 析构 SFINAE 探针 | **接受**；A8/A9（r01/r02 PASS）；补桩矩阵与 std 抽样一致（数组/引用/私有析构/union） |

**复核发现并修正的问题（本文件对应提交）**：
1. 三个提交的 C++11 分支原先用裸 `#if defined(__cplusplus) && __cplusplus >= 201103L`
   守卫，**违反平台层纪律**（业务头不得直读 `__cplusplus`）：MSVC 在 `/std:c++14`
   下 `__cplusplus` 默认仍是 199711L（需 `/Zc:__cplusplus`），会静默退化为 C++98
   分支——恰好在 win11 多机验收上会暴露。已统一改为 `#if CXX14_LANG_VERSION >= 201103L`
   （优先 `_MSVC_LANG`），语义不变、MSVC 消费方言真实生效。
2. 新增 `tests/unit/cxx14/consumer_dialect_test.cpp` 的 A6–A9 回归断言（C++11 消费
   方言 TU），把这些修复锁在**消费方编译口径**下，而不只在 `construct_test` 的
   条件断言里。
3. `CHANGELOG` 的 `Unreleased` 条目并入 `[8.3.1]`（这些修复随 8.3.1 发布），并
   修正守卫口径描述。

**流程处置**：保留代码（已复核、已验证），但后续任何分支→main 的合入必须先在
`triage` 中登记（吸收/不吸收）并经 lead 复核后再合；本次教训登记于此，避免再次
出现“他人随意吸收”的不可控改动。
