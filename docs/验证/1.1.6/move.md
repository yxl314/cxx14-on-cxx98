# move 模块 1.1.6 审查报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | **1.1.6** / `constexpr`、`auto` / 返回类型 |
| 模块 | `move`（单头 `include/cxx14/move/move.hpp`，1,342 行）；写域内改动：`include/cxx14/move/move.hpp`（+49/−36）、`tests/cxx14/move/move_cxx14_constexpr_test.cpp`（新增 545 行）、本报告 |
| 任务 | `task-117`（owner `worker-8`，1.1.6 审查线程池） |
| 分支 / 基线 | `ver116/integration` @ `2874aec40b58312245180798fcce5c66e794d1f5`（只读；未 commit / 未切分支） |
| 参考 | C++14 N4140 `[forward]`、`[utility.arg.requirements]`、`[utility.swap]`、`[utility.exchange]`、`[expr.const]`；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/move.h:75-77`（`forward` 左值）、`:86-91`（`forward` 右值）、`:100-101`（`move`）、`:119-121`（`move_if_noexcept`）、`:135-136`（`addressof`，非 constexpr）、`utility:249-255`（`exchange`，非 constexpr）；宿主 libstdc++ 15 `/usr/include/c++/15/bits/move.h`、`utility` 与 libc++ 注释仅作边界观察；编译器 `g++ 15.2.0`、`clang++ 22.1.2`（Ubuntu 26.04.1 LTS x86_64） |
| 结论 | **P0 = 1 类（11 处声明，已修）**：`move` ①平凡左值、⑤数组四 cv、⑥const 左值、⑦volatile 左值、⑧函数左值（8 处）、`move_if_noexcept` 拷贝回退分支（1 处）、`fwd`/`forward` 裸左值入口（2 处）原均缺 `constexpr`，C++14 常量求值失败；已按标准/GCC 6.4 补 `CXX14_DETAIL_CONSTEXPR`，并把 `move_if_noexcept` 由单一 conditional 模板拆为按 `move_traits<T>::nothrow_move` 互斥的 `enable_if` 双载（仅拷贝回退分支标 `constexpr`）。**B 类（登记，不标）**：`move` ②③④、`move_if_noexcept` 移动分支、`fwd`/`forward` 的 tag/rvalue 入口、`tag`/`rvalue` 载体链、`move_traits`/`make_rvalue*` 扩展（`mutable _M_ptr/_M_live` + `addressof` 非 constexpr + C++98 载体）；`swap`/`exchange` C++14 非 constexpr，保持不标。**auto / 返回类型**：公开 API 0 处 `auto`/`decltype(auto)`/尾置返回，返回类型本轮零变化。**测试侧零平台/编译器/配置宏、零分档、零 `#if`（include guard 除外）、零跳过/放宽。** |
| 测试 | 新增 `tests/cxx14/move/move_cxx14_constexpr_test.cpp`（545 行 / 5 TEST / 38 处 `static_assert` 语句 / 57 直接 `EXPECT_EQ` + 3 处 `CHECK_EQ_BOTH` 对拍 / 10 个契约标记）；`tests/cxx14/move` 合计 4 TU / 15 TEST / 1,246 行；`tests/unit/move` 12 TEST TU + 1 辅助 TU / 113 TEST / 3,839 行（另有 `support_move_types.hpp` 208 行）；`tests/negative/move` 12 项；move 契约标记 133 个（17 个文件） |
| 验证 | `g++ 15.2.0` / `clang++ 22.1.2`：新 TU 5/5 PASS（两编译器严格档 0 告警）；`tests/cxx14/move` 15/15 PASS（两编译器）；`tests/unit/move` 113/113 PASS（两编译器 `-std=c++98` 严格档）；负向 12/12 PASS；头文件 C++98/C++11/C++14 冒烟 6/6 PASS；基线红探针（旧头副本）g++ 26 errors → 修复后 `after.cpp` 两编译器 exit 0；`test_purity`/`check_contract_refs`/`check_test_includes`/`check_license_headers`/`platform_guard`/`layer_guard` 全 PASS（§6） |

> 说明：本机 Ubuntu 26.04.1 LTS x86_64（g++ 15.2.0 / clang++ 22.1.2）；GCC 6.4 仅作仓库内源码对照，未在宿主机编译运行；1.1.5 报告中的历史五机数据不在本轮复测范围，本报告结论只基于本轮真实执行的命令与输出。

## 1. 审计口径与范围

- **审计对象**：`include/cxx14/move/move.hpp` 全部公开面与测试面：
  - 公开入口：`move` 11 载（①平凡、②非平凡→`tag`、③`tag` 幂等、④`rvalue`→`tag`、⑤数组四 cv、⑥const 左值、⑦volatile 左值、⑧函数左值）、`move_if_noexcept`、`fwd` 3 载、`forward` 3 载、`swap` 2 载（类/联合、数组）、`exchange` 2 载（拷贝入口、tag 入口）；
  - 公开类型/定制点：`tag<T>`、`tag<void>`、`rvalue<T>`、`move_traits`/`move_traits_base`、`is_tag`/`is_rvalue`、`make_rvalue`/`make_rvalue_copy`；
  - 测试：`tests/cxx14/move/`（C++14 标准模式）、`tests/unit/move/`（C++98 载体）、`tests/negative/move/`（负向）。
- **判定口径（1.1.6 brief）**：
  - **P0**：公开 API 在 C++14 标准中可/应 `constexpr` 且当前实现能常量求值，却被静默去掉 `constexpr`；返回类型可观察错误；C++14 模式编译/常量求值失败；C++98 模式回归。
  - **P1/B**：C++98 载体无法表达（如载体类型、`mutable` 成员、非 constexpr 取址、动态存储），必须写清标准要求、本库边界、替代写法与证据；不得把 B 写成 A，也不得强行标注不可常量求值的入口。
  - **P2**：测试补齐、注释/契约/文档同步、跨模块对齐。
- **标准事实（C++14 / GCC 6.4）**：
  - `std::move` 在 `[forward]` 为 `constexpr`（GCC 6.4 `bits/move.h:100-101`，模板覆盖平凡/非平凡/数组/cv/函数）；`std::forward` 两载 `constexpr`（`:75-77`、`:86-91`）；`std::move_if_noexcept` 为 `constexpr`（`:119-121`，返回 `conditional<..., const T&, T&&>`）。
  - `std::swap`（类/联合、数组）与 `std::exchange` 在 **C++14 非 `constexpr`**：GCC 6.4 `bits/move.h:179-180`、`:184`、`:202-206` 与 `utility:249-255` 均未标；宿主 libstdc++ 15 以 `_GLIBCXX20_CONSTEXPR`（`/usr/include/x86_64-linux-gnu/c++/15/bits/c++config.h:209-215`，仅 `__cplusplus >= 202002L` 展开为 `constexpr`）标注 `swap`/`exchange`，即 C++20 才要求。因此本轮**保持不标**，不跟随宿主 C++20 能力。
  - `addressof`：本库 `cxx14::addressof`（`include/cxx14/detail/platform/support/addressof.hpp:36-38`）经 `reinterpret_cast` 链绕过用户重载 `operator&`，C++14 非 constexpr；GCC 6.4 `std::addressof`（`bits/move.h:135-136`）亦非 constexpr，且 6.4 无 `__builtin_addressof`。`tag` 的真实取址必须绕过用户 `operator&`（BUG-MOVE-001 回归面），不能退回裸 `&`。
  - `mutable`：`tag::_M_ptr`（`move.hpp:479`）与 `rvalue::_M_live`（`:678`）为 `mutable`，`const` 载体“复制即转移/复位”契约（`tests/unit/move/const_volatile_test.cpp` 的 const 载体语义）依赖之；C++14 常量表达式禁止读/写 `mutable` 成员（探针：g++ `mutable 'S::m' is not usable in a constant expression`；clang++ `read of mutable member 'm' is not allowed in a constant expression`）。
- **属性基线（修复前，实测）**：`grep -nE 'constexpr|\bauto\b|decltype' include/cxx14/move/move.hpp` → `constexpr` 代码 **0 处**（仅旧 `:35` 注释“constexpr 不模拟”）；`auto` 仅 2 处内部 SFINAE 探针尾置返回（旧 `:265`/`:1074`，现 `:268`/`:1083`）；`decltype` 仅内部探针与注释（旧 `:261`/`:262`/`:265`/`:1053`/`:1074`）；无 `decltype(auto)`、无公开 `auto` 返回。旧头注释把无条件 `constexpr` 与条件 `noexcept` 合并省略。
- **本轮改动边界**：只改 `include/cxx14/move/move.hpp` 与 `tests/cxx14/move/move_cxx14_constexpr_test.cpp`、新增本报告；未改 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG、`docs/test-contract/move.md`、负向用例、既有测试；未 git commit/切分支/改版本。

## 2. 常量表达式指派与 API 矩阵

逐接口对照头文件、GCC 6.4 与 C++14 标准；行号为修复后 `include/cxx14/move/move.hpp` 现行号。“类”列：`A`=constexpr 能力与标准一致；`B`=载体/语言边界不标；`—`=标准非 constexpr 保持不标。

| # | 公开接口 | 位置（修后） | C++14 / GCC 6.4 事实 | 基线 | 处置 | 类 |
|---|---|---|---|---|---|---|
| 1 | `move(T&)` ① 平凡左值 → `T` | 声明 `:733`（`constexpr` `:728`） | `constexpr`（`move.h:100-101`；返回副本可常量求值） | 无 `constexpr` | 加 `CXX14_DETAIL_CONSTEXPR` | P0→A |
| 2 | `move(T&)` ② 非平凡左值 → `tag<T>` | `:755` | std 侧 `constexpr`；本库返回 `tag<T>` 载体 | 无 | 不标（B-1） | B |
| 3 | `move(const tag<T>&)` ③ 幂等 | `:765` | 本库扩展（GCC 源码转调形态） | 无 | 不标（B-1） | B |
| 4 | `move(const rvalue<T>&)` ④ 载体 → `tag<T>` | `:774` | 本库扩展 | 无 | 不标（B-1） | B |
| 5 | `move(T(&)[N])` ⑤ 四 cv 数组 | `:784`/`:787`/`:790`/`:793` | `constexpr`（模板覆盖数组；返回数组引用可常量求值） | 无 | 4 处均加 | P0→A |
| 6 | `move(T&)` ⑥ const 左值 → `const T&` | 声明 `:808`（`:803`） | `constexpr`（std 返回 `const T&&`） | 无 | 加（constexpr 面 A；返回类型形态维持既有契约 #15 B） | P0→A |
| 7 | `move(T&)` ⑦ volatile 左值 → `volatile T&` | 声明 `:826`（`:820`） | `constexpr`（std 返回 `volatile T&&`） | 无 | 加（constexpr 面 A；返回类型形态维持既有契约 #16 B） | P0→A |
| 8 | `move(T&)` ⑧ 函数左值 → `Fn&` | 声明 `:840`（`:838`） | `constexpr`（std 返回 `Fn&&`） | 无 | 加（constexpr 面 A；返回类型形态维持既有契约 #17 B） | P0→A |
| 9 | `move_if_noexcept(T&)` 拷贝回退分支（`nothrow_move == 0`）→ `const T&` | 声明 `:884`（`constexpr` `:882`） | `constexpr`（`move.h:119-121`，回退分支返回 `const T&`） | 无（统一模板 + 非 constexpr helper） | 拆互斥 `enable_if` 重载 + 加 | P0→A |
| 10 | `move_if_noexcept(T&)` 移动分支（`nothrow_move != 0`）→ `tag<T>` | 声明 `:876` | std 侧 `constexpr`；本库返回 `tag<T>` 载体 | 无 | 不标（B-1） | B |
| 11 | `fwd(const P&)` 裸左值 → `const P&` | `:919` | 本库扩展（`std::forward` 裸左值形态；`constexpr`） | 无 | 加 | P0→A |
| 12 | `fwd(const tag<T>&)` / `fwd(const rvalue<T>&)` | `:907` / `:913` | 本库扩展（载体） | 无 | 不标（B-1） | B |
| 13 | `forward(const P&)` 裸左值 → `const P&` | `:937` | `constexpr`（`move.h:75-77/86-91` 的受限裸左值近似） | 无 | 加 | P0→A |
| 14 | `forward(const tag<T>&)` / `forward(const rvalue<T>&)` | `:925` / `:931` | 本库扩展（载体） | 无 | 不标（B-1） | B |
| 15 | `swap(T&, T&)` 类/联合 | `:1197` | C++14 非 `constexpr`（C++20 才加；GCC 6.4 `:179-180` 无） | 无 | 保持不标 | — |
| 16 | `swap(T(&)[N], T(&)[N])` 数组 | `:1208` | 同上（GCC 6.4 `:184`、`:202-206` 无） | 无 | 保持不标 | — |
| 17 | `exchange(T&, const T&)` 拷贝入口 | `:1227` | C++14 非 `constexpr`（GCC 6.4 `utility:249-255`；libstdc++ 15 C++20+） | 无 | 保持不标 | — |
| 18 | `exchange(T&, const tag<T>&)` tag 入口 | `:1327` | 本库扩展（std 无 tag 重载）；C++14 非 `constexpr` | 无 | 保持不标 | — |
| 19 | `tag<T>` 构造 3 处、`get()`、`_M_ptr` | 类 `:434`；构造 `:447`/`:461`/`:475`；`get` `:470`；`mutable _M_ptr` `:479` | 扩展；常量表达式禁读/写 `mutable`，取址走非 constexpr `addressof` | 无 | 不标（B-1） | B |
| 20 | `rvalue<T>` 构造/析构/赋值/`release`/`empty`、`make_rvalue*` | 类 `:498`；`:504`/`:533`/`:543`/`:554`/`:610`/`:628`/`:654`；`:698`/`:705` | 扩展（C++98 持有式载体，含就地存储/堆壳/析构回收） | 无 | 不标（B-1） | B |
| 21 | `move_traits` / `move_traits_base` / `is_tag` / `is_rvalue` | `:400`/`:423` 等 | 本库扩展；`nothrow_move` 为整型常量成员（已可作 `static_assert`/`constexpr` 条件，非函数） | 无 | 不改；新 TU 常量断言覆盖 | — |

- **`auto` / 返回类型审计**：
  - 公开 API **0 处** `auto` 返回、**0 处** `decltype(auto)`、**0 处**尾置返回；所有公开入口返回类型显式（`T`/`T&`/`const T&`/`volatile T&`/`T(&)[N]`/`tag<T>`/`rvalue<T>`/`T*`/`bool`/`void`）。
  - `move.hpp` 仅 2 处 `static auto test(int) -> decltype(...)` 内部 SFINAE 探针（`:268` `has_tag_ctor` 探测、`:1083` `has_swap` 探测），属既有 C++98 可解析实现细节，非公开返回类型，本轮未改。
  - 本轮 diff 未改任何返回类型：新增的 `move_if_noexcept` 双载分别精确返回 `tag<T>`（移动分支，与原 `conditional<..., tag<T>, const T&>` 真分支一致）与 `const T&`（回退分支，与原假分支一致）；新 TU 用 `decltype`/`std::is_same` 锁定全部 11 个 `move` 载、`move_if_noexcept` 三分支、`fwd`/`forward` 各 4 形态的返回类型（并标注既有 B 返回形态）。
- **常量表达式指派汇总**：`CXX14_DETAIL_CONSTEXPR` 代码命中 **11 处**（`:728`、`:784`、`:787`、`:790`、`:793`、`:803`、`:820`、`:838`、`:882`、`:919`、`:937`）+ 头注释 1 处（`:35`）；字面 `constexpr` 0 处（业务头不写裸 `constexpr`）；C++98/C++11 档宏展开为空。

## 3. P0 判定与修复（先红后绿）

### 3.1 现象（修复前，真实失败）

修复前在 C++14 下，标准/GCC 6.4 可常量求值的入口全部报错（旧 `move.hpp` 副本 + `/tmp/w8-probe/before.cpp`）：

- g++ 15.2.0：`error: non-constant condition for static assertion` / `error: 'constexpr int trivial_move_int()' called in a constant expression` 等，共 **26 errors**，错误行 `6/8/10/13/17/19/27/30/36/37/41/44/48/50`（其中 `30` 为探针脚本笔误行，其余 13 行对应 12 项入口断言：`move` ①×4、⑤×2、⑥、⑧、`move_if_noexcept` 回退×2、`fwd`、`forward`）。
- clang++ 22.1.2：`error: constexpr function never produces a constant expression [-Winvalid-constexpr]` + `error: static assertion expression is not an integral constant expression`，至 `-ferror-limit`（40 行）截断；`move` ①/⑤/⑥/⑧、`move_if_noexcept` 回退、`fwd`/`forward` 全部为红。
- 代表项：`constexpr int f() { int x = 5; int y = cxx14::move(x); return y; }` 无法常量求值；`constexpr const int& r = cxx14::move_if_noexcept(x)` 无法常量求值；`constexpr int (&r)[2] = cxx14::move(arr)` 无法常量求值。

### 3.2 根因

1. 1.1.4 头注释把“无条件 `constexpr`”与“条件 `noexcept`”合并写成“constexpr 不模拟；move_if_noexcept 的分支判定用公开定制点近似”，导致 `move.hpp` 全文件 0 处 `constexpr`/`CXX14_DETAIL_CONSTEXPR`；1.1.6 已提供共享 `constexpr_spec.hpp`（`CXX14_DETAIL_CONSTEXPR`），但 move 未接入。
2. `move_if_noexcept` 原实现为单一模板 + `move_detail::move_if_noexcept_impl<true/false>::apply` 静态分派；回退分支的常量求值路径经过非 constexpr 的 `apply`，无法仅靠给入口加 `constexpr` 变绿。

### 3.3 修法

1. **11 处入口加 `CXX14_DETAIL_CONSTEXPR`**（只加属性，不改函数体/返回类型/重载集合）：
   - `move` ①（`:728`）、⑤四 cv（`:784`/`:787`/`:790`/`:793`）、⑥（`:803`）、⑦（`:820`）、⑧（`:838`）；
   - `fwd` 裸左值（`:919`）、`forward` 裸左值（`:937`）。
2. **`move_if_noexcept` 拆为互斥 `enable_if` 双载**（`:874-887`）：
   - `nothrow_move != 0` 分支（`:876`）：返回 `tag<T>`，**不标** `constexpr`（`tag` 构造链不可常量求值；B-1）；
   - `nothrow_move == 0` 分支（`:884`）：返回 `const T&`，标 `CXX14_DETAIL_CONSTEXPR`（`:882`）；
   - 两条件 `!= 0` / `== 0` 互斥，任意 `T` 恰一个可行重载，返回类型与分派行为与拆分前逐项一致（113 个 unit TEST + 12 项负向 + 既有 10 个 cxx14 TEST 复跑通过）。
   - **备选方案评估**：曾用探针评估“保留单一 `constexpr` 模板 + 给 helper `apply` 加 `constexpr`”——两编译器严格档可编译，回退分支亦可常量求值（C++14 允许 constexpr 函数模板的某特化不满足字面返回类型要求）；但该写法会把永不产生常量表达式的 `tag<T>` 分支也声明为 `constexpr`，与 `constexpr_spec.hpp` 头注释“只修饰在 C++14 常量求值中可用的函数”及 brief“不得强行标注不可常量求值入口”口径不符，故采用拆分方案。拆分同时移除了内部 `move_detail::move_if_noexcept_impl`（2 结构 + 2 `apply`；仓库内无其它引用，见 §5 P2-4）。
3. **头/入口注释同步**：文件头 `:31-38` 改为“constexpr 以 `CXX14_DETAIL_CONSTEXPR` 对齐可常量求值入口；载体相关入口登记 B”；`tag` 类 `:429-431`、`move` ①–⑧、`move_if_noexcept` `:866-871`、`fwd`/`forward` `:904-905`、`exchange` `:1223-1225`/`:1245` 补 1.1.6 说明。
4. **未改动**：`move` ②③④ 函数体、`tag`/`rvalue` 实现、`swap`/`exchange`、`move_traits`、`make_rvalue*`、负向用例、既有测试。

### 3.4 修复前后可观察差异（代表项）

| 代表项（C++14 严格档） | 修复前 | 修复后 |
|---|---|---|
| `constexpr int f(){ int x=5; return cxx14::move(x); }` + `static_assert(f()==5)` | 编译失败（g++ `called in a constant expression`；clang `-Winvalid-constexpr`） | PASS（新 TU `:166-172`） |
| 平凡枚举/指针/成员指针 `move` 常量求值 | 编译失败 | PASS（`:174-197`） |
| `move` ⑤ 数组四 cv 常量引用（含 volatile/const volatile） | 编译失败 | PASS（`:208-241`） |
| `move` ⑥ const 左值、⑦ volatile 左值（静态对象引用）、⑧ 函数左值 | 编译失败 | PASS（`:199-205`、`:243-250`、`:252-262`） |
| `move_if_noexcept` 回退分支（`int`、字面类 `LiteralValue`） | 编译失败 | PASS（`:264-280`） |
| `fwd` / `forward` 裸左值 | 编译失败 | PASS（`:282-297`） |
| `move` ② 非平凡→`tag<T>` 常量求值 | 编译失败 | 仍不可常量求值（B-1；不标 `constexpr`，运行期行为不变） |
| `exchange` / `swap` 常量求值 | 非 constexpr | 保持非 constexpr（C++14 标准不要求） |
| 返回类型 | — | 零变化（新 TU `decltype` 断言 `:300-379` 锁定） |
| 基线红探针 | `before.cpp`：g++ 26 errors / clang 至 error-limit | `after.cpp`（含 ⑦ volatile 引用真实常量求值 + 全部 `decltype` 断言）：两编译器编译 exit 0、运行 exit 0 |

## 4. P1/B 登记

| 编号 | 形态 | 标准要求 / 本库事实 | 本库处置 | 替代写法 | 证据 |
|---|---|---|---|---|---|
| **B-1** | 载体路径不可常量求值：`move` ②③④、`move_if_noexcept` 移动分支、`fwd`/`forward` 的 tag/rvalue 入口、`tag` 构造/`get()`、`rvalue`/`make_rvalue*`、`exchange` tag 入口 | C++14 对 `std::move`/`std::forward`/`std::move_if_noexcept` 要求 `constexpr`；本库以 C++98 载体 `tag<T>`/`rvalue<T>` 交付（契约 #11/#13/#18/#19/#23）。载体构造必须用 `addressof` 绕过用户重载 `operator&`（BUG-MOVE-001 回归；`addressof.hpp:36-38` 为 `reinterpret_cast` 链，C++14 非 constexpr；GCC 6.4 无 `__builtin_addressof`）；`tag::_M_ptr`/`rvalue::_M_live` 为 `mutable`（const 载体复位/复制即转移契约依赖），C++14 常量表达式禁止读/写 `mutable` 成员；`rvalue` 还含析构回收/堆分配。 | 不标 `constexpr`，不伪造；保留 `CXX14_DETAIL_NOEXCEPT` 与运行期语义；`move_if_noexcept` 拆分使回退分支可常量求值；头注释/本报告登记。 | 需要编译期移动语义时用平凡类型（走 ① constexpr）或 C++14 标准 `std::move`/`std::forward`；载体路径仅运行期使用（`rvalue<T>` 为 C++98 模拟载体，非标准类型）。 | 新 TU：`decltype` 类型断言 + 运行期对拍；探针 `taglit.cpp`（`!is_literal_type<tag<int>>`）、`mut.cpp`（mutable 常量表达式拒绝，g++/clang 原文见 §1）、`after.cpp`。 |
| **B-2** | `move_if_noexcept` 分派判据（`move_traits<T>::nothrow_move` 公开申报制） | C++14 以 `!is_nothrow_move_constructible<T> && is_copy_constructible<T>` 探测；C++98 无 `noexcept` 运算符，只能申报。 | 既有契约 #18 B；拆分后判据不变（`nothrow_move == 0` → `const T&`；否则 `tag<T>`）；`move_if_noexcept` 返回类型形态亦为既有 B。 | 特化 `move_traits<T> : move_traits_base<T>` 控制分支。 | 新 TU `MoveIfNoexceptBranchesMatchStdFallback`：`int`（申报 0 → cxx14 `const int&` vs std `int&&`，消费均拷贝同址，类型差异登记不冒充 A）、`LiteralValue`（字面类回退与 std 同址）、`TaggedValue`（申报 1 → tag 分支）、`FallbackValue`（显式申报 0 → 回退）。 |
| **B-3** | C++98 / C++11 模式 | `CXX14_DETAIL_CONSTEXPR` 在 C++98/C++11 展开为空；1.1.6 常量表达式保证以 C++14 为验收口径（brief 约定）。 | 不承诺 C++11 常量表达式；C++98/C++11 保持可解析与运行语义不变。 | 需常量求值请用 C++14 标准模式。 | 冒烟 `smoke.cpp` 在 `-std=c++98/c++11/c++14` × g++/clang++ 6/6 OK；unit/move 113 TEST（C++98 严格档）通过。 |
| **B-4** | `swap`/`exchange` 非 `constexpr` | C++14 标准未要求；GCC 6.4 `bits/move.h:179-180/184/202-206`、`utility:249-255` 非 constexpr；libstdc++ 15 仅 C++20+ 以 `_GLIBCXX20_CONSTEXPR` 启用。 | 保持不标（不冒充 C++20 能力）；`exchange` tag 入口为本库扩展，同样不标。 | C++14 无标准 constexpr 替代；运行期使用。 | 新 TU `NonConstexprEntriesKeepStdSemantics` 运行期对拍；源码对照（GCC 6.4 / 宿主 libstdc++ 15 `c++config.h:209-215`）。 |
| **B-5** | `auto` / 尾置返回 | 公开 API 无 `auto`/`decltype(auto)`/尾置返回；内部 2 处 SFINAE 探针（`:268`/`:1083`）为既有实现细节。 | 不改；公开返回类型零变化。 | — | `grep -nE '\bauto\b|decltype' move.hpp` 仅命中 2 处内部探针 + 注释。 |

- 既有 B 边界（契约 #11/#14–#19/#22–#23，1.0.5/1.0.8 已登记）不因本轮 constexpr 修复升级或降级：constexpr 面与返回类型形态分别判定（如 ⑥⑦⑧ 的 constexpr 面为 A，返回类型形态仍为既有 B）。

## 5. P2 与测试整改

- **P2-1 新增 C++14 对拍 TU** `tests/cxx14/move/move_cxx14_constexpr_test.cpp`（545 行，GLOB 自动注册；标签沿用 `tests/cxx14/<module>/` 的 `cxx14_public;cxx14_std14;cxx14_module_move`；只含公开聚合头 `<cxx14/move/move.hpp>`、`<gtest/gtest.h>`、`<cstddef>`、`<type_traits>`、`<utility>`；无平台/编译器/配置宏、无 `#if` 语义分支、无 `cxx14::detail::`、无 `using namespace std`；SPDX 头与仓库一致）：
  - **38 处 `static_assert` 语句**（另有 1 行注释提及，`grep -c` 为 39 行）：
    - 标准档自检 1 处（C++14 循环体 `constexpr`，旧标准模式编译即失败）；
    - 常量求值断言 15 条：`move` ① 平凡（int/enum/pointer/member-pointer）4 条、⑥ const 左值 1 条、⑤ 数组四 cv 4 条（int/const/volatile/const volatile）、⑦ volatile 左值 1 条（静态对象引用）、⑧ 函数左值 1 条、`move_if_noexcept` 回退（`int`、`LiteralValue`）2 条、`fwd`/`forward` 裸左值 2 条；
    - 返回类型/分派 `decltype` 断言 22 条：`move` ①–⑧ 返回类型 8 条、`move_traits` 3 条、`move_if_noexcept` 三分支 3 条、`fwd`/`forward` 4 形态 4 条（裸左值×2 + tag/rvalue×2）、`is_tag`/`is_rvalue` 4 条；
  - **5 个 TEST**（10 个 `CONTRACT: move:10`–`move:19` 标记，覆盖契约 #10–#19）：
    - `MoveCxx14Constexpr.MoveEntriesConstantEvaluationMatchesStd`：`move` ①⑤⑥⑦⑧ 运行期结果/地址与 `std::move` 对拍（平凡源不变、数组四 cv 同址、const/volatile/函数引用同址、`fr(4)==5`）；
    - `MoveCxx14Constexpr.MoveIfNoexceptBranchesMatchStdFallback`：回退分支 `const T&` 同址与 std 消费一致、移动分支 `tag<T>` 消费即转移、`FallbackValue` 显式申报强制回退；
    - `MoveCxx14Constexpr.ForwardPlainLvalueMatchesStd`：`fwd`/`forward` 裸左值与 `std::forward<int&>`/`<const int&>` 同址；
    - `MoveCxx14Constexpr.NonConstexprEntriesKeepStdSemantics`：`exchange` 拷贝/tag 入口与 `swap` 数组运行期语义不回归；
    - `MoveCxx14Constexpr.StdModeSelfCheck`：自检函数运行期调用，证明自检非死代码。
  - 运行期断言 60 条（57 直接 `EXPECT_EQ` + 3 处 `CHECK_EQ_BOTH` 宏展开）；未改既有 3 个 cxx14 TU、unit TU、负向用例。
- **P2-2 头注释同步**：`move.hpp` 文件头 1.1.4/1.1.5 的“constexpr 不模拟”已更新为 1.1.6 口径；`tag`、`move` ①–⑧、`move_if_noexcept`、`fwd`/`forward`、`exchange` 注释同步（见 §3.3）。
- **P2-3 契约文档计数债（已由 worker-7 task-124 同步）**：该文件原记录“公开头 1,022/1,254 行、`tests/unit/move` 8 TU/70 TEST、负向 11 条”等旧计数，与现状不符；本轮真实计数：`move.hpp` 1,342 行、`tests/unit/move` 12 TEST TU + 1 辅助 TU / 113 TEST / 3,839 行（+ support 头 208 行）、`tests/cxx14/move` 4 TU / 15 TEST / 1,246 行、`tests/negative/move` 12 项、契约标记 133 个/17 文件（`check_contract_refs` 5 项 PASS）；现契约已同步为 1,342 行、12 测试 TU + 1 辅助 TU / 113 TEST、`tests/cxx14/move` 4 TU / 15 TEST、负向 12、契约 35 行（A 20 / B 10 / C 5 / D 0）。
- **P2-4 自动生成 API 快照（未改，登记）**：拆分移除了内部 `cxx14::move_detail::move_if_noexcept_impl`（2 个结构 + 2 个 `apply`），并把 `cxx14::move_if_noexcept` 从单一模板拆为两个互斥 `enable_if` 重载；`docs/API分析/api-surface/target/move.md`（自动生成、勿手工编辑）仍含旧内部条目与旧行号，需 lead 在 1.1.6 集成后重新生成。仓库内无其它代码/测试引用 `move_if_noexcept_impl`（`grep -rn` 仅命中该分析文档与 1.1.1 历史报告）。
- **P2-5 跨模块对齐**：`docs/验证/1.1.6/utility.md` §5 B-1 已登记“`tag<T>` 载体路径不可常量求值（worker-8/move 同源）”，与本节 B-1 一致；worker-3 已给 `pair` 的 tag 载体构造加 `CXX14_DETAIL_CONSTEXPR`，但 `tag` 路径仍受 `mutable`/`addressof` 限制，不改变 move 的 B 判定（无需回退 worker-3 的标注：`pair` 的 tag 构造本身可在非常量上下文调用，且其 `get(pair)` 读路径已可常量求值）。
- **测试计数（最终态）**：`tests/unit/move` 12 TEST TU + 1 辅助 TU / 113 TEST / 3,839 行（`support_move_types.hpp` 208 行）；`tests/cxx14/move` 4 TU / 15 TEST / 1,246 行（新增 1 TU / 5 TEST / 545 行）；`tests/negative/move` 12 项；move 模块测试目标 16 个（12 unit + 4 cxx14）。

## 6. 验证与证据

- 环境：`Ubuntu 26.04.1 LTS x86_64`；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`clang++ 22.1.2`（默认 libstdc++ 15）。独立构建/编译路径 `/tmp/cxx14-116-build-worker8/`（含自建 gtest 静态库 `libgtest.a` + `gtest_main.o`）；**未触碰/未并发运行 `build-1.1.6`**；未修改共享构建文件。
- 命令均在仓库根 `/home/wpx/桌面/tmp/cxx14-111-base` 执行（产物在 `/tmp`）：

| 验证项 | 命令摘要 | 结果 |
|---|---|---|
| 新 TU 严格编译/链接/运行（g++） | `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include tests/cxx14/move/move_cxx14_constexpr_test.cpp /tmp/cxx14-116-build-worker8/libgtest.a /tmp/cxx14-116-build-worker8/gtest_main.o -lpthread -o /tmp/cxx14-116-build-worker8/move_constexpr_g++ && …` | 编译 0 告警，**5/5 PASS** |
| 新 TU 严格编译/链接/运行（clang++） | 同上换 `clang++` | 编译 0 告警，**5/5 PASS**（首轮暴露未使用全局 `g_const_volatile_int` 的 `-Wunused-const-variable`，已删除该测试装置变量后复验） |
| 既有 `tests/cxx14/move/*`（g++） | `a_review`（2 TEST）、`noexcept`（7）、`std_swap`（1），严格档 + 新 TU | 4 TU **15/15 PASS** |
| 既有 `tests/cxx14/move/*`（clang++） | 同上 | 4 TU **15/15 PASS** |
| `tests/unit/move/*`（C++98，g++/clang++ 严格档） | 12 TEST TU + `rvalue_test_allocation.cpp` 辅助 TU，`-std=c++98 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -Itests -isystem third_party/googletest/include …` | 两编译器各 12 目标构建通过（0 告警），**113/113 PASS** |
| 负向用例 | `python3 tools/run_negative_tests.py --repo . --module move` | **12/12 PASS**、0 FAIL |
| 头文件标准兼容冒烟 | `/tmp/cxx14-116-build-worker8/smoke.cpp`（`move` ①/②、`move_if_noexcept`、`forward`、`exchange`、`swap` 数组），`g++`/`clang++` × `-std=c++98/c++11/c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` | 6/6 编译并运行 `SMOKE_OK` |
| 先红探针（旧头副本） | `/tmp/w8-probe/before.cpp` 以 `-I/tmp/w8-probe/old-include`（`git show HEAD:include/cxx14/move/move.hpp` 副本）编译：`g++/clang++ -std=c++14 -fsyntax-only` | g++ **26 errors**（14 错误行）；clang++ 至 error-limit（40 行）；拟修入口全部为红（§3.1） |
| 后绿探针 | `/tmp/w8-probe/after.cpp`（`move` ①⑤⑥⑦⑧、`move_if_noexcept` 回退、`fwd`/`forward` 裸左值 + 全部 `decltype` 断言，含 ⑦ volatile 引用真实常量求值），`g++/clang++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude` | 两编译器编译 exit 0、运行 exit 0 |
| 载体边界探针 | `mut.cpp`（`mutable` 成员常量表达式）、`taglit.cpp`（`!is_literal_type<tag<int>>` + 统一 constexpr 模板可行性） | mutable 读被两编译器拒绝（原文见 §1）；`tag<int>` 非字面类型；统一模板可编译（备选方案评估，未采用） |
| 纯度门禁 | `python3 tools/test_purity.py --repo . --module move --gate` | **16/16 PASS**、0 FAIL；扫描 gtest TU 16（其中 C++14 标准模式目录 4）、辅助 TU 1、负向 12、helper 头 3，合计 32 源文件 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module move` | 5 项 PASS、0 FAIL；A/B 契约行 30 条；契约标记 133 个（17 文件），新 TU 10 个 |
| 包含粒度/许可/平台/分层 | `check_test_includes.py --repo .`；`check_license_headers.py --repo .`；`platform_guard.py --repo .`；`layer_guard.py --repo .` | 全部 PASS（0 违规；license `total=923 … bad=0`；layer 160 头/636 边/0 违规） |
| 行数/改动量 | `wc -l`、`git diff --stat -- include/cxx14/move/move.hpp` | `move.hpp` +49/−36（1,342 行）；新 TU 545 行；`tests/cxx14/move` 1,246 行 |

- **未执行**：全量 cmake 配置/build/ctest（brief 规定由 lead 统一执行，避免与其它 worker 争用 `build-1.1.6`；新 TU 按 `tests/CMakeLists.txt` 的 `tests/cxx14/*/*_test.cpp` GLOB 自动纳入）；GCC 6.4 实机编译（宿主机无 GCC 6.4，仅源码对照）；MSVC/Windows 验证（不在本机范围）。
- **变更文件**：`include/cxx14/move/move.hpp`（11 处 `CXX14_DETAIL_CONSTEXPR` + `move_if_noexcept` 拆分 + 注释）；`tests/cxx14/move/move_cxx14_constexpr_test.cpp`（新增 545 行 5 TEST）；本报告。未改其它模块头、共享平台头、构建文件、契约文档、负向用例、既有测试。

## 7. 跨模块、风险与交接

- **共享文件/越界**：无。未改 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、README/CHANGELOG；无需要 lead 处理的共享改动。
- **跨模块发现**：
  1. `utility`（worker-3）：`docs/验证/1.1.6/utility.md` B-1 已按“worker-8/move 同源”登记 `tag<T>` 载体路径不可常量求值；move 侧本轮以 B-1 落地并加 `decltype`/运行期测试，双方口径一致，无冲突。`pair` 的 tag 构造/`get` 标 `constexpr` 与 move B-1 不矛盾（构造标注本身不破坏；常量求值仍受 tag 载体限制）。
  2. `functional`（worker-6）：载体 B-2（`function` 无真实 `T&&` 移构）与 move B-1 同源（C++98 载体），非 move 修复面；本轮未改 functional。
  3. `iterator`/`container`/`algorithm`：只读核对，`move_iterator`/`iter_swap`/`swap_ranges`/`move`/`move_backward` 均不属 move 写域，本轮未改；1.1.6 常量表达式面由各自 owner 负责。
  4. 无新增跨模块 X 缺陷；无 P0 需他模块联动。
- **风险**：
  1. `move_if_noexcept` 拆分后 `cxx14::move_if_noexcept` 为两个互斥函数模板（原 1 个）；直接调用、`decltype`、显式模板实参与 `&cxx14::move_if_noexcept<T>` 均验证可用；仓库内无其它对 `move_detail::move_if_noexcept_impl` 的引用，但自动生成的 `docs/API分析/api-surface/target/move.md` 快照需重新生成（P2-4）。
  2. `move` ②（非平凡→`tag`）在 C++14 仍不可常量求值：依赖标准 `constexpr std::move` 的泛型代码对非平凡类型若在常量表达式里使用 `std::move` 并消费，本库会失败；这是 C++98 载体边界，登记 B-1，不强行标注。
  3. `swap`/`exchange` 保持非 constexpr；若未来 1.1.x 提升到 C++20 口径需另行评估（本轮不跟随宿主 libstdc++ 15 的 C++20 扩展）。
  4. `move_if_noexcept` 对 `int` 等标量 cxx14 走 `const int&` 而 std 返回 `int&&`（既有契约 #18 B 申报制），常量求值/消费结果一致、类型差异已在测试注释与报告登记。
- **1.1.7 交接**：move 模块 constexpr/auto/返回类型面已闭合（P0 修复 11 处、B 登记 4 项、P2 文档债 2 项）；无新增待办。遗留：`docs/test-contract/move.md` 计数已由 worker-7 task-124 同步；`docs/API分析/api-surface/target/move.md` 重新生成交 lead/文档轮统一处理。

## 8. 整改历史

- 本轮（1.1.6）首次交付：审计完成；P0=1 类 11 处声明已修（`CXX14_DETAIL_CONSTEXPR`）；`move_if_noexcept` 拆分并评估统一模板备选；新增 C++14 对拍 TU（1 TU / 5 TEST / 38 处 `static_assert` / 10 契约标记）；B/P2 登记与头注释同步；上述命令均在本机真实执行。
- 过程记录（不作为结论依据）：曾按 worker-3 询问评估“是否给 `tag` 构造/`get` 与 `move` ②③④ 加 `constexpr`”，经 `mutable`/`addressof` 探针后定为 B 并回复 worker-3；新 TU 首轮 clang++ 严格档暴露未使用测试装置变量 `g_const_volatile_int`（`-Wunused-const-variable`），删除后两编译器 0 告警复验；`tests/cxx14/move/move_cxx14_constexpr_test.cpp` 早期草稿中的 `move_if_noexcept` 对拍与特化顺序问题已修正为当前最终态。
