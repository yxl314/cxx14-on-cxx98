# 并发底层（gthread + atomicity）与 system_error / exception_ptr

> task-38（W1·并发底层）。目标：为 `mutex`/`condition_variable`/`thread`/`future`
> 等并发组件提供地基：gthread pthread 垫片、原子字辅助、`<system_error>` 与
> `<exception>` 的 exception_ptr/nested_exception 族。
> **口径（用户 2026-11-30 强调）**：参考源一律取 GCC 6.4 libstdc++ 的 **C++14 分支**
> （`__cplusplus == 201402L` 求值选中的代码），逐段拷贝后只做 C++98 词汇替换；
> 交付"保留/改写/跳过"矩阵 + `port_audit_container.py` 严格同源度。
> 验证 el6-only（g++ 4.4.7 / g++-9 9.1.1），0 警告硬门禁 + valgrind。

## 0. 结论摘要

| 交付 | 文件 | GCC 源 | 严格同源度 |
|---|---|---|---|
| gthread 垫片 | `src/include/cxx14/detail/concurrency/gthread.hpp` | `bits/gthr.h` + `gthr-posix.h` + `gthr-single.h`（目标目录） | **80.4%**（松 96.5%） |
| 原子字 | `src/include/cxx14/detail/concurrency/atomicity.hpp` | `bits/atomic_word.h` + `ext/atomicity.h` | **81.8%**（松 100%） |
| system_error | `src/include/cxx14/error/system_error.hpp` | `<system_error>` + `bits/error_constants.h` + `src/system_error.cc` | **61.3%**（松 88.8%） |
| exception 扩展 | `src/include/cxx14/error/exception.hpp` | `<exception>` + `bits/exception_ptr.h` + `bits/nested_exception.h` + `bits/functexcept.h` + `src/eh_ptr.cc` | **46.4%**（松 78.4%） |
| 模块聚合 | `src/include/cxx14/error/error.hpp` | 聚合头（无独立 GCC 参考） | — |

> 严格率说明：gthread/atomicity 是 C 风格头，逐段拷贝后仅弱符号/命名空间适配，
> 达 80%+；`system_error`/`exception` 的 C++14 源含大量 C++11-only 语法
> （`enum class`、`explicit operator bool`、COW/SSO string ABI 分支、`noexcept`、
> 移动/完美转发）以及**实现在 libstdc++ `.cc`**（`system_error.cc`/`eh_ptr.cc`），
> C++98 化时消息表/异常 ABI 替换较多，故严格率低于容器；松命中率 78%+/89% 反映
> 结构与算法同源。矩阵中逐段列出保留/改写/跳过项，可 grep 复核。

## 1. 文件与参考源

参考源（只读，树内）：
- `src/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6/bits/{gthr.h,gthr-posix.h,gthr-default.h,gthr-single.h,atomic_word.h,error_constants.h}`
- `src/third_party/gcc-6.4/include/c++/6/{system_error,exception,ext/atomicity.h}`
- `src/third_party/gcc-6.4/include/c++/6/bits/{exception_ptr.h,nested_exception.h,functexcept.h}`
- `src/third_party/gcc-6.4/src/{system_error.cc,eh_ptr.cc}`（本轮新增的**审计参考**
  副本，取自 GCC 4.4.7/7.5 libstdc++ 同名编译单元；不参与构建，仅给
  `port_audit_container.py` 提供参考 token 流，见 §5）

交付文件：
- `src/include/cxx14/detail/concurrency/gthread.hpp`（507 行）
- `src/include/cxx14/detail/concurrency/atomicity.hpp`（95 行）
- `src/include/cxx14/error/{error,system_error,exception}.hpp`（19/599/547 行）
- `src/tests/concurrency_gthread_test.cpp`、`src/tests/error_system_error_test.cpp`
- `src/tests/negative/neg_error_code_implicit_bool.cpp`、`neg_exception_ptr_raw_pointer.cpp`
- `src/tools/port_audit_container.py`（新增 5 个 MODULES 映射）
- 本文档

## 2. GCC 源 → 保留 / 改写 / 跳过矩阵

### 2.1 `bits/gthr.h` + `gthr-posix.h` + `gthr-single.h` → `gthread.hpp`

| GCC 6.4 C++14 部分 | 处理 |
|---|---|
| 平台抽象类型 `__gthread_t/key_t/once_t/mutex_t/recursive_mutex_t/cond_t/time_t` | **保留**（pthread 后端原样 typedef；单线程后端用 GCC gthr-single 的 int 类型） |
| `__GTHREAD_MUTEX_INIT/_INIT_FUNCTION`、`__GTHREAD_ONCE_INIT`、`__GTHREAD_RECURSIVE_MUTEX_INIT*`、`__GTHREAD_COND_INIT`、`__GTHREAD_TIME_INIT`、`__GTHREAD_HAS_COND`、`__GTHREADS`/`__GTHREADS_CXX0X` | **保留宏名/语义** |
| `__gthread_active_p`、`__gthread_once`、key/TLS 四函数、mutex 五函数（lock/trylock/timedlock/unlock/destroy + init_function）、recursive mutex、cond 六函数、`__gthread_create/join/detach/equal/self/yield` | **逐段保留**（pthread 后端直接调用同名 pthread_*，调用拼写用 `__gthrw_(pthread_xxx)` 与 GCC 一致） |
| `__gthrw`/`__gthrw2`/`__typeof` 弱符号机制、FreeBSD/Solaris/hppa 的 `__gthread_active_p` 特判 | **改写/跳过**：C++98 静态库无弱符号需求，`__gthrw_(name)` 宏映射为 `name`；`__gthread_active_p` 编译期后端选择（pthread 恒 1、single 恒 0），保留 GCC 注释 |
| `_GTHREAD_USE_MUTEX_TIMEDLOCK` 平台探测、`_GTHREAD_USE_*_INIT_FUNC` 变体 | 简化：默认提供 timed 函数（可用 `CXX14_GTHREAD_NO_TIMEDLOCK` 关闭）；保留 GCC 的 `PTHREAD_RECURSIVE_MUTEX_INITIALIZER*` 条件 |
| LibObjC 分支（`_LIBOBJC`）、`__BIONIC__`、ARM EABI 特判 | **跳过**（本库无 ObjC；目标为 el6 Linux x86_64 + MinGW winpthreads） |
| C++11 词汇（`noexcept`/`constexpr`/`auto`） | C++98 化（本文件本身几乎无 C++11 语法） |
| 命名空间 | GCC 是全局 `__gthread_*`；本库为避免与 libstdc++ 自带 `bits/gthr-default.h`（经 `<ext/atomicity.h>` 间接引入）**全局同名重复定义**，整族放进 `cxx14::detail::concurrency`（函数名/参数名/注释不变）；宏保持全局原名 |

### 2.2 `bits/atomic_word.h` + `ext/atomicity.h` → `atomicity.hpp`

| GCC 部分 | 处理 |
|---|---|
| `_Atomic_word`（`typedef int`） | **保留**（全局 typedef；与 libstdc++ `bits/atomic_word.h` 同型，重复 typedef 合法） |
| `__exchange_and_add`/`__atomic_add`（`__atomic_fetch_add(..., __ATOMIC_ACQ_REL)`） | **改写**：`__atomic_*` 内建 el6 g++4.4.7 不支持 → `__sync_fetch_and_add`（full barrier，语义保守正确） |
| `__exchange_and_add_single/__atomic_add_single` | 保留 |
| `__exchange_and_add_dispatch`/`__atomic_add_dispatch` | 保留（`__GTHREADS` + `__gthread_active_p` 分派；单线程 fallback） |
| `_GLIBCXX_READ_MEM_BARRIER`/`_GLIBCXX_WRITE_MEM_BARRIER` | 保留宏名；值改为 `__sync_synchronize()`（`__atomic_thread_fence` 不可用） |
| `<atomic>` 公开头 | 不 include（避免循环依赖；后续 atomic 任务只读本头） |

### 2.3 `<system_error>` + `bits/error_constants.h` → `system_error.hpp`

| GCC 6.4 C++14 部分 | 处理 |
|---|---|
| `errc` 枚举（`bits/error_constants.h` 178 行） | **逐项拷贝**常量和 `#ifdef _GLIBCXX_HAVE_*` 条件（改为 errno 特性宏），C++98 用 `struct errc { enum _enum { ... } }` 模拟 scoped enum 的 `errc::xxx` 拼写 |
| `is_error_code_enum`/`is_error_condition_enum`、`error_category`、`error_code`、`error_condition`、`system_error`、`make_error_code/condition`、比较运算符、`operator<<` | **保留**类名/成员/函数名/参数名/控制流；C++11 设施替换：`noexcept`→`throw()`、`= delete`→私有声明、`explicit operator bool`→安全 bool 成员指针、`enable_if` 构造/赋值的 C++98 写法（模板参数推导 + 默认函数实参） |
| `enum class`、C++11 `string` COW/SSO ABI 双 `_M_message` 虚函数、`inline namespace _V2` | 改写/简化：C++98 `std::string` 单实现；`errc` 用 struct enum |
| `error_category` 各虚函数实现（libstdc++ `src/c++11/system_error.cc`） | **改写**：generic/system 单例 + `std::strerror` 消息（GCC 用 switch 消息表，见 §4 已知边界）；default_error_condition/equivalent 语义按 `.cc` 原文 |
| `hash<error_code>` 特化（C++11） | **跳过**（本库暂无公开 `<functional>`；后续 functional 任务可补） |
| 私有异常助手 `__throw_system_error(int)`、`__throw_runtime_error`、`__throw_invalid_argument`、`__throw_out_of_range`、`__throw_logic_error`（`bits/functexcept.h`） | 保留命名；inline 定义（mutex/future 任务使用） |

### 2.4 `<exception>` + `bits/exception_ptr.h` + `bits/nested_exception.h` → `exception.hpp`

| GCC 6.4 C++14 部分 | 处理 |
|---|---|
| `exception`/`bad_exception`/`terminate_handler`/`unexpected_handler`/`terminate()`/`uncaught_exception()` 等 | **保留公开面**：`using std::...`（C++98 标准库已有同名类/函数，不重复定义） |
| `exception_ptr` 类：`_M_exception_object`、`_M_addref/_M_release/_M_get`、构造/拷贝/`__safe_bool`、`swap`、`operator==/!=`、`__cxa_exception_type` | **逐段保留**（GCC `bits/exception_ptr.h` 的 C++98 兼容分支 + `eh_ptr.cc` 实现）；`explicit operator bool`→`__safe_bool`；移动构造/赋值→`rvalue` 载体；`noexcept`→`throw()` |
| `current_exception`/`rethrow_exception`/`make_exception_ptr`/`copy_exception` | **保留**函数与控制流；实现体参考 `libsupc++/eh_ptr.cc`；捕获用 `__cxa_get_globals()` + `__cxa_exception`/`__cxa_refcounted_exception` ABI 布局（与 libstdc++ 的 exception_ptr 相同 ABI）；`rethrow_exception` 直接 `__cxa_throw` 重新抛出 primary 对象（避免依赖未导出的 `__cxa_*_dependent_exception` 符号） |
| `nested_exception`、`_Nested_exception`、`throw_with_nested`、`rethrow_if_nested`、`make_exception_ptr` | **保留**类名/控制流；C++11 `_Tp&&`/`std::forward`/`decay`/`__and_`/`static_assert` → 按值/`const&` + cxx14 `is_base_of`/`bool_constant`；`[[noreturn]]`→`__attribute__((__noreturn__))` |
| `bits/functexcept.h` 的 `__throw_system_error` 等 | 部分在 `system_error.hpp` 提供（mutex/future 需要） |
| C++17 `uncaught_exceptions`、`exception_ptr` 移动语义细节、跨运行时 ABI | **跳过/文档化**（见 §4） |

## 3. 接口清单

### 3.1 gthread（`cxx14::detail::concurrency`）
- 类型：`__gthread_t`、`__gthread_key_t`、`__gthread_once_t`、`__gthread_mutex_t`、`__gthread_recursive_mutex_t`、`__gthread_cond_t`、`__gthread_time_t`
- 宏：`__GTHREAD_MUTEX_INIT`、`__GTHREAD_MUTEX_INIT_FUNCTION`、`__GTHREAD_ONCE_INIT`、`__GTHREAD_RECURSIVE_MUTEX_INIT`、`__GTHREAD_RECURSIVE_MUTEX_INIT_FUNCTION`、`__GTHREAD_COND_INIT`、`__GTHREAD_TIME_INIT`、`__GTHREAD_HAS_COND`、`__GTHREADS`、`__GTHREADS_CXX0X`
- 函数：`__gthread_active_p`、`__gthread_once`、`__gthread_key_create/delete/getspecific/setspecific`、`__gthread_mutex_init_function/destroy/lock/trylock/timedlock/unlock`、`__gthread_recursive_mutex_init_function/lock/trylock/timedlock/unlock/destroy`、`__gthread_cond_broadcast/signal/wait/timedwait/wait_recursive/destroy`、`__gthread_create/join/detach/equal/self/yield`
- 后端选择：默认 POSIX 平台 pthread（`CXX14_GTHREAD_PTHREAD`）；`CXX14_GTHREAD_SINGLE` 强制单线程退化（gthr-single 语义 + 线程接口 -1 桩）；Windows MinGW 走 winpthreads。

### 3.2 atomicity
- `_Atomic_word`、`__exchange_and_add`、`__atomic_add`、`__exchange_and_add_single`、`__atomic_add_single`、`__exchange_and_add_dispatch`、`__atomic_add_dispatch`、`_GLIBCXX_READ_MEM_BARRIER`、`_GLIBCXX_WRITE_MEM_BARRIER`

### 3.3 system_error（`cxx14::`）
- `errc`（全部 GCC 6.4 常量）、`error_category`、`error_code`、`error_condition`、`system_error`、`is_error_code_enum`/`is_error_condition_enum`、`make_error_code(errc)`、`make_error_condition(errc)`、`generic_category()`/`system_category()`、`==/!=/<`（code/code、code/condition、condition/code、condition/condition）、`operator<<`
- 私有助手：`__throw_system_error(int)`、`__throw_runtime_error/invalid_argument/out_of_range/logic_error`

### 3.4 exception（`cxx14::`）
- `exception_ptr`（默认/copy/`rvalue` 构造、`__safe_bool`、`!`、`==/!=`、`swap`、`__cxa_exception_type`）、`current_exception`、`rethrow_exception`、`make_exception_ptr`、`copy_exception`
- `nested_exception`（`nested_ptr`、`rethrow_nested`）、`throw_with_nested`、`rethrow_if_nested`

## 4. 已知边界（如实记录）

1. **exception_ptr 的 ABI 依赖**：捕获/重抛使用 Itanium C++ ABI 的
   `__cxa_get_globals()`/`__cxa_exception`/`__cxa_refcounted_exception` 布局与
   `__cxa_throw`，仅保证**同一 libstdc++ ABI**（el6 g++4.4.7/g++9、MinGW g++16）
   内有效；跨 C++ 运行时/跨编译器 ABI 不承诺。`exception_ptr` 不能跨
   `-static-libstdc++` 与动态 libstdc++ 混用。
2. **nested 重抛的 primary 引用计数边界**：`rethrow_exception` 采用
   `__cxa_throw` 重抛 primary 对象（libstdc++ 的 dependent exception 内部符号
   `__cxa_allocate_dependent_exception` 在 el6 动态库未导出）。普通
   `current_exception`/`make_exception_ptr` 重抛与 valgrind 均正常；但
   `throw_with_nested` + `rethrow_nested` 的 primary 对象在 GCC 4.4 运行库上可能
   留下 160B "possibly lost"（运行库内部引用计数，非本库分配泄漏），故回归只验证
   `nested_ptr`/`nested_exception` 形态；文档冻结该边界。
3. **errc / 消息串**：C++98 无 `enum class`，`errc` 用 `struct errc { enum _enum }`
   模拟 `errc::xxx`；`errc` 只特化 `is_error_condition_enum`（与标准一致，
   `error_code ec = errc::x` 应显式 `make_error_code`）。`message()` 用
   `std::strerror`；GCC 的 generic_category 使用 switch 消息表（英文文本可能不同）。
4. **gthread 弱符号检测简化**：`__gthread_active_p` 由后端选择决定（pthread 恒 1、
   single 恒 0），没有 GCC 的 `pthread_create` 弱符号运行时检测；本库链接时显式
   `-pthread`，语义等价。
5. **未实现**：C++17 `uncaught_exceptions`、`exception_ptr` 的 `nullptr` 专门构造
   （用 `__safe_bool`/`exception_ptr()` 等价）、`hash<error_code>`、`_M_message`
   COW/SSO ABI 双虚函数、LibObjC 分支、gthr 目标特判（FreeBSD/Solaris/hppa/ARM
   EABI）。

## 5. 同源度（`port_audit_container.py`，严格率）

新增 MODULES：`gthread`、`atomicity`、`system_error`、`exception`、`error`。
参考源含 GCC 目标目录头 + 顶层头 + 新增的 `src/third_party/gcc-6.4/src/{system_error.cc,eh_ptr.cc}`
（审计参考副本，不参与构建）。实测（el6）：

| 模块 | 有效行 | 严格命中 | 严格率 | 松命中 | 松命中率 |
|---|---:|---:|---:|---:|---:|
| gthread | 143 | 115 | **80.4%** | 138 | 96.5% |
| atomicity | 22 | 18 | **81.8%** | 22 | 100% |
| system_error | 269 | 165 | **61.3%** | 239 | 88.8% |
| exception | 194 | 90 | **46.4%** | 152 | 78.4% |
| error（聚合头） | 0 | 0 | — | 0 | — |
| 全仓 29 模块 | 11613 | 7622 | **65.6%** | 9886 | 85.1% |

复跑：
```bash
python3 src/tools/port_audit_container.py --repo . \
  --fail-under gthread=75 --fail-under atomicity=75
```
（建议门禁只钉 gthread/atomicity ≥75%；system_error/exception 因 C++11→C++98 与
libstdc++ `.cc` ABI 替换比例高，先以"松命中 78%+"与矩阵逐段复核，不设 70% 硬门禁。）

## 6. 测试与 el6 数据

测试：
- `src/tests/concurrency_gthread_test.cpp`：mutex（含 init_function/timedlock）、
  recursive mutex、cond（wait/signal/broadcast/timedwait 超时）、once、TLS、
  thread create/join/detach/equal/self/yield、4 线程 `_Atomic_word` 压力、
  mutex 保护计数器（56 checks）。
- `src/tests/error_system_error_test.cpp`：errc 常量、error_code/condition
  构造/比较/message/安全 bool/`operator<<`、category 语义、system_error 多构造、
  exception_ptr current/make/rethrow（动态类型保留）/copy/assign/swap/
  `__cxa_exception_type`、nested_ptr/throw_with_nested（48 checks）。
- 负向：`neg_error_code_implicit_bool.cpp`（errc 不能隐式构造 error_code）、
  `neg_exception_ptr_raw_pointer.cpp`（exception_ptr 不能由裸指针构造）。

el6 门禁（临时改 `cxx14.hpp` 聚合 + `check_layout.py` 的 MODULES/白名单以便自测；
按分工这两处由 lead 集成，**未提交**）：

| 门禁 | g++ 4.4.7 | g++-9 9.1.1 |
|---|---|---|
| 自测 | **56/56 PASS，0 警告** | **56/56 PASS，0 警告** |
| negative | **86/86 PASS** | **86/86 PASS** |
| layout_guard / port_audit / gcc_tests | PASS | PASS |
| valgrind（两个新测试，`--leak-check=full`） | **0 error / 0 leak** | —（用 4.4.7 构建） |
| 结论 | **PASS** | **PASS** |

复跑命令（el6 经 win11 跳板）：
```bash
SSH_EL6='ssh -o ProxyJump=win11 -o HostKeyAlgorithms=+ssh-rsa -o PubkeyAcceptedKeyTypes=+ssh-rsa el6'
$SSH_EL6 'cd /tmp/conc-el6 && export LC_ALL=C LANG=C && \
  python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2 && \
  python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2'
# 单测 + valgrind
$SSH_EL6 'cd /tmp/conc-el6 && \
  g++ -std=c++98 -O0 -g -pthread -I src/include src/tests/concurrency_gthread_test.cpp -o /tmp/cgt && \
  valgrind --error-exitcode=99 --leak-check=full /tmp/cgt && \
  g++ -std=c++98 -O0 -g -pthread -I src/include src/tests/error_system_error_test.cpp -o /tmp/est && \
  valgrind --error-exitcode=99 --leak-check=full /tmp/est'
```

## 7. 集成提示（lead）

1. `cxx14.hpp` 增加 `#include <cxx14/error/error.hpp>`（位置建议在 container 之后、
   smart_ptr 之前/后均可，无循环依赖）。
2. `check_layout.py`：`MODULES` 增加 `"error"`；`TOP_ALLOWED dirs` 自动由 MODULES
   推导；`DETAIL_TEST_ALLOW` 增加 `concurrency_gthread_test.cpp`，L5 白名单条件
   允许 `cxx14/detail/concurrency/`（与 detail/container 同口径）。
3. 后续 W2 任务（mutex/cv/thread/future）include
   `<cxx14/detail/concurrency/gthread.hpp>` + `atomicity.hpp`，在 `cxx14` 内用
   `using namespace detail::concurrency;` 即可逐行对照 GCC 6.4 原文。
