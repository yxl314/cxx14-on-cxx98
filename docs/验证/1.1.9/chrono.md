# chrono 模块 1.1.9 审查报告（声明与链接）

| 项 | 内容 |
|---|---|
| 模块 / 任务 | `chrono`（聚合头 `include/cxx14/chrono/chrono.hpp`）/ **task-225**（worker w118b-3，承 1.1.8 task-189 / w118b-7） |
| 分支 / 基线 | `ver119/integration`；基线 `main` `1df01f22`（1.1.8 发布后）；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`；本模块改动未提交（铁律：不 commit） |
| 日期 / 环境 | 2026-12-22 起草、2026-12-23 落盘与复验；Linux x86_64（Ubuntu 26.04 类），`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`、`Ubuntu clang version 22.1.2` |
| 基准 | 唯一基准：本地 GCC 6.4 源码 `third_party/gcc-6.4/include/c++/6/{chrono,ratio}`；宿主 `::std` 仅作标准强制可观察语义补充（构造约束矩阵/值初始化/限定名可用性对照），不作实现定义/oracle |
| 写域 | `include/cxx14/chrono/**`、`include/cxx14/detail/chrono/**`、`tests/{unit,cxx14,negative,regression}/chrono/**`、`docs/test-contract/chrono.md`、`docs/验证/1.1.9/chrono.md` |

## 0. 结论摘要

| 项 | 结论 |
|---|---|
| P0 | **0 项**。公开头零改动；无声明/链接/ODR 缺陷（`ratio` 常量类外定义、`is_steady` 基类模板 ODR 定义、`now()`/`to_time_t`/`from_time_t` 头内 `inline`、`duration_cast`/`time_point_cast` 模板签名均与 GCC 6.4/标准一致） |
| P1 | 0 项新增（B 类边界登记 3 项，见 §5） |
| P2 | 3 项：① 新增 2-TU 跨 TU 链接/ODR 测试 1 目标（304 行 / 4 TEST + 113 行辅助 TU）与 C++14 负向 5 条（#24–#28）；② 契约 `chrono.md` 同步（§0/§1/§3.2/§6/§16，388→429 行）；③ 本报告 |
| B 类边界 | 3 项：B-1 构造约束尾随默认实参模拟（`__chrono_ctor_pass` + `enable_if* = 0`，额外接受 `{}`/第三实参 `0`）；B-2 `ratio` 内部常量 `__ratio_max`/`__ratio_umax`/`__ratio_min` 为内部链接 `static const`（无 ODR-use；`__ratio_min` 未引用）；B-3 自由运算符/转换函数为命名空间作用域函数（非 hidden friend，限定名可用） |
| C / D / TLS | C 9 / D 1 不变（#45–#50、#52–#54 / #55）；TLS 不适用（1.1.8 #58/#60 已登记：公开面无 TLS API、无内部载体） |
| 既有结论 | 1.1.6 constexpr、1.1.7 virtual/override/final、1.1.8 属性/对齐/TLS 结论保持，未回退；`include/cxx14/chrono/**` 0 行改动 |
| 验证概览 | cxx14 7 TU / 30 TEST：g++/clang++ 严格档 x64 全 PASS；新增 2-TU 链接测试 `-m32` 两编译器 4/4 PASS；负向 28/28（两编译器）；purity 16/16；contract 5/5（49 A/B 行、102 标记/13 文件）；独立 cmake/ninja `ctest -R chrono` 21/21 PASS；includes/license/diff-check 全 PASS |

## 1. 范围、口径与 P 级定义

- **范围**：`接口属性审查范围.md` §6 的「声明与链接」维度——默认实参默认构造/`explicit` 位置、ODR 与类外定义、`inline`/模板/内部链接常量、`using`/`friend`/命名空间可见性、`extern`/显式实例化、链接期重复/缺失符号；对 chrono 2 个公开头（`chrono.hpp` 1292 行、`ratio.hpp` 729 行）与既有测试/契约/前序报告全面对照。
- **P0**：公开接口硬编译错误/静默语义差异、声明形式偏离标准或 GCC 6.4 基线（默认实参与默认构造可观察差异、ODR-use 链接失败、类外定义缺失/重复强符号、限定名不可用等）必须修复。
- **P1**：非硬错误但语义/契约不完整；**P1-B**：C++98/C++11 语言或实现差异以边界收口。**P2**：契约/测试/文档同步与证据补强，不改变库行为。
- **语言基线**：chrono 为 C++98 可用的兼容实现；C++14 档 `constexpr`/`noexcept` 拼写由 `detail/platform/compiler/{constexpr_spec,noexcept_spec}.hpp`（T0/lead 写域，只读）映射。C++14 对拍只断言标准强制语义与 GCC 6.4 可观察声明形态；宿主 `::std` 仅补充对照构造约束矩阵与值初始化，不作 oracle。
- **铁面测试规范**：新 TU 只经公开聚合头 `#include <cxx14/chrono/chrono.hpp>`，无平台/编译器/标准宏、无条件编译、无 detail include；负向文件 `NEG-STD: c++14` 且不含 `std::` oracle。

## 2. 声明与链接对照（C++14 规范 / GCC 6.4）

| 契约点 | GCC 6.4 基线 | 本库实现 | 判定 |
|---|---|---|---|
| `duration` 显式构造 `duration(const Rep2&)` | `template<typename _Rep2, typename = enable_if<...>>` 模板默认实参（`chrono:585-590`） | `explicit duration(const _Rep2&, __chrono_ctor_pass = __chrono_ctor_pass(), enable_if<...>::type* = 0)`（`chrono.hpp:425-433`） | A 语义等价；B-1 形态边界 |
| `duration` 转换构造 | 同上模板默认实参（`chrono:592-597`） | 同形尾随默认实参（`chrono.hpp:435-443`） | A 等价；B-1 |
| `time_point` 转换构造 | 同上（`chrono:743-748`） | 同形（`chrono.hpp:733-738`） | A 等价；B-1 |
| `ratio` 静态 `num/den` ODR | `static constexpr` + 类外定义（`ratio:279-283`） | `static const CXX14_DETAIL_CONSTEXPR` + 类外定义（`ratio.hpp:421-424`） | A 等价（`-O0` 取址链接通过） |
| `ratio_add/subtract/multiply/divide` `num/den` | 类外定义（`ratio:306-309/329-332/482-485/503-506`） | 类外定义（`ratio.hpp:447-450/473-476/644-647/667-670`） | A 等价 |
| `is_steady` ODR | 类内 `static constexpr bool`（头内无类外定义，库内定义） | `__clock_steady_flag<_IsSteady>` 基类模板静态成员 + 类外定义（`chrono.hpp:875-887`） | A 等价（`-O0` 取址链接通过；#38） |
| `now()`/`to_time_t`/`from_time_t` | 类内声明 + libstdc++ 库定义 | 类内声明 + 头内 `inline` 定义（`chrono.hpp:979-996` 等） | A 等价（单头库无库目标；跨 TU 调用链接通过） |
| 自由比较/算术运算符 | 命名空间作用域自由函数模板 | 命名空间作用域自由函数模板（`chrono.hpp` 多处） | A 等价；限定名/ADL 双路径可用（B-3） |
| `duration_cast`/`time_point_cast` | `template<class ToDuration, class Rep, class Period> constexpr ...`（无默认实参） | 同签名（`chrono.hpp`） | A 等价；无目标类型调用不存在（负向 #28） |
| `cxx14::chrono::ratio` | `ratio` 在 `std`，`chrono` 不注入（`ratio` 头独立） | `ratio` 在 `cxx14`，`cxx14::chrono` 不注入 | A 等价（负向 #24） |
| `operator<<`/`hash` 特化 | GCC 6.4 头内无 | 不提供（标准未要求） | A 一致（无消费点） |
| `common_type` 3–8 元 | GCC 6.4 头内仅 2 元（3–8 元为 libstdc++ 内部实现） | 2–8 元特化（`chrono.hpp:1030-1266`） | 既有 #44/#54，不变 |

## 3. 审计方法与原始证据

- **声明/链接维度 grep**（只读）：`static`/`inline`/`friend`/`using`/`extern`/默认实参/匿名命名空间/显式实例化；结论：chrono 头无 `using namespace`、无 `extern "C"`、`extern template`、无 `static` 命名空间级函数；仅时钟 `now()`/`to_time_t`/`from_time_t` 类内声明 + 尾随 `inline` 类外定义；自由运算符为命名空间作用域模板；`__clock_steady_flag` 为类模板 static 成员 + 类外定义。
- **GCC 6.4 对照**（`third_party/gcc-6.4/include/c++/6/{chrono,ratio}`）：`ratio` 类外定义 `ratio:279-283/306-309/329-332/482-485/503-506`；`system_clock`/`steady_clock` 在 `chrono:728-777`（`is_steady` 类内 `static constexpr`）；`high_resolution_clock` 别名 `system_clock`（`chrono:777`）；`operator<<`/`hash` 在 chrono 头内不存在。
- **构造约束矩阵探针**（`-O0`/`-O2`，g++/clang++，x64）：26 行 `is_constructible`/`is_convertible`/`is_nothrow_*` 组合与宿主 `::std` 零差异；额外形态探针：本库接受 `duration<int>(1, {})`、`duration<int>(1, {}, 0)`、`time_point<sys,ms>(tps, {})`、`time_point<sys,ms>(tps, {}, 0)`（rc=0 两编译器），GCC 6.4/宿主 `::std` 拒绝；`(1, 0)` 两库均拒绝（→ B-1）。
- **2-TU 链接/ODR 探针**：`-O0` 下 `&ratio<1,2>::num`、`&nano::den`、`&system_clock::is_steady`、`&steady_clock::is_steady` 跨 TU 取址链接；`now()`/`to_time_t`/`from_time_t` 跨 TU 调用；`nm -C`：含 `chrono.hpp` 的 TU 无 `cxx14::(chrono|ratio)` 强符号（`T/D/B/R` 0；仅弱符号 `W`，g++ 3 个、clang++ 14 个）。
- **限定名/ADL 探针**：`cxx14::chrono::operator==`/`<`/`+`/`-`、`duration_cast`/`time_point_cast` 限定调用 rc=0；`cxx14::chrono::ratio` 报 `is not a member of`/`no template named`（负向 #24）。
- **无目标类型调用探针**：`duration_cast(seconds(1))` 两编译器均 `no matching function`（负向 #28）；`time_point_cast` 同。
- **工作区事件**：2026-12-22 18:39–20:xx 上游 OOM 导致 `/home/wpx/桌面/tmp` 被清空；2026-12-23 08:53 lead 重建工作区（`ver119/integration` @ `1df01f22`），本报告据落盘文件在 2026-12-23 09:24–09:40 重新执行全部验证命令（见 §7）；旧 scratch 探针结论来自清理前真实执行（当时保存的探针源码/结果已随 `/tmp` 丢失，未伪造；本报告只引用清理前有记录且与当前树一致的结论，凡新跑项以新输出为准）。

## 4. P0 判定与修复

**P0 = 0**：无必须修复项；`include/cxx14/chrono/**` 零改动。判据逐项核对：

1. **默认构造/值初始化**：`duration`、`time_point` 为聚合/类内默认构造；`duration<int> d{}` 与 GCC 6.4 语义一致（既有 B #11/#27 保持；C++14 下 `duration<int>` 为平凡默认构造、默认初始化不写值）；未新增默认实参或 `= default` 变化。
2. **ODR**：行 #2 的 `ratio` 类外定义与行 #38 的 `is_steady` 类外定义均存在；2-TU 测试 `-O0` 链接 + 取址通过；无重复强符号（nm 0 强符号）。
3. **链接**：`now()`/`to_time_t`/`from_time_t` 头内 `inline`，跨 TU 调用通过；`duration_cast`/`time_point_cast`/自由运算符为模板/内联，无缺失符号；`execute_native_thread_routine` 类问题不适用于 chrono。
4. **声明形式**：`explicit` 位置、`constexpr` 位置、`static` 成员访问、`ratio` SITraits、`common_type` 特化均与 GCC 6.4/标准一致（矩阵探针零差异）。
5. **命名空间可见性**：`cxx14::chrono::ratio` 不注入；自由运算符限定名可用；无 `using namespace` 泄漏。

## 5. P1 / B 类边界与 C 类（登记，不改）

- **P1 = 0**。**B 类新增 3 项**（契约 §16.3 同表）：

| 编号 | 类别 | 边界 | 处置/证据 |
|---|---|---|---|
| B-1 | B | 构造约束以尾随默认实参（`__chrono_ctor_pass` 标签 + `enable_if* = 0`）模拟 C++14 函数模板默认实参：额外接受 `{}` 标签与第三实参 `0` 的非标准形态；整数 `0` 不能匹配标签 | 标准强制矩阵与 GCC 6.4/宿主 `::std` 零差异；额外形态仅 cxx14 接受（探针 rc=0）；拒绝形态由负向 #25–#28 锁定 |
| B-2 | B | `ratio` 内部常量 `__ratio_max`/`__ratio_umax`/`__ratio_min` 为命名空间作用域 `static const`（内部链接、仅常量表达式、无 ODR-use；GCC 6.4 无同类内部常量）；`__ratio_min` 无引用 | 2-TU 测试验证公开 `ratio::num/den` ODR 可用；内部常量不进入公开面（无取址/引用） |
| B-3 | B | 自由运算符/`duration_cast`/`time_point_cast` 为命名空间作用域函数（非 hidden friend）：`cxx14::chrono::operator==` 等限定名可用，与 GCC 6.4 自由函数模板同形 | `ChronoLinkOdr.QualifiedOperatorsAndRatioAliasesResolveAtNamespaceScope` 锁定；`cxx14::chrono::ratio` 不注入由负向 #24 锁定 |

- **C/D 不变**：C 9（#45–#50、#52–#54）、D 1（#55）。B 类总数由 9 → 12（#9、#11、#36、#51、#56、#57–#60 + B-1..B-3 登记于 §16，不计入 §1 行数）；契约 §1 仍 59 行（A40/B9/C9/D1）。
- **观察项（不改，供后续清理）**：
  1. `ratio.hpp` 重复包含 `platform.hpp` 4 处（:7/:8、:63/:64），`chrono.hpp` 3 处（:10/:58/:67）；include guard 下无害，清理需重算契约 §0 行数，本次不动。
  2. `ratio.hpp:96` `__ratio_min` 无任何引用（死常量），保留不影响可观察语义。
  3. `high_resolution_clock` 别名为 `system_clock` 属既有 B #37/#56 口径，不在 1.1.9 重开。
  4. `duration::operator%=(rep)` 浮点 rep 的 SFINAE 差异为既有 B #51，不在 1.1.9 重开。

## 6. P2 与测试补充

### 6.1 新增 2-TU 跨 TU 链接/ODR 测试

`tests/cxx14/chrono/chrono_cxx14_link_odr_test.cpp`（304 行 / 4 TEST / 97 条 `EXPECT_*` / 10 个 `// CONTRACT: chrono:<行号>` 标记，覆盖 #1/#2/#12/#13/#21/#28/#33/#35/#36/#38）+ `chrono_cxx14_link_odr_test_tu2.cpp`（113 行，辅助 TU 链接进同目标、不单独注册）：

- `ChronoLinkOdr.RatioStaticMembersAreOdrUsableAcrossTus`：跨 TU 取 `ratio<1,2>::num/den`、`nano::den`、四则别名 `num/den` 地址并校验值（ODR-use，`-O0` 链接）。
- `ChronoLinkOdr.ClockIsSteadyAndNowLinkAcrossTus`：跨 TU 取 `&system_clock::is_steady`、`&steady_clock::is_steady`，调用两端 `now()`/`to_time_t`/`from_time_t` 并校验往返。
- `ChronoLinkOdr.ConstructorConstraintMatrixMatchesGcc64AndStandard`：26 行 `is_constructible`/`is_convertible` 矩阵与宿主 `::std` 对照；锁定 `(1, 0)` 拒绝与 `{}` 标签 B-1 形态。
- `ChronoLinkOdr.QualifiedOperatorsAndRatioAliasesResolveAtNamespaceScope`：限定名调用 `cxx14::chrono::operator==`/`<`/`+`/`-`、`duration_cast`/`time_point_cast`，并验证 `cxx14::ratio` 别名。

### 6.2 新增负向 5 条（`tests/negative/chrono/`，`NEG-STD: c++14`）

| # | 契约点 | 文件 | NEG-EXPECT |
|---|---|---|---|
| 24 | `cxx14::chrono::ratio` 不存在（#1） | `neg_chrono_ratio_not_in_chrono_namespace.cpp` | `is not a member of\|no template named\|has not been declared\|does not name a type` |
| 25 | `duration` 无 `(int,int)` 构造（B-1；#12/#13） | `neg_chrono_duration_ctor_second_arg_int.cpp` | `no matching function\|no matching constructor\|no viable constructor\|cannot convert` |
| 26 | `time_point` 无 `(tp,int)` 构造（B-1；#28） | `neg_chrono_time_point_ctor_second_arg_int.cpp` | 同上 |
| 27 | 跨 clock `time_point` 构造拒绝（#28/#48） | `neg_chrono_time_point_cross_clock_ctor.cpp` | `no matching function\|no matching constructor\|no viable constructor\|cannot convert\|conversion from` |
| 28 | `duration_cast` 无目标类型调用不存在（#19/#47） | `neg_chrono_duration_cast_without_target.cpp` | `no matching function\|no match for\|candidate template ignored\|requires explicit template arguments` |

### 6.3 既有测试同步

- 既有 6 个 cxx14 TU 未改动语义，仅随契约 #24–#28 计数核对；`tests/cxx14/chrono/` 共 7 TU / 30 TEST（attr_align_tls 5、constexpr 5、link_odr 4、noexcept_parity 6、steady_contract 2、traits 5、virtual_final 3）。
- 既有负向 23 条未改；共 28 条。

### 6.4 契约同步 `docs/test-contract/chrono.md`（388 → 429 行，`+58 / −17`）

- §0：测试目录 cxx14 7 TU / 30 TEST、负向 28 条；契约维护/完成状态追加 1.1.9 task-225 摘要（§16 链接、新测/负向计数、报告路径）。
- §1：行 #1/#2/#12/#13/#21/#28/#33/#35/#36/#38 的「测试用例/测试证据」列追加 `cxx14/chrono/chrono_cxx14_link_odr_test.cpp:TEST(ChronoLinkOdr, ...)`；其余行与 A/B/C/D 计数不变。
- §3.2：负向清单 23→28 条，新增 #24–#28 并更新说明。
- §6：完成清单计数同步（负向 28、ctest 21 个：12 unit + 2 integration + 7 cxx14）。
- §16：新增「1.1.9 声明与链接审查（task-225，worker w118b-3）」：16.1 结论、16.2 对照证据、16.3 B-1..B-3 表、16.4 测试/负向/契约同步、16.5 门禁。
- 跨模块：`docs/test-contract/cxx14.md` 不涉及本模块，未改；`docs/验证/1.1.9/README.md` 由 lead 收口回填。

## 7. 验证命令与结果（真实执行）

> 全部命令在 `/home/wpx/桌面/tmp/cxx14-111-base` 执行，构建/临时目录 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-3/`（`bin/`、`gtest/`、`gtest32/`、`cmake-build/`、`replay/`），严格按 lead 新规用 `flock /home/wpx/桌面/tmp/cxx14-build.lock -c '<命令>'` 串行、单命令 `-j2`；验证重跑时间为 2026-12-23 09:33–09:40（OOM 重建工作区后）。

1. **gtest 目标文件自建**（x64 与 `-m32`，`g++ -std=c++14 -O2`，`third_party/googletest` 源码）→ `gtest-all.o` + `gtest_main.o`，用于独立编译/链接（不依赖仓库构建产物）。
2. **严格档编译运行（7 个 cxx14 TU，x64，g++ / clang++）**
   ```
   g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude \
     -Ithird_party/googletest/include tests/cxx14/chrono/<tu>.cpp ... gtest-all.o gtest_main.o
   ```
   结果：7 TU 全部 0 warning / 0 error，运行 **30/30 TEST PASS**（attr_align_tls 5、constexpr 5、link_odr 4、noexcept_parity 6、steady_contract 2、traits 5、virtual_final 3）——g++ 与 clang++ 均同；`link_odr` 为 `_test.cpp` + `_tu2.cpp` 双 TU 链接。
3. **`-m32` 跨 TU 链接**：`g++/clang++ -m32 -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 编译链接 `link_odr`（`_test.cpp` + `_tu2.cpp`，32 位 gtest 静态库自建于 `gtest32/`）→ 两编译器 **4/4 PASS**。
4. **负向**：
   ```
   python3 tools/run_negative_tests.py --repo . --module chrono --cxx g++ --jobs 1     # 28/28 PASS
   python3 tools/run_negative_tests.py --repo . --module chrono --cxx clang++ --jobs 1 # 28/28 PASS
   ```
   新增 #24–#28 与既有 23 条全 PASS，无 FAIL/SKIP。
5. **纯净度**：
   ```
   python3 tools/test_purity.py --repo . --module chrono --gate   # 16 项，FAIL 0（R1–R16 规则计数全 0）
   ```
6. **契约标记**：
   ```
   python3 tools/check_contract_refs.py --repo . --module chrono
   ```
   输出：契约文件 1 个；A/B 接口契约行 **49**；B 边界行 0；契约标记 **102 个（13 个文件）**；5 项全 PASS，FAIL 0；无幽灵标记。
7. **独立 cmake/ninja 构建 + ctest**：
   ```
   cmake -S . -B /home/wpx/桌面/tmp/cxx14-119-build-w118b-3/cmake-build -G Ninja \
     -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_INSTALL=OFF   # 配置成功：279 unit / 17 integration / 41 regression / 125 cxx14 TU
   ninja -C <build> -j2 $(chrono 相关目标 21 个)
   ctest --test-dir <build> -R chrono -j1 --output-on-failure
   ```
   结果：**21/21 PASS，0 failed，Total Test time 0.21 sec**（12 unit + 2 integration + 7 cxx14；标签 `cxx14_module_chrono` 19、`cxx14_integration` 2、`cxx14_std14` 7）。
8. **其它门禁**：
   - `python3 tools/check_test_includes.py --repo .` → PASS（1446 条 cxx14 include，允许 21 个头；0 条细粒度/detail include，0 个 detail 测试目录）。
   - `python3 tools/check_license_headers.py --repo .` → `license headers: total=1145 derived=68 self=1077 bad=0`。
   - `git diff --check` → DIFF_CHECK_OK。
9. **文件统计**：新增 `tests/cxx14/chrono/chrono_cxx14_link_odr_test.cpp`(304)、`_tu2.cpp`(113)、负向 5 文件（19/20/22/20/17 行）、本报告；修改 `docs/test-contract/chrono.md`（+58/−17）；**未改** `include/cxx14/chrono/**`、`include/cxx14/detail/platform/**`、`tests/CMakeLists.txt`、tools、既有测试、其它模块。

## 8. 跨模块登记、风险与遗留

- **跨模块**：仅 chrono 写域内文件；未改 `detail/platform` 共享头、`cxx14.md`、其它模块头/测试。工作树中其它 worker 的改动（`container/*`、`error/system_error.hpp`、`functional/*`、`iterator/iterator.hpp`、`smart_ptr/*`、`tuple/tuple.hpp`、`type_traits/type_traits.hpp`、`detail/container/functional_hash.hpp` 等）未触碰；`docs/验证/1.1.9/README.md` 索引待 lead 回填。
- **风险/注意**：
  1. B-1：本库构造约束用尾随默认实参模拟 C++14 模板默认实参，因此 `duration<int> d(1, {})` 等非标准形态可编译；标准强制拒绝形态已由负向锁定，但若用户代码依赖「非法形态必错」，属边界差异（已登记，不新增约束技术以免改动头行数）。
  2. B-2：`__ratio_min` 为未引用内部常量；不影响链接/Odr，但属维护噪声；`ratio.hpp`/`chrono.hpp` 存在重复 `#include platform.hpp`（无害）。
  3. 3–8 元 `common_type` 为 libstdc++ 兼容扩展（标准按递归定义），GCC 6.4 头内仅 2 元；属既有 #44/#54 口径，1.1.9 不重开。
  4. 本报告验证使用自建 gtest 目标文件而非仓库构建产物；独立 cmake/ninja 仅构建/运行 chrono 21 项，未构建全量（按 lead 新规不跑全量构建）。
- **遗留/待 lead**：
  1. 全量构建/全量 ctest/全量负向/三机严格验证待 lead 收口；本报告仅 chrono 子集 + 共享门禁。
  2. `docs/验证/1.1.9/README.md` 索引行待 lead 回填（本报告路径 `docs/验证/1.1.9/chrono.md`；P0=0、P2=3、B=3）。
  3. 1.1.8 的 TSan/ASan/UBSan/覆盖率证据沿用 `docs/验证/1.1.8/chrono.md`，本任务未重跑。
  4. 工作区 2026-12-22 OOM 重建后，`docs/test-contract/chrono.md` 由本 worker 在 2026-12-23 重新落地（§0/§1/§3.2/§6/§16 与 2026-12-22 计划一致）；concurrency 报告/契约已于 2026-12-23 09:20 前落盘并复验。

## 9. 未执行声明与结论

**未执行**（不伪造）：
- 未做全仓库构建/全量 ctest/全量负向（仅 chrono 21 项 ctest 与 chrono 负向 28 条；concurrency 另行复验）——由 lead 收口；未做三机严格验证（打 tag 前）。
- 未做 ASan/UBSan/TSan/valgrind、`-fno-exceptions` 全量、覆盖率重测；沿用 1.1.8 对应证据与结论。
- `-m32` 仅验证新增 2-TU 链接测试（两编译器 4/4 PASS），未把 chrono 全量 30 TEST 在 `-m32` 下重跑。
- 未在 GCC 6.4 实机编译/运行（仅以 `third_party/gcc-6.4/` 源码为基准逐行对照）；宿主 `::std` 仅对照构造约束矩阵与限定名可用性，未作其它 oracle。
- 链接期负向（重复/缺失符号、ODR 违规）不在负向框架能力内，未编写/未伪造；以 `nm` 符号表 + 2-TU 链接运行佐证。
- 未重跑 1.1.8 的 mutation/覆盖率/三机证据（1.1.8 既有结论保持引用）。

**结论**：chrono 模块 1.1.9「声明与链接」审查完成——P0=0、公开头零改动；`ratio` 类外定义/`is_steady` 基类模板 ODR/`now()` 等头内 inline/自由运算符命名空间可见性/构造默认实参形态逐项对照 GCC 6.4 与标准，登记 B-1..B-3 三项边界；新增 2-TU 跨 TU 链接/ODR 测试（4 TEST）与负向 5 条，负向 28/28、cxx14 30/30、`-m32` 4/4、purity 16/16、contract 5/5、ctest 21/21 全 PASS；契约 `chrono.md` 同步至 429 行。全量/三机验证待 lead 收口。
