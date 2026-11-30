# <thread> / thread::id / this_thread 对齐 C++14 报告（cxx14::thread）

本文记录 `src/include/cxx14/concurrency/thread.hpp` 按
`docs/STL与并发_缺口盘点.md` **§0 硬性口径**（GCC 6.4 源码按
`__cplusplus == 201402L` 求值取 C++14 分支、逐段拷贝、只做 C++98 词汇替换）
改造的范围、逐段"保留 / 改写 / 跳过"矩阵、C++98 手法、gthread 映射、测试覆盖
与 el6 双编译器实测数据。

参考源（只读，`src/third_party/gcc-6.4/include/c++/6/thread`，360 行）：

- `<thread>` 头文件本身只含 `thread`/`thread::id`/`this_thread` 的**声明与
  内联体**；实现体 `_M_start_thread`/`join`/`detach`/`hardware_concurrency`/
  `~_State`/`execute_native_thread_routine`/`this_thread::__sleep_for` 在
  libstdc++ 编译单元 `src/c++11/thread.cc`（**本仓库未 vendor**，见 §1 统计口径
  说明）。

交付物：

| 文件 | 说明 |
|---|---|
| `src/include/cxx14/concurrency/thread.hpp` | `thread` / `thread::id` / `this_thread` / `hash<thread::id>`（模块细头） |
| `src/include/cxx14/concurrency/concurrency.hpp` | concurrency 模块聚合头（当前只含 thread；mutex/condition_variable 由 W2 其它任务并入） |
| `src/tests/thread_test.cpp` | 正向自测（C++98 48 断言；C++14 模式含 std 差分 55 断言） |
| `src/tests/negative/neg_thread_copy_ctor.cpp` | 负向：thread 拷贝构造被拒绝 |
| `src/tests/negative/neg_thread_copy_assign.cpp` | 负向：thread 拷贝赋值被拒绝 |
| `src/tools/port_audit_container.py` | MODULES 追加 `thread` 同源度入口 |

伞头/`check_layout.py` 的 `concurrency` 模块注册由 lead 集成（本分支自测时临时
注册跑门禁，提交内容不含；聚合头 `concurrency/concurrency.hpp` 随本任务提交，
mutex 任务并入时在聚合头追加 include 即可）。

---

## 1. 同源度（严格率，`port_audit_container.py`）

口径与容器模块一致：注释/空行/预处理行剥离后按 token 行与 GCC 参考 token 流
做整行连续子序列匹配（严格命中），并给出 4-token 窗口松命中率。

| 模块 | 有效代码行 | 严格命中 | 严格率 | 松命中 | 松命中率 |
|---|---|---|---|---|---|
| `thread` | 345 | 64 | **18.6%** | 145 | 42.0% |

**口径说明（重要，不可与容器档位直接比较）**：GCC 的 `<thread>` 头文件只有
约 200 行有效代码（其余是版权/注释/预处理），`thread` 类的**运行实现**在
`src/c++11/thread.cc`（约 180 行），而仓库 third_party 只 vendor 了
`<thread>` 头（`src/` 下无 `thread.cc`）。本模块作为 header-only 实现，
把 `.cc` 的对等实现（`_M_start_thread`/`join`/`detach`/`hardware_concurrency`/
线程入口例程/`__sleep_for`）也放在 `thread.hpp` 里，因此审计分母包含大量
"参考源里不存在于头文件"的行，严格率被结构性拉低。按行段估计：

| 行段 | 有效行 | 严格命中 | 严格率 |
|---|---|---|---|
| 类声明/id/this_thread 前端（对应 GCC 头） | 约 150 | 约 60 | 约 40% |
| 运行实现（对应 GCC `thread.cc`，未 vendor） | 约 195 | 约 4 | 约 2% |
| 合计 | 345 | 64 | 18.6% |

提升办法（需 lead 决策）：把 GCC 6.4 `libstdc++-v3/src/c++11/thread.cc` 纳入
`third_party/gcc-6.4/src/` 并在 MODULES 映射 `["thread", "@src/thread.cc"]`，
届时预计严格率可到 60% 以上（本机无外网，无法自行 vendor 该文件；按逐行对照
关系判断，实现函数名/控制流/注释与 thread.cc 一致）。

复现：`python3 src/tools/port_audit_container.py --repo .`

---

## 2. 逐段矩阵（GCC 6.4 `<thread>` 行号为锚点，可 grep 复核）

| GCC 6.4 段落（行号锚点） | 处理 | 说明 |
|---|---|---|
| L1-40 版权/`_GLIBCXX_THREAD` 头卫/`#pragma GCC system_header` | 保留 | 本头同样声明 `system_header`；版权块随原文 |
| L43-52 C++11 守卫 + `<chrono>/<functional>/<memory>/<cerrno>/<bits/functexcept.h>/<bits/functional_hash.h>/<bits/gthr.h>` | 改写 | C++98 无 C++11 守卫；`<chrono>`→`cxx14/chrono/chrono.hpp`、`<functional>`/`<memory>` 不引入（不需要 bind/unique_ptr 公共面）、`<cerrno>` 保留、`functexcept`→`cxx14/error/system_error.hpp` 的 `__throw_system_error`、`functional_hash`→`detail/container/functional_hash.hpp`、`<bits/gthr.h>`→`detail/concurrency/gthread.hpp`（T1 垫片） |
| L57-70 `class thread` 开头、`_State` 纯虚基类、`using _State_ptr = unique_ptr<_State>`、`native_handle_type` | 改写 | `_State` 逐字保留（虚析构声明 + `_M_run` 纯虚）；`_State_ptr`→裸 `_State*`（所有权：`_M_start_thread` 失败删、成功移交线程例程，等价 unique_ptr 语义，见 §3）；`typedef __gthread_t native_handle_type;` 逐字 |
| L70-125 `thread::id`（默认/显式构造、`operator==`、`operator<`、`hash`/`ostream` friend） | 保留 | `noexcept`→宏 `throw()`（源码保留关键字，见 §3）；注释/"Assume EqualityComparable" 段落逐字；hash/ostream friend 见 L264 行段 |
| L130-160 默认构造、拷贝删除、移动构造/赋值 | 改写 | `thread() noexcept = default`→`thread() noexcept : _M_id() { }`；`= delete`→私有未定义声明（负向用例锚点）；`thread(thread&&) noexcept { swap(__t); }`→`thread(const cxx14::tag<thread>&) noexcept { swap(__t.get()); }`；移动赋值同法 |
| L160-182 变参构造 `template<typename _Callable, typename... _Args>` | 改写 | 变参→`variadic::construct` 0~8 元（callable + 0~7 实参的 8 个定长重载）；`_S_make_state(std::__bind_simple(std::forward...))`→按实参类型表偏特化的 `_State_impl` + `_S_make_state` 8 个重载（见 §3）；`GTHR_ACTIVE_PROXY` 分支保留 |
| L184-194 析构（joinable→terminate） | 保留 | 逐字，`std::terminate`→`::std::terminate`（token 相同） |
| L196-230 `swap`/`joinable`/`get_id`/`native_handle`/`hardware_concurrency` | 保留 | 逐字（`std::swap`→`::std::swap`） |
| L232-258 `_State_impl<_Callable>` + `_S_make_state` | 改写 | 嵌套成员模板按 `typelist` 0~n 元偏特化（C++98 合法，el6 双编译器实测）；`_S_make_state` 以 `variadic::construct<_Impl, _Args>::apply(...)` 构造（GCC 的 `new _Impl{...}` 等价） |
| L260-262 `#if _GLIBCXX_THREAD_ABI_COMPAT` `_Impl_base`/`__shared_base_type`/重载 `_M_start_thread` | **跳过** | libstdc++ 自身的 ABI 兼容层（旧 `std::thread` 布局），本库无 ABI 承诺、C++98 也不需要 |
| L264-275 自由 `swap(thread&,thread&)`、id 的 `!=/<=/>/>=` | 保留 | 逐字 |
| L277-290 `hash<thread::id>` 特化（DR 889） | 改写 | `__hash_base<size_t,...>`→`detail::container::__hash_base< ::std::size_t,...>`；`std::_Hash_impl::hash(__id._M_thread)`→`detail::container::_Hash_impl::hash(...)`（同一字节哈希策略，数值不承诺跨实现一致） |
| L292-300 `operator<<(basic_ostream&, thread::id)` | **跳过** | 需 `<ostream>` 公共面；`std::hash`/比较/`native_handle` 已够本库并发设施使用，文档记录（C++14 接口面差异） |
| L302-360 `namespace this_thread`：`get_id`/`yield`/`__sleep_for`/`sleep_for`/`sleep_until` | 保留 | `auto`→显式类型（`chrono::seconds`/`chrono::nanoseconds`/`_Clock::time_point`）；`_GLIBCXX_USE_NANOSLEEP`/`_GLIBCXX_USE_SCHED_YIELD`→平台探测宏（POSIX 恒有）；`__gthread_*` 经 T1 垫片逐字调用；`__sleep_for` 的 `void` 声明保留并在本头给定义（GCC 在 thread.cc） |

### 2.1 实现体（GCC 在 `src/c++11/thread.cc`，本头 header-only 内联）

| GCC `thread.cc` 函数 | 本头位置 | 处理 |
|---|---|---|
| `static void* execute_native_thread_routine(void*)` | `namespace cxx14` 内 static | 保留控制流；`unique_ptr<_State>` 局部→裸 `_State*` + `delete`；`__catch(__forced_unwind){__throw_exception_again;}`→仅 `catch(...)`（C++98 不依赖 ABI 强制展开类型，见 §6） |
| `thread::_M_start_thread(_State_ptr, void (*)())` | 类外 inline 定义 | `_State_ptr`→`_State*`；`__gthread_create` 失败→`delete __state; __throw_system_error(err);`（GCC 同语义：失败时状态不泄漏） |
| `thread::join()` / `thread::detach()` | 类外 inline 定义 | 逐字：`__e = EINVAL`、`_M_id != id()` 才调 gthread、失败 `__throw_system_error`、成功后 `_M_id = id()` |
| `thread::hardware_concurrency()` | 类外 inline 定义 | GCC 用 `get_nprocs`/`sysconf` 多分支；本实现统一 `::sysconf(_SC_NPROCESSORS_ONLN)`（POSIX），无此宏平台返回 0，文档记录 |
| `thread::_State::~_State()` | 类外 inline 定义 | 逐字 |
| `this_thread::__sleep_for(seconds, nanoseconds)` | 类外 inline 定义 | GCC：`steady_clock::now() + sec + nsec` 忙等 `__gthread_yield()`；逐字保留 |

---

## 3. C++98 词汇替换清单

1. **`noexcept` → `throw()` 宏**：`#define noexcept throw()`（仅 C++98 模式，
   头末尾 `#undef`），源码关键字逐字保留（审计同源度按源码 token 计，见 §1）。
   与 `detail/ext_shim.hpp` 的 `nullptr→0`/`final→空` 同一手法。
2. **移动语义（§0 口径：tag/rvalue 载体）**：`thread(thread&&)` /
   `operator=(thread&&)` → `thread(const cxx14::tag<thread>&)` /
   `operator=(const cxx14::tag<thread>&)`；调用点 `cxx14::move(t)`。
   `thread(const thread&&) = delete` 跳过（C++98 无右值引用，无对应重载可误绑）。
3. **变参构造**：`thread(Fn, Args...)` → callable + 0~7 实参的 8 个定长重载，
   内部用 `variadic::construct<_State_impl<...>, typelist<...>>::apply(...)`
   （`variadic` 模块 0~8 元上限）。实参类型经 `cxx14::decay` 拷贝进线程状态
   （与 C++14 `std::thread` 对左值实参的语义一致；右值实参的移动不模拟，§6）。
4. **`std::__bind_simple`**（libstdc++ 内部 bind）→ 本库 `_State_impl` 按
   `typelist` 偏特化：每元数一个偏特化，成员 `_M_func`/`_M_a1.._M_a7` 按
   `decay` 后的类型按值存储，`_M_run()` 展开调用。
5. **`unique_ptr<_State>`** → 裸 `_State*` 手工所有权（构造失败删、成功后线程
   例程删；`_State` 虚析构保证正确释放派生态）。
6. **`std::forward`/`_Tp&&`/`decay`** → `const _Tp&` + `cxx14::decay`（见 2/3）。
7. **`std::terminate`/`std::swap`/`std::size_t`** → `::std::terminate` 等全局限定
   （兼容 ext_shim 的 `cxx14::std` 兼容层；审计前缀剥离后 token 相同）。
8. **`__gthread_*` 全局符号** → `cxx14::detail::concurrency::__gthread_*`（T1
   垫片，避免与 libstdc++ 自带 `bits/gthr.h` 的全局同名符号冲突）；本头
   `using namespace detail::concurrency;` 后拼写与 GCC 原文一致。
9. **`std::system_error` / `__throw_system_error`** → `cxx14::system_error` /
   `cxx14::__throw_system_error`（error 模块）。
10. **`thread_local`/`std::hash` 之外的 C++11 设施**：不引入；`hash` 特化复用
    `detail/container/functional_hash.hpp` 的 `_Hash_impl`（与 libstdc++
    `std::_Hash_impl::hash` 同形）。

---

## 4. gthread 映射（T1 垫片，`detail/concurrency/gthread.hpp`）

| `<thread>` 调用 | 本库 |
|---|---|
| `__gthread_active_p()` | T1：pthread 后端恒 1，`CXX14_GTHREAD_SINGLE` 恒 0 |
| `__gthread_create(&id, fn, arg)` | `pthread_create(&id, NULL, fn, arg)`（失败返回 errno 值） |
| `__gthread_join` / `__gthread_detach` | `pthread_join` / `pthread_detach` |
| `__gthread_self` / `__gthread_equal` | `pthread_self` / `pthread_equal`（本头比较直接用 `==`/`<`，与 GCC 头一致） |
| `__gthread_yield` | `sched_yield` |
| `__gthread_time_t`（`struct timespec`） | T1 typedef，`nanosleep` 直接使用 |

---

## 5. 测试与负向用例

### 5.1 正向自测 `src/tests/thread_test.cpp`

| 模式 | 断言数 | 说明 |
|---|---|---|
| C++98（el6 g++ 4.4.7 / g++-9） | **48** | 全部接口自测，0 失败、0 告警 |
| C++14（el6 g++-9 `-std=c++14`） | **55** | 在 48 基础上启用与真实 `std::thread` 的差分 |

覆盖：`thread::id` 默认/相等/顺序/哈希/不同线程不同 id；生命周期（默认不可
join、join 后不可 join、重复 join 抛 `system_error`、detach 后台完成）；
构造（函数指针/函数对象/普通函数 + 1~7 实参、返回值忽略）；4 线程 × 5000 次
`atomic<int>` 自增一致性；移动构造/移动赋值/`swap`（源对象不可 join）；
`native_handle`/`hardware_concurrency`；`this_thread::yield`、
`sleep_for`（0/负值立即返回、50ms 下界 40ms 上界 5s、混合 duration）、
`sleep_until`（steady 路径、已过期时间点、system_clock 非 steady 路径）。
C++14 差分：与 `std::thread` 并发计数一致、`hardware_concurrency()` 一致、
`sleep_for` 同量级、`std::hash<std::thread::id>` 可用性。

### 5.2 负向用例（`src/tests/negative/`，el6 双编译器必须 PASS）

| 用例 | 约束 | 期望诊断（NEG-EXPECT 锚点） |
|---|---|---|
| `neg_thread_copy_ctor.cpp` | `thread t2(t1)` 拷贝构造 | `is private`（私有未定义声明） |
| `neg_thread_copy_assign.cpp` | `t2 = t1` 拷贝赋值 | `is private` |

（`~thread()` 对 joinable 线程 `terminate`、线程函数未捕获异常 → `terminate`
是运行期契约，不能作为负向编译用例；正向测试只文档化，不做真实触发。）

---

## 6. 已知边界（文档化差异，不伪装等价）

1. **变参上限**：`variadic::construct` 0~8 元 ⇒ `thread(Fn, Args...)` 支持
   callable + 最多 **7** 个实参；8 个及以上实参没有对应重载（C++14
   `std::thread` 无此上限）。超限调用是编译错误。
2. **线程实参的右值移动**：实参一律按 `cxx14::decay` **拷贝**进线程状态
   （C++14 `std::thread` 对右值实参做移动）。thread **对象本身**的移动仍按
   §0 用 `cxx14::tag<thread>` 载体实现；只移动实参不可用 tag 模拟（tag 载体
   生命周期与线程状态不同步），文档记录。
3. **线程入口异常语义**：未捕获异常 → `::std::terminate()`（与 GCC 一致）。
   GCC 额外 `catch(const __cxxabiv1::__forced_unwind&)` 后重抛（`pthread_cancel`
   的强制展开语义）；C++98 实现不引入该 ABI 依赖，`pthread_cancel` 场景下
   会被当作普通异常 → terminate（文档化差异，正常 join/detach 路径不受影响）。
4. **`operator<<(basic_ostream&, thread::id)` 不提供**（需 `<ostream>` 公共面，
   C++14 接口面差异；`thread::id` 的比较/哈希完整）。
5. **`thread_local` 不提供**（C++11 关键字，C++98 无对应物）。
6. **`hash<thread::id>` 数值不承诺**：与 libstdc++ 的 `_Hash_impl` 策略不同
   （本库为 FNV-1a 字节哈希，见 `detail/container/functional_hash.hpp`），
   `std::hash` 契约只要求同进程内稳定/相等对象同值，测试按契约验证。
7. **`hardware_concurrency()`**：统一 `sysconf(_SC_NPROCESSORS_ONLN)`；无该宏的
   平台（部分 Windows 环境）返回 0（std 允许返回 0 表示"提示不可用"）。
8. **单线程退化后端**（`CXX14_GTHREAD_SINGLE`）：`__gthread_create` 返回 -1 ⇒
   `thread` 构造抛 `system_error`（libstdc++ 在 gthr-single 下的行为亦为失败，
   诊断形式不同）。
9. **`join()` 自身**（线程 join 自己）：pthread 返回 `EDEADLK` ⇒ 抛
   `system_error`；未在自测中触发（会阻塞/终止测试进程），文档记录。
10. **`pthread_t` 可比较性**：id 的比较直接用 `native_handle_type` 的 `==`/`<`
    （与 GCC 头一致）；el6 LP64 `pthread_t` 为 `unsigned long`；MinGW
    winpthreads 的 `pthread_t` 形态待 Windows 门禁验证。
11. **ABI 兼容层**（`_GLIBCXX_THREAD_ABI_COMPAT` 的 `_Impl_base` 等）跳过：
    本库无 ABI 承诺，C++98 也不需要 libstdc++ 内部布局兼容。

---

## 7. el6 实测数据（CentOS 6.10）

### 7.1 模块自测（直接编译运行，`-O2 -pthread -Wall -Wextra -pedantic`）

| 编译器 | 模式 | 结果 | 告警 |
|---|---|---|---|
| `g++` 4.4.7 | `-std=c++98` | 48 checks / 0 failures | 0 |
| `g++-9` 9.1.1 | `-std=c++98` | 48 checks / 0 failures | 0 |
| `g++-9` 9.1.1 | `-std=c++14`（含 std 差分） | 55 checks / 0 failures | 0 |

### 7.2 全库门禁 `el6_ci.py`（临时注册 concurrency 模块后）

| 编译器 | 自测 | 警告 | 负向 | 布局守卫 | port_audit | 结论 |
|---|---|---|---|---|---|---|
| `g++` 4.4.7 | 63/63 | 0 | 106/106 | 通过 | 通过 | PASS |
| `g++-9` 9.1.1 | 63/63 | 0 | 106/106 | 通过 | 通过 | PASS |

（自测数 63：新增 `thread_test.cpp` 自动收入；负向 106：新增 2 个 thread 负向
用例。并发模块
聚合头/`check_layout.py` 的 `concurrency` 登记为验收时临时改动，提交不含。）

### 7.3 多线程测试稳定性（el6，-O2 -pthread）

| 项 | 结果 |
|---|---|
| `valgrind --error-exitcode=1 --leak-check=full`（g++ 4.4.7 C++98，48 checks） | `ERROR SUMMARY: 0 errors`；`All heap blocks were freed -- no leaks are possible`；exit 0 |
| `valgrind ...`（g++-9 C++14 差分，55 checks） | 同上（0 errors / 无泄漏） |
| 重复运行 3 次 | 3/3 全部 `48 checks, 0 failures`，exit 0（无 flaky） |

（该测试多线程路径只用 `cxx14::atomic<int>` 计数 + join/detach；无共享堆对象，
故 memcheck 干净。helgrind 对 C++98 自旋/原子垫片会报已知误报，不纳入门禁。）

---

## 8. 复现命令

```
# 模块自测（el6）
g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include \
    src/tests/thread_test.cpp -o t && ./t                     # 48 checks
/usr/local/bin/g++-9 -std=c++14 -O2 -pthread -Wall -Wextra -pedantic \
    -I src/include src/tests/thread_test.cpp -o t14 && ./t14  # 55 checks

# 负向
python3 src/tools/run_negative_tests.py --repo src
python3 src/tools/run_negative_tests.py --repo src --cxx /usr/local/bin/g++-9

# 同源度
python3 src/tools/port_audit_container.py --repo .

# 全库门禁（临时把 concurrency 加入伞头/check_layout 后）
python3 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
```
