# umbrella / version —— 1.1.5 第一轮属性验证（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.5 第一轮（属性族：**noexcept / throw / 异常规范**） |
| 模块 | `umbrella/version`：`include/cxx14/cxx14.hpp`（伞头，52 行，20 个 include，0 声明）+ `include/cxx14/version.hpp`（8 个 `#define`，其中 1 个守卫 + 7 个版本对象宏，+ 1 个自由函数声明 `smart_ptr_module_version()`）+ `src/libs.cpp`（版本函数实现）；另审平台层 `detail/platform/**`（53 处 `throw()`：`abi/itanium.hpp` 21、`select/exception_ops.hpp` 20、`abi/msvc.hpp` 11、`support/addressof.hpp` 1）及经伞头聚合导出的 `error` 模块异常规范面（`exception_ptr`/`nested_exception` 族，归 error） |
| worktree / 分支 | `/home/honor/桌面/tmp/cxx14-115-worktrees/umbrella-version` / `ver115/umbrella-version` |
| 基线 | `84acc17ae`（1.1.4 合并提交；`ver115/integration` 同点） |
| C++14 参考 | C++14 标准条款（[except.spec]、[exception.ptr]、[thread.thread.member]、[thread.condvar]、[future]）；GCC 6.4 原文（`third_party/gcc-6.4/include/c++/6/{bits/exception_ptr.h,bits/stl_mutex.h,cxxabi.h}` + `src/eh_ptr.cc`）；本机 std oracle `g++ 13.3.0 -std=c++14` 与 `clang++ 18.1.3 -std=c++14` |
| 被测侧 | g++ 13.3.0 / clang++ 18.1.3：`-std=c++98 -Wall -Wextra -Werror -pedantic` 严格档；`-std=c++14` 对拍档（伞头可编译，探针实测通过） |
| 审计维度 | ① 平台层 53 处 `throw()` 是否有可抛调用/是否与 GCC 6.4 运行库原型对齐；② 伞头聚合导出面（`exception_ptr` 族、`thread`/`condition_variable`/`atomic` 等代表点）的 `throw()`/无规范/条件 noexcept 对照；③ 关键字宏窗口（`noexcept`/`constexpr`）是否平衡、是否泄漏用户宏；④ 伞头/版本头自有面（0 类、0 异常规范声明；版本函数）；⑤ `-fno-exceptions` 与 MSVC 边界登记 |
| 结论 | **本模块自有面与平台层 P0 = 0**：53 处 `throw()` 全部只做 ABI 运行时原语/纯指针运算/宿主运行库转发，无一调用用户代码、分配器、回调或可抛 `T` 操作；可抛入口（`rethrow_exception`、`throw_with_nested`、`__cxa_rethrow_primary_exception` 等）均**未**标 `throw()`，运行期探针与新增 4 TEST 证实按声明传播；`chrono`/`ratio`/`thread` 三处关键字宏窗口成对 push/pop，窗口内无 include，用户宏前后一致（探针 failures=0）；34 项 C++14 `noexcept` 对拍仅 2 项信息性差异（`std::swap(ep,ep)` 通用 swap 非契约面；`cv.wait` 本机 g++13 std 与 GCC 6.4 规范漂移，见 §7）。**P1/B = 5；P2 = 3（含新增 4 TEST）；源码 0 改动**（`version.hpp`/`cxx14.hpp`/`src/**`/`CMakeLists.txt` 归 lead，只审计）。跨模块观察 4 项见 §7 |
| 测试 | 新增 `tests/unit/cxx14/umbrella_exception_spec_test.cpp`（4 TEST，纯 C++98，纯公开头，GLOB 自动注册，无需改 CMake） |
| 结果 | 新增 TU 严格编译 + **4/4 PASS**（g++ 13.3.0 `-std=c++98 -Wall -Wextra -Werror -pedantic`）；探针：34 项 `noexcept` 对拍 0 failures/2 DIFF、宏窗口 0 failures、ABI 运行期 0 failures、C++98/C++14 严格伞头 TU 双编译器 PASS；门禁：`test_purity --gate` PASS（8 项 0 FAIL）、`check_test_includes` PASS（1049 include/0 细粒度）、`platform_guard --gate` PASS（10 项 0 FAIL）、`layer_guard --gate` PASS（158 头/570 边/0 违规）、`check_contract_refs` PASS（23 项 0 FAIL/2857 标记 231 文件）、`check_license_headers` PASS（853 文件 bad=0）。**未跑全量 ctest**（定向验证；全量由 lead 合并集成后跑） |
| 探针 | `/home/honor/桌面/tmp/cxx14-115-probes/umbrella-version/`：`noexcept_static_probe.cpp`、`public_noexcept_probe.cpp`（34 项）、`macro_window_probe.cpp`、`abi_runtime_probe.cpp`、`umbrella_strict_tu.cpp`（C++98/C++14）、`std_swap_probe.cpp`、`spec_type_probe.cpp`/`spec_type_neg.cpp`（C++98 `throw()` 类型可测性观察）；各 `*_g++.log` / `*_clang++.log` 与 `gates/*.log` |

## 1. 审计口径

- **P 级定义（`接口属性审查范围.md` §3.3 / `docs/1.1.5计划书.md` §4）**
  - **P0**：错误异常规范导致可观察语义错误或 terminate 风险——`throw()` 函数体可抛（C++14 应传播）；条件 `noexcept` 被无条件 `throw()`；C++14 无条件 `noexcept` 缺失导致 `is_nothrow_*` 误判；trait 声称 nothrow 但操作可抛；析构/move/swap/allocator 关键路径异常规范错误；C++14 合法用法因异常规范冲突编译失败或运行 terminate。
  - **P1 / B**：C++98 无法精确表达的条件 `noexcept`、旧编译器 `__has_nothrow_*` 近似、动态异常规范差异、`noexcept` 运算符不存在等；登记限制、影响与风险。
  - **P2**：测试/契约/文档缺口；可补的 C++14 对拍用例；注释与报告措辞。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记近似边界；C = 不提供；N/A = 该维度无对象。
- **四类异常规范（§3.1）**：① 无条件 `noexcept` → C++98 `throw()`；② 条件 `noexcept(expr)` → C++98 默认不写规范、登记 B（禁止无条件 `throw()`）；③ 可抛 → 不写 `throw()`；④ 动态 `throw(T...)` → 本库不新增，空 `throw()` 按 ①② 处理。
- **本模块自有面**：`cxx14.hpp` 纯聚合（20 include、0 声明）；`version.hpp` 仅版本宏 + 1 个自由函数；`src/libs.cpp` 仅返回字面量。⇒ 自有面不存在类/析构/move/trait 异常规范；可审计的是「平台层 `throw()` 正确性」「聚合导出面异常规范一致性」「版本函数规范」。
- **三轨证据**：声明级（grep 清单 + GCC 6.4 原文对照）→ 编译级（C++14 `noexcept(expr)` 对拍、C++98 `throw()` 类型可测性、关键字宏窗口、C++98/C++14 严格 TU、ABI 运行期探针）→ 测试级（新增 4 TEST + 6 项门禁）。

## 2. 平台层异常规范清单与对照（53 处 `throw()`）

### 2.1 原语清单

| 文件 | `throw()` 数 | 行号 | 内容 | 对照 | 判定 |
|---|---|---|---|---|---|
| `detail/platform/abi/itanium.hpp` | 21 | 98,101,111,116,117,125,280,286,295,301,310,457,466,480,492,500,515,523,530,537,596 | ① `__cxa_allocate/free_exception`、`__cxa_get_globals`（`__attribute__((__const__))`）、`__cxa_increment/decrement_exception_refcount`、`__cxa_current_primary_exception`（98–125）；② 纯指针/布局运算 `__get_object_from_ambiguous_exception`、`__wrapped`、type_info 取址（280–310）；③ 9 个 `exception_ptr_abi_*` 原语（457–596） | GCC 6.4 `cxxabi.h:606-617` 为 `_GLIBCXX_NOTHROW` / `__attribute__((__const__))`；libc++abi 对应声明 `_NOEXCEPT`；`__cxa_throw`（106）与 `__cxa_rethrow_primary_exception`（121）**无** `throw()`，对齐 `cxxabi.h:621` 与 libc++abi | **A** |
| `detail/platform/abi/msvc.hpp` | 11 | 185,268,274,281,293,304,310,317,324,331,344 | `exception_type_of(const std::exception_ptr&)`（185）+ 9 个 `exception_ptr_abi_*` 原语（268–344） | MSVC STL/EH 运行时语义静态对齐（`_CxxThrowException` 无 `throw()`、`std::exception_ptr` 成员/自由操作不抛） | **B-4**（本机不可验证） |
| `detail/platform/select/exception_ops.hpp` | 20 | 39–47,49,64,67,70,73,76,79,82,85,88,94 | 10 个自由原语声明（39–49）+ 10 个 `exception_ptr_ops<>` 转发声明（64–94）；`rethrow`（49）/`rethrow_impl`（94 附近）无规范 | 与 GCC 6.4 `bits/exception_ptr.h`（`current_exception` noexcept、成员操作 noexcept、`rethrow_exception` 无规范）一致 | **A** |
| `detail/platform/support/addressof.hpp` | 1 | 33 | `addressof(_Tp&)` 返回 `reinterpret_cast` | GCC 6.4 `__addressof` `noexcept` 语义；纯指针运算不抛 | **A** |

其它平台层目录（`compiler/**`、`os/**`、`arch/**`、`detect/**`）：**0 处 `throw()`**（`grep throw()` 仅命中上述 4 文件 + error 模块）；`os/win32/gthread.hpp:379-401` 的 `catch(...)` 仅做回滚后原样 `throw;`（不属于 `throw()` 声明面）；`abi/select.hpp` 0 处 `throw()`（`CXX14_EP_BACKEND_ID` 选择宏族）。

### 2.2 「`throw()` 内是否有可抛调用」逐类结论

- **`itanium.hpp`（A）**：21 处 `throw()` 均为 ABI 运行时原语或纯指针运算/宿主 sret 适配，不调用用户代码/分配器/回调。`exception_ptr_abi_create` 只清零布局（`__cxa_allocate_exception` 在 OOM 时返回 null 而不抛）；`copy/assign/move/destroy/swap` 只做引用计数与宿主 `exception_ptr` 操作；`current` 在无异常上下文返回空；`rethrow`（564–593）**无** `throw()`，失败路径 `::std::abort()`（GCC 6.4 同）；`type` 只读 `type_info*`。`__host_*` 转发声明（391–431）**不带** `noexcept`，但只转发宿主运行库不抛操作（macOS libc++abi 兼容路径 351–366）→ 宿主 ABI 边界（B-3）。
- **`exception_ops.hpp`（A）**：20 处声明全部为对上一行原语的 `throw()` 转发；实际函数体调用目标均为 `throw()` 或纯运算；`rethrow` 无规范。
- **`msvc.hpp`（B-4）**：`exception_type_of` 只读 `_Exception`/`_ThrowInfo`/`_CatchableTypeArray` 运行时布局；原语只做清零/拷贝/宿主操作；`rethrow`（336–341）无规范。全部依赖 MSVC EH 运行时实际行为，本机无 MSVC，仅静态核对。
- **`addressof.hpp`（A）**：单行 `reinterpret_cast`，不抛。
- **无 `throw()` 内调用可抛函数证据**：53 处 `throw()` 体内无 `new`/`malloc`（除 `__cxa_allocate_exception` 声明本身语义为不抛）、无用户比较器/谓词/回调、无 `T` 拷贝构造、无 `printf`/流/文件操作。

### 2.3 经伞头聚合导出的 error 模块异常规范面（只审计，归 error）

| 公开项 | cxx14 声明 | GCC 6.4 / C++14 参照 | 判定 |
|---|---|---|---|
| `current_exception()` | `throw()`（`error/exception.hpp:136`） | C++14 `noexcept`；GCC 6.4 `_GLIBCXX_USE_NOEXCEPT` | A |
| `make_exception_ptr(_Ex)` | `throw()`（`:408`）；体 `try{throw __ex;}catch(...){return current_exception();}` | C++14 `noexcept`；GCC 6.4 `noexcept` | A |
| `exception_ptr` 构造/拷贝/tag 构造/赋值/tag 赋值/析构/`swap`/`operator!`/`operator __safe_bool`/`operator==`/类型查询 | 全部 `throw()`（`:167-197`）；`swap` 成员 `throw()` | C++14 成员操作 `noexcept`；GCC 6.4 成员 `_GLIBCXX_USE_NOEXCEPT` | A |
| `rethrow_exception(exception_ptr)` | 无 `throw()`，`CXX14_NORETURN`（`:139`） | C++14 `[[noreturn]]` 无 `noexcept`；GCC 6.4 无 `noexcept` | A |
| 自由 `swap(exception_ptr&, exception_ptr&)` | 无 `throw()`（`:239-240`） | GCC 6.4 自由 `swap` 无 `noexcept`（`bits/exception_ptr.h`）；C++14 非成员 `swap` 无规范 | A（见 P2/§5 B-1：通用 `std::swap` 条件 noexcept 属 B） |
| `nested_exception` 构造/拷贝/赋值/虚析构/`nested_ptr()` | 全部 `throw()`（`:430-450`） | C++14 均 `noexcept`；GCC 6.4 同 | A |
| `nested_exception::rethrow_nested()` | 无 `throw()`（`:440-446`） | 可抛；C++14/GCC 6.4 无 `noexcept` | A |
| `_Nested_exception<_Ex>` 析构 | 显式 `~_Nested_exception() throw()`（`:454-473`） | C++11 起用户析构隐式 `noexcept(true)`；C++98 适配显式 `throw()` 合法 | A |
| `throw_with_nested` / `rethrow_if_nested` | 无 `throw()` / 无 `throw()`（`:492-548`） | 可抛；C++14/GCC 6.4 无 `noexcept` | A |
| `condition_variable::wait(unique_lock<mutex>&)` | `throw()`（`concurrency/condition_variable.hpp:115,233`） | **GCC 6.4 `noexcept` = A；本机 g++13 std `noexcept` = 0（规范漂移）** | A（对 GCC 6.4）/ 差异已登记 §7 |
| `thread` 空构造/`joinable`/`get_id`/`hardware_concurrency` | `throw()`（`thread.hpp:194,356,366,377,515,640`） | GCC 6.4 `noexcept` | A |
| `thread::join`/`detach`、`mutex::lock`/`unlock`、`unique_lock(mutex&)`/`unlock`、`atomic` 部分操作 | 无 `throw()` | GCC 6.4 与本地 std 均无规范（`mutex::try_lock` 则 `throw()` 对齐 GCC 6.4 `noexcept`） | A |

### 2.4 关键字宏窗口（`noexcept`/`constexpr`）

| 头 | 窗口 | 进入/退出 | 窗口内 include | 用户宏恢复 | 判定 |
|---|---|---|---|---|---|
| `chrono/chrono.hpp` | `#if CXX14_COMPILER_KNOWN` push `constexpr`/`noexcept`（89–90）→ `#undef` + `#define constexpr`（94）/`#define noexcept throw()`（95）→ 退出 pop（1264–1265） | `CXX14_COMPILER_KNOWN`（GNU/Clang/MSVC=1） | 无（include 均在 88 之前） | push/pop 成对；未知编译器分支 `#undef`（1267–1268） | **A**（未知编译器回退见 B-2） |
| `chrono/ratio.hpp` | push `constexpr`（86）→ `#define constexpr const`（89）→ pop（721）；71–73 行注释说明 | `CXX14_COMPILER_KNOWN` | 无 | push/pop 成对；未知分支 `#undef` | **A** |
| `concurrency/thread.hpp` | `#if CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA` push `noexcept`（113）→ `#define noexcept throw()`（118）→ 尾部 `#undef noexcept` + pop（679–684）；`#pragma GCC system_header`（16） | GNU/Clang=1，MSVC=0 | 无（include 102–110 在窗口前） | GNU/Clang 成对；MSVC 分支不 push，尾部 `#undef` 会删除用户 `noexcept` 宏 | **A（GNU/Clang）/ B-4（MSVC 用户宏）** |

`macro_window_probe`（g++/clang++，C++98 严格档，七关键字宏 `noexcept`/`constexpr`/`nullptr`/`final`/`alignas`/`alignof`/`static_assert` 前置定义并字符串化断言）：**failures=0**，伞头前后 before==after、窗口内按 `throw()`/`const`/`0`/空 展开，伞头后无关键字宏残留。`-dM` 差分：基线 420 宏 → 伞头后 4055（+3635，-0），无关键字宏增删（`CXX14_*` 命名空间宏除外）。

## 3. C++14 规范对照与探针证据

### 3.1 34 项公开 `noexcept(expr)` 对拍（`public_noexcept_probe.cpp`，g++/clang++ `-std=c++14`）

| 结果 | 项 |
|---|---|
| 一致（32/34） | `exception_ptr()`/拷贝/析构/成员 `swap`/`current_exception`/`rethrow_exception`（均 0）/`ep==ep`/`!ep`；`system_clock::now`/`steady_clock::now`；`thread()`/`joinable`/`join`/`detach`/`hardware_concurrency`/`get_id`/`yield`；`mutex()`/`lock`/`try_lock`/`unlock`；`condition_variable()`/`notify_one`/`notify_all`；`unique_lock(mutex&)`/`unlock`/`swap`；`atomic<int>` `load`/`store`/`fetch_add`；`smart_ptr_module_version()`（均 0） |
| 信息性 DIFF（2/34） | ① `std::swap(ep,ep)`：ours=1 vs std=0 —— **非本库契约面**（`std::swap` 是 std API）：`std::exception_ptr` 在 libstdc++ 有专属 `std::swap` 重载（无 noexcept，GCC 6.4 同），本库 `exception_ptr` 无 `std::` 重载，走 `std::swap` 泛型模板；其 `noexcept(is_nothrow_move_constructible && is_nothrow_move_assignable)` 因 C++98 无移动构造/赋值、拷贝构造/赋值均为 `throw()` 而求值为 true。对照 `std_swap_probe`：纯 std 侧 `unqualified swap=0 / std::swap=0 / member swap=1`；本库侧非限定 ADL `swap(ep,ep)` 为 0（自由 `swap` 无 `throw()`，对齐 GCC 6.4）、成员 `swap` 为 1。属 B-1 类条件 noexcept 差异，不修；② `cv.wait(unique_lock<mutex>&)`：ours=1（`throw()`，对齐 GCC 6.4 `noexcept`），本机 g++13 std=0 —— 跨模块观察 §7-1 |

### 3.2 运行期与编译期探针

| 探针 | 内容 | 结果（g++ 13.3.0 / clang++ 18.1.3） |
|---|---|---|
| `noexcept_static_probe.cpp` | `-std=c++14` 下 `static_assert` 平台原语/公开操作 `noexcept` 期望（成员 `swap`、`exception_ptr` 操作、`current_exception`、`rethrow_exception` 非 noexcept、`throw()` 与 `noexcept` 等价性） | **PASS**（exit 0，无失败输出） |
| `abi_runtime_probe.cpp` | 真实抛/捕获 `std::runtime_error("...")`、`make_exception_ptr` → `exception_ptr` 拷贝/tag 移动清源/自赋值/`swap`/类型查询/`rethrow_exception`/catch 内 `current_exception`、无异常上下文为空 | **PASS**（failures=0） |
| `macro_window_probe.cpp` | 七关键字宏 + 用户普通宏：伞头前后字符串化对比、窗口内展开展望、无残留 | **PASS**（failures=0） |
| `umbrella_strict_tu.cpp` | 仅 `#include <cxx14/cxx14.hpp>` + 调 `smart_ptr_module_version()`；C++98 严格档（`-Wall -Wextra -Werror -pedantic`）与 C++14 严格档各编一次 | **PASS**（输出 `version=cxx14::smart_ptr 1.1.4 (pure C++98, ported from GCC 6.4 libstdc++)`；C++14 档伞头可编译） |
| `spec_type_probe.cpp`/`spec_type_neg.cpp` | C++98 下 `throw()` 声明可测性：typedef 函数指针带 `throw()` 两编译器均拒；直接成员指针 `void (S::*p)() throw() = &S::a` 两编译器通过；无规范 `&S::b` 赋给带 `throw()` 指针仅 Clang 报错、GCC 接受 ⇒ **不可作跨编译器负向断言**，改用 C++14 `noexcept` 对拍 | 结论记录；探针留档不入库 |
| `-fno-exceptions` 伞头编译 | `g++ -std=c++98 -fno-exceptions -I include umbrella_strict_tu.cpp` | 两编译器均失败于 `future.hpp:92`/`mutex.hpp:1163`/`detail/container/memory.hpp` 等；**非缺陷**，`error.md:228` 仅承诺 `error/error.hpp` 单头，登记 B-5 |

## 4. P0 修复（0 项）

**本模块自有面与平台层均无 P0。** 判定依据：

1. **53 处 `throw()` 无可抛调用**：逐条对照 §2.1–2.2；无 `throw()` 体内调用用户代码/分配器/回调/可抛 `T` 操作；`rethrow`/`__cxa_throw`/`throw_with_nested`/`rethrow_if_nested`/`rethrow_nested` 等可抛入口均**未**写 `throw()`。
2. **条件 noexcept 未被无条件 `throw()`**：平台层与 error 异常面没有 C++14 条件 `noexcept(expr)` 对应 API；无条件项（`current_exception`、`make_exception_ptr`、成员析构/拷贝/赋值/swap）均按 ① 映射 `throw()`；`std::swap` 泛型条件 `noexcept` 未被误标。
3. **无条件 `noexcept` 无缺失**：34 项 `noexcept` 对拍 32 项一致，2 项差异均非无条件契约面（§3.1/§7）；`exception_ptr` 族/`nested_exception` 族、`thread` 空构造/`joinable`/`get_id`/`hardware_concurrency`、`mutex::try_lock`、`condition_variable()`/`notify_*`、`atomic` 代表操作均与 C++14/GCC 6.4 对齐。
4. **可观察行为正确**：新增 4 TEST + `abi_runtime_probe` 验证声明不抛面回环不抛、声明可抛面按具体类型/错误码/消息传播、nested_exception 内层异常保留；无 `throw()` 误标导致的 terminate。
5. **宏窗口不破坏异常规范**：`noexcept`/`constexpr` 窗口成对恢复，无泄漏；C++14/C++98 严格 TU 均通过。

> 未发现「C++14 无条件 noexcept 缺失致 `is_nothrow_*` 误判」：本模块自有面 0 类/0 trait 断言；平台层仅 detail 原语，无公开 `is_nothrow_*` trait；error 模块异常面在 `error` 模块报告审计。

## 5. P1 / B 登记（5 项）

- **B-1 条件 `noexcept(expr)` 不可表达**：C++98 无 `noexcept` 运算符与条件异常规范；本库对 C++14 条件 noexcept（通用 `std::swap`、容器/智能指针条件移动等）统一「不写规范、允许传播」。本模块自有面无此类 API；对拍差异 `std::swap(ep,ep)`（通用 swap）按 B 登记，不修。影响：C++14 下 `noexcept(conditional_expr)` 可能与 std 文本不同；C++98 无 `noexcept` 表达式可观察，仅 `is_nothrow_*` 近似口径（归各模块）。
- **B-2 `throw()` 拼写 vs C++14 `noexcept`**：单一 C++98 源码以 `throw()` 表达无条件不抛；`-std=c++14` 下二者语义等价（`noexcept(expr)` 对拍验证），但声明文本非 `noexcept`；`CXX14_COMPILER_KNOWN==0` 的未知编译器走 `#undef` 回退（宏恢复不完全，仅可能丢失用户自定义同名宏）——已登记边界，影响仅未知编译器 + 用户自带关键字宏的组合。
- **B-3 宿主 ABI 转发声明**：`itanium.hpp:391-431` 的 `__host_*` 声明不带 `noexcept`，仅转发宿主 libstdc++/libc++abi 的 `noexcept` 操作；macOS libc++abi 符号兼容路径（`itanium.hpp:351-366`，`_ZSt17rethrow_exception...`/`___cxa_rethrow_primary_exception`）亦属宿主 ABI 边界。C++98 无法表达宿主 `noexcept` 属性，且不影响本库可观察语义。
- **B-4 MSVC/win32 分支本机不可验证**：`msvc.hpp` 11 处 `throw()` 与 `exception_type_of` 的布局读取仅静态对齐 MSVC EH 运行时（`_Exception`/`_ThrowInfo`/`_CatchableTypeArray`），本机无 MSVC；MSVC 对 `throw()` 可能有 C4290 告警，而平台层头无 4290 诊断窗口（`attributes.hpp:132-138` 的诊断宏未被平台头使用，`error/exception.hpp:45` 先 include 平台层、`:63-70` 才 push/ignore）；`thread.hpp` 在 MSVC（`CXX14_COMPILER_HAS_PUSH_MACRO_PRAGMA==0`）不 push/pop 用户 `noexcept` 宏，尾部 `#undef noexcept`（679）会删除用户宏、进入窗口未先 `#undef`（118）可能在用户自带 `noexcept` 宏时触发重定义告警。风险登记，需 win11 MSVC x64/x86 严格档验证，不虚构修复。
- **B-5 `-fno-exceptions` 边界**：仅 `error/error.hpp` 承诺可编译（`error.md:228`：不抛路径可用，`__throw_*` 退化 abort，`exception_ptr`/nested 不提供）；平台层异常运行时声明、error 异常模块 try/catch、concurrency/container 的 try/throw 使伞头在 `-fno-exceptions` 不可编译——非异常规范错误，不属本模块修复面，按契约登记。

## 6. P2 与测试补充（3 项）

- **P2-1 异常规范专项测试缺口 → 已补**：新增 `tests/unit/cxx14/umbrella_exception_spec_test.cpp`（4 TEST，纯 C++98，仅含 `<gtest/gtest.h>`、`<cxx14/cxx14.hpp>` 与 `<cerrno>/<cstring>/<stdexcept>/<string>/<typeinfo>`；无 `#if`/平台宏/运行时跳过；GLOB 自动注册，不改 `tests/CMakeLists.txt`）：
  1. `ExceptionPtrNonThrowingSurfaceRoundTrips`（`cxx14:9`）：空 `exception_ptr`/`current_exception`；`make_exception_ptr(runtime_error)` 类型查询与 `typeid` 一致；拷贝/赋值/自赋值；成员 `swap` 与 ADL 自由 `swap` 往返；tag 移动构造/赋值清源后可重抛；catch 内 `current_exception` 捕获并在 catch 后恢复为空。
  2. `ThrowingOperationsPropagateAsDeclared`（`cxx14:9`）：`rethrow_exception` 保消息；空 `cxx14::thread` `join()` 抛 `cxx14::system_error` 且 `code().value()==EINVAL`；默认 `cxx14::future<int>` `valid()==false` 且 `get()` 抛 `cxx14::future_error` 且 `code()==make_error_code(future_errc::no_state)`。
  3. `NestedExceptionPreservesInnerException`（`cxx14:1`）：`throw_with_nested` → `dynamic_cast<const nested_exception*>`、`nested_ptr()!=0`、`rethrow_if_nested` 与 `nested->rethrow_nested()` 均重抛内层 `runtime_error("inner-umbrella")`。
  4. `AggregatedModulesKeepThrowContract`（`cxx14:1`）：`cxx14::vector<int>::at` 越界抛 `cxx14::out_of_range`、空 `cxx14::function<void()>` 抛 `cxx14::bad_function_call`、过期 `cxx14::weak_ptr<int>` 构造 `shared_ptr<int>` 抛 `cxx14::bad_weak_ptr`。
  设计意图：若把可抛操作误标 `throw()`，测试进程将 terminate 非零退出；若把 `throw()` 操作实现成可抛，同样 terminate；类型/错误码/消息断言给出可读失败。
- **P2-2 `smart_ptr_module_version()` 未声明 `throw()`**：`version.hpp:47` 声明 `const char *smart_ptr_module_version();`、`src/libs.cpp:19-26` 定义均无 `throw()`；函数体仅返回字面量指针，实际不抛，故 `-std=c++14` 下 `noexcept(cxx14::smart_ptr_module_version())==false`（探针行 `ours=0 std=0`）。**不构成 P0**：该函数是库扩展 API，无 C++14 无条件 `noexcept` 对照、无 trait 误判、无 terminate/编译语义后果；`version.hpp`/`src/**` 归 lead，本模块只审计不改。**建议 lead 在 1.1.5 bump 时决定是否同步加 `throw()`**（C++98 严格档无影响；如加，与全库自由函数不抛面一致）。
- **P2-3 契约/文档缺口**：`docs/test-contract/cxx14.md` 未单列「平台层 `throw()` 清单」「关键字宏窗口恢复」「`_Nested_exception` 显式 `throw()` 析构」等异常规范条目；本报告承载（§2/§5），未改契约（写范围限定）。1.1.4 报告以 60 项 explicit/safe-bool 探针为主；本版新增异常规范探针 5 类，证据留存探针目录。

## 7. 跨模块观察（转交 lead，不改本模块/他人文件）

1. **`condition_variable::wait(unique_lock<mutex>&)`（concurrency）**：cxx14 `throw()`（`condition_variable.hpp:115,233`），失败路径调 `__throw_system_error` 后 terminate，与 GCC 6.4 `noexcept` 一致（GCC 6.4 `condition_variable::wait` 体亦在失败时调 `__throw_system_error`）；本机 g++13 libstdc++ 已改为非 `noexcept`（std=0）。对 GCC 6.4 参照为 A；若 1.1.5 对拍以本机 g++13 为准则出现 1 项 DIFF，请 concurrency/lead 确认口径（未改 concurrency 文件）。
2. **`chrono/ratio.hpp` 重复 include**：`:7-8` 与 `:62-63` 各两次 `#include <cxx14/detail/platform/platform.hpp>`（幂等、`check_test_includes`/`layer_guard` 均 PASS；无功能影响），属 chrono-owned 清理项。
3. **`docs/test-contract/error.md:228` 引用 `docs/cxx14兼容说明.md:50`**，该文件在本 worktree 不存在（文档引用悬空），请 lead/error 模块确认。
4. **MSVC 诊断窗口**：平台层 53 处 `throw()` 所在头无 `C4290` push/ignore 窗口（业务头 `attributes.hpp:132-138` 宏未被平台头使用；`error/exception.hpp:45` 先 include 平台层、`:63-70` 才 push/ignore 4290）→ 与 B-4 合并验证，不在本模块擅改。

## 8. 验证命令与结果

```sh
# 1) 新增测试严格编译 + 运行（复用已构建 gtest 静态库；定向验证，不重建全量）
cd /home/honor/桌面/tmp/cxx14-115-worktrees/umbrella-version
P=/home/honor/桌面/tmp/cxx14-115-probes/umbrella-version
g++ -std=c++98 -Wall -Wextra -Werror -pedantic -I include \
  -isystem third_party/googletest/include -isystem third_party/googletest \
  tests/unit/cxx14/umbrella_exception_spec_test.cpp src/libs.cpp \
  /home/honor/桌面/tmp/cxx14-115-builds/functional/tests/libcxx14_gtest_main.a \
  /home/honor/桌面/tmp/cxx14-115-builds/functional/tests/libcxx14_gtest.a \
  -pthread -o $P/umbrella_exception_spec_test
$P/umbrella_exception_spec_test        # 4/4 PASS（日志 $P/umbrella_exception_spec_test.log）
# 2) 探针（g++ 13.3.0 / clang++ 18.1.3；C++98 与 C++14 严格档）
#    见 §3：34 项 noexcept 对拍 0 failures/2 DIFF；macro_window 0 failures；
#    abi_runtime 0 failures；umbrella_strict_tu C++98/C++14 PASS；std_swap_probe 记录
#    日志：$P/*_g++.log、$P/*_clang++.log
# 3) 门禁（全量仓库）
python3 tools/test_purity.py --repo . --gate          # PASS（8 项，FAIL 0）
python3 tools/check_test_includes.py --repo .         # PASS（1049 include，0 细粒度）
python3 tools/platform_guard.py --repo . --gate       # PASS（10 项，FAIL 0；R9 仅警告级 3 文件复合条件）
python3 tools/layer_guard.py --repo . --gate          # PASS（158 头/570 边/0 违规/0 悬空）
python3 tools/check_contract_refs.py --repo .         # PASS（23 项，FAIL 0；2857 标记/231 文件）
python3 tools/check_license_headers.py --repo .       # PASS（853 文件，bad=0）
```

| 项 | 结果 |
|---|---|
| 新增 TU 严格编译（g++ `-std=c++98 -Wall -Wextra -Werror -pedantic`） | **PASS** |
| 新增 TEST | **4/4 PASS** |
| `noexcept` 对拍（g++/clang++ `-std=c++14`） | **34 项 / 0 failures / 2 信息性 DIFF** |
| 宏窗口探针（g++/clang++） | **PASS（failures=0）** |
| ABI 运行期探针（g++/clang++） | **PASS（failures=0）** |
| 伞头严格 TU（C++98 ×2、C++14 ×2） | **PASS** |
| `test_purity --gate` | **PASS（8 项 0 FAIL）** |
| `check_test_includes` | **PASS** |
| `platform_guard --gate` | **PASS（10 项 0 FAIL）** |
| `layer_guard --gate` | **PASS** |
| `check_contract_refs` | **PASS（23 项 0 FAIL）** |
| `check_license_headers` | **PASS（bad=0）** |
| 全量 ctest（330+ 项） | **未跑**（本模块定向验证；由 lead 在 `ver115/integration` 合并后执行） |

## 9. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/cxx14/umbrella_exception_spec_test.cpp` | **新增**：4 个 TEST（`UmbrellaExceptionSpec.*`），覆盖 `throw()` 不抛面回环、可抛面传播（`rethrow_exception`/`thread::join`/`future::get`）、`nested_exception` 族、聚合模块 `vector::at`/`function`/`weak_ptr` 契约；标记 `cxx14:9`×2、`cxx14:1`×2 |
| `docs/验证/1.1.5/umbrella-version.md` | **新增**：本验证报告 |
| `include/cxx14/version.hpp`、`include/cxx14/cxx14.hpp`、`src/**`、`CMakeLists.txt`、`tests/CMakeLists.txt` | **无改动**（P0=0；版本函数 `throw()` 建议 P2-2 交 lead 决策） |
| `include/cxx14/detail/platform/**` | **无改动**（53 处 `throw()` 审计通过；B-3/B-4 登记） |

基线 `84acc17ae`；分支 `ver115/umbrella-version`；不 push。

## 10. 结论与残余风险

- **结论**：`umbrella/version` 在 1.1.5 第一轮（noexcept / throw / 异常规范）**P0 = 0**；平台层 53 处 `throw()` 声明与语义自洽、无 `throw()` 内可抛调用；伞头聚合导出的异常规范面与 C++14/GCC 6.4 对齐；关键字宏窗口不泄漏；新增 4 TEST 锁定不抛/可抛两侧可观察行为；P1/B = 5、P2 = 3。
- **残余风险**：① MSVC/win32 分支（`msvc.hpp` 11 处 `throw()`、C4290 告警、MSVC `noexcept` 用户宏恢复）仅静态核对，需 win11 严格验证（B-4）；② 全量 ctest 未在本 worktree 执行，需 lead 合并后跑全量 + 负向用例；③ `smart_ptr_module_version()` 是否加 `throw()` 待 lead 在 bump 时决策（P2-2）；④ `cv.wait` 与 GCC 6.4/本机 g++13 的规范漂移需 concurrency/lead 确认对拍口径（§7-1）。

> **五机汇总轮补充（2026-12-19）**：① MSVC 五机严格验证（x64/x86）实测暴露平台层 `detail/platform/compiler/msvc_atomic.hpp` 指针原子 ops 的 `reinterpret_cast` 不支持 `atomic<const T*>`（C2440/C2660）；已由 lead 在 integration 改为安全 `void*` 转换（`_to_void_ptr`/`_from_void_ptr`/`_as_void_ptr_to_ptr`，GCC/Clang 路径不变），win11 四配置复验通过。② P2-2 决策：`smart_ptr_module_version()`（`version.hpp:47`/`src/libs.cpp:19`）保持无 `throw()`——它是本库扩展接口，无 C++14/参考对应面，发布前不做签名变更。③ B-4 残余风险①随 win11 MSVC 实测关闭；B-3/B-4 其余登记不变。

## 11. 铁面测试整改（1.1.5 G6，2026-12-19）

按 `docs/铁面测试规范.md` 与 lead 裁决（m02533）：C++98 测试禁 `CXX14_TEST_*`/内部宏白名单/平台宏/std oracle；公开可移植面保留。

| 文件 | 变更 |
|---|---|
| `tests/unit/cxx14/explicit_conversion_test.cpp` | 删 `support/cxx14_trait_exact.hpp` 与 3 条 `CXX14_EXPECT_TRAIT_TRUE`（`unique_ptr`/`shared_ptr` 从裸指针、`shared_ptr` 从 `weak_ptr` 的显式构造）→ 迁 `tests/cxx14/smart_ptr/smart_ptr_constructible_test.cpp` 做 C++14 严格 std 对拍；注释指向新文件 |
| `tests/unit/cxx14/umbrella_macro_test.cpp` | 重写（123 行，4 TEST）：删 `CXX14_TEST_*` 本地宏与 `CXX14_TT_*`/平台/编译器/架构内部宏断言；保留用户宏跨伞头保持、宏语义可编译、宿主环境宏（`CHAR_BIT`/`INT_MAX`/`RAND_MAX`/`EXIT_SUCCESS`）前后一致、文档化公开宏可用 |
| `tests/regression/cxx14/hunt_r1_c9_01_test.cpp` | 重写（77 行，2 TEST）：删内部宏白名单与 `std::strcmp` oracle；保留公开宏/伞头幂等性与文档化公开宏回归断言 |
| `tests/regression/cxx14/hunt_ex_b13_test.cpp` | 重写（171 行，4 TEST）：删 `__STDC_LIMIT_MACROS`/`__STDC_CONSTANT_MACROS` 快照与平台分支；保留公开定宽类型/宏取值、`INT*_MIN/MAX` 常量宏、size/align 类型；STDC 门控恢复行为仍由库内测试契约覆盖，测试不触碰门控宏 |
| `docs/验证/1.1.5/umbrella-version.md` | 本节 |

- 宿主环境面（`tests/regression/cxx14/hunt_ex_b13_test.cpp`、`umbrella_macro_test.cpp`）：仅用公开头后断言标准宏/类型可用且宽度/极值正确（`sizeof(int64_t)==8` 等由标准/宿主保证）；不再断言 `__STDC_*` 宏的最终定义状态（宿主 libc 分裂：libc++ 无条件定义、glibc 旧 C++98 需门控）。
- 验证：`cxx14_module_cxx14` 24 项（unit/cxx14 21 + regression/cxx14 3，含上述重写的 `hunt_r1_c9_01`/`hunt_ex_b13`）、`cxx14_regression` 标签 9 项（smart_ptr 4 + type_traits 2 + cxx14 3）在 g++ 13.3.0 与 clang++ 18.1.3 的 G6 范围 94 目标 ctest 中全部通过；`test_purity --gate` 8 项 0 FAIL；`check_test_includes` PASS；`platform_guard`/`layer_guard` PASS；`check_license_headers` bad=0。
- 残留：§8 B-3/B-4 不变（平台头宏窗口与 MSVC 分支，已由五机补充关闭实测风险）；§9 的 `version::*` B 项不变（本轮未改 `include/cxx14/version.hpp`、伞头、`src/**`、CMake）；本轮无新增 B。
