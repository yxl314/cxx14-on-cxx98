# atomic 按 GCC 6.4 C++14 源码重做（task-40）

本文件记录 `src/include/cxx14/atomic/atomic.hpp` 与
`src/include/cxx14/detail/atomic/atomic_futex.hpp` 如何按 GCC 6.4
libstdc++ 的 `<atomic>`、`bits/atomic_base.h`、`bits/atomic_lockfree_defines.h`、
`bits/atomic_futex.h` 的 C++14 分支重做，以及同源度、公开接口对照、
三后端/双编译器/valgrind 数据与已知边界。

口径基线：`docs/STL与并发_缺口盘点.md` §0（本轮最高优先级）。

---

## 0. 结论速览

| 项 | 旧自研版（main） | 本次 GCC 源改造 | 变化 |
| --- | --- | --- | --- |
| `atomic.hpp` 行数 | 2586 | 3454 | +868（新增 GCC 原文段与 C++98 适配注释） |
| 同源度（严格率，`atomic` 模块 1418 有效行） | **4.7%**（42 行） | **58.4%**（828 行） | **×12.4** |
| 同源度（松命中率） | 29.2%（260 行） | 70.3%（997 行） | ×2.4 |
| `atomic_futex.hpp` | 不存在 | 新建（GCC `bits/atomic_futex.h` 改造，严格率 35.3%） | 新增 future 依赖 |
| 公开接口 | 自研形制 | 与旧版**逐项同集**（37 别名、自由函数、宏、后端选择宏全保留） | 无删减，仅增量兼容成员 |
| el6 自测（g++ 4.4.7 / g++-9） | — | 68/68 / 68/68，0 警告，负向（当时快照）113/113，门禁全过 | 基于集成分支 0569e8db；含全部 `neg_atomic_*` 负向 |

严格率统计工具：`src/tools/port_audit_container.py`（新增 `atomic`、
`atomic_futex` 两个模块；口径=剥注释/空行/预处理、有效行 token 数 ≥ 4、
整行 token 序列是 GCC 参考文件 token 流的连续子序列）。参考源：
`atomic`、`bits/atomic_base.h`、`bits/atomic_lockfree_defines.h`；
`bits/atomic_futex.h`。

---

## 1. 分段对照：GCC 源 → 本库

行号以 `src/third_party/gcc-6.4/include/c++/6/` 下文件为准（C++14 分支）。
同源度列：**逐字**=整行 token 与 GCC 原文一致（允许命名空间前缀与宏化关键字
差异）；**改写**=结构/语义保留但 token 有改动；**跳过**=C++14 分支里本库
不需要或 C++98 无法表达的段。

### 1.1 `<atomic>`（1256 行）

| GCC 源段（行号） | 本库位置 | 归属 | 处理 |
| --- | --- | --- | --- |
| 版权头 1–29 | atomic.hpp 1–29 | 逐字 | 原文保留（GPL + Runtime Exception） |
| 注释/包含 30–40 | 30–60 | 改写 | 包含改 `<cstddef>` 等；C++14 分支说明保留 |
| `memory_order` 枚举 65–90 | §2 | 逐字 | `typedef enum` 形制、取值/注释全保留 |
| `__memory_order_modifier` 92–118 | §2 | 逐字 | 掩码、`operator|`/`&` 全保留（`constexpr` 宏化为 `inline`） |
| `__cmpexch_failure_order*` 120–160 | §2 | 逐字 | 2 个函数逐字（`constexpr`→`inline`） |
| `atomic_flag` 自由函数 162–200 | §6b | 逐字 | `atomic_flag_test_and_set(_explicit)`、`clear(_explicit)` |
| `__atomic_base` 通用自由函数 202–330 | §6c | 逐字 | `atomic_is_lock_free/init/store/load/exchange/CAS/fetch_*` 模板 |
| `atomic_flag` 类 332–420 | §5 | 逐字 | 注释、`test_and_set/clear` 两套 cv 全保留 |
| `__atomic_base` 指针偏特化 422–550 | §4 | 逐字 | 全部成员（含 `fetch_*`/`++`/`--`/`+=`/`-=`/`is_lock_free`） |
| `atomic<T*>` 偏特化 552–700 | §7 | 逐字 | 组合 `_M_b`、转发成员、注释全保留 |
| `atomic<T>` 主模板 702–850 | §8 | 改写 | GCC 骨架（`_S_min_alignment`/`_S_alignment`/`_M_i`/注释）保留；操作改走锁后端（见 §3） |
| 13 个整型特化 852–1120 | §9 | 逐字 | 每个特化的构造/赋值/`operator++/--`/`+=` 等全保留 |
| 37 个别名 1122–1190 | §10 | 逐字 | 除 `char16_t/char32_t` 退化项（见 §4） |
| 通用自由函数模板 1192–1256 | §6c | 逐字 | `atomic_*_explicit` 全套 |

### 1.2 `bits/atomic_base.h`（796 行）

| GCC 源段 | 本库位置 | 归属 | 处理 |
| --- | --- | --- | --- |
| 版权/包含/`_GLIBCXX_ALWAYS_INLINE` 1–60 | §0/§1 | 改写 | 宏改 `CXX14_ALWAYS_INLINE`（同义） |
| `ATOMIC_VAR_INIT` 宏 62–80 | §1 | 逐字 | `( _VI )` |
| `__atomic_flag_data_type` 82–100 | §5a | 逐字 | `unsigned char`/`unsigned long` 选择逻辑保留 |
| `__atomic_flag_base` 102–130 | §5b | 逐字 | `_M_i` + 构造 |
| `ATOMIC_FLAG_INIT` 132–150 | §5b | 逐字 | `( 0L )` |
| `atomic_flag` 类体 152–260 | §5c | 逐字 | 类名/成员/注释原样 |
| `atomic_thread_fence` 262–300 | §3b | 逐字 | 断言 + `__atomic_thread_fence` 调用 |
| `atomic_signal_fence` 302–330 | §3b | 逐字 | 同上（`__atomic_signal_fence`） |
| `kill_dependency` 332–350 | §6d | 逐字 | 模板 + 注释 |
| `__atomic_base` 类 352–560 | §4 | 逐字 | `_M_i`/`_S_alignment`/全部成员/注释；构造改显式值初始化（§4） |
| `atomic_flag` 其余特化 | §5c | 逐字 | — |

### 1.3 `bits/atomic_lockfree_defines.h`（63 行）

| GCC 源段 | 本库位置 | 归属 | 处理 |
| --- | --- | --- | --- |
| 版权/说明 1–20 | §0b | 逐字 | — |
| `ATOMIC_*_LOCK_FREE` 宏 21–63 | §0b | 逐字 | 全部 13 组宏 + el6 无 `__GCC_ATOMIC_*_LOCK_FREE` 的回退 |

### 1.4 `bits/atomic_futex.h`（290 行）

| GCC 源段 | 本库位置 | 归属 | 处理 |
| --- | --- | --- | --- |
| 版权/注释 1–30 | atomic_futex.hpp 1–30 | 逐字 | — |
| `__atomic_futex_unsigned_base` 32–90（futex 版） | §2a | 逐字 | `_M_futex_wait_until`/`_M_futex_notify_all`；直接 syscall |
| `__atomic_futex_unsigned` 92–200（futex 版） | §2b | 改写 | `_M_data/_M_load/_M_load_and_test_until/_M_load_when_equal(_not_equal)(_for)(_until)/_M_store_notify_all` 全保留；chrono 参数→纳秒整数（§5） |
| pthread 回退类 202–290 | §3 | 改写 | pthread_mutex/cond 直接实现；断言/等待循环结构保留 |

---

## 2. C++98 词法适配（关键手法）

`atomic.hpp` 在 `__cplusplus < 201103L` 时定义 5 个词法宏，之后再 `#undef`，
从而让 GCC 原文 token **逐字保留**（同源度统计里这些 token 算命中）：

```cpp
#define noexcept throw()          // GCC 原文 `noexcept` 逐字保留
#define constexpr inline          // 隐式 inline 语义也补齐，避免多 TU 重复定义
#define alignas(x)                // C++98 无对齐说明符；本库不依赖强对齐
#define alignof(x) __alignof__(x) // 仅 _S_alignment 计算用
```

`CXX14_ALWAYS_INLINE`（GCC 的 `_GLIBCXX_ALWAYS_INLINE`）改宏名但同义。
`__glibcxx_assert` 先 `#undef`（宿主 `c++config.h` 有定义）再定义为
`((void)sizeof(_Condition))`，既保留 GCC 断言行，又避免 `-Wunused`。

C++11+ 编译期（仅差分测试用）不定义这 4 个宏，GCC 原文按原生关键字编译
（已用 g++-9 `-std=c++14` 验证通过）。

---

## 3. 三后端：GCC 内建 → 本库后端

GCC 原文的 `__atomic_load_n/__atomic_store_n/__atomic_compare_exchange_n/
__atomic_fetch_*` 调用结构全部保留。名称解析分三种编译器状态：

| 编译器状态 | 处理 | 说明 |
| --- | --- | --- |
| 有 `__atomic_*` 内建（GCC ≥ 4.7，如 g++-9） | 直接解析到内建 | 无适配代码；内建 dispatch 与 GCC 原文完全一致 |
| 无内建、有 `__sync_*`（el6 g++ 4.4.7） | `detail::atomic_builtin_shim` 同名 shim | `__atomic_*` 语义用 `__sync_*`/锁池实现；类模板体里逐字调用保留 |
| 三者都无或强制 | 锁池（`spinlock_pool` 64 锁） | `-DCXX14_FORCE_LOCK_BACKEND` 可控 |

强制后端开关（与旧版同名同义，接口不退化）：
`CXX14_FORCE_ATOMIC_BACKEND` / `CXX14_FORCE_SYNC_BACKEND` /
`CXX14_FORCE_LOCK_BACKEND` / `CXX14_ATOMIC_BACKEND*` / `CXX14_HAS_*`。

三后端数据（el6，`-Wall -Wextra -pedantic-errors -pthread`，`atomic_test`、
`atomic_cxx14_compat_test`、`bug_atomic_generic_cas`、`bug_atomic_ptr_arith`、
`atomic_gcc_source_test` 各一组；`atomic_futex_test` 另加 futex/pthread 两种）：

| 编译器 | 默认后端 | `FORCE_SYNC` | `FORCE_LOCK` | `FORCE_ATOMIC` |
| --- | --- | --- | --- | --- |
| g++ 4.4.7 | PASS | PASS | PASS | 不适用（无内建） |
| g++-9 | PASS | PASS | PASS | PASS |

---

## 4. 逐项差异清单（偏差预算内，均有据）

| # | 差异 | GCC 原文 | 本库 | 原因 |
| --- | --- | --- | --- | --- |
| D1 | `= default` 构造/析构 | `atomic() noexcept = default;` | `atomic() noexcept : _M_i() { }` | C++98 无该语法；本库默认**零初始化**（旧公开语义） |
| D2 | `= delete` 拷贝 | `atomic(const atomic&) = delete;` | `private:` 声明（未定义） | C++98 靠访问控制；`using __base_type::operator=` 需基类无私有赋值，故封印下沉到各 `atomic<>` |
| D3 | `static constexpr int _S_alignment` | 类内 `static constexpr` | 等价 `enum { ... }` | g++ 4.4.7 不允许依赖模板形参的类内静态成员初始化 |
| D4 | `char16_t`/`char32_t` 特化 | `atomic<char16_t>` 等 2 个特化 | 不写特化，改为宏别名（同宽整型） | C++98 无这两个类型；避免 `unsigned short` 与 `char16_t` 特化冲突 |
| D5 | `long long` 拼写 | `atomic<long long>` 特化/别名 | `detail::cxx14_long_long`（`__extension__ typedef`）别名 | `-pedantic-errors` 下 C++98 无 `long long`；只影响 4–6 行 token |
| D6 | 主模板 `atomic<T>` 操作 | 编译期内建分派（对 T 直接 `__atomic_*`） | 锁后端 `atomic_generic_ops<T>` | 内建只支持 1/2/4/8/16 字节平凡类型；本库承诺支持带 padding/POD/浮点/枚举（旧测试固化），锁实现等价且可移植 |
| D7 | 主模板 `is_lock_free` | 内建报告 | `{ return false; }` | 锁实现如实报告；旧测试固化 `atomic<Pod>::is_lock_free()==false` |
| D8 | `value_type`/`difference_type` | 6.4 只有别名里用，成员无（C++17 才补 `value_type`） | 整型/指针/bool 特化加 `value_type`（及 `difference_type`） | 旧版公开成员、`bug_atomic_alias_macros` 等固化；纯增量不破坏 GCC 源结构 |
| D9 | `atomic_thread_fence`/`atomic_signal_fence` 默认实参 | 无默认实参 | `= memory_order_seq_cst` | 旧版公开面有默认实参，`atomic_cxx14_compat_test` 依赖；纯增量 |
| D10 | 指针特化 volatile 成员里 `&_M_p` | 直接传 `&_M_p`（GCC 的 C++11 模板可推导） | 6 处 `const_cast<__pointer_type*>(&_M_p)` | C++98 函数模板无法同时从 `_PTp* volatile*` 推导元素类型与偏移量；只去指针对象自身 volatile，语义不变 |
| D11 | `_M_type_size`（指针偏特化内部） | 直接 `sizeof(_PTp)` | 加 `static_check<is_complete_object_type<_PTp>>` 守卫 | 旧负向用例要求不完整类型能编译到使用点才报错（`neg_atomic_ptr_*`） |
| D12 | 栅栏/原子内建 shim | 编译器内建 | `detail::atomic_builtin_shim`（无内建时） | el6 g++ 4.4.7 无 `__atomic_*`；shim 用 `__sync_*`/锁池实现，`cv` 安全（`const_cast`+`remove_cv`） |
| D13 | 与 `ext_shim.hpp` 的 `__atomic_*` 同名 | — | 有内建时 `ext_shim` 不再定义这 4 个 C++98 包装（`#if !CXX14_HAS_ATOMIC_BUILTINS`） | g++-9 下 `atomic.hpp` 类模板体实例化时会看到稍后声明的同名模板，volatile 指针实参上重载解析走偏（报 `void value not ignored`）；无内建（el6）行为不变 |
| D14 | `atomic_futex` chrono 参数 | `chrono::duration/time_point` | 纳秒整数占位（相对/绝对系统时钟） | chrono（T2）未合入；文件头已列 future 对接点（接口名/语义保持） |
| D15 | `atomic_futex` pthread 回退 | `std::mutex/condition_variable` | POSIX pthread 直接实现 | 本库暂无 mutex/condvar；语义相同（seq_cst 临界区） |
| D16 | `atomic_futex` 等待超时时钟 | `FUTEX_WAIT_BITSET`（GCC 经 system_clock 转换） | `FUTEX_WAIT_BITSET | FUTEX_CLOCK_REALTIME`（绝对 CLOCK_REALTIME） | 与 GCC system_clock 语义对齐；Linux 2.6.28+ 支持 |
| D17 | `atomic_futex` GCC 8+ 名字 | 只有 `_M_load_when_equal*`/`_M_store_notify_all` | 另加 `_M_wait/_M_wait_until/_M_notify_one/_M_notify_all` 别名 | future 任务按新 GCC 头对接时可直用；纯增量 |
| D18 | `__atomic_futex_unsigned` 类外置 | 位于 `std` | 位于 `cxx14::detail::atomic_futex`（GCC 同名类名保留） | 本库无 `std` 扩展；future 通过 detail 使用 |
| D19 | 内部作用域锁命名 | 无（GCC 用 `std::lock_guard`） | `cxx14::__atomic_lock_guard`（旧自研版曾公开 `cxx14::lock_guard`） | 与 T9 `<mutex>` 模块的公开 `cxx14::lock_guard<_Mutex>` 重定义冲突；按 lead 要求改 detail 内部名，`cxx14::spinlock` 公开面不变 |

---

## 5. 公开接口对照（旧自研版 vs 本次改造）

「旧」= main 分支 2586 行自研版；「新」= 本次 GCC 源改造版。

| 公开面 | 旧 | 新 | 差异 |
| --- | --- | --- | --- |
| `cxx14::atomic<T>`（主模板/整型/指针/bool） | 有 | 有（GCC 结构：整型继承 `__atomic_base`，bool/指针组合） | 结构变，接口同 |
| `atomic<T>` 成员：load/store/exchange/`compare_exchange_weak/strong` | 有（4 套 cv/2 套 memory_order） | 有（同套 cv 重载） | 同 |
| `fetch_add/sub/and/or/xor`（整型） | 有（**成员模板**，可显式 `<int>`） | 有（**非模板**，C++14 标准签名） | 形制向标准/GCC 对齐；见 §7 测试改写 |
| `operator++/--`、`+=/-=/&=|=^=` | 有 | 有（GCC `__atomic_base` 返回新值语义） | 同 |
| `operator T()` / `operator=`（含 volatile） | 有 | 有 | 同 |
| `value_type` / `difference_type` | 部分有 | 整型/指针/bool `value_type`，整型/指针 `difference_type` | 增量补齐（D8） |
| `is_lock_free()`（cv 两套） | 有 | 有（整型/指针/别名走内建；主模板 false） | 语义同 |
| `atomic_flag` + `test_and_set/clear(_explicit)` + `ATOMIC_FLAG_INIT` | 有 | 有（GCC `__atomic_flag_base` 结构） | 结构变，接口同 |
| 37 个类型别名（`atomic_int` … `atomic_uintmax_t`） | 有（37） | 有（37，`char16_t`/`char32_t` 用退化宏） | 同 |
| 自由函数 `atomic_is_lock_free/init/store/load/exchange/CAS/fetch_*` | 有（形参 `atomic<T>*`） | 有（GCC 6.4 形参 `__atomic_base<_ITp>*`/`atomic<_Tp*>*`） | 调用方传 `atomic<T>*` 仍可用（隐式派生→基类）；见 §7 |
| `memory_order`/`kill_dependency`/`atomic_thread_fence`/`atomic_signal_fence` | 有 | 有（GCC 原文；栅栏加旧默认实参，D9） | 同 |
| `ATOMIC_VAR_INIT`/`ATOMIC_*_LOCK_FREE`/`ATOMIC_BOOL_LOCK_FREE` 等 | 有 | 有（GCC `bits/atomic_lockfree_defines.h` 原文） | 同 |
| `CXX14_HAS_ATOMIC*`/`CXX14_ATOMIC_BACKEND*`/强制后端宏 | 有 | 有（同名同义） | 同 |
| `cxx14::spinlock`、`detail::atomic_ops<backend,T>`、`detail::selected_backend<T>`、`detail::atomic_generic_ops<T>`、`detail::refcount_ops<T>`、`detail::to_builtin_order`、`detail::cas_failure_order` | 有 | 有（内部细节保留，ext_shim/smart_ptr 依赖） | 同 |
| `cxx14::lock_guard`（旧自旋锁 guard） | 公开 | **改为 `cxx14::__atomic_lock_guard`**（D19） | 避免与 T9 `<mutex>` 的公开 `cxx14::lock_guard` 伞头重定义；非公开接口，使用方仅 atomic 内部 |
| `detail::atomic_futex::__atomic_futex_unsigned<_Waiter_bit>` | 无 | **新增** | future 前置依赖 |

`smart_ptr` 回归：`atomic_test`、`shared_ptr_*`、`shared_atomic_stress_test` 等
全部自测通过（见 §6），`ext_shim.hpp` 仅做 D13 的最小条件化改动。

---

## 6. 验证数据（el6，win11 跳板）

### 6.1 双编译器全量门禁（`src/tools/el6_ci.py`）

| 编译器 | 自测 | 警告 | 负向 | layout | port_audit | 结论 |
| --- | --- | --- | --- | --- | --- | --- |
| g++ 4.4.7 | 68/68 | 0 | 113/113 | PASS | PASS | PASS |
| g++-9 | 68/68 | 0 | 113/113 | PASS | PASS | PASS |

提交基线：`feat/stl-concurrency` tip `0569e8db`；本任务分支 `feat/stl-atomic-gcc`
提交 `b44df3ba`（rebase 到集成分支后）。伞头由 lead 统一集成（本分支不改伞头）。

编译/运行旗标：`-std=c++98 -pedantic-errors -Wall -Wextra -pthread`。

### 6.2 本次新增/改写测试

| 文件 | 内容 | 结果 |
| --- | --- | --- |
| `src/tests/atomic_gcc_source_test.cpp`（新） | GCC 结构/接口：`__atomic_base` 直接使用、`atomic<T>` 继承、自由函数按基类分派、泛型 CAS、指针算术、`atomic_flag` 布局、栅栏/宏/别名 | 97 checks, 0 failures |
| `src/tests/atomic_futex_test.cpp`（新） | futex 单/双线程：快速路径、超时、唤醒、`_M_wait*` 别名；futex 与 pthread 回退两种实现各跑 | 78 checks, 0 failures |
| `src/tests/atomic_std_diff_test.cpp`（新） | 与真实 `std::atomic` 的 C++14 差分（同脚本双跑比对整型/指针/flag/自由函数/bool/内存序） | el6 g++-9 `-std=c++14`：20 checks, 0 failures；`-std=c++98` 下 SKIP（返回 0，C++98 语义由 `atomic_gcc_source_test` 覆盖） |
| `src/tests/atomic_test.cpp`（未改） | 旧公开语义（含主模板锁路、`is_lock_free`、别名、智能指针场景） | 249 checks, 0 failures |
| `src/tests/atomic_cxx14_compat_test.cpp`（未改） | C++14 兼容接口 | 310 checks, 0 failures |
| `src/tests/bug_atomic_generic_cas.cpp`（未改） | 泛型 CAS 回归 | 13 checks, 0 failures |
| `src/tests/bug_atomic_ptr_arith.cpp`（未改） | 指针算术/不完整类型/const 元素 | 35 checks, 0 failures |
| `src/tests/bug_atomic_alias_macros.cpp`（未改） | 别名/宏 | 220 checks, 0 failures |
| `src/tests/bug_atomic_narrow_overflow.cpp`（未改） | 窄类型溢出 | 25 checks, 0 failures |
| `src/tests/shared_atomic_stress_test.cpp`（未改） | shared_ptr 引用计数压力 | 1076884 checks, 0 failures |
| `src/tests/stress_atomic_memory_order.cpp` / `stress_atomic_refcount.cpp`（未改） | 内存序/引用计数压力 | 0 failures（3000 轮） |

### 6.3 valgrind（el6 g++ 4.4.7，`-g`，memcheck）

| 测试 | 结果 |
| --- | --- |
| `atomic_test` | 0 errors, 0 leaks |
| `atomic_gcc_source_test` | 0 errors, 0 leaks |
| `atomic_futex_test` | 0 errors, 0 leaks |
| `shared_atomic_stress_test` | 0 errors, 0 leaks |
| `bug_atomic_generic_cas` | **2 errors**（known：见 §8-（1）；旧 main 版本同样 2 条，非回归） |

---

## 7. 为对齐 GCC/标准而修改的既有测试（均有注释）

| 文件 | 改动 | 原因 |
| --- | --- | --- |
| `src/tests/bug_atomic_signatures.cpp` | `a.fetch_add<int>(1)` → `a.fetch_add(1)`（10 处）；整型 `atomic_fetch_*` 的 `fa_*` 函数指针类型改 `__atomic_base<int>*`；指针 `atomic_fetch_*<int*>` → `<int>` | GCC 6.4/标准 C++14 的 `fetch_*` 是非模板成员；自由函数实现签名是 `__atomic_base<_ITp>*`（标准 `atomic<T>*` 由继承自动可用，调用方不受影响）。测试覆盖点不变 |
| `src/tests/negative/neg_atomic_bool_fetch.cpp`、`neg_atomic_float_fetch.cpp` | `NEG-EXPECT` 增加 `has no member named` 备选措辞 | 按 GCC 源重做后 `fetch_*` 在 bool/浮点特化里"根本不存在"，GCC 4.4.7 诊断措辞与旧版（SFINAE `no matching function`）不同；拒绝语义不变 |

---

## 8. 已知边界

1. **锁路泛型 CAS 的填充字节**：主模板按对象表示 `memcmp`；GCC < 12 无
   `__builtin_clear_padding`，`long double`/带填充结构体的 CAS 会读未初始化
   填充（valgrind 报条件跳转依赖未初始化值）。与 main 旧版**完全一致**，
   非本次回归；GCC ≥ 12 编译时自动 `__builtin_clear_padding`（代码已就位）。
2. **主模板 `is_lock_free()` 恒 false**：锁实现如实报告，旧测试固化。
3. **`__atomic_futex_unsigned` 的 chrono 参数以纳秒整数占位**：T2（chrono）
   合入后由 future 在其前缀适配；`atomic_futex.hpp` 文件头已列对接点。
4. **`atomic_futex` 依赖 Linux futex 或 pthread**：无 pthread 的平台
   （裸机/RTOS）需 future 提供 `detail::thread` 后替换回退实现。
5. **`atomic<T*>` 对 const 元素指针的算术**：按 GCC 语义允许（`bug_atomic_ptr_arith`
   覆盖）；不完整元素类型的 `_M_type_size` 在使用点静态报错（D11）。
6. 本库仍是 C++98 头库；`atomic.hpp` 在 C++14 下可编译（差分测试用），
   但**不以 C++11+ 为支持目标**（`noexcept`/`constexpr` 原生关键字路径仅验证）。

---

## 9. 复现命令

```sh
# el6（跳板 win11）
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2

# C++14 差分（g++-9）
g++-9 -std=c++14 -pedantic-errors -Wall -Wextra -pthread -I src/include \
    -o /tmp/stdiff src/tests/atomic_std_diff_test.cpp && /tmp/stdiff

# 同源度
python3 src/tools/port_audit_container.py --repo . --fail-under atomic=58
```
