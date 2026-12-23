# 1.1.9 验证报告 · move（声明与链接）

> 轮次：1.1.9 声明与链接（静态/ODR/链接/默认实参约束）；任务：task-232（owner: w118b-8）；基线：`ver119/integration`（当前 HEAD `966ce70c`，T0/T1 提交；其父 `1df01f22`）；唯一参考实现：GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/move.h`、`utility`、`type_traits`、`bits/stl_pair.h`。
> 结论：**P0 = 1（已修：库头净 +21/−1 行，1343→1363 行）**、**P1 = 0**、**P2 = 4**；B 边界 3 项（§1.4 B1–B3；表内既有 B 10 行沿用）；C 类 5 项沿用（§1 #24–#27、#29）；TLS 0 项；新增 2-TU 声明/链接/ODR 证据 2 组（C++98 4 TEST + C++14 5 TEST/25 `static_assert`）与负向 4 条（`NEG-STD: c++14`）；本机 g++ 15.2.0/clang++ 22.1.2 严格档与独立 Ninja ctest 全过（09:20 OOM 重启后在新构建目录全部重跑，见 §7）。

## 0. 结论摘要

- 审查范围：`include/cxx14/move/move.hpp`（1363 行；1.1.9 前 1343 行；单头模块）；测试 `tests/unit/move/`（13 个测试 TU + 2 个辅助 TU + 1 个共享头 / 117 TEST）、`tests/cxx14/move/`（7 个测试 TU + 1 个辅助 TU / 28 TEST）、`tests/negative/move/`（21 条：既有 17 + 新增 4）、`tests/integration/`（1 TU / 2 TEST）；口径 `接口属性审查范围.md` §6、`docs/1.1.9计划书.md`、`docs/铁面测试规范.md`。
- 声明/链接审计：`extern "C"` 0、`extern template` 0、显式实例化 0、匿名命名空间 0、`using namespace` 0、命名空间作用域 `static` 0、`thread_local`/`__thread`/`pthread_key`/`FlsAlloc` 0、`[[`/`__attribute__` 0、`virtual`/`override`/`final` 0、编译器/标准极性宏 0；自由函数 28 处全部 `inline` 或函数模板、无类外定义；`static` 37 处全部是类内 `static` 成员函数（无静态数据成员、无函数局部静态变量、无命名空间静态）；公开默认实参仅 `tag` 转换构造 1 处（P0 所在）；`using` 13 处（minimal 7 别名 + `aligned_buffer` + adl 探针 2 条 using 声明）；`friend` 1 处（`move.hpp:124`，供 `tag<...>` 访问 P0 载体私有构造）；内部默认模板实参 2 处（`move_detail` 实现细节）；`tag<void>` 惰性实例化且私有不可构造；无 hidden friend 运算符泄漏；`CXX14_DETAIL_NOEXCEPT` 31 处（24 代码行），与 GCC 6.4 `bits/move.h` 的 noexcept 面一致。
- **P0 1 项（已修）**：`tag` 转换构造（`<Up>` 派生到基类）的 SFINAE 约束在 C++98 用默认实参承载，旧写法 `enable_if<...>::type* = 0`（基线 `move.hpp:462-468`）在 C++14 下吸收多余实参：`tag<Base> t(tag<Derived>(d), 0)`、`(..., {})`、`(..., nullptr)` 静默编译通过，而 C++14 参照 `Base&& r(std::move(d), 0)` 无匹配、GCC 6.4 亦无第二形参；C++98 档 `(td, 0)` 同样被吸收。改为空类 `move_detail::__tag_ctor_pass` 的类类型默认实参（`move.hpp:119-125` 定义，`:480-487` 构造；默认构造私有、拷贝构造公开——AppleClang 17 严格 C++98 要求按值传递默认实参的临时量具有可访问拷贝构造）：合法单参调用保持，越权多参/花括号/`nullptr` 被拒；修复后 `git diff` 仅 +21/−1 行（含注释），无其它行为变化。
- 结论：**P0 = 1（已修）、P1 = 0、P2 = 4**（①unit 2-TU 正测试；②cxx14 2-TU 正测试；③负向 #18–#21；④契约/报告同步）；无跨模块需修项（全仓 `check_test_includes` 0 条 detail、`license bad=0`，见 §8）。
- 测试：新增 `tests/unit/move/move_linkage_shared.hpp`（107 行）、`move_linkage_odr_test.cpp`（217 行 / 4 TEST / 58 gtest 断言 / 2 标记）+ `move_linkage_odr_test_tu2.cpp`（131 行）；`tests/cxx14/move/move_cxx14_link_odr_test.cpp`（301 行 / 5 TEST / 25 `static_assert` / 52 gtest 断言 / 3 标记）+ `move_cxx14_link_odr_test_tu2.cpp`（131 行）；负向 `neg_move_tag_convert_extra_arg.cpp`（32 行）、`neg_move_tag_convert_brace_arg.cpp`（32 行）、`neg_move_tag_convert_not_convertible.cpp`（31 行）、`neg_move_tag_convert_nullptr_arg.cpp`（33 行）；既有测试 0 改动。
- 验证（重启后新目录实测）：g++/clang++ 严格档 unit **117/117 PASS**、cxx14 **28/28 PASS**（`TOTAL_OK=290`，0 告警）；负向 **21/21 PASS**（两编译器）；独立 Ninja `ctest -R move -E algorithm` **27/27 PASS**；契约 **5/5 PASS**（A/B 30 条、B 边界 3 条、标记 138 个/19 文件）；纯度 **16/16 PASS**；`check_test_includes` **1488 条 include / 0 细粒度**；`license headers: total=1189 derived=68 self=1121 bad=0`；`layer_guard` PASS（162 头/0 违规）；`platform_guard` 10/10；`git diff --check` rc=0。

## 1. 范围、口径与基线

- 轮次定义：`接口属性审查范围.md` §6（1.1.9 专章：声明与链接）、§2 维度；`docs/1.1.9计划书.md`；`docs/铁面测试规范.md`；`tests/cxx14/README.md`。
- 基线：`ver119/integration`（HEAD `966ce70c` "feat(1.1.9): placeholders external linkage, less unification and 1.1.9 baseline docs"，T0/T1 由 lead 落盘；其父 `1df01f22`），工作区 `/home/wpx/桌面/tmp/cxx14-111-base`。09:20 机器 OOM 重启后旧 `/tmp` 证据丢失；本任务全部编译/运行/门禁在**新构建目录** `/home/wpx/桌面/tmp/cxx14-119-build-w118b-8` 重跑，按 lead 规则对编译/构建命令加 `flock /home/wpx/桌面/tmp/cxx14-build.lock`、并发 ≤ `-j2`、`TMPDIR` 指向该构建目录、不写 `/tmp`；全部证据为重启后真实执行（§7）。
- 口径：GCC 6.4 为唯一参考实现（vendored 源码）；C++14 标准强制可观察语义可对照宿主 std（仅标准强制项）；实现定义项按 GCC 6.4；只审声明/链接/默认实参/ODR 可观察行为；公共头/测试不引用 detail、不按编译器/标准宏分支（purity R1–R16）；负向只做 `-c` 编译期（链接期 ODR 冲突不可表达，见 §9）；2-TU 测试由 `tests/CMakeLists.txt` 的 `<stem>_test_*.cpp` 自动链接，不改 CMake。
- 模块性质：`move` 为 C++98 实现的 C++14 移动语义载体（`tag<T>`/`rvalue<T>`/`move_traits`/`move`/`move_if_noexcept`/`fwd`/`forward`/`swap`/`exchange`），标准里对应 `std::move`/`std::forward`/`std::swap`/`std::exchange` 的**可观察等价/边界**；C++98 无右值引用、`noexcept`、默认模板实参、inline 变量。本轮回答：这些声明/定义跨 TU 是否同实体、ODR 是否安全、C++98 载体是否改变 C++14 可观察约束（P0 即后者的约束逃逸）。
- 并发背景：工作树含其它 worker 未提交改动（atomic/container/functional/iterator/smart_ptr/type_traits 等）；本任务只改本模块写域与 `docs/test-contract/move.md`、本报告，不触碰其它模块。

## 2. 审计：声明 / 链接 / ODR

### 2.1 方法与原始证据（全部本机真实执行）

1. 结构/关键字扫描（`grep` on `include/cxx14/move/move.hpp`，1363 行）：`extern` 0、`extern "C"` 0、`extern template` 0、匿名命名空间 0、`using namespace` 0、命名空间作用域 `static` 0、`thread_local` 0、`__thread` 0、`pthread_key` 0、`FlsAlloc` 0、`[[`/`__attribute__` 0、`virtual|override|final` 0、`__cplusplus|_MSC_VER|__GNUC__|__clang__` 0、`friend` 1、`using` 13、`static` 37（全 `static` 成员函数，逐行核对 `static` 行均为函数定义/声明，无数据成员）、`inline` 28、`= default`/`= delete` 0、`noexcept` 6（均注释）、`alignas/alignof/aligned_storage/max_align_t` 3（均注释）、`noreturn/deprecated/carries_dependency` 1（注释）。
2. 自由函数定义行定位（全部非成员、头内 `inline` 或函数模板）：`make_rvalue` 719、`make_rvalue_copy` 726、`move` 749/768/786/795/805/808/811/814/824/841/859、`move_if_noexcept` 897/905、`fwd` 928/934/940、`forward` 946/952/958、`swap` 1218/1229、`exchange` 1248/1348；无类外定义、无显式实例化。
3. 载体与共享声明：`using` 13 处（`:97-103` minimal 7 别名、`:256` `aligned_buffer`、`:1096-1097` `using a::swap; using b::swap;` 仅声明不定义）；`friend` 1 处 `:124`（`template<typename> friend class ::cxx14::tag;`）；`tag<void>` 私有惰性特化 `:508-513`；公开默认实参仅转换构造 1 处（P0，§3）；内部默认模板实参 2 处（`move_detail::tag_address_of` `:179`、`has_adl_swap_impl` `:1120`）；`tag` 值构造 `explicit tag(T&) :466`、`explicit tag(T&&)` 不可表达（C++98）、`rvalue` 派生 `tag` 并持有对齐存储。
4. GCC 6.4 基准（`third_party/gcc-6.4/include/c++/6/`）：`bits/move.h:78-96` `forward` 两 overload `constexpr noexcept`、`:98-101` `move` `constexpr noexcept`、`:118-123` `move_if_noexcept` `constexpr noexcept`、`:140-148` `__exchange` 无 noexcept、`:180-193` `swap` 条件 `noexcept`、`:200-214` 数组 `swap` 条件 `noexcept`；`utility:252-256` `exchange(_Tp&, _Up&&)` 无 `noexcept`。对照：move 族与 GCC 6.4 的 `noexcept` 面一致；本库 `swap` 无条件 `noexcept`、`exchange` 无 `noexcept`（与 GCC `exchange` 一致）——`swap` 的既有 X-1 边界不重开（B3）。
5. 2-TU 实证：`move_linkage_shared.hpp` 统一声明共享类型/函数指针 typedef/`tu2_*` 导出；`_tu2.cpp` 定义 inline 函数与模板实例化的取址函数及跨 TU 操作；两个测试主 TU（C++98 unit、C++14 cxx14）分别取址比较并验证共享状态/运行时语义；由 tests/CMakeLists 自动链接（ctest 27/27 覆盖 `move_linkage_odr_test`、`move_cxx14_link_odr_test`）。
6. 基线探针：`git show HEAD:include/cxx14/move/move.hpp`（1343 行）落盘为 `$B/probe-move-before/include/cxx14/move/move.hpp`，与当前头（1363 行）分别编译同一组 C++14/C++98 探针（`$B/probe-move2/*.cpp`），记录 before/after 返回码与首行诊断（§3）。

### 2.2 逐项结论

| 维度 | 事实（本模块） | 判定 |
|---|---|---|
| 显式/隐式 inline、模板头内定义 | 28 处 `inline`/模板自由函数全部头内定义；跨 TU 取址相等（unit TEST1、cxx14 TEST1）；无类外定义、无显式实例化 | 通过 |
| 类外静态数据成员/命名空间静态/函数局部静态 | 0 个静态数据成员（37 处 `static` 均为成员函数）；0 个命名空间作用域静态；库头内无函数局部静态变量（单例/计数器由用户类型 `movable::count()` 承担，跨 TU 唯一性由 2-TU TEST2 验证） | 通过 |
| 默认实参/默认模板实参 | 公开默认实参仅 `tag` 转换构造 1 处（约束载体，P0 已修）；内部默认模板实参 2 处均 `move_detail` 实现细节、非公开 API；`tag` 值构造 `explicit`、`rvalue` 构造 `explicit`/非 explicit 与契约一致 | P0 1 项（已修），其余通过 |
| `extern "C"` / `extern template` / 显式实例化 / 匿名命名空间 / `using namespace` / `using` 别名 | 全部 0 处上述声明；`using` 13 处仅为 C++98 别名/声明转发（§2.1-3） | 通过 |
| `friend` / hidden friend | 1 处 friend（`tag` 访问 P0 载体私有构造）；无 hidden friend 运算符/ADL 泄漏；`swap` 经 `adl_swap_probe` 两阶段查找 | 通过 |
| `tag<void>` 惰性实例化 | `:508-513` 私有未定义构造，`tag<void>` 不可默认构造（负向 #15）；不触发其他特化硬错 | 通过 |
| C++98 载体对跨 TU/ABI 的影响 | 载体为 C++98 空类 + 私有默认实参；`rvalue` 对齐存储经 `aligned_buffer`；无静态数据；`noexcept` 面与 GCC 一致（move 族） | 通过 |
| 2-TU ODR/链接 | unit 4 TEST（inline/模板/函数局部单例/转换绑定同一子对象/载体 swap·exchange 跨 TU）；cxx14 5 TEST（跨 TU 取址、tag 运行时/std 对照、合法转换路径与载体切片、nothrow 与 noexcept 状态、swap/exchange/单例）；两编译器严格档通过 | 通过 |
| 负向约束面 | 新增 4 条（#18 extra、#19 brace、#20 not_convertible、#21 nullptr）两编译器/runner 均命中 NEG-EXPECT 且 NEG-LINE 正确；既有 17 条不回归 | 通过 |

## 3. P0 判定与修复

- 判定：C++14 下 `tag<Base>` 转换构造（`tag(const tag<_Up>&)`，`<Up>` 派生自 `Base`）的 SFINAE 条件「`tag_value<_Up>::type*` 可隐式转换为 `Base*`」是实现约束；旧写法把「通过」类型设为指针并配默认实参 `= 0`，于是调用方可显式提供第二实参把默认实参喂满，从而绕开该约束：
  - `tag<Base> t(tag<Derived>(d), 0);`（C++14/C++98 均编译通过；C++14 参照 `Base&& r(std::move(d), 0)` 无匹配）
  - `tag<Base> t(tag<Derived>(d), {});`（C++14 编译通过；C++14 参照无匹配；C++98 无 `{}` 语法）
  - `tag<Base> t(tag<Derived>(d), nullptr);`（C++14 编译通过；C++14 参照无匹配）
  这是 C++14 档可观察的**约束逃逸**（默认实参不构成第二形参，多出的实参在 C++14 参照与 GCC 6.4 下均应被拒绝），按 1.1.9 P0 定义判 **P0**（不是诊断噪声：越权实参被静默接受）。
- 影响面：仅 `tag` 转换构造；`tag` 值构造/拷贝、`rvalue` 构造、`move`/`fwd`/`swap`/`exchange` 均不受影响；`is_constructible`/`is_convertible`/`is_nothrow_constructible` 对合法路径与 std 同值（cxx14 `static_assert` 矩阵与既有 1.1.7/1.1.8 测试保持通过）。
- 修复：新增 `move_detail::__tag_ctor_pass`（`move.hpp:119-125`）：空类、private 默认构造、public 拷贝构造 `CXX14_DETAIL_NOEXCEPT`（AppleClang 17 严格 C++98 要求按值传递默认实参的临时量具有可访问拷贝构造）、`template<typename> friend class ::cxx14::tag;`；转换构造改为
  `tag(const tag<_Up>&, typename move_detail::enable_if<... , move_detail::__tag_ctor_pass>::type = move_detail::__tag_ctor_pass()) CXX14_DETAIL_NOEXCEPT`（`:480-487`）。
  合法单参调用由私有默认实参 `__tag_ctor_pass()` 填充（在友元 `tag<...>` 上下文构造，空类复制省略无运行期开销）；`0`/整数不能转换为空类、重载不可行；`{}` 需要可访问默认构造、`nullptr` 无转换，均被拒；约束不满足时 `enable_if<false, ...>::type` 仍缺失，在模板实参替换阶段 SFINAE 掉。AppleClang 17 三机复验（2026-12-23）发现 C++98 对按值默认实参临时量的拷贝构造可访问性要求，已将拷贝构造改为 public；负向 #18–#21 仍全拒，本机 g++/clang++ move 负向 21/21、全量 ctest 491/491 通过。
- 基线/修复后探针（`-std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -pthread`，g++ 15.2.0 / clang++ 22.1.2；before = `git show HEAD:include/cxx14/move/move.hpp` 逐字副本 1343 行）：

| 探针（`$B/probe-move2/`） | before g++ | before clang++ | after g++ | after clang++ |
|---|---|---|---|---|
| `valid.cpp`（合法单参转换） | rc=0 | rc=0 | rc=0 | rc=0 |
| `bad_extra.cpp`（`(td, 0)`） | **rc=0** | **rc=0** | rc=1 `no matching function for call to ‘cxx14::tag<Base>::tag(cxx14::tag<Derived>, int)’` | rc=1 `no matching constructor for initialization of 'cxx14::tag<Base>'`（`not viable: no known conversion from 'int' to 'typename move_detail::enable_if<...`） |
| `bad_brace.cpp`（`(td, {})`） | **rc=0** | **rc=0** | rc=1 `‘cxx14::move_detail::__tag_ctor_pass::__tag_ctor_pass()’ is private within this context`（`move.hpp:122`） | rc=1 `calling a private constructor of class 'cxx14::move_detail::__tag_ctor_pass'` |
| `bad_nullptr.cpp`（`(td, nullptr)`） | **rc=0** | **rc=0** | rc=1 `no matching function for call to ‘cxx14::tag<Base>::tag(cxx14::tag<Derived>, std::nullptr_t)’` | rc=1 `no matching constructor ... not viable: no known conversion from 'std::nullptr_t' ...` |
| `bad_other_arg.cpp`（`(to, 0)` 非派生） | rc=1 | rc=1 | rc=1 | rc=1 |
| `bad_other.cpp`（`(to)` 非派生，双括号） | rc=1 `no matching function ... tag<Other>` | rc=1 `no matching constructor` | rc=1 同 before | rc=1 同 before |
| C++98 `bad_extra.cpp`（`(td, 0)`） | **rc=0** | **rc=0** | rc=1 | rc=1 |

- C++14 参照探针（`$B/probe-move/tag_extra_arg_std.cpp`，`Base&& r1(std::move(d), 0);`）：g++ rc=1 `expression list treated as compound expression in initializer [-fpermissive]`；clang++ rc=1 `reference cannot be initialized with multiple values`（即 C++14 无第二形参可匹配；本库修复后拒绝面与之一致）。
- 修复 diff：`include/cxx14/move/move.hpp` 仅两处 hunk（P0 注释/空类 + 转换构造默认实参），`git diff --stat` = `22 +++++++++++++++++++++-` → 净 +21/−1，1343→1363 行；无其它库文件改动（`include/cxx14/detail/**` 0 改动）。既有 1.1.8 对齐/TLS 结论不回退（本轮无 align/TLS 相关改动，相关测试全过）。

## 4. 测试变更

| 文件 | 行数 | 内容 |
|---|---|---|
| `tests/unit/move/move_linkage_shared.hpp`（新） | 107 | `namespace move_linkage_test`：共享类型 `link_base`/`link_derived`/`link_other`、`movable`/`counters` 别名；10 个函数指针 typedef；`tu2_*` 声明（取址/计数/转换/载体/swap/exchange 操作） |
| `tests/unit/move/move_linkage_odr_test_tu2.cpp`（新） | 131 | 辅助 TU：定义 `tu2_*` 导出、在第二 TU 实例化 inline 函数与模板 |
| `tests/unit/move/move_linkage_odr_test.cpp`（新） | 217 | 4 TEST / 58 gtest 断言（34 `EXPECT_EQ`、22 `EXPECT_TRUE`、2 `EXPECT_FALSE`）；TEST 行 72/116/143/174；标记 `// CONTRACT: move:B2`@70、`move:B1`@141 |
| `tests/cxx14/move/move_cxx14_link_odr_test_tu2.cpp`（新） | 131 | 辅助 TU（C++14 档，内容与 unit 对应） |
| `tests/cxx14/move/move_cxx14_link_odr_test.cpp`（新） | 301 | 5 TEST / 25 `static_assert` / 52 gtest 断言（26 `EXPECT_EQ`、24 `EXPECT_TRUE`、2 `EXPECT_FALSE`）；TEST 行 158/190/210/239/254；标记 `move:B1`@75、`move:B3`@132、`move:B2`@156 |
| `tests/negative/move/neg_move_tag_convert_extra_arg.cpp`（新） | 32 | `NEG-STD: c++14`；`tag<base> t(td, 0);`（NEG-LINE 29）；`NEG-EXPECT: no matching function|no matching constructor|no known conversion|cannot convert` |
| `tests/negative/move/neg_move_tag_convert_brace_arg.cpp`（新） | 32 | `NEG-STD: c++14`；`tag<base> t(td, {});`（NEG-LINE 29）；`NEG-EXPECT: private|no matching function|no matching constructor|no known conversion|cannot convert` |
| `tests/negative/move/neg_move_tag_convert_not_convertible.cpp`（新） | 31 | `NEG-STD: c++14`；`tag<base> t(to);`（NEG-LINE 28）；`NEG-EXPECT` 同上（无 private） |
| `tests/negative/move/neg_move_tag_convert_nullptr_arg.cpp`（新） | 33 | `NEG-STD: c++14`；`tag<base> t(td, static_cast<std::nullptr_t>(0));`（NEG-LINE 30）；`NEG-EXPECT` 同 extra |

- unit TEST：`InlineFunctionsAndTemplateInstantiationsShareAddresses`（inline/模板实例化跨 TU 同址+行为）、`FunctionLocalSingletonStateIsSharedAcrossTUs`（函数局部静态唯一性）、`TagConversionBindsSameBaseSubobjectAcrossTUs`（转换绑定同一基类子对象、源被搬空）、`CarrierSwapAndExchangeAcrossTUs`（载体/`swap`/`exchange` 跨 TU）。
- cxx14 TEST：`InlineFunctionsAndTemplateAddressesMatchAcrossTUs`、`TagConversionRuntimeAndStdParity`（tag 转换/切片/回调运行时与 std 对照）、`ValidConversionPathsAndCarrierSlicing`、`NothrowTraitAndNoexceptStateAcrossTUs`、`CarrierSwapExchangeAndSingletonAcrossTUs`；25 个 `static_assert` 覆盖 `is_constructible`/`is_convertible`/`is_nothrow_constructible`、`move_traits` 默认/nothrow 位、`swap`/`exchange` 返回类型与 noexcept 面等。
- 既有测试 0 改动；负向 `tests/negative/move/` 由 17 条增至 21 条（#18–#21 为本轮新增，全部 `NEG-STD: c++14`）；`tests/integration/` 未改（1 TU/2 TEST 保持通过）。
- 契约 `docs/test-contract/move.md` 同步（278 行）：§0 头表计数/版本；§1.4 新增 B1–B3 边界行；§3 负向 21 条；§6 项 4/5 行号重定位 + 新增项 12；§7 勾选；文末新增 §13 本轮审查记录。新增 5 处 `// CONTRACT: move:Bn` 标记（unit 2、cxx14 3）。

## 5. B 类边界与 C 类

- **B1（§1.4）`tag` 转换构造的默认实参约束载体（P0 已修）**：C++98 无模板默认实参，改用 `move_detail::__tag_ctor_pass` 类类型默认实参（`move.hpp:119-125`、`:480-487`）；C++14 参照按 `[dcl.init.ref]`/`[over.match]` 的 `T&&` 单参面；约束不满足仍 SFINAE（负向 #18–#21 锁定）。登记 B、不判缺陷（已修 P0 后约束面与 C++14 参照一致）。
- **B2（§1.4）声明/链接/ODR 的 C++98 兼容载体（2-TU）**：C++98 无 `noexcept`/`constexpr`/inline 变量；本库以 `inline` 自由函数 + 头内模板 + 类内成员 + 用户类型函数局部静态实现；`using` 13、`friend` 1、内部默认模板实参 2；无静态数据成员/命名空间静态/类外定义；2-TU 地址与状态验证通过。登记 B。
- **B3（§1.4）`noexcept` 面与 `swap`/`exchange` 既有边界**：move 族/转换构造/`tag` 值构造均 `CXX14_DETAIL_NOEXCEPT`，与 GCC `bits/move.h:78-123` 一致；`exchange` 无 `noexcept`（与 GCC `utility:252-256` 一致）；`swap` 未做条件 `noexcept` 属 1.1.5 X-1 既有边界（`neg_swap_nocopy_nomove` 等锁定；本轮不重开）。登记 B。
- 既有表内 B 10 行沿用（#11 `move(T&)`→`tag<T>`、#14–#19 数组/cv/函数/move_if_noexcept/fwd、#22/#23 `exchange`、#32 `move_traits` 降级）；**C 类 5 行沿用**（#24 `rvalue<T&>`、#25 裸临时量/字面量、#26 `forward<T>` 任意完美转发、#27 `swap` 标量/指针、#29 `swap` const/volatile）；D 0。**TLS 0**（本模块无公开 TLS API、无内部 TLS 载体、不新增宏）。
- 1.1.8 结论保持：本模块 1.1.8 P0=0/B-2 类 4 项/属性-TLS 维度 C 类 3 项不变；1.1.9 契约表 C 行 5 项（#24–#27、#29）沿用。本轮仅声明/链接面 B1–B3 登记与 P0 修复；对齐/TLS 无新增消费点、无头文件改动。

## 6. P1/P2 与文档交接

- **P1 = 0**：无 C++98 可近似但本轮未做项。
- **P2 = 4**：①unit 2-TU 正测试（共享头 + TU2 + 4 TEST）；②cxx14 2-TU 正测试（TU2 + 5 TEST/25 static_assert）；③负向 #18–#21（4 条，`NEG-STD: c++14`）；④契约同步（§0/§1.4/§3/§6/§7/§13、5 个标记）与本报告。
- 文档交接：`docs/test-contract/move.md` 已含 §13（任务/基线/P0/P1/P2/B/C/验证/未执行）；`docs/验证/1.1.9/README.md` 索引中 move 状态仍为「待开始」——该索引不在本任务写域，交 lead 收口时更新；`docs/验证/1.1.8/move.md` 不回改（历史记录）。
- 版本/发布：1.1.9 进行中（未打 tag）；本机验证完成，三机严格验证按计划在 tag 前另行执行（§9）。

## 7. 验证与证据（真实执行）

构建环境：`/home/wpx/桌面/tmp/cxx14-119-build-w118b-8`（`TMPDIR=$B/tmp`；编译/链接/运行/门禁经 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 串行、`-j2` 以内；gtest 由 `third_party/googletest` 源码以 `-std=c++98 -O2 -pthread` 重建为 `$B/gtest/gtest-all-{gcc,clang}.o`、`gtest_main-*.o`，`GTEST_BUILD_RC=0`）。工具链：g++ 15.2.0（Ubuntu 15.2.0-16ubuntu1）、clang++ 22.1.2、cmake 4.2.3、ninja 1.13.2。

| # | 命令（摘要） | 结果 | 证据 |
|---|---|---|---|
| 1 | `bash run_move_all_strict.sh`（g++/clang++ × unit/C++14 全量，`-O2 -Wall -Wextra -Werror -pedantic-errors -pthread -Iinclude -Itests`） | unit 13 TU **117/117**、cxx14 7 TU **28/28**（每编译器），`RUN_RC=0`、0 告警，`TOTAL_OK=290 MOVE_ALL_STRICT_RC=0` | `$B/logs/all/`（每 TU compile/link/run 日志） |
| 2 | `python3 tools/run_negative_tests.py --repo . --module move --cxx g++`（clang++ 同） | **21/21 PASS**、FAIL 0（两编译器） | `$B/logs/neg_move_{gcc,clang}.log` |
| 3 | `cmake -G Ninja`（`cmake-move`）+ `ninja -j2`（move 目标）+ `ctest -R move -E algorithm -j1` | 27 目标构建 `BUILD_RC=0`/0 warning；**27/27 Passed**（100%，0.18s） | `$B/logs/{cmake_move_configure,move_build,move_cmake_build,move_ctest}.log` |
| 4 | `python3 tools/check_contract_refs.py --repo . --module move` | **5/5 PASS**：A/B 30 条、B 边界 3 条、标记 138 个（19 文件） | 终端输出（10:19 复核） |
| 5 | `python3 tools/test_purity.py --repo . --module move --gate` | **16/16 PASS**（FAIL 0） | 终端输出 |
| 6 | `python3 tools/check_test_includes.py --repo .` | **PASS**：1488 条 cxx14 include、允许 21 头、0 细粒度/detail、0 detail 测试目录 | 终端输出（10:19；并行 worker 新增测试使全仓计数动态变化，首次 1483→1488，move 0 违规） |
| 7 | `python3 tools/check_license_headers.py --repo .` | `total=1189 derived=68 self=1121 bad=0` | 终端输出（10:19；首次 1183/68/1115/0 亦 bad=0） |
| 8 | `python3 tools/layer_guard.py --repo .` | PASS（头文件 162、违规 0、悬空 0） | 终端输出 |
| 9 | `python3 tools/platform_guard.py --repo .` | 10 项、FAIL 0 | 终端输出 |
| 10 | `git diff --check` | rc=0 | 终端输出 |
| 11 | P0 基线探针（`run_before.sh` + `probe-move2/run.sh`，§3 表） | before：extra/brace/nullptr rc=0（g++/clang++）；after：rc=1 且诊断命中；`valid` 恒 rc=0；C++98 `(td,0)` before rc=0→after rc=1 | `$B/probe-move-before/`、`$B/probe-move2/` |
| 12 | 严格档链接/运行 2-TU 专门复核 | `move_linkage_odr_test`（117 内）与 `move_cxx14_link_odr_test`（28 内）两编译器 `RUN_RC=0 OK=4/5 FAILED=0`；ctest 27/27 含两条 | `$B/logs/all/`、`$B/logs/move_ctest.log` |

- 全量严格档逐 TU 结果（两编译器一致）：unit 13 个测试 TU 117 OK（含新增 link_odr 4）；cxx14 7 个测试 TU 28 OK（含新增 link_odr 5）；`TOTAL_OK=290` = (117+28)×2。负向 21 条两编译器均 PASS。
- 说明：本轮所有证据均在 09:20 OOM 重启后的新构建目录执行，未使用 `/tmp`；旧 `/tmp/cxx14-119-error-probe` 为上一任务残留、与本任务无关。期间其它 worker 的并行改动只影响全仓计数（#6/#7），不影响 move 结果（重跑保持通过）。

## 8. 跨模块登记

- 本模块未发现跨模块缺陷；`move` 为单头模块，写域仅 `include/cxx14/move/move.hpp`、`docs/test-contract/move.md`、`docs/验证/1.1.9/move.md` 及本模块测试目录。
- 全仓门禁观测：`check_test_includes` 0 条细粒度（此前 1.1.9 早期 functional 2 条 FAIL 已由相关 worker 修复）；`check_license_headers` `bad=0`（早期 atomic `bad=2` 已由相关 worker 修复；本轮中途两次采样计数因并行新增文件变动，均 `bad=0`）；`layer_guard`/`platform_guard` PASS。
- 集成验证：ctest 27/27 含 `tests/integration/xintegration_move_chain_test`、`bitset_conv_move_test`、`container_explicit_moveonly_test`、`container_seq_move_assign_empty_test`、`iterator_move_iterator_test`、`smart_ptr_ref_move_only_test`、`type_traits_cxx14_a4_move_test` 等跨模块 move 使用方，均 Passed（其它模块文件未改动）。
- 交接：`docs/验证/1.1.9/README.md` 中 move 状态「待开始」→ 需 lead 更新为已完成（索引不在本任务写域）；其余报告/契约不动。
- 无跨模块 P0/P1/P2 外溢；未触碰 `include/cxx14/detail/**`、`src/**`、`tests/CMakeLists.txt` 及其它模块文件。

## 9. 未执行声明与结论

- **未执行**：三机严格验证（centos6/win11/macos）未跑——按 1.1.9 计划，进行中版本仅本机简单编译/ctest，tag 前另行三机；ASan/valgrind/覆盖率未跑（非本任务验收项，1.1.8 已记录边界）；链接期负向（重复定义/ODR 冲突）不可由 `-c` 负向表达，改由 2-TU 正向测试覆盖（§4）；`docs/验证/1.1.9/README.md` 索引未改（非写域）；未 commit/未切分支/未 push/未远程执行。
- **已知边界**：B1–B3 与既有 B 行（#11/#14–#19/#22/#23/#32）为已登记边界，不判缺陷；C 行 #24–#27/#29 为明确不提供（负向/文档锁定）；`swap` 条件 noexcept 为 X-1 既有边界不在本轮重开；实现定义项（如平台异常载体/`alignof` 数值）按 GCC 6.4/宿主环境，未重测三机。
- **结论**：move 模块 1.1.9 **P0 = 1（已修：`move.hpp` 净 +21/−1，1343→1363 行）、P1 = 0、P2 = 4、B 边界 3 项（§1.4 B1–B3）+ 既有 B 10 行、C 类 5 项、TLS 0 项**；新增 2-TU 正测试（unit 4 TEST / cxx14 5 TEST + 25 static_assert）、负向 4 条、契约 B1–B3/21 条负向/§13、本报告已落盘；g++/clang++ 严格档、负向、ctest、契约/纯度/包含/许可/层级/平台/git diff 门禁全部通过；1.1.6/1.1.7/1.1.8 结论保持；给出本机真实执行证据，未虚构未执行项。建议 lead 收口：接受本报告并更新 `docs/验证/1.1.9/README.md` 的 move 状态。
