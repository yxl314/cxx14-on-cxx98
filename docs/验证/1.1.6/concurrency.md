# 1.1.6 concurrency 审计与整改报告（constexpr / auto / 返回类型）

| 项 | 内容 |
|---|---|
| 版本/属性族 | 1.1.6（constexpr / auto / 返回类型） |
| 模块 | concurrency（公开头 6 个合计 8140 行：concurrency.hpp 54、condition_variable.hpp 547、future.hpp 4833、mutex.hpp 1541、shared_mutex.hpp 475、thread.hpp 690；本轮改 3 个公开头合计 +70/−30（含跨平台预验证线程 `future.hpp` 注释 +2/−0）、task-130 授权改平台层 4 个头 +35/−0、`docs/test-contract/concurrency.md`（+78/−7，409 行）、新增 C++14 测试 TU（642 行，当前树实测）与本报告） |
| 任务 | `task-119`（1.1.6 concurrency 审查与修复）、`task-130`（B #31 收口：C++14 `mutex()`/`once_flag()` 静态初始化改造）；owner 均为 worker-4（1.1.6 审查线程池） |
| 参考 | **oracle 统一口径（task-159）：本地 GCC 6.4 参考源码（`third_party/gcc-6.4/include/c++/6/`）是唯一统一基准**；宿主 `::std`（本机 libstdc++ 15，`/usr/include/c++/15/`）仅作标准强制可观察语义（返回类型、标准类型关系等）的补充对照，**不是基准**（不作枚举数值/实现定义表示 oracle）。C++14 N4140 `[thread.lock]` 30.4.2、`[thread.mutex.class]` 30.4.1.2.1、`[thread.once.onceflag]` 30.4.4.1、`[thread.condition]`、`[futures.errors]`/`[futures.async]`/`[futures.unique_future]`/`[futures.shared_future]` 30.6；载体数值/运算基准出处：`future_errc`=`future:65-71`、`launch`=`future:127-152`、`future_status`=`future:164-169`、`cv_status`=`condition_variable:62`；constexpr 站点：`future:133/139/145/151/737/765/808/851/885/924/963`、`mutex:567`、`bits/std_mutex.h:68/92/142/145/148`、`shared_mutex:212/214`（`thread`/`condition_variable` 无 constexpr 函数站点） |
| 结论 | **P0 全部修复**：`task-119` 恢复 28 处 C++14 `constexpr` 站点（锁标签 6、`cv_status` 2、`future_errc` 2、`launch` 16、`future_status` 2）并给 `launch::_enum` 增 `_all_bits = -1` 值域补位；`task-130` 按 lead 裁决把 `mutex()`/`once_flag()` 的 C++14 `constexpr` 落地（平台三后端静态初始化宏 + `concurrency_backend` `mutex_init_value`/`cond_init_value` + `mutex.hpp` `#if CXX14_TT_CXX14` 分支 + 平凡析构），全量 31 处 `CXX14_DETAIL_CONSTEXPR`（含内部 `__mutex_base()`），使 `mutex`/`once_flag` 成为 C++14 字面类型并可声明 `constexpr` 对象；B #31 由「未达/待平台改造」**收口为已解决（保留 3 项边界）**；返回类型 / `auto` 审计 0 缺陷；`task-159` 将报告/契约 oracle 口径统一为本地 GCC 6.4 唯一基准并同步当前测试实测（642 行/5 TEST/149 static_assert/`:490`）；P2：新 TU、契约计数同步、本报告 |
| 测试 | 新增 `tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`（1 TU / 5 TEST / 149 处 `static_assert`）；`tests/cxx14/concurrency/` 合计 3 TU / 24 TEST；`tests/unit/concurrency/` 18 TU / 219 TEST 未改动；`tests/regression/concurrency/` 3 TU / 11 TEST 未改动；负向 26 条未改动 |
| 验证 | g++ 15.2.0、clang++ 22.1.2（Ubuntu 26.04.1 LTS x86_64）：新 TU 5/5 PASS（两编译器 0 告警）；基线 `constexpr` 测试 145 error 红 → 修复后 5/5 绿；`mutex`/`once_flag` 专项探针基线 6 error 红 → 修复后两编译器编译+运行 rc=0；C++98/C++11/C++14 × POSIX/SINGLE **12/12** 组合编译+运行通过（modes/include/carrier 三组各 12/12）；concurrency ctest 24/24 PASS（18 unit + 3 regression + 3 cxx14）；负向 26/26 PASS；契约/purity/include/license/layout/platform/api 门禁全 PASS（§6） |

> 说明：本机为 Ubuntu 26.04.1 LTS x86_64（g++ 15.2.0 / clang++ 22.1.2；`uname -srm` = `Linux 7.0.0-31-generic x86_64`）；GCC 6.4 仅作仓库内只读源码对照（`third_party/gcc-6.4/`），未在本机编译运行；**本地 GCC 6.4 参考源码是唯一统一基准**（task-159）。**Win32 后端**已由三机矩阵在 win11 MSVC x64/x86 真机 ctest 验证（`concurrency_cxx14_constexpr_test` 5/5，`mutex()`/`once_flag()` 字面类型与运行期路径均通过）；POSIX 与 SINGLE 已在本机实测。**跨平台预验证状态（macOS/win/centos）**：已在 1.1.6 三机矩阵完成（见 `docs/验证/1.1.6-three-machine.md`）；本地结论仍只基于本机真实执行的命令，不把旧预验证结果作为本报告通过证据。另：约 15:00 本机 `/tmp`（tmpfs）被清理，旧 `/tmp/w4_*` 探针与 `/tmp/cxx14-116-worker4` 构建目录已不在；本报告全部证据已在持久路径 `/home/wpx/桌面/tmp/cxx14-116-worker4-probes/` 与 `/home/wpx/桌面/tmp/cxx14-116-worker4/` 重建并**重新实测**，下文只引用重建后的实测结果与日志。 |

## 1. 审计口径与范围

- 审计对象（6 个公开头，8140 行，全部通读 + `grep` 交叉核对 `constexpr`/`auto`/`->`/`enum _enum`/`struct *_t`）：
  - `include/cxx14/concurrency/mutex.hpp`（1541 行）：`mutex`/`recursive_mutex`/`timed_mutex`/`recursive_timed_mutex`、`defer_lock_t`/`try_to_lock_t`/`adopt_lock_t`、`defer_lock`/`try_to_lock`/`adopt_lock`、`lock_guard`/`unique_lock`、`once_flag`/`call_once`、`lock`/`try_lock`。
  - `include/cxx14/concurrency/condition_variable.hpp`（547 行）：`cv_status`、`condition_variable`、`condition_variable_any`、`notify_all_at_thread_exit`。
  - `include/cxx14/concurrency/future.hpp`（4833 行）：`future_errc`/`is_error_code_enum`、`future_category`/`make_error_code`/`make_error_condition`/`future_error`、`launch` + 位运算、`future_status`、`__future_base` 状态机、`__basic_future`、`future`/`shared_future`、`promise` 三形态、`packaged_task` 0..8 元、`async`。
  - `include/cxx14/concurrency/thread.hpp`（690 行）、`shared_mutex.hpp`（475 行）、`concurrency.hpp`（54 行，仅装配）：无 constexpr 站点（与 GCC 6.4 对照一致），`thread.hpp` 有 `noexcept` 宏窗口（与本轮 constexpr 无关，未动）。
  - 平台层（`task-119` 只读；`task-130` 经 lead 明确授权仅改以下 4 个文件）：`include/cxx14/detail/platform/os/{posix,win32,single}/gthread.hpp`（新增 `CXX14_GTHREAD_MUTEX_INIT`/`CXX14_GTHREAD_COND_INIT`）、`include/cxx14/detail/platform/os/concurrency_backend.hpp`（新增 `mutex_init_value()`/`cond_init_value()`）；`constexpr_spec.hpp`（`CXX14_DETAIL_CONSTEXPR`：C++14+ 展开 `constexpr`，C++98/C++11 为空；经 `platform.hpp` 带入，未新增 include）。
  - 测试与契约：`docs/test-contract/concurrency.md`（399 行，31 行契约：A16/B13/C2/D0）；`tests/unit/concurrency/`（18 TU/219 TEST）、`tests/regression/concurrency/`（3 TU/11 TEST）、`tests/cxx14/concurrency/`（3 TU/24 TEST，含新增 constexpr TU）、`tests/negative/concurrency/`（26 条）。
- 判定口径（1.1.6 brief）：
  - **P0**：C++14 标准要求 `constexpr`（或 GCC 6.4 参考实现本可常量求值）却缺失/被静默去掉；标准无 `constexpr` 而实现多标；`auto`/尾置返回导致公开返回类型与标准/GCC 6.4 不一致；返回类型被简化/改变但不影响 ABI/语义。
  - **P1-B**：标准无 `constexpr` 但参考实现可用、或实现依赖宿主扩展/标准档位/平台设施而无法在不越界前提下满足；需登记边界与替代。
  - **P2**：契约/报告/测试计数等文档与测试缺口。
  - 约束：不改共享平台头（**例外**：`task-130` 经 lead 裁决授权改 `detail/platform/os/{posix,win32,single}/gthread.hpp` 与 `concurrency_backend.hpp` 4 个文件；其余 `detail/platform/**`、`cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、根 README/CHANGELOG 未动）；不改 `noexcept` 语义、不删弱化已有测试、不伪造验证。

## 2. 规范清单与 API 矩阵

### 2.1 `constexpr` 面（`include/cxx14/concurrency/`，修改后行号）

| 接口（文件:行） | C++14 标准 / GCC 6.4 形式 | 当前实现 | 结论 |
|---|---|---|---|
| `defer_lock_t`/`try_to_lock_t`/`adopt_lock_t` 默认构造（`mutex.hpp:422,428,435`） | [thread.lock] 30.4.2：`constexpr defer_lock_t defer_lock { };` 等；GCC 6.4 `bits/std_mutex.h:142/145/148` 对象 constexpr（标签类型 `= default`，`:120-125`） | `explicit CXX14_DETAIL_CONSTEXPR defer_lock_t() { }`（空体，C++98 可写；triviality 维持 1.1.5 契约既有 B 边界） | **P0 已修**（task-119） |
| `defer_lock`/`try_to_lock`/`adopt_lock` 对象（`mutex.hpp:439,442,445`） | 同上，`constexpr` 对象（GCC 6.4 为 `constexpr ... {}`） | `static const CXX14_DETAIL_CONSTEXPR defer_lock_t defer_lock = defer_lock_t();` 等 | **P0 已修**（task-119） |
| `cv_status` 构造 + `operator _enum()`（`condition_variable.hpp:59-60`） | C++14 [thread.condition] `cv_status` 为 scoped enum（GCC 6.4 无 constexpr 函数；本库为 struct + `_enum` 模拟） | `CXX14_DETAIL_CONSTEXPR cv_status(_enum __e = no_timeout) ...`、`CXX14_DETAIL_CONSTEXPR operator _enum() const ...` | **P0 已修**（载体模拟，使枚举值可常量求值） |
| `future_errc` 构造 + `operator _enum()`（`future.hpp:111-112`） | C++14 [futures.errors] `enum class future_errc`；GCC 6.4 `<future>:64-79` | 同上标 `CXX14_DETAIL_CONSTEXPR` | **P0 已修**（载体模拟） |
| `launch` 构造 + `operator _enum()`（`future.hpp:217-218`） | C++14 [futures.async] `launch` 位掩码枚举；GCC 6.4 `launch` 4 个 `& | ^ ~` 为 `constexpr`（`future:133/139/145/151`），`&= |= ^=` 非 constexpr | `CXX14_DETAIL_CONSTEXPR launch(_enum __e = async)`、`CXX14_DETAIL_CONSTEXPR operator _enum() const` | **P0 已修** |
| `launch` 位运算（`future.hpp:223,229,235,241` + `_enum` 混合重载 `:263,269,275,281,294,299,304,309,314,319`） | GCC 6.4 仅 4 个 `(launch,launch)` 为 constexpr；本库因 C++98 无 enum class，额外有 10 个 `_enum` 混合重载（1.1.4 补齐，行为同 `std` 拼写） | 14 个重载全部 `inline CXX14_DETAIL_CONSTEXPR ...`；`&= |= ^=`（`:246-259`）保持非 constexpr | **P0 已修** |
| `future_status` 构造 + `operator _enum()`（`future.hpp:333-334`） | C++14 [futures.unique_future] `future_status` 为 scoped enum（GCC 6.4 无 constexpr 函数；struct 在 `:324`） | `CXX14_DETAIL_CONSTEXPR future_status(_enum __e = ready)`、`CXX14_DETAIL_CONSTEXPR operator _enum() const` | **P0 已修**（载体模拟） |
| `mutex()`（`mutex.hpp:124-130`） | [thread.mutex.class] 30.4.1.2.1：`constexpr mutex() noexcept;`；GCC 6.4 `bits/std_mutex.h:60-112` 在 `__GTHREAD_MUTEX_INIT` 下 `constexpr mutex() noexcept = default;`（`mutex:92-93`） | `#if CXX14_TT_CXX14`：`CXX14_DETAIL_CONSTEXPR mutex() CXX14_DETAIL_NOEXCEPT { }`、无显式析构（隐式平凡）；基类 `__mutex_base()` 以 `mutex_init_value()` 静态初始化 + `~__mutex_base() = default`（`:92-100`）；`#else` 保留运行期 `mutex_init`/`mutex_destroy` 路径（`:101-110`） | **P0 已修**（task-130；C++14 字面类型、可常量构造） |
| `once_flag()`（`mutex.hpp:1101-1110`） | [thread.once.onceflag] 30.4.4.1：`constexpr once_flag() noexcept;`；GCC 6.4 `mutex:567` `constexpr once_flag() noexcept = default;`（`__gthread_once_t _M_once = __GTHREAD_ONCE_INIT`） | `#if CXX14_TT_CXX14`：`CXX14_DETAIL_CONSTEXPR once_flag()` 以 `mutex_init_value()`/`cond_init_value()`/`_M_state(0)` 静态初始化 + `~once_flag() = default`；`#else` 保留运行期 init/destroy（`:1111-1124`） | **P0 已修**（task-130；C++14 字面类型、可常量构造） |
| `future()`/`shared_future()` 默认构造（`future.hpp:2504/2559`） | C++14 标准 30.6.6/30.6.7 为 `future() noexcept;`/`shared_future() noexcept;`（**未要求 constexpr**）；GCC 6.4 以 `constexpr` 提供（依赖其 `__shared_ptr` 默认构造 constexpr）；本机 `::std` 补充对照：同样因非平凡析构，`constexpr std::future<int>`/`std::shared_future<int>` 在 C++14 编译失败（实测 2 error），仅佐证标准未要求 constexpr 与非字面边界，非基准 | 不标 constexpr；`_M_state`（`shared_ptr`）与析构非平凡 | **B #31 边界（①）** |
| 其余接口（`unique_lock`/`lock_guard`/`condition_variable`/`thread`/`shared_timed_mutex`/`shared_lock`/`promise`/`packaged_task`/`async` 等） | 标准与 GCC 6.4 均非 constexpr（`shared_mutex.hpp:212/214` 仅内部 `static constexpr` 常量，非函数接口） | 未标 constexpr（未误标） | 一致（不标） |

**载体数值基准表（task-159；本地 GCC 6.4 参考源码为唯一统一基准，宿主 `::std` 仅作标准强制可观察语义的补充对照）**：

| 载体（本库位置） | 本地 GCC 6.4 基准值（唯一基准） | 本库实现值 | 宿主 `::std` 角色 |
|---|---|---|---|
| `future_errc`（`future.hpp:102-113`） | `future:65-71`：`future_already_retrieved=1`、`promise_already_satisfied=2`、`no_state=3`、`broken_promise=4` | 同左（`_enum` 1/2/3/4） | 仅标准强制可观察语义补充对照，不作数值基准 |
| `launch`（`future.hpp:200-218`、运算 `:223-322`） | `future:127-152`：`async=1`、`deferred=2`；`& | ^ ~` 为 int 位运算（`~async=-2`、`~deferred=-3`）；`&= |= ^=` 非 constexpr | 同左；`any=3` 为本库 `async\|deferred` 扩展（GCC 6.4 无 `any` 名），`~any=-4`；14 个重载常量求值 | 同上；不作表示基准（不依赖宿主 `std::launch` 的底层表示） |
| `future_status`（`future.hpp:322-334`） | `future:164-169`：`ready=0`、`timeout=1`、`deferred=2` | 同左（`_enum` 0/1/2） | 同上 |
| `cv_status`（`condition_variable.hpp:57-60`） | `condition_variable:62`：`no_timeout=0`、`timeout=1` | 同左（`__cv_detail::cv_status::_enum` 0/1） | 同上 |

`launch::_enum` 值域补位说明：C++98 无 scoped enum，`launch` 用 struct + 未命名 `enum _enum { async=1, deferred=2, any=3, _all_bits=-1 }`；GCC 6.4 `launch` 在 C++14 为 `enum class launch { async=1, deferred=2 }`（底层默认 int，`~async=-2` 良构，`future:127-131`、`:151-152`）。未命名 enum 值域按枚举值最小位宽为 `[0,3]`，`~` 的负结果在常量求值中是 UB（clang 22 报 `integer value -2 is outside the valid range of values [0, 3]`）。本轮在 `launch::_enum` 增 `_all_bits = -1`（`future.hpp:214`，附注释）把值域扩到 `[-4,3]`，使 `~` 四个重载在 g++/clang++ 常量表达式下可用；语义为 int 按位取反（`~async=-2`/`~deferred=-3`/`~any=-4`），与本地 GCC 6.4 `future:151-152` 同口径；既有枚举值（1/2/3）与运算结果不变。

跨平台口径说明（task-159）：此前 macOS 预验证（AppleClang/libc++）曾发现 libc++ 的 `std::launch` 将 `~` 掩码到 3 位（`~async=2`）、与 libstdc++ 的 int 取反不同；本库 oracle 现统一为本地 GCC 6.4 参考源码（`future:151-152` 的 int 取反），测试对 `~` 只断言本库 `-2/-3/-4` 与 `_enum` 自洽、不依赖宿主 `std::launch` 表示。该跨平台结论**待预验证**（macOS 待重跑确认；win/centos 预验证未重跑，已知原因同上）；本机未在 macOS/win/centos 复跑，不引用旧预验证作为本轮通过证据。

`mutex()`/`once_flag()` 的 C++14 分支说明（task-130）：`mutex.hpp` 用 `#if CXX14_TT_CXX14`（`platform_guard` R5+ 白名单的标准能力宏，不涉及平台身份/OS 分支）在 C++14 档切到「平台静态初始化值 + 平凡析构」，C++98/C++11 档逐字保留 1.1.5 运行期 `mutex_init`/`cond_init`/`destroy` 路径；`recursive_*`/`timed_*` 不动。静态初始化器由三平台后端提供：POSIX `PTHREAD_MUTEX_INITIALIZER`/`PTHREAD_COND_INITIALIZER`、Win32 `SRWLOCK_INIT`/`CONDITION_VARIABLE_INIT`、SINGLE `0`/`0`（与 GCC 6.4 `bits/gthr-posix.h:59/69` 同口径），后端以 `CXX14_DETAIL_CONSTEXPR mutex_init_value()`/`cond_init_value()` 在编译期返回静态初始化副本（C++98/C++11 下宏为空时退化为普通返回，仍可用于运行期 mem-init）。

### 2.2 返回类型与 `auto` 核对

- **`auto` / 尾置返回类型**：6 个头文件 0 处 `auto` 返回/变量与尾置返回（`grep -n "auto\|->"` 仅命中注释与成员指针 `->`/比较箭头；与 1.1.5 基线一致，无新增）。
- **公开返回类型**：逐项核对 `future`/`shared_future` `get()` 三形态、`share()`、`valid()`、`wait_for`/`wait_until`、`promise::get_future`、`future_error::code()`/`what()`、`future_category()`/`make_error_code()`、`launch` 位运算、`mutex`/`unique_lock`/`shared_lock`/`shared_timed_mutex`/`thread`/`condition_variable` 代表性成员，用 `decltype`/`is_same` 校验返回类型（标准强制返回类型；对照：本地 GCC 6.4 参考源码 + 本机 `::std` 补充对照，`::std` 非基准）；`decltype` 等值性辅以 GCC 6.4 参考面完整对照（见 §2.1），**无差异**（新增测试 149 处 `static_assert`，其中锁标签 21 条、cv_status 7 条、future_errc 8 条、future_status 8 条、launch 38 条、返回类型 67 条）；`future<int>::get()` → `int`、`future<int&>::get()` → `int&`、`future<void>::get()` → `void`、`shared_future<int>::get()` → `const int&`、`shared_future<int&>::get()` → `int&`、`shared_future<void>::get()` → `void`，与标准 30.6.6/30.6.7 一致（实现见 `future.hpp:2408-2447` `_Future_get_result`/`_Shared_future_get_result`）。
- 返回类型/`noexcept` 均未改变（本轮只加 `CXX14_DETAIL_CONSTEXPR` 标注、`_all_bits` 枚举值与注释，以及 task-130 的 C++14 析构平凡化分支）。

## 3. P0 判定与修复

### 3.1 A-CONCURRENCY-1.1.6-001：C++14 `constexpr` 站点被静默剥除（P0，task-119 已修复）

- **现象**：C++14 档 `-std=c++14` 下无法用常量表达式使用并发公共接口（oracle：本地 GCC 6.4 参考源码；`::std` 仅补充对照，非基准）：
  - `constexpr cxx14::defer_lock_t d;`、`constexpr auto t = cxx14::try_to_lock;` 等报 `not literal` / `no constexpr constructor`；
  - `constexpr cxx14::cv_status s = cxx14::cv_status::timeout;`、`constexpr cxx14::future_errc e = cxx14::future_errc::broken_promise;`、`constexpr cxx14::future_status fs = cxx14::future_status::ready;` 报 `not literal`；
  - `constexpr auto l = cxx14::launch::async | cxx14::launch::deferred;`、`~cxx14::launch::async`、`launch::_enum` 混合位运算均报错：`the type 'const cxx14::launch' ... is not literal`。
  - 基线：`w4_conc_probe_fixed.cpp` 对 `before/include`（`git show HEAD:` 的 3 个修改前头）+ 当前未改头编译 **rc=1，51 个 error（26 个 `not literal`）**；当前 642 行 constexpr 测试 TU 对同一基线编译 **rc=1，141 个 error（48 个 `not literal`）**（`logs/baseline_test_gxx.log`，task-159 复测），覆盖 tags/cv_status/future_errc/future_status/launch 与 `mutex`/`once_flag`。
- **根因**：1.1.5 C++98 词汇移植时删除了全部 `constexpr`，且未接 `CXX14_DETAIL_CONSTEXPR`；C++14 档 `constexpr_spec.hpp` 已把宏定义为 `constexpr`，但并发头未使用。另：C++14 `launch` 的 `~` 在 clang 上对 C++98 未命名枚举值域越界，仅加 constexpr 标注仍会失败（需同步扩值域）。
- **修复**：
  1. `mutex.hpp`：3 个锁标签默认构造、3 个标签对象标 `CXX14_DETAIL_CONSTEXPR`（+6 处）；
  2. `condition_variable.hpp`：`cv_status` 构造与 `operator _enum()`（`__cv_detail`，+2 处）；
  3. `future.hpp`：`future_errc`（+2）、`launch` 构造/转换（+2）与 14 个位运算重载（+14）、`future_status`（+2）；`launch::_enum` 增 `_all_bits = -1`；共 28 处宏标注；
  4. 不改 `noexcept`、控制流、成员布局/ABI、公开 API 形态；不新增 include（`platform.hpp` 已在三头中）。
- **修复前后可观察差异**：基线 `constexpr` 变量/`static_assert` 51 error（探针）/141 error（当前 642 行测试 TU；`not literal` 48 个）→ 修复后两编译器编译+运行 rc=0；`cxx14::launch` 的 `& | ^ ~` 与 `_enum` 混合运算常量结果按本地 GCC 6.4 `future:133-152` 的 int 位运算口径断言（`~async=-2`/`~deferred=-3`/`~any=-4`，`any=3` 为本库扩展），不依赖宿主 `std::launch` 表示（`::std` 仅补充对照，非基准）；`defer_lock`/`try_to_lock`/`adopt_lock` 可作 `constexpr` 对象并驱动 `unique_lock`；`cv_status`/`future_errc`/`future_status` 取值与 §2.1「载体数值基准表」（本地 GCC 6.4 基准）一致。
- **代表项**：`mutex.hpp:422/428/435/439/442/445`；`condition_variable.hpp:59-60`；`future.hpp:111-112/217-218/223-322/333-334`。

### 3.2 A-CONCURRENCY-1.1.6-002：`mutex()` / `once_flag()` 的 C++14 `constexpr` 平台依赖（P0，task-130 已修复）

- **标准要求**：[thread.mutex.class] `constexpr mutex() noexcept;`、[thread.once.onceflag] `constexpr once_flag() noexcept;`。GCC 6.4 在 `__GTHREAD_MUTEX_INIT`/`__GTHREAD_ONCE_INIT` 可用时以静态初始化 + 默认化/平凡析构实现（`bits/std_mutex.h:60-112`、`mutex:567`）。
- **task-119 时的基线现象**（未越界，登记 B #31 并上报 lead）：平台后端只有 `CXX14_GTHREAD_ONCE_INIT`/递归互斥静态初始化宏，**无**普通 `mutex`/`cond` 静态初始化宏；`__mutex_base` 构造/析构调用运行期 `mutex_init`/`mutex_destroy`（`:88-95`），`once_flag` 构造调用 `mutex_init`+`cond_init`、析构调用 destroy（`:1081-1093`）；因析构非平凡且 C++98 无 `= default`，C++14 档 `mutex`/`once_flag` 非字面类型。专项基线探针 `w4_b31_probe.cpp` 对 `before/include` 编译 **rc=1，6 个 error**：`static assertion failed: cxx14::mutex must be literal`、`... once_flag must be literal`、`... mutex trivial dtor`、`... once_flag trivial dtor`、`the type 'const cxx14::mutex' of 'constexpr' variable 'g_m' is not literal`、`the type 'const cxx14::once_flag' of 'constexpr' variable 'g_of' is not literal`。
- **lead 裁决（m01504）**：B #31 在 1.1.6 内做，创建 `task-130`；授权写域：三 OS gthread、`concurrency_backend.hpp`、`mutex.hpp`、`tests/cxx14/concurrency/`、concurrency 契约与报告；不碰 smart_ptr/其它模块、不 commit。设计基线由 lead 本机验证。
- **修复（task-130）**：
  1. `posix/gthread.hpp:74-75`：新增 `CXX14_GTHREAD_MUTEX_INIT`=`PTHREAD_MUTEX_INITIALIZER`、`CXX14_GTHREAD_COND_INIT`=`PTHREAD_COND_INITIALIZER`（与 `bits/gthr-posix.h:59/69` 同口径；保留 ONCE_INIT 与递归互斥函数式初始化）；
  2. `win32/gthread.hpp:101-102`：新增 `CXX14_GTHREAD_MUTEX_INIT`=`SRWLOCK_INIT`、`CXX14_GTHREAD_COND_INIT`=`CONDITION_VARIABLE_INIT`（零值静态初始化语义）；
  3. `single/gthread.hpp:78-79`：新增 `CXX14_GTHREAD_MUTEX_INIT`=`0`、`CXX14_GTHREAD_COND_INIT`=`0`；
  4. `concurrency_backend.hpp:200-212`：新增 `CXX14_DETAIL_CONSTEXPR native_mutex_type mutex_init_value()`、`CXX14_DETAIL_CONSTEXPR native_cond_type cond_init_value()`（以静态初始化宏构造返回副本；C++14 下常量表达式，C++98/C++11 下宏为空仍可普通 mem-init 调用）；
  5. `mutex.hpp`：`#if CXX14_TT_CXX14` 分支——`__mutex_base()` 以 `mutex_init_value()` 初始化（`CXX14_DETAIL_CONSTEXPR`，`:96-98`），`~__mutex_base() = default`（`:100`）；`mutex()` 标 `CXX14_DETAIL_CONSTEXPR` 并去掉显式空析构（`:124-130`，隐式平凡析构）；`once_flag()` 三成员静态初始化（`:1104-1108`）且 `~once_flag() = default`（`:1110`）；`#else` 分支（C++98/C++11）逐字保留运行期 init/destroy（`:101-110`、`:1111-1124`）；`recursive_*`/`timed_*` 不动。
- **语义与边界**：
  - C++14 档：`std::is_literal_type<cxx14::mutex/once_flag>` 为真、`is_trivially_destructible` 为真、`noexcept(cxx14::mutex())`/`noexcept(cxx14::once_flag())` 符合标准 `noexcept` 要求，本机 `::std` 补充对照的 `noexcept(...) == noexcept(std::...)` 静态断言通过（非基准）；可声明 `constexpr cxx14::mutex`/`constexpr cxx14::once_flag` 对象；静态初始化由 OS 静态初始化器承担，不再运行期 init/destroy（与本地 GCC 6.4 的 `__GTHREAD_MUTEX_INIT` 路径同口径；pthread/SRWLOCK 静态初始化对象无需显式 destroy）。
  - C++98/C++11 档：行为/布局与改造前一致（运行期 init/destroy 路径），12 组合探针与 24 目标全量验证通过。
  - 规范门禁：业务头 `#if CXX14_TT_CXX14` 为 `platform_guard` R5+ 白名单的标准能力分支（非 OS/平台身份分支），`platform_guard --gate` 10 项 FAIL 0。
  - **未跑边界/闭环**：Win32 路径已由三机矩阵在 win11 MSVC x64/x86 真机 ctest 验证（5/5）；POSIX 与 SINGLE 已在本机 g++/clang++ 实测；macOS/win/centos 三机复测已完成，见 `docs/验证/1.1.6-three-machine.md`。
- **证据**：`w4_b31_probe.cpp` 基线 6 error → 修复后 g++/clang++ C++14 编译+运行 rc=0（`b31 probe OK`）；`w4_b31_modes.cpp` 12/12 组合 build=0 run=0 fails=0；新测试第 5 个 TEST `MutexAndOnceFlagConstexprObjectsUsableAtRuntime` 两编译器 PASS；ctest 24/24（§6）。

### 3.3 其他 P0 判定

- 返回类型/`auto`：0 缺陷（§2.2）。
- `&=`/`|=`/`^=` 复合赋值：GCC 6.4 非 constexpr（`future:155-160`），本轮保持非 constexpr，未误标。
- `thread`/`shared_mutex`/`condition_variable` 类：GCC 6.4 无 constexpr 函数站点，未误标；`shared_mutex.hpp:212/214` 的 `static constexpr unsigned` 内部常量在 C++14 档原样保留，本轮未改（不属公开 API，见 §4.2）。
- 锁标签构造函数 `noexcept`：C++14 下 `cxx14::defer_lock_t()` 等未标 noexcept（1.1.5 既有状态），本轮只加 `constexpr` 不改 `noexcept`；本机 `::std` 补充对照下标签为 `= default` 故 noexcept（非基准），该差异属 1.1.5 已登记 B 边界范畴，不在本轮 constexpr/auto/返回类型 P0 内。

## 4. P1-B 登记

### 4.1 B #31（`docs/test-contract/concurrency.md` §1 行 31、§7.5、§12；task-130 收口）

| 项 | 内容 |
|---|---|
| 标准要求 | `mutex()`/`once_flag()` 的 C++14 `constexpr` 为标准要求（[thread.mutex.class]/[thread.once.onceflag]）；锁标签、`launch` 位运算与载体数值/运算按本地 GCC 6.4 参考源码（`future:127-152`、`future:65-71`、`future:164-169`、`condition_variable:62`）；`future()`/`shared_future()` 标准不要求 constexpr |
| 实现处置 | 锁标签/`cv_status`/`future_errc`/`future_status`/`launch`（task-119）与 `mutex()`/`once_flag()`（task-130）均已恢复 C++14 `constexpr`；`future()`/`shared_future()` 不标；C++11 档 `CXX14_DETAIL_CONSTEXPR` 为空；Win32 静态初始化已由 win11 MSVC x64/x86 真机 ctest 实测 |
| 剩余边界/影响 | ① `future()`/`shared_future()` 非字面（标准不要求 constexpr；本机 `::std` 补充对照在 C++14 同样不可声明 constexpr 变量、实测 2 error，非基准）；② C++11 档不可常量求值；③ `launch::_enum` 增 `_all_bits = -1`（值域补位）；④ Win32 路径已由 win11 MSVC x64/x86 真机 ctest 实测（5/5；POSIX/SINGLE 本机实测）；⑤ macOS/win/centos 三机复测已完成（见 `docs/验证/1.1.6-three-machine.md`）；其余常量面按 GCC 6.4 基准与 §2.1「载体数值基准表」一致（`launch` 的 `~` 为本库 int 按位取反，不依赖宿主 `std::launch` 表示），`#31` 由新增 constexpr TU 与契约 #31 行锁定 |
| 证据 | `w4_b31_probe.cpp`（基线 6 error → 修复后两编译器 rc=0）、`w4_b31_modes.cpp`（12/12）、`w4_conc_probe_fixed.cpp`（基线 51 error → 修复后 rc=0）、`w4_std_boundary.cpp`（`::std` 补充对照，非基准）、`tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`（642 行/5 TEST/149 static_assert/46 EXPECT_，`:490` CONTRACT 标记，当前树实测） |
| 后续 | 三机矩阵已闭环（win11 MSVC x64/x86 实测、macOS/win/centos 复测通过）；1.1.7 不再需要平台层改造 |

- 既有 B 边界复核未改：#8 锁标签 A 维持（恢复 constexpr 后 A 语义增强）；#10 `once_flag` B、#13 `cv_status` B（`struct` 模拟 scoped enum，`int` 隐式转换仍存在）、#20 `future_errc`/`error_code` B、#22 `launch` B（C++98 无 enum class，`_enum` 重载为兼容层）、#30 成员 swap B 等均保持不变。
- 新增 `_all_bits = -1` 枚举值为 `launch::_enum` 公开面新增的常量（不改变既有枚举值/重载），是本轮唯一公开面增项；目的与边界见 §2.1「载体数值基准表」后段，已写入 B #31。

### 4.2 既有边界与参考漂移

- 本地 GCC 6.4 参考源码的 `mutex`/`once_flag` constexpr 依赖其实现特定静态初始化（`bits/std_mutex.h:60-112`、`mutex:567`），本库 `task-130` 已在 POSIX/Win32/SINGLE 后端补齐同类静态初始化设施并落地（POSIX/SINGLE 本机实测，Win32 已由 win11 MSVC x64/x86 真机 ctest 实测）；`future()`/`shared_future()` 的 constexpr 标准不要求，仍受 shared_ptr/状态机析构非平凡限制，本机 `::std` 补充对照亦不可作 constexpr 变量（非基准），维持 B 边界。
- `shared_mutex.hpp:212/214` 内部 `static constexpr unsigned` 在 C++14 档直接写 `constexpr`（非 `CXX14_DETAIL_CONSTEXPR`），为 1.1.5 前既有写法；本轮仅只读确认其不在公开 API、未被本轮改动范围覆盖（1.1.6 其他模块/平台属主可另评），不改。

## 5. P2 与测试整改

- 新增 `tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`（**642 行**，5 个 TEST，149 处 `static_assert`、46 处 `EXPECT_`；当前树实测）：
  - `ConstexprTagsDriveScopedLocks`（`:491`）：用 `c_defer_default`/`c_try_default`/`c_adopt_default`/`c_defer_copy`/`c_try_copy`/`c_adopt_copy` 真实驱动 `unique_lock`，验证锁状态变化；
  - `CarrierValuesMatchGcc64Reference`（`:532`）：`cv_status`/`future_errc`/`future_status`/`launch` 运行期取值按本地 GCC 6.4 基准逐项断言（`no_timeout=0,timeout=1`；`future_already_retrieved=1,promise_already_satisfied=2,no_state=3,broken_promise=4`；`ready=0,timeout=1,deferred=2`；`async=1,deferred=2,any=3`），`~` 只断言本库 `-2/-3/-4` 与 `_enum` 自洽、不依赖宿主 `std::launch` 表示（`::std` 仅补充对照，见 §2.1）；`&=`/`|=`/`^=` 运行期行为；
  - `FutureStatusInObservableWait`（`:566`）：`promise`/`future` 的 `wait_for(0ms)` 超时→`ready`、`get()` 取值与 `valid()` 变化（`<chrono>` 见 `:51`）；
  - `FutureErrcValuesInObservableError`（`:580`）：`make_error_code(future_errc)` 各值（1/2/3/4），以及 `promise` 未赋值析构触发 `future_error` 时 `code().value()` 与 `broken_promise` 一致、`what()` 非空；
  - `MutexAndOnceFlagConstexprObjectsUsableAtRuntime`（`:616`）：`constexpr cxx14::mutex`/`constexpr cxx14::once_flag` 对象可取址；运行期 `mutex` lock/try_lock/unlock（持锁时 `try_lock()` 为 false）与 `call_once` 两次只执行一次；
  - `// CONTRACT: concurrency:31` 位于 `:490`；测试文件通过 `test_purity` 16 项（R1–R16 全 0）、`check_test_includes`（0 detail）、`check_contract_refs`（无幽灵标记）。
- 契约同步（`docs/test-contract/concurrency.md`，**409 行，+78/−7**）：
  - 头部行数/测试计数/完成状态（mutex.hpp 1541、合计 8140；unit 18 TU/219 TEST、regression 3 TU/11 TEST、cxx14 3 TU/24 TEST；task-119 + task-130 B #31 收口 + task-159 口径/实测同步）；
  - §1 行 31 改写为 B（明确 task-130 收口 + 三后端宏/`mutex_init_value`/`cond_init_value`/`CXX14_TT_CXX14` 分支 + 5 个 TEST `ConstexprTagsDriveScopedLocks`/`CarrierValuesMatchGcc64Reference`/`FutureStatusInObservableWait`/`FutureErrcValuesInObservableError`/`MutexAndOnceFlagConstexprObjectsUsableAtRuntime` + 边界 ①②③ + Win32 编译推理（后由三机矩阵更新为 win11 实测））；
  - §7.5 改写（本地 GCC 6.4 唯一基准、平台依赖收口、POSIX/SINGLE 实测、Win32 编译推理（后由三机矩阵更新为 win11 实测）、5 TEST/149 static_assert/642 行/`:490`、探针路径、跨平台预验证（后由三机矩阵复测完成））；
  - §12.2/§12.3/§12.5 更新（测试 642 行/5 TEST/149/46、mutex 对拍 bullet、`:490` 标记、已收口项、载体数值基准）；新增 §12.6（task-159 口径/数值/当前实测/复跑证据/跨平台预验证）。
- 未修改任何既有测试（unit/regression/cxx14 旧 TU/negative 均未动），未删弱化断言。
- P2 文档事实核对：契约旧头部 7835 行/13 TU/183 TEST 已更新为实测 8140 行/18 TU/219 TEST + 3 TU/11 TEST + 3 TU/24 TEST；1.1.5 concurrency 报告实测 23/23（18 unit + 3 regression + 2 cxx14），本轮 task-119 新增 constexpr TU、task-130 追加第 5 个 TEST 后 cxx14 为 3 TU/24 TEST，unit/regression 未改动且全量 PASS（本轮 ctest 24/24）。

## 6. 验证与证据

### 6.1 环境

- 主机：Ubuntu 26.04.1 LTS x86_64（`Linux 7.0.0-31-generic x86_64`）；`g++ (Ubuntu 15.2.0-16ubuntu1) 15.2.0`；`Ubuntu clang version 22.1.2 (1ubuntu1)`（默认 libstdc++ 15）；`Python 3.14.4`。
- GCC 6.4 仅 `third_party/gcc-6.4/` 只读对照；本机未编译 GCC 6.4。
- 证据根目录（持久路径，重建并复跑）：探针与日志 `/home/wpx/桌面/tmp/cxx14-116-worker4-probes/`（`logs/` 子目录）；构建目录 `/home/wpx/桌面/tmp/cxx14-116-worker4/`。

### 6.2 基线红 → 修复绿探针（C++14）

- 基线快照：`git show HEAD:include/cxx14/concurrency/{mutex,condition_variable,future}.hpp` → `/home/wpx/桌面/tmp/cxx14-116-worker4-probes/before/include/cxx14/concurrency/`（HEAD 行数：mutex 1509、condition_variable 547、future 4825）。
- 基线命令与结果（均 rc=1）：
  - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -I.../before/include -Iinclude ... w4_conc_probe_fixed.cpp -o /dev/null` → **51 个 error（26 个 `not literal`）**，代表：`the type 'const cxx14::defer_lock_t' ... is not literal`、`const cxx14::cv_status ... is not literal`、`const cxx14::launch ... is not literal`、`static assertion failed: defer_lock_t 应为字面类型`；日志 `logs/baseline_fixed_gxx.log`。
  - 同法编译 `w4_b31_probe.cpp` 对基线 → **6 个 error**：`cxx14::mutex must be literal`、`cxx14::once_flag must be literal`、`mutex trivial dtor`、`once_flag trivial dtor`、`const cxx14::mutex ... not literal`、`const cxx14::once_flag ... not literal`；日志 `logs/baseline_b31_gxx.log`。
  - 同法编译当前 642 行 `tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp` 对基线 → **141 个 error（48 个 `not literal`）**，覆盖 tags/cv_status/future_errc/future_status/launch 与 `mutex`/`once_flag`（`before/.../mutex.hpp:104`/`:1062` 非平凡析构 note）；日志 `logs/baseline_test_gxx.log`（task-159 复测；基线快照未变，`before/` 3 文件仍为 HEAD 版本）。
- 修复后命令与结果：
  - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude w4_conc_probe_fixed.cpp` → build rc=0，运行 rc=0（`fixed probe OK`）；
  - `clang++` 同命令 → build rc=0，运行 rc=0；
  - `g++`/`clang++` C++14 `w4_b31_probe.cpp` → build rc=0，运行 rc=0（`b31 probe OK`）；
  - 宿主补充对照 `w4_std_boundary.cpp`（**非基准**）：`constexpr std::mutex`/`std::once_flag` 编译+运行 rc=0（`std boundary probe OK`）；加 `-DW4_TRY_FUTURE` 后两编译器均 **2 个 error**（`const std::future<int>`/`const std::shared_future<int>` not literal），仅佐证 `future()`/`shared_future()` 非字面边界在本机 `::std` 下同现象，不用它定义本库语义。

### 6.3 头文件多标准模式与多模式运行探针（含 SINGLE）

- 组合：g++/clang++ × C++98/C++11/C++14 × 默认 POSIX / `-DCXX14_GTHREAD_SINGLE`，均 `-O2 -Wall -Wextra -Werror -pedantic-errors`：
  - `w4_conc_include.cpp`（包含全部 6 个并发头）`-fsyntax-only`：**12/12 rc=0**（无告警）；
  - `w4_b31_modes.cpp`（`mutex` lock/unlock、`recursive_mutex`、`once_flag`+`call_once`、`condition_variable` notify、`promise`/`future`、`unique_lock` 运作）：**12/12 build=0 run=0 fails=0**（`b31 modes probe fails=0`）；
  - `w4_conc_mode_probe.cpp`（`launch`/`future_errc`/`future_status`/`cv_status`/标签运行期取值与位运算、`&=`/`|=`/`^=`）：**12/12 build=0 run=0 fails=0**（`mode probe fails=0`）。
- 说明：SINGLE 后端 `try_lock` 恒成功，故 `w4_b31_modes.cpp` 不校验持锁 `try_lock` 失败语义；该断言在 POSIX 的 `w4_b31_probe.cpp` 中验证。

### 6.4 新增 TU 严格编译与运行（两编译器）

- `tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`（当前 642 行）：
  - `g++ -std=c++14 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinclude -isystem third_party/googletest/include -fsyntax-only ...` → rc=0；
  - `clang++` 同命令 → rc=0；
  - 直接运行构建产物（task-159 重链后）：**5/5 PASS**（`[  PASSED  ] 5 tests.`；`logs/task159-run.log`）；
  - clang++ 编译并链接 `libcxx14_gtest_main.a`+`libcxx14_gtest.a`+`-lpthread` 运行：**5/5 PASS**（0 告警；`logs/task159-clang-build.log`、`logs/task159-clang-run.log`）；
  - 基线复测（task-159）：对 `before/include` 编译当前 642 行 TU → rc=1、**141 个 error（48 个 `not literal`）**（`logs/baseline_test_gxx.log`），与 §6.2 一致。

### 6.5 CMake 构建与 ctest（worker-4 自有持久目录 `/home/wpx/桌面/tmp/cxx14-116-worker4`）

- 配置：`cmake -S . -B /home/wpx/桌面/tmp/cxx14-116-worker4 -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON -DCXX14_ENABLE_CXX14_TESTS=ON` → `cxx14 tests：单元 269 个 TU，集成 17 个 TU，回归 41 个 TU，C++14 标准模式 76 个 TU`（含其他 worker 新增 TU；concurrency 占 18 unit + 3 regression + 3 cxx14 = 24 目标）。
- 构建 24 个 concurrency 目标：`ninja -C /home/wpx/桌面/tmp/cxx14-116-worker4 -j1 <24 目标>` → rc=0（`[54/54]` 全部链接完成；`-j1` 避开本机内存压力）。
- `ctest --test-dir /home/wpx/桌面/tmp/cxx14-116-worker4 -R concurrency -E atomic_concurrency -j1`：
  - `100% tests passed, 0 tests failed out of 24`（`Total Test time (real) = 4.96 sec`）；
  - 标签：`cxx14_module_concurrency` 24、`cxx14_public` 24、`cxx14_regression` 3、`cxx14_std14` 3、`cxx14_timing` 3；新目标 `cxx14_test_cxx14_concurrency_concurrency_cxx14_constexpr_test` PASS。
- task-159 复跑（当前 642 行 TU，持久目录同前）：`ninja -C /home/wpx/桌面/tmp/cxx14-116-worker4 -j1 cxx14_test_cxx14_concurrency_concurrency_cxx14_constexpr_test` → rc=0（重编 1 TU+链接，`logs/task159-rebuild.log`）；直接运行 5/5 PASS；`ctest -R '^cxx14_test_cxx14_concurrency_concurrency_cxx14_constexpr_test$'` → Passed 0.01s；`ctest --test-dir ... -R '^cxx14_test_(unit|regression|cxx14)_concurrency_'` → **24/24**，`Total Test time (real) = 4.90 sec`（`logs/task159-ctest24.log`；其中 `cxx14_std14` 0.05、`cxx14_timing` 4.49）。

### 6.6 负向与门禁

| 检查 | 命令 | 结果 |
|---|---|---|
| 负向编译失败 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --jobs 3 --module concurrency --gate` | `26 项，FAIL 0 项`；PASS |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module concurrency` | 5 项 FAIL 0；A/B 行 29 条、标记 280 个（27 文件）、无幽灵标记；PASS |
| 测试纯净 | `python3 tools/test_purity.py --repo . --module concurrency --gate` | 16 项 FAIL 0；R1..R16=0；PASS |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | 检查 1219 条 cxx14 include、允许 21 头；0 detail；PASS |
| 许可头 | `python3 tools/check_license_headers.py --repo .` | `total=935 derived=68 self=867 bad=0`；PASS |
| 布局 | `python3 tools/check_layout.py --repo .` | L6 775 个消费者文件、L7 160 个头文件；PASS |
| 平台守卫 | `python3 tools/platform_guard.py --repo . --gate` | 10 项 FAIL 0；PASS（仅列既有 `!defined(_WIN32)` 3 文件信息） |
| API 守卫 | `python3 tools/api_guard.py --repo . --gate` | PASS（违规 0，未覆盖平台规则 0，查询错误 0） |
| 空白/差异卫生 | `git diff --check` | rc=0 |

task-159（仅文档改动后）复跑：`test_purity` 16 项 FAIL 0、`check_test_includes` PASS（1219/21）、`check_contract_refs --module concurrency` 5 项 FAIL 0（A/B 行 29 条、标记 280 个/27 文件）、`git diff --check` rc=0；仓库级门禁（license/layout/platform/api）未因文档改动回退（上表值为 15:48 复跑实测）。

### 6.7 变更与差异

- `git diff --numstat`（本轮 worker-4 改动，相对 HEAD；截至 task-159 收尾）：
  - `include/cxx14/concurrency/condition_variable.hpp +2/−2`、`future.hpp +29/−21`、`mutex.hpp +39/−7`（合计 +70/−30；其中 task-119 +35/−29、task-130 +33/−1、跨平台预验证线程 `future.hpp` 注释 +2/−0）；
  - `include/cxx14/detail/platform/os/concurrency_backend.hpp +17/−0`、`posix/gthread.hpp +8/−0`、`single/gthread.hpp +3/−0`、`win32/gthread.hpp +7/−0`（合计 +35/−0；task-130 授权改动）；
  - `docs/test-contract/concurrency.md +78/−7`（409 行）；
  - 新增未跟踪：`tests/cxx14/concurrency/concurrency_cxx14_constexpr_test.cpp`（642 行）、`docs/验证/1.1.6/concurrency.md`（本报告）。
- 未改：`include/cxx14/detail/platform/**` 除上述 4 文件外的部分、`include/cxx14/cxx14.hpp`、`version.hpp`、`tests/CMakeLists.txt`、根 README/CHANGELOG、其他模块文件；未 git commit/切分支。
- 本轮仅新增 1 个测试文件，未运行全量 `build-1.1.6`；所有验证在自有路径完成（探针 `桌面/tmp/cxx14-116-worker4-probes`、构建 `桌面/tmp/cxx14-116-worker4`）。task-159 只改 `docs/验证/1.1.6/concurrency.md` 与 `docs/test-contract/concurrency.md` 两个文档（+78/−7 中的全部文档差异；代码/测试 0 改动）；工作区并存的 `chrono`/`bitset` 文档与 `chrono`/`concurrency` 测试、`future.hpp` 注释更新由 lead/跨平台预验证线程完成，本 worker 已在 task-148/task-159 复核中纳入实测。

## 7. 跨模块、风险与交接

1. **共享平台层（B #31 收口）**：`task-130` 已在 `include/cxx14/detail/platform/os/{posix,win32,single}/gthread.hpp` 与 `concurrency_backend.hpp` 增加普通 `mutex`/`cond` 静态初始化宏与 `*_init_value()` 工厂，并让 `mutex`/`once_flag` 在 C++14 档走静态初始化 + 平凡析构。POSIX 与 SINGLE 已在本机实测；**Win32 路径已由三机矩阵在 win11 MSVC x64/x86 真机 ctest 实测（5/5）**（此前仅编译推理，三机后已闭环）。若其他模块（如 `shared_mutex`/`condition_variable_any`/`thread`）后续要求类似 C++14 平凡/字面改造，可复用本次后端口径，但本轮未改其公开 API。
2. **`future()`/`shared_future()` constexpr**：标准不要求；本机 `::std` 补充对照在 C++14 同样因非平凡析构不能声明 `constexpr` 变量（实测 2 error，非基准）；`future`/`shared_future` 析构非平凡，不标，保持 B 边界。
3. **`launch::_enum` 新增 `_all_bits = -1`**：公开枚举值面增项（仅用于值域），对其他模块无影响；已登记 B #31。若后续允许 C++11 档不同的 enum 表示，可收回该补位。
4. **C++11 档**：`CXX14_DETAIL_CONSTEXPR` 为空（1.1.6 全局设计），常量求值不可承诺；C++98/C++11 编译与运行语义零变化（12 组合探针 + 24 目标验证）。
5. **契约计数**：concurrency 契约头部 1.1.5 遗留的 7835 行/13 TU/183 TEST 已按实测更新为 8140 行/18 TU/219 TEST + 3 TU/11 TEST + 3 TU/24 TEST；其他模块若有同类 stale 计数由对应 worker/lead 统一同步（`task-124` 等不在本 worker 写域）。
6. **1.1.7 交接**：B #31 在 1.1.6 已收口，Win32 实机矩阵已由 win11 MSVC x64/x86 复测闭环；`thread`/`shared_mutex` 的 `static constexpr` 内部常量与 `noexcept` 宏窗口保持 1.1.5 状态，无新增风险。
7. **证据路径提醒（lead）**：约 15:00 `/tmp`（tmpfs）被清理，旧 `/tmp/w4_*` 与 `/tmp/cxx14-116-worker4` 已不在；本报告证据均已在 `桌面/tmp/cxx14-116-worker4-probes/` 与 `桌面/tmp/cxx14-116-worker4/` 重建复跑。若其他 worker 报告仍引用 `/tmp/...` 证据路径，建议统一改为持久路径或在 lead 侧复跑确认。
8. **跨平台预验证状态（task-159）**：macOS/win/centos 预验证本轮**未重跑**，统一记「待预验证/已知原因」（已知原因：macOS 旧预验证曾暴露 libc++ `std::launch` 的 `~` 掩码差异，现 oracle 统一为本地 GCC 6.4 参考源码 `future:151-152` 的 int 按位取反，测试不再依赖宿主 `std::launch` 表示，待 macOS 重跑确认；win/centos 矩阵未重跑）。本报告不引用旧预验证结果作为本轮通过证据，也不声称 macOS/win/centos 已通过。

## 8. 整改历史

- 2026-12-21，worker-4：1.1.6 constexpr/auto/返回类型轮（`task-119`）。只读审计 6 个公开头（8106 行）→ 确认 `CXX14_DETAIL_CONSTEXPR` 在并发头 0 处使用、`launch`/标签/载体均不可常量求值 → 修改 `mutex.hpp`/`condition_variable.hpp`/`future.hpp`（28 处 constexpr 标注 + `launch::_enum::_all_bits`）→ 新增 `concurrency_cxx14_constexpr_test.cpp`（4 TEST/147 static_assert）→ 契约 #31/§7.5/§12 与计数同步 → 基线红→绿探针、6 组合多模式、24/24 ctest、26/26 负向、8 项门禁全 PASS → 登记 B #31 并上报 lead（`mutex`/`once_flag` 平台依赖未达）。
- 2026-12-21，worker-4：`task-130`（lead 裁决 B #31 在 1.1.6 内收口）。三 OS gthread 增 `CXX14_GTHREAD_MUTEX_INIT`/`CXX14_GTHREAD_COND_INIT`，`concurrency_backend.hpp` 增 `mutex_init_value()`/`cond_init_value()`，`mutex.hpp` 增 `#if CXX14_TT_CXX14` 静态初始化 + 平凡析构分支（C++98/C++11 运行期路径保留）→ 测试追加第 5 个 TEST（635 行；task-148 复核时因并发断言更新为 638 行/5 TEST/149 static_assert）→ 契约 §1 行 31、§7.5、§12.2/§12.3/§12.5 与计数同步（399 行）→ 报告更新（本节；§2/§3/§4/§6/§7）→ `/tmp` 清理后于持久路径重建探针与构建并复跑：基线 145 error/51 error/6 error 红（当时 635 行 TU；当前 642 行 TU 复测 141 error）→ 修复后新 TU 5/5（g++/clang++）、b31 探针两编译器 rc=0、12/12 多模式、ctest 24/24、负向 26/26、门禁全 PASS；Win32 实机矩阵已由 lead 三机矩阵复测（win11 MSVC x64/x86，5/5）。
- 2026-12-21，worker-4（task-148 收尾复核）：同步跨平台预验证线程的并发更新——`future.hpp` 仅注释 +2 行（`~` 语义为 int 按位取反、libc++ 掩码到 3 位、测试不跨 stdlib 对拍），`concurrency_cxx14_constexpr_test.cpp` 的 `~` 断言改为本库 `-2/-3/-4` 与 `_enum` 自洽（635→638 行，5 TEST；static_assert 共 149 处，并发断言更新前后数量不变）；更新本报告/契约计数与行号（公开头 8140 行、`future.hpp` 4833、3 公开头 +70/−30、`_all_bits` `:214`、CONTRACT `:490`、`launch` `:217-218`/`:223-322`、`future_status` `:333-334`、`future()`/`shared_future()` `:2504`/`:2559`、`get()` 适配 `:2408-2447`、`mutex`/`once_flag` `#else` 分支 `:101-110`/`:1111-1124`），契约当时为 +66/−5/399 行（当前见下条）；在持久构建 `/home/wpx/桌面/tmp/cxx14-116-worker4` 重链并复跑三模块 58/58 PASS（chrono 18、bitset 16、concurrency 24；含并发更新后的 chrono/concurrency TU），`clang++` 严格编译+运行 concurrency 新 TU 5/5 与 chrono 新 TU 5/5，三模块 purity/contract/negative 与 repo-wide 门禁保持 PASS；`docs/验证/1.1.6/chrono.md` 同步 474 行与测试行号。
- 2026-12-21，worker-4（`task-159`，lead 派发）：按「本地 GCC 6.4 参考源码为唯一基准」统一本报告与 `docs/test-contract/concurrency.md` 的 oracle 口径——删除/改写「宿主 `::std` 枚举值对拍」「libc++ 掩码差异」「`~` 跨 stdlib 差异」表述，改为 GCC 6.4 出处（`future:65-71`、`future:127-152`、`future:164-169`、`condition_variable:62`）与数值基准表（`launch` `async=1`/`deferred=2`、`any=3` 本库扩展、`~` int 取反 `-2/-3/-4`；`future_errc` 1/2/3/4；`future_status` 0/1/2；`cv_status` 0/1），宿主 `::std` 降为「标准强制可观察语义的补充对照（非基准）」；按当前树实测同步（测试 **642 行**/5 TEST/149 `static_assert`/46 `EXPECT_`/CONTRACT `:490`/`#include <chrono>` `:51`/TEST 行号 491/532/566/580/616、`CarrierValuesMatchGcc64Reference`、契约 **409 行/+78/−7**、`_all_bits` `:214`、`future()`/`shared_future()` `:2504`/`:2559`、`launch` `:217-218`/`:223-322`、`future_status` `:333-334`、`launch` 位运算 `:223-322`）；同步修改 `future_status` 取值基准（`ready=0,timeout=1,deferred=2`，按 GCC 6.4 `future:164-169`）与 `future_errc` 基准（1/2/3/4，按 `future:65-71`）；macOS/win/centos 预验证统一记「待预验证/已知原因」，不引用旧结果；复跑：当前 642 行 TU 重链 rc=0、直接运行 5/5、ctest 单目标 PASS、ctest 24/24（real 4.90s）、clang++ 严格编译+链接+运行 5/5、purity 16 项 FAIL 0、includes PASS、contract 5 项 FAIL 0、`git diff --check` rc=0；基线复测当前 642 行 TU → 141 error（48 not literal）。本轮仅改 2 个文档，未改代码/测试。
