# concurrency 模块 1.1.9 审查报告（声明与链接）

| 项 | 内容 |
|---|---|
| 模块 / 任务 | `concurrency`（聚合头 `include/cxx14/concurrency/concurrency.hpp`）/ **task-219**（worker w118b-3，承 1.1.8 task-190 / w118b-7） |
| 分支 / 基线 | `ver119/integration`；基线 `main` `1df01f22`（1.1.8 发布后）；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`；本模块改动未提交（铁律：不 commit） |
| 日期 / 环境 | 2026-12-22；Linux x86_64（Ubuntu 26.04 类），`g++ (Ubuntu 15.2.0-…) 15.2.0`、`clang++ 22.1.2` |
| 基准 | 唯一基准：本地 GCC 6.4 源码 `third_party/gcc-6.4/include/c++/6/`（`future`、`condition_variable`、`thread`）；宿主 `::std` 仅作标准强制可观察语义补充（枚举值初始化对照），不作实现定义/oracle |
| 写域 | `include/cxx14/concurrency/**`、`include/cxx14/detail/concurrency/**`、`tests/{unit,regression,cxx14,negative}/concurrency/**`、`docs/test-contract/concurrency.md`、`docs/验证/1.1.9/concurrency.md` |

## 0. 结论摘要

| 项 | 结论 |
|---|---|
| P0 | **2 项，均已修复**：① `future_errc`/`launch`/`future_status`/`cv_status` 四个枚举模拟载体的默认实参使 `future_errc()`/`launch()` 值初始化为 1（GCC 6.4 `enum class` 为 0）；② `detail::concurrency::execute_native_thread_routine` 为 `static` 内部链接却被 `inline` 的 `thread::_M_start_thread` 取地址，违反 C++14 [basic.def.odr]/6，改 `inline` 弱符号 |
| P1 | 0 项新增（B 类边界登记 3 项，见 §5） |
| P2 | 3 项：新增 2-TU 跨 TU 链接测试 1 TU / 3 TEST（+ `_tu2.cpp`）、负向 3 条（#28–#30）、既有 constexpr 测试 2 处断言同步 + 契约 `concurrency.md` 同步（§0/§1/§3/§6/§8/§15） |
| B 类边界 | 3 项：B-1 hidden friend `thread::id` 比较不可限定名调用；B-2 枚举模拟载体默认初始化恒 0（真实 `enum class` 默认初始化未初始化）；B-3 `execute_native_thread_routine` 仍为 `detail` 非公开名（弱符号、无 ABI） |
| C / D / TLS | C 0、D 0；TLS 不适用（公开头无 `thread_local`/`__thread`；内部并发状态用 `pthread_key`/`pthread_once` 载体，非 TLS 公开 API，无缺口） |
| 既有结论 | 1.1.8 P0（`__throw_future_error` `[[noreturn]]`、结果存储 `aligned_buffer` + `_reset` 保留分配器）与 B#31–#34 边界保持，未回退 |
| 验证概览 | cxx14 6 TU / 41 TEST：g++/clang++ 严格档 x64 全 PASS；新增 2-TU 链接测试 `-m32` 两编译器 3/3 PASS；负向 30/30（两编译器）；purity 16/16；contract 5/5（32 A/B 行、303 标记/31 文件）；独立 cmake/ninja `ctest -R concurrency` 29/29 PASS；include/license/diff-check 全 PASS |

## 1. 范围、口径与 P 级定义

- **范围**：concurrency 6 个公开头 —— `concurrency.hpp`(54)、`condition_variable.hpp`(550)、`future.hpp`(4926)、`mutex.hpp`(1544)、`shared_mutex.hpp`(475)、`thread.hpp`(695)（1.1.9 后行数，合计 8244 行）；`detail/concurrency/` 内部实现；32 条 A/B 接口契约行（A18/B14/C3/D0）与 30 条负向用例。
- **审查维度**（`接口属性审查范围.md` §6.1）：`static`/`inline`/`friend`/`using`/默认实参、`extern "C"`、`extern template`/显式实例化、匿名命名空间、内部链接、ODR、静态数据成员类外定义、友元与重载、命名空间/可见性；重点 C++14 inline 函数/类模板静态成员/constexpr 静态成员 ODR-use，及 C++98 模拟载体（struct+enum、friend、tag、static const）边界。
- **P 级定义**（§6.3）：**P0** = 公开 API 声明/链接/ODR 与 C++14 或 GCC 6.4 可观察语义不符（如默认实参改变值初始化、inline 函数引用内部链接实体、ODR-use 链接失败、重复强符号、extern 声明无定义、hidden friend 不可见、using 泄漏可观察名）；**P1** = C++98/旧编译器/平台/链接期负向等无法在本套件可靠表达者 → 登记 B；**P2** = 测试/契约/报告同步。
- **负向框架限制**：`tools/run_negative_tests.py` 仅 `-c` 编译，链接期负向不伪造；本模块 ODR/链接以 `nm` 符号表 + 2-TU 正向下游链接运行佐证（见 §3、§4）。
- **本机简化验证**：独立 build 目录 `/home/wpx/桌面/tmp/w118b-3-c119/build`，仅构建并运行 concurrency 相关 ctest（29 项）；全量/三机待 lead 收口。

## 2. C++14 规范清单与对照表

| 主题 | C++14 要求 / GCC 6.4 基准 | 本库 1.1.9 状态 | 判定 |
|---|---|---|---|
| scoped enum 值初始化/默认初始化 | `enum class E { A }; E e{}; E e2 = E();` 得零值（`future:65-71` `future_errc`、`future:127-131` `launch`、`future:164-169` `future_status`、`condition_variable:62` `cv_status`）；`E e;` 默认初始化不初始化 | 四个载体统一改零值默认构造 + 仅 `_enum` 带值构造；探针 `future_errc()=launch()=cv_status()=future_status()=0`，与 `::std` 一致 | **P0 已修** |
| scoped enum 不隐式转 `int` | `int x = ::std::launch();` 编译错误（GCC 6.4/宿主一致） | 载体保留 `operator _enum()`（文档化模拟差异）但带值构造仅收 `_enum`，`launch(int)` 不存在 → 负向 #30 锁定 | B 边界 + 负向 |
| inline 函数/模板 ODR（[basic.def.odr]/6） | inline 函数中 odr-use 的实体在所有 TU 必须同一实体；`static` 函数取地址放 inline 成员内违反 | `execute_native_thread_routine` `static`→`inline`，`nm` 由 `t`→`W`；2-TU 链接运行通过 | **P0 已修** |
| inline 函数中的函数内 `static` 局部量 | C++14 起 inline 函数内 `static` 局部量跨 TU 唯一（[dcl.fct.spec]）；`condition_variable` 退出钩子 `__cv_at_exit_once()`/`__cv_at_exit_key_slot()`（`condition_variable.hpp:298-310`）为 inline，`__once`/`__key` 跨 TU 唯一 | 2-TU 链接测试两 TU 各启动线程并汇合，退出路径无重复注册/崩溃 | 符合（未改） |
| 模板隐式实例化/weak 符号 | 头文件内模板定义、类模板静态成员定义在类内（`defer_lock_t` 等 `static const CXX14_DETAIL_CONSTEXPR`）为 inline 语义 | 全头 `nm` 探针：`grep ' [TDBR] ' | grep cxx14::` 0 个强符号；仅弱符号/局部/匿名 | 符合（无需改） |
| `using` 引入的赋值运算符 | GCC 6.4 `bits/shared_ptr_base.h`/`promise` 用 `using _Ops::operator=` 暴露 `operator=(const tag<_Derived>&)`；类内 `using` 不改变可访问性，成员仍受访问控制 | `future.hpp:2821` 等 12 处 `using _Ops::operator=` 与 GCC 6.4 同形；UDT 转换测试通过 | 符合（无需改） |
| hidden friend 比较运算符 | GCC 6.4 `thread:90-107` `operator==`/`operator<` 为 hidden friend（仅 ADL，不可 `cxx14::operator==` 限定调用）；`operator<<` 自 1.1.8 起为 C 类未提供（契约 #4） | 保持 hidden friend；新增负向 #28/#29 锁定限定名不可见；ADL 表达式/`std::less` 等可用 | B-1（登记） |
| 枚举模拟载体默认初始化 | 真实 `enum class` 默认初始化（`E e;`）未初始化；本库 `struct` 载体恒 0 | 值初始化/列表初始化与 GCC 6.4 一致；默认初始化差异属 C++98 模拟边界，文档化 | B-2（登记） |
| `execute_native_thread_routine` 可见性 | GCC 6.4 `thread` 内部例程不在公开面（`std::thread` 无此名）；1.0.3 已收进 `detail::concurrency`，无外部 ABI | 改 `inline` 后仍只在 `detail`，负向 #20（`cxx14::` 顶层不可见）继续 PASS | B-3（登记） |
| `launch` 位运算与 `any` 扩展 | GCC 6.4 `future:133-162`：`& | ^` 返回 `launch`，`~` 返回 `int`，`&= |= ^=` 非 constexpr；枚举仅 `async=1, deferred=2` | 保留 `launch={async=1,deferred=2,any=3,_all_bits=-1}` 与 1.1.8 位运算实现；`~` 返回 int、复合赋值经 `_enum` 写入；`any`/`_all_bits` 为扩展（既有 B 边界） | 既有 B，未回退 |
| `extern "C"`/`extern template`/匿名命名空间/TLS | 公开头不得出现可观察的 `extern "C"` 链接名、显式实例化声明泄漏、匿名命名空间类型进入公开签名、公开 `thread_local` 变量 | grep 公开头 0 命中（`extern "C"`、`extern template`、匿名 namespace、`thread_local`/`__thread`）；`detail/concurrency` 并发状态为 `pthread_*` 载体 | 符合 |

## 3. 审计方法与原始证据

1. **grep 全头扫描**：`static`/`inline`/`friend`/`using`/默认实参/`extern`/`namespace {`/`thread_local`；逐条判定公开面与 ODR 影响。
2. **枚举值初始化探针**（scratch `/home/wpx/桌面/tmp/w118b-3-c119/probe/probe_enum.cpp`，x64 与 `-m32`，g++/clang++ 四组；宿主 `::std` 对照）：
   - 修复前：`future_errc()=1 launch()=1 cv_status()=0 future_status()=0`；`::std` 四者均 0；`is_enum` 四者 0（`::std` 1）；`future_errc e;` 默认初始化 = 1、`launch e;` = 1。
   - 修复后：`future_errc()=0 launch()=0 cv_status()=0 future_status()=0`；默认初始化均 0；枚举值 `future_errc::future_already_retrieved=1…broken_promise=4`、`launch::async=1/deferred=2`、`cv_status::no_timeout=0/timeout=1`、`future_status::ready=0/timeout=1/deferred=2` 与 GCC 6.4 一致；`::std` 四者值初始化仍 0。
3. **GCC 6.4 基准逐行对照**：`third_party/gcc-6.4/include/c++/6/future`（`:65-71` `future_errc`、`:127-131` `launch`、`:133-162` 位运算、`:164-169` `future_status`、`:65-71`/`:127-131` 枚举值）、`condition_variable`（`:62` `cv_status`）、`thread`（`:76-112` `id`、`:87-88` friend、`:90-107` `==`/`<`、`:110` `<<`）。
4. **符号表探针**（`nm -C`）：修复前 `t cxx14::detail::concurrency::execute_native_thread_routine(void*)`；修复后 `W cxx14::detail::concurrency::execute_native_thread_routine(void*)`（x64 两编译器；`-m32` 探针同）。
5. **2-TU 链接/ODR 运行**：`concurrency_cxx14_link_odr_test.cpp` + `_tu2.cpp`；两 TU 均启动 `cxx14::thread` 并经 `join()` 返回真实不同 id，枚举/哈希/比较在第二 TU 再次 odr-use，链接后运行 3 TEST PASS。
6. **负向诊断探针**（`probe_hidden_eq.cpp`/`probe_hidden_lt.cpp`/`probe_launch_int.cpp`）：`cxx14::operator==(id,id)` → `'operator==' is not a member of 'cxx14'`（g++）/`no member named 'operator==' in namespace 'cxx14'`（clang++）；`cxx14::operator<(id,id)` 同类；`cxx14::launch l = 1;` → `invalid conversion from 'int' to 'cxx14::launch::_enum'`（g++）/`no viable conversion`（clang++）。
7. **框架命令**：`run_negative_tests.py --module concurrency`（g++/clang++ 各 30/30）、`test_purity.py --module concurrency --gate`、`check_contract_refs.py --module concurrency`、独立 cmake/ninja + ctest、`check_test_includes.py`、`check_license_headers.py`、`git diff --check`。

## 4. P0 判定与修复

### P0-1 枚举模拟载体值初始化偏离 GCC 6.4 `enum class`（A 类可观察语义，B 边界登记）

- **位置**：`include/cxx14/concurrency/future.hpp:113-116`（`future_errc`）、`:222-225`（`launch`）、`:341-344`（`future_status`）；`include/cxx14/concurrency/condition_variable.hpp:60-62`（`cv_status`）。
- **原因**：以 `struct` + 未命名 `enum` 模拟 scoped enum 时，原实现用默认实参 `future_errc(_enum __e = future_already_retrieved)` / `launch(_enum __e = async)` 代替零值默认构造；`future_errc()`、`future_errc{}`、`future_status()`、`cv_status()` 的值初始化语义因此取首枚举值（`future_errc`=1、`launch`=1），而 GCC 6.4 `enum class` 值初始化/列表初始化/默认初始化均为 0（枚举无默认成员初始化器，值初始化零初始化底层对象）。`cv_status`/`future_status` 首枚举值恰为 0，未表现为错值，但默认实参形状与 GCC 6.4 不一致。
- **修复**：四个载体统一改为显式零值默认构造 + 仅收 `_enum` 的带值构造（无默认实参）：
  ```cpp
  CXX14_DETAIL_CONSTEXPR future_errc() CXX14_DETAIL_NOEXCEPT : _M_e(static_cast<_enum>(0)) { }
  CXX14_DETAIL_CONSTEXPR future_errc(_enum __e) CXX14_DETAIL_NOEXCEPT : _M_e(__e) { }
  ```
  （`launch`/`future_status`/`cv_status` 同形；保留 `operator _enum()` 与既有位运算/比较语义。）
- **影响面**：`future_errc()` 由 1→0、`launch()` 由 1→0；全仓库无依赖旧非零默认值之处（grep `future_errc()/launch()/cv_status()/future_status()` 仅命中测试与构造定义）；`async(f)` 等默认策略调用显式传 `launch::async|launch::deferred`，不受影响。
- **证据**：`tests/cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)`（值初始化/花括号初始化/默认初始化=0、枚举数值、位运算、`~` 为 int、`make_error_code`、`::std` 值初始化对照）；`concurrency_cxx14_constexpr_test.cpp` 的 `c_fe_default`/`c_l_default` 断言改 `== 0`；探针四组配置前后对照（§3.2）。
- **边界**：默认初始化 `T t;` 在真实 `enum class` 未初始化，本模拟载体恒 0（B-2）；载体保留 `operator _enum` 可隐式转 int、带值构造拒绝 int（负向 #30）。

### P0-2 `execute_native_thread_routine` 内部链接被 inline 成员取地址（ODR，[basic.def.odr]/6）

- **位置**：`include/cxx14/concurrency/thread.hpp:589`（定义；调用点 `:617`）。
- **原因**：`detail::concurrency::execute_native_thread_routine` 原为 `static void*`（内部链接）；`inline` 的 `thread::_M_start_thread`（类内定义）将其地址传给平台启动例程（`:617`）。C++14 [basic.def.odr]/6 要求 inline 函数/模板中 odr-use 的实体在所有 TU 为同一实体；`static` 使每个 TU 各有一份，构成 ODR 违规（且不同 TU 的 inline 定义引用不同实体）。
- **修复**：`static void* execute_native_thread_routine(void* __p)` → `inline void* execute_native_thread_routine(void* __p)`，仍留在 `detail::concurrency`，无外部 ABI；注释同步（`thread.hpp:581-589`）。
- **证据**：`nm -C` 探针同 TU 修复前 `t`、修复后 `W`（弱符号，每 TU 同一 COMDAT 实体）；2-TU 跨 TU 链接运行 `TEST(ConcurrencyLinkOdr, ThreadStartFromBothTusJoinAndReturnRealIds)`（两 TU 各创建线程并 `join()`，返回真实 id、互不相等）；负向 #20（`cxx14::execute_native_thread_routine` 顶层不可见）继续 PASS。
- **未以负向覆盖的说明**：链接期重复/缺失符号超出 `run_negative_tests.py`（仅 `-c`）能力，未伪造负向；以 `nm` 符号表 + 2-TU 链接运行佐证。

## 5. P1 / B 类边界与 C 类（登记，不改）

| 编号 | 类别 | 边界/差异 | 处置与证据 |
|---|---|---|---|
| B-1 | B | `thread::id` 的 `operator==`/`operator<` 为 hidden friend（GCC 6.4 `thread:90-107` 同形）；`cxx14::operator==(id,id)` 限定名不可见，仅 ADL 可用 | 负向 #28 `neg_thread_id_qualified_eq.cpp`、#29 `neg_thread_id_qualified_lt.cpp`；ADL 表达式/`std::less`/`hash` 正向覆盖（`ThreadIdPublicComparisonsAndHash`） |
| B-2 | B | 枚举模拟载体默认初始化（`T t;`）恒 0，真实 `enum class` 默认初始化未初始化；值初始化/花括号初始化与 GCC 6.4 一致 | `EnumValueInitAndCarrierValuesMatchGcc64`；`concurrency_cxx14_constexpr_test.cpp` 常量初始化断言 |
| B-3 | B | `execute_native_thread_routine` 仍为 `detail::concurrency` 非公开名；由 `static` 改 `inline` 后为弱符号（每 TU 同一实体），无外部 ABI/公开名承诺 | 负向 #20 保留；`nm` 探针；2-TU 链接测试 |

- **P1 新增**：0。**C 类**：0（1.1.8 既有 C 行 #4 `operator<<`、#23、#35 不变）。**D 类**：0。
- **TLS 审计**：6 个公开头 `thread_local`/`__thread`/`CXX14_THREAD_LOCAL` 0 命中；无公开 TLS API 缺口；`detail/concurrency` 线程/退出钩子状态使用 `pthread_key_t`/`pthread_once_t`（非 TLS 载体），`condition_variable` 退出钩子内部 `static` 局部量跨 TU 唯一（2-TU 运行验证），保持既有口径。
- **1.1.8 结论保持**：`tests/cxx14/concurrency/` 既有 5 TU / 38 TEST 全 PASS（x64 严格档 2 编译器 + ctest）；`__throw_future_error` `[[noreturn]]`、结果存储对齐与 `_reset` 保留分配器未改动。

## 6. P2 与测试补充

### 6.1 新增 2-TU 跨 TU 链接/ODR 测试：`tests/cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp`（161 行 / 3 TEST / 52 断言 / 6 `// CONTRACT:` 标记）+ `_tu2.cpp`（34 行）

- `TEST(ConcurrencyLinkOdr, EnumValueInitAndCarrierValuesMatchGcc64)`（`CONTRACT: concurrency:13/20/21/22`）：四载体值初始化/花括号初始化/默认初始化=0、枚举数值与 `::std` 对照、`launch` 位运算（`async|deferred=3`、`&`、`^`、`~` 为 int）、`make_error_code(future_errc())`。
- `TEST(ConcurrencyLinkOdr, ThreadIdPublicComparisonsAndHash)`（`CONTRACT: concurrency:2`）：`==`/`!=`/`<`/`<=`/`>`/`>=`、`hash<thread::id>` 一致性、`std::less`/`std::hash` 适配、与第二 TU 返回的 id 比较。
- `TEST(ConcurrencyLinkOdr, ThreadStartFromBothTusJoinAndReturnRealIds)`（`CONTRACT: concurrency:1`）：两 TU 各启动线程并 `join()`，校验 `joinable` 状态、真实不同 id、`hardware_concurrency`；第二 TU 内再次 odr-use 枚举/哈希/比较。
- 2-TU 依据：`_test.cpp` + `_test_*.cpp` 自动链接（`tests/CMakeLists.txt` 既有约定）。

### 6.2 新增负向 3 条（`tests/negative/concurrency/`，`NEG-STD: c++14`）

| # | 文件 | 意图 | `NEG-EXPECT` |
|---|---|---|---|
| 28 | `neg_thread_id_qualified_eq.cpp` | hidden friend：`cxx14::operator==(id, id)` 非公开成员，限定名不可见 | `is not a member\|no member named\|no matching` |
| 29 | `neg_thread_id_qualified_lt.cpp` | 同上：`cxx14::operator<(id, id)` 限定名不可见 | 同上 |
| 30 | `neg_launch_implicit_int.cpp` | `launch` 带值构造仅收 `_enum`，`int` 不隐式转换（值初始化=0 后仍拒绝 `launch l = 1`） | `invalid conversion\|no viable conversion\|no matching\|cannot convert` |

### 6.3 既有测试同步

- `tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`：`c_fe_default`/`c_l_default` 的 `static_assert` 随 P0-1 改为 `== 0`（+4 行注释/断言），其余 3 TU 未改；5 TU 既有断言全部保持。

### 6.4 契约同步 `docs/test-contract/concurrency.md`（501 → 533 行，`+45 / −13`）

- §0：公开头行数 547→550、4915→4926、690→695、合计 8225→8244（行数随修复变动）；测试目录 cxx14 6 TU / 41 TEST；负向 30 条；完成状态追加 1.1.9 task-219 交付摘要（§15 链接、新测/负向计数、报告路径）。
- §1：行 #1/#2/#13/#20/#21/#22 证据补 `cxx14/concurrency/concurrency_cxx14_link_odr_test.cpp:TEST(...)`；行 #22 语义列补 1.1.9 值初始化口径与负向 #30 说明。
- §3：负向清单 27→30 条，新增 #28–#30（与 §6.2 对应）。
- §6：完成清单同步——负向 30 条、cxx14 6 TU / 41 TEST、1.1.9 task-219 后计数。
- §8：`execute_native_thread_routine` 注记补 1.1.9 `static`→`inline` ODR 处置（第 302 行）。
- §15：新增「1.1.9 声明与链接审查（task-219，worker w118b-3）」：15.1 枚举值初始化（P0-1 + B-2 + 负向 #30）、15.2 `execute_native_thread_routine`（P0-2 + 证据 + 链接负向说明）、15.3 B-1..B-3 边界表、15.4 门禁与验证。
- 跨模块/umbrella：`docs/test-contract/cxx14.md` 不涉及本模块，未改；`docs/验证/1.1.9/README.md` 由 lead 收口回填（未改）。

## 7. 验证命令与结果（真实执行）

> 所有命令在 `/home/wpx/桌面/tmp/cxx14-111-base`（或注明的 build 目录）执行；scratch：`/home/wpx/桌面/tmp/w118b-3-c119/{probe,build,gtest32}`；日志未另存盘，以下为命令输出摘要。
>
> **2026-12-23 重启后复验**（OOM 重建工作区后，`ver119/integration` @ `1df01f22`，严格串行 `flock`、`-j2`）：2-TU `link_odr` 两编译器 x64 **3/3 PASS**；负向 30/30（g++/clang++）；purity 16/16；contract 5/5（32 A/B 行、303 标记/31 文件）；独立 `cmake-build` 重建 29 目标 + `ctest -R concurrency` **29/29 PASS（4.59s）**。以下 1–8 为 2026-12-22 原始执行记录（`w118b-3-c119` 等 `/tmp` 路径已随重启清理），结论与 12-23 复验一致。

1. **严格档编译运行（6 个 cxx14 TU，x64，g++ / clang++）**
   ```
   g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude \
     -Ithird_party/googletest/include -Ithird_party/googletest \
     tests/cxx14/concurrency/<tu>.cpp ... libcxx14_gtest.a libcxx14_gtest_main.a
   ```
   结果：6 TU 全部 0 warning / 0 error，运行 **41/41 TEST PASS**（attributes_align 9、constexpr 5、link_odr 3、noexcept 9、override_final 5、traits 10）— g++ 与 clang++ 均同。
2. **`-m32` 跨 TU 链接探针**：`g++/clang++ -m32 -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread` 编译链接 `link_odr`（`_test.cpp`+`_tu2.cpp`，32 位 gtest 静态库 `/home/wpx/桌面/tmp/w118b-3-c119/gtest32`）→ 两编译器 **3/3 TEST PASS**；枚举探针 `probe_enum32_{g++,clang++}` 输出与 x64 一致（值初始化=0）。
3. **负向**：
   ```
   python3 tools/run_negative_tests.py --repo . --module concurrency --cxx g++    # 30/30 PASS
   python3 tools/run_negative_tests.py --repo . --module concurrency --cxx clang++ # 30/30 PASS
   ```
   新增 #28–#30 与既有 27 条全 PASS，无 FAIL/SKIP。
4. **纯净度**：
   ```
   python3 tools/test_purity.py --repo . --module concurrency --gate   # 16/16 PASS
   ```
   （新增 2-TU 与负向文件过 R1–R16；曾因 R5 恒真断言/同操作数比较修正测试后重跑 PASS。）
5. **契约标记**：
   ```
   python3 tools/check_contract_refs.py --repo . --module concurrency
   ```
   输出：契约文件 1 个；A/B 接口契约行 **32**；B 边界行 0；契约标记 **303 个（31 个文件）**；5 项全 PASS，FAIL 0（C 类 0）；无幽灵标记。
6. **独立 cmake/ninja 构建 + ctest**：
   ```
   cmake -S . -B /home/wpx/桌面/tmp/w118b-3-c119/build -G Ninja   # 配置成功（119 cxx14 TU / 275 unit / 17 integration / 41 regression 可构建集合）
   ninja -C /home/wpx/桌面/tmp/w118b-3-c119/build $(concurrency targets 29 个)
   ctest --test-dir /home/wpx/桌面/tmp/w118b-3-c119/build -R concurrency --output-on-failure
   ```
   结果：**29/29 PASS，0 failed，Total Test time 4.80 sec**（unit 19/224 + regression 3/11 + cxx14 6/41 + `unit/atomic` 中名字含 concurrency 的 1 项；标签 `cxx14_module_concurrency` 28 + `cxx14_module_atomic` 1）。
7. **其它门禁**：
   - `python3 tools/check_test_includes.py --repo .` → PASS（1401 条 cxx14 include，允许 21 个头；0 条细粒度/detail include，0 个 detail 测试目录）。
   - `python3 tools/check_license_headers.py --repo .` → `license headers: total=1105 derived=68 self=1037 bad=0`。
   - `git diff --check` → DIFF_CHECK_OK（无空白错误）。
8. **改动统计**：`condition_variable.hpp` +4/−1 → 550 行；`future.hpp` +14/−3 → 4926 行；`thread.hpp` +7/−2 → 695 行；`concurrency_cxx14_constexpr_test.cpp` +7/−3；新增 `concurrency_cxx14_link_odr_test.cpp`(161)、`_tu2.cpp`(34)、负向 3 文件（20/20/24 行）；契约 +45/−13；新增本报告。

## 8. 跨模块登记、风险与遗留

- **跨模块**：仅 concurrency 写域内文件；未改 `detail/platform` 共享头、`cxx14.md`、其它模块头/测试。工作树中其它 worker 的改动（`include/cxx14/detail/container/functional_hash.hpp`、`error/system_error.hpp`、`functional/reference_wrapper.hpp`、`smart_ptr/unique_ptr.hpp`、`type_traits/type_traits.hpp` 及 iterator/type_traits 新测/负向）未由本任务修改/验证，由 lead 汇总；本任务全部门禁基于共享工作树当前状态运行（concurrency 相关项全 PASS）。
- **风险/注意**：
  1. 枚举载体 `operator _enum()` 仍允许隐式转 `int`（C++98 模拟既有 B 边界；负向 #30 只锁「int→载体」，不锁「载体→int」）；新增代码依赖 `launch()` 旧值 1 的外部用户需知悉行为变更（测试/grep 显示库内无依赖）。
  2. `execute_native_thread_routine` 改 `inline` 后每个包含 `thread.hpp` 的 TU 生成弱符号（COMDAT 合并为同一实体）；`nm` 面向单 TU；跨 TU 链接由 2-TU 测试验证。若未来要求完全隐藏符号，需迁至 `src/` 实现库（本任务不范围）。
  3. `async(launch(), f)` 的策略 0 在 C++14 下不满足 [futures.async] 前置条件（实现未定义）；本任务未新增该行为测试，仅保证值初始化与 GCC 6.4 一致。
- **遗留/待 lead**：
  1. 本机全量构建/全量 ctest/全量负向/三机严格验证待 lead 收口；本报告仅 concurrency 子集 + 共享门禁。
  2. `docs/验证/1.1.9/README.md` 索引行待 lead 回填（本报告路径 `docs/验证/1.1.9/concurrency.md`；P0=2、P2=3、B=3）。
  3. 1.1.8 TSan/ASan/UBSan/覆盖率证据沿用 `docs/验证/1.1.8/concurrency.md`，本任务未重跑。

## 9. 未执行声明与结论

**未执行**（不伪造）：
- 未做全仓库构建/全量 ctest/全量负向（仅 concurrency 29 项 ctest 与 concurrency 负向 30 条）——由 lead 收口执行；未做三机严格验证（打 tag 前）。
- 未做 ASan/UBSan/TSan/valgrind、`-fno-exceptions` 全量、覆盖率重测；沿用 1.1.8 对应证据与结论。
- `-m32` 仅验证新增 2-TU 链接测试与枚举探针（两编译器），未把 concurrency 全量 29 项/41 TEST 在 `-m32` 下重跑。
- 未在 GCC 6.4 实机编译/运行（仅以 `third_party/gcc-6.4/` 源码为基准逐行对照）；宿主 `::std` 仅对照枚举值初始化，未作其它 oracle。
- 链接期负向（重复/缺失符号、ODR 违规）不在负向框架能力内，未编写/未伪造；以 `nm` + 2-TU 链接运行佐证。
- 未重跑 1.1.8 的 mutation/覆盖率/三机证据（1.1.8 既有结论保持引用）。

**结论**：concurrency 模块 1.1.9「声明与链接」审查完成——2 项 P0（枚举载体值初始化对齐 GCC 6.4、`execute_native_thread_routine` static→inline 满足 ODR）已修复并以正/负测试与 2-TU 链接运行验证；3 项 B 边界登记；新增/同步测试与契约 `concurrency.md` 已落盘；concurrency 相关门禁全 PASS。全量/三机验证待 lead 收口。

## 附：重放复核记录（2026-12-23，OOM 重启后）

> 背景：2026-12-23 上午工作区（含 `/tmp` scratch 与未提交改动）因机器 OOM 重启丢失，lead 从 `main 1df01f22` 重建工作区并与其它 worker 并行重放。本模块的库改动（`condition_variable.hpp` `cv_status` 零值默认构造；`future.hpp` `future_errc`/`launch`/`future_status` 零值默认构造；`thread.hpp` `static`→`inline` 的 `execute_native_thread_routine`）、新增测试（`concurrency_cxx14_link_odr_test.cpp` + `_tu2.cpp`）、3 条负向（`neg_launch_implicit_int.cpp`、`neg_thread_id_qualified_eq.cpp`、`neg_thread_id_qualified_lt.cpp`）、既有 `concurrency_cxx14_constexpr_test.cpp` 两处断言同步、`docs/test-contract/concurrency.md`（533 行）与本报告均已按原内容重放回树。

- 重放后复核（2026-12-23 10:37，本机 g++ 15.2.0 / clang++ 22.1.2，独立构建目录 `/home/wpx/桌面/tmp/cxx14-119-build-w118b-3/cmake-build`）：
  - 构建 29 个 concurrency 相关 ctest 目标 rc=0；`ctest -R concurrency` → **29/29 PASS**（`cxx14_module_concurrency` 28 + `xintegration_utility_traits_concurrency_test` 1；含 3 个 regression 与 6 个 std14 测试；总耗时 4.61 s）。
  - 负向：`run_negative_tests.py --module concurrency --cxx g++` → 30/30 PASS、FAIL 0；`clang++` 同 30/30 PASS。
  - `check_contract_refs.py --module concurrency` → 5/5 PASS（32 A/B 行、303 标记/31 文件）；`test_purity.py --module concurrency --gate` → 16/16 PASS。
  - 说明：重放后未重复 `nm`/`-m32` 枚举探针（原报告 §3/§7 记录的 2026-12-22 结果基于同一份源码/测试内容；如 lead 要求全量复核可再跑）。
- 未执行项沿用 §9；重放后的新验证以本节为准。
