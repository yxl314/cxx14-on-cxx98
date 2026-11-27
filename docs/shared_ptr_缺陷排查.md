# shared_ptr / weak_ptr / shared_ptr_atomic 深度对抗性缺陷排查报告

分支：`feat/bughunt-shared`（基线 main `8b84f20`；首个提交 `536fa7f`，本报告含后续追加提交）
范围：`src/include/cxx14/smart_ptr/{shared_ptr_base,shared_ptr,shared_ptr_atomic,smart_ptr}.hpp`、
`src/include/cxx14/detail/ext_shim*.hpp`、`src/tests/`（仅新增回归测试）、本文件。
约束：不改动其它模块、不修改 CMake/README；跨模块问题只记录不改。

---

## 1. 结论摘要

本轮以"构造对抗性用例 + 三档原子后端重编 + 多线程压力 + 消毒器/valgrind +
与 GCC 6.4 `std::shared_ptr`（C++14）差分"的方式排查，共确认并修复 **5 个缺陷**
（前 3 个为首轮，后 2 个为 Lead 交办 / g++-9 门禁新增）：

| # | 缺陷 | 严重度 | 影响面 | 回归测试 |
|---|------|--------|--------|----------|
| 1 | `make_shared` / `allocate_shared` 对 over-aligned 用户类型返回错位对象 | 高（UB，UBSan alignment 可检出） | 所有扩展对齐类型（32/64 字节对齐等） | `src/tests/shared_ptr_bug_align_test.cpp` |
| 2 | `unique_ptr<Y, D&>` → `shared_ptr` 时，删除器写成 `operator()(Y*&)` 无法编译 | 中（GCC 6.4 可编译的合法用法，移植版拒绝） | 引用型删除器 + 指针非 const 左值引用签名 | `src/tests/shared_ptr_bug_ref_deleter_test.cpp` |
| 3 | C++11/14/17 下 `std::binary_function` 触发 `-Wdeprecated-declarations` | 低（告警，非运行期） | `less<shared_ptr>` / `owner_less<*>` 的实例化 TU | warning 探针（见 §3/§4；构建期 0 告警） |
| 4 | **F1**：`shared_ptr<void> p((void*)0)` 本应编译失败却通过（丢失 GCC 6.4 的两条 `static_assert`） | 中高（类型安全/`delete void*` UB） | 裸 `void*` / 不完整类型构造 | `src/tests/negative/neg_shared_ptr_void_from_raw.cpp` + 正向 `shared_ptr_bug_void_raw_test.cpp` |
| 5 | el6 GCC 9.1.1 `-std=c++98` 下 `ext_shim_end.hpp` 的 `#pragma pop_macro` 触发 `-Wvariadic-macros` | 低（告警，阻断 g++-9 0 告警门禁） | 所有包含共享指针头的 TU | el6_ci 0 告警（g++ 4.4.7/9.1.1） |

其余重点怀疑面（控制块并发、weak lock、异常回收、弱引用延迟释放、5~8 元参数、
有状态分配器、aliasing/cast、`enable_shared_from_this` 多/虚继承、原子自由函数、
ext_shim 宏 push/pop）经对抗性测试未发现新的运行期缺陷，详见 §3。

---

## 2. 缺陷详情

### 2.1 缺陷 1：over-aligned 类型的 `make_shared` / `allocate_shared` 对象错位

**现象**：对 `__attribute__((aligned(64)))` 的用户类型，`make_shared` /
`allocate_shared` 返回的对象地址不是 64 的倍数（32 字节对齐同理）。这是未定义
行为；UBSan `-fsanitize=alignment`、以及依赖 SIMD/原子指令的类型会直接出错。

**最小复现**（修复前 `failures=200`）：

```cpp
struct __attribute__((aligned(64))) A64 { char c; A64() : c(0) { } };
cxx14::shared_ptr<A64> p = cxx14::make_shared<A64>();
// 修复前：reinterpret_cast<std::size_t>(p.get()) % 64 != 0
// 修复后：恒等于 0；g++/clang × C++98/11/14/17 全绿
```

**根因**（两处叠加，均在 `detail/ext_shim.hpp`）：

1. `__aligned_buffer` 只用 `long double / double / void* / long` 把 union 的对齐
   抬到基础对齐（x86-64 为 16），没有按 `__alignof__(_Tp)` 强制对齐，导致控制块内
   内嵌对象的偏移只保证 ≤16 字节对齐；
2. `_Sp_default_allocator::allocate` 用 `::operator new` 分配控制块；C++98/11/14 的
   `operator new` 只保证基础对齐，超过基础对齐的类型会得到未对齐地址
   （C++17 的 aligned new 不适用于本库的纯 C++98 目标）。

**修复**：

- 新增 `_Sp_aligned_marker<_Tp>`：`char` 字段 + `__attribute__((aligned(__alignof__(_Tp))))`，
  作为 `_Sp_aligned_buffer::_Storage` 的 union 成员，使控制块内缓冲区的对齐 ≥
  `__alignof__(_Tp)`（对普通类型不改变大小/对齐）；
- `_Sp_default_allocator`：仅当 `__alignof__(_Tp) > __alignof__(long double)` 时改用
  `malloc + 手工对齐`（在返回地址前保存原始 malloc 指针，`deallocate` 对称 `free`），
  其它类型仍走 `::operator new/delete`，常规路径零变化；
- 仍是**单次分配**（对象与控制块在同一块内存里），不引入额外分配。

**回归测试**：`src/tests/shared_ptr_bug_align_test.cpp`
（64 字节 `make_shared`、32 字节 5 元 `make_shared`、`allocate_shared`、weak.lock
后地址仍对齐、普通类型对照；21 checks）。

**验证**：修复前 UBSan 可报错、地址断言失败；修复后 g++ 15 / clang 22 ×
C++98/11/14/17、ASAN+UBSAN、valgrind（dev 与 el6）全部通过。

### 2.2 缺陷 2：引用型删除器 + `operator()(Y*&)` 的 unique_ptr→shared_ptr 转换编译失败

**现象**：

```cpp
struct D { void operator()(int*& p) { delete p; p = 0; } };
D d;
cxx14::unique_ptr<int, D&> up(new int(11), d);
cxx14::shared_ptr<int> sp(cxx14::move(up));   // 修复前：编译错误
// error: no match for call to '(D)(int* const&)'
```

GCC 6.4 的 `std::shared_ptr(unique_ptr&&)` 用 `std::reference_wrapper<D>` 归一化
引用型删除器，其 `operator()` 以完美转发把控制块内的指针成员（左值）传给删除器，
因此 `operator()(Y*&)` 是合法的；我们的纯 C++98 移植版 `reference_wrapper::operator()`
只接收 `const _A&`，非 const 左值引用签名无法绑定。

**修复**（`detail/ext_shim.hpp` 的 `reference_wrapper`）：在原有 `operator()(const _A&)`
之外增加 `operator()(_A&)` 重载——左值实参按非 const 左值传递（`_Sp_counted_deleter::_M_dispose`
传入的 `_M_ptr` 正是左值成员），右值/const 实参仍走 const 重载。构造仍用
`const _Tp&`（C++98 的 `allocator_traits::construct(const _A&)` 中转需要，见代码注释）。

**回归测试**：`src/tests/shared_ptr_bug_ref_deleter_test.cpp`
（引用型删除器 `unique_ptr<int, D&>` → `shared_ptr<int>`，删除器被调用一次、收到的
指针非空并可置空；值删除器对照组；11 checks）。

**验证**：修复后 g++/clang × C++98/14 编译运行通过；GCC 6.4 测试集
`shared_ptr/cons/unique_ptr_deleter_ref_1` 由 FAIL-LIB 恢复为 PASS（68/68 PASS）。

### 2.3 缺陷 3：C++11+ 的 `std::binary_function` 弃用告警

**现象**：以 C++11/14/17 编译本库时，`shared_ptr_base.hpp` 的 `_Sp_less` /
`_Sp_owner_less` 继承 `std::binary_function`，在 libstdc++ 上触发
`-Wdeprecated-declarations`（`std::binary_function` C++11 弃用、C++17 移除）。

**修复**（`detail/ext_shim.hpp` 的两处 `cxx14::std` / `cxx14` 命名空间）：
`__cplusplus >= 201103L` 时改用本地等价的 `binary_function`（`first_argument_type /
second_argument_type / result_type` 三个 typedef 与原版一致），C++98 仍
`using ::std::binary_function`，保持 C++98 行为与逐字保真。

**验证**：`warn_probe.cpp`（实例化 `less<shared_ptr>`、`owner_less<shared_ptr>`、
`owner_less<weak_ptr>`、`atomic_*` 自由函数）在
**g++ 15 + clang 22 × C++98/11/14/17** 共 8 种组合下，以
`-Wall -Wextra -Wdeprecated-declarations -pedantic -Werror` 编译全部通过（0 告警）。

### 2.4 缺陷 4（F1）：裸 `void*` 构造 `shared_ptr<void>` 应被拒绝却通过

**现象**：`cxx14::shared_ptr<void> p((void*)0);` 编译通过。GCC 6.4 的
`bits/shared_ptr_base.h:884-886` 在 `__shared_ptr(_Tp1*)` 里用两条静态断言拒绝
`_Tp1` 为 void / 不完整类型：

```cpp
static_assert( !is_void<_Tp1>::value, "incomplete type" );
static_assert( sizeof(_Tp1) > 0, "incomplete type" );
```

本移植在 `shared_ptr_base.hpp:1129-1134` 的对应构造函数里丢失了这两条约束，
于是 `delete void*` 这类未定义行为可以静默通过编译。`shared_ptr<void>` 只能来自
转换/别名构造（控制块必须知道原对象的删除方式），不能直接接管裸 `void*`。

**修复**：在该构造函数体内恢复等价的 C++98 编译期拒绝（依赖型静态断言，
`type_traits` 的 `CXX14_STATIC_ASSERT_DEPENDENT`）：

- `!is_void<_Tp1>::value`；
- `_Sp_complete_size<_Tp1>::value > 0`——新增的 `_Sp_complete_size` 把 void 的
  尺寸特化为 0，避免直接写 `sizeof(_Tp1)` 在 `_Tp1=void` 时构成 `sizeof(void)`
  （GCC 4.4 会把它当扩展接受）；非 void 的不完整类型仍在 `sizeof` 处报错，
  与 GCC 的 `static_assert(sizeof(_Tp1)>0)` 拒绝效果一致。

**回归**：
- 负向：`src/tests/negative/neg_shared_ptr_void_from_raw.cpp`（NEG-EXPECT 命中
  `incomplete type`/`static_assertion<false>`，NEG-LINE 指向 `(void*)0` 构造行；
  el6 g++4.4.7 与 GCC 9.1.1 均 PASS）；
- 正向：`src/tests/shared_ptr_bug_void_raw_test.cpp` 守住所有合法 `shared_ptr<void>`
  用法（`int*` 裸指针、`shared_ptr<int>/<A>` 转换、别名构造、`weak_ptr<void>`、
  空指针/ reset/swap；18 checks），防止静态断言过度拒绝。

### 2.5 缺陷 5：el6 g++-9 `-Wvariadic-macros`（宏恢复阶段）

**现象**：el6 GCC 9.1.1 以 `-std=c++98 -Wall -Wextra -pedantic` 编译任何包含
共享指针头的 TU，都会在 `detail/ext_shim_end.hpp` 的
`#pragma pop_macro("__glibcxx_assert")` 处报
`-Wvariadic-macros`。该告警由预处理器在 pop_macro 处发出，**不受
`#pragma GCC diagnostic` 控制**（文件内原有的 `CXX14_DIAG_IGNORE_VARIADIC` 在
g++-9 上无效；GCC 4.4 不会报此告警）。

**修复**：在 `ext_shim_end.hpp` 顶部（注释之后、`#ifdef CXX14_EXT_SHIM_ACTIVE`
之前）加 `#pragma GCC system_header` + 原因注释，把该文件整体标记为系统头，
定点屏蔽宏恢复动作产生的告警，不影响其它头（g++ 4.4/9、Clang 均接受该 pragma）。

**验证**：el6 GCC 9.1.1 的 `-Wvariadic-macros` 2 行 → 0；g++4.4.7 保持 0 告警。
（同机 g++-9 另发现 `unique_ptr.hpp:135` 的 `-Wc++11-compat` 属既有实现、不在本
任务写权限内，已由 unique-dev task-19 的 `detail/nullptr_obj.hpp` 定点修复覆盖，
见 §4.2。）

---

## 3. 对抗性排查覆盖面（未发现新缺陷的面）

| 面 | 手段 | 结果 |
|----|------|------|
| 控制块并发（拷贝/赋值/reset/析构/weak lock） | 6~8 线程 × 3~20 万次压力；`shared_ptr_atomic` 槽 CAS/exchange/store 与普通拷贝混合；构造==析构计数 | 通过；TSAN 0 race（`-fsanitize=thread`） |
| `_M_release` dispose/destroy 两阶段、weak 计数延迟释放 | 弱引用存活期间对象已析构但内存未回收；`expired/lock` 语义；长压力 | 通过；ASAN/valgrind 无泄漏/无重复释放 |
| make_shared / allocate_shared | 单次分配计数、原地构造、ctor 抛异常回收、5~8 元、有状态分配器、`const T`、LWG2070 分配器钩子 | 通过（除 over-aligned 缺陷，已修） |
| 异常安全 | 控制块分配失败时 `delete __p`／调用删除器；`reset(new T)` 分配失败强保证；`-fno-elide-constructors` + ASAN | 通过 |
| aliasing ctor / 4 种 cast / `shared_ptr<void>` / `const T` | 与 `std::shared_ptr` 逐观察对照 | 通过 |
| `enable_shared_from_this` | 非零偏移多继承、虚继承菱形、基类启用/派生对象、const 对象、非 shared 对象 `bad_weak_ptr`、make_shared 路径 | 通过 |
| weak_ptr | lock/expired/use_count/reset/swap/owner_before、与 shared 混合比较 | 通过 |
| `shared_ptr_atomic` | load/store/exchange/CAS（成功+失败 expected 更新）/weak 转发/is_lock_free、并发压力 | 通过 |
| 三档原子后端 | `-DCXX14_FORCE_SYNC_BACKEND` / `-DCXX14_FORCE_LOCK_BACKEND` 重编重跑压力 | 通过（每档 6~8 线程 × 5~20 万次） |
| ext_shim 宏 push/pop | 多次包含、不同包含顺序、include 后宿主宏状态 / `nullptr`/`final` 不泄漏 / 继续使用 `<vector>/<string>` | 通过 |
| 与 GCC 6.4 `std::shared_ptr` 差分（C++14） | 49 项可观察语义（use_count/expired/lock/owner_before/cast/void/const/esft/bad_weak_ptr what()/分配器/5~8 元等） | 0 不一致 |
| 编译期拒绝（F1） | `void*`/不完整类型裸指针构造 shared_ptr 应被拒绝；负向 + 正向守卫 | 通过（见 §2.4） |
| 警告 | 8 种编译器×标准组合 `-Werror` + el6 两编译器 `el6_ci.py`（0 告警门禁） | 通过（见 §4） |

---

## 4. 验证矩阵（el6 单机，当时验收环境；现为三端）

> 流程约定（历史）：当时 pad 与开发机不编译/运行代码，**所有编译/运行/测试在 el6
> （CentOS 6.10，g++ 4.4.7 默认 + GCC 9.1.1 `/usr/local/bin/g++-9`，无
> CMake、无 ASAN/UBSAN 运行库）执行**；消毒器由 valgrind-3.8.1 代替；统一门禁
> 用 `src/tools/el6_ci.py`（等价 ctest：逐个编译运行 `src/tests/*.cpp`、负向、
> layout、port_audit，并要求 0 告警）。

### 4.1 el6 g++4.4.7（默认，主验收）

- `python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2 --skip-gcc-tests`
  → **PASS**：自测 **18/18**、警告 **0**、negative **49/49**、layout、port_audit；
- 自测含：原有 14 个 + 首轮 3 个缺陷回归 + F1 正向守卫 `shared_ptr_bug_void_raw_test`
  （18 checks）；
- valgrind-3.8.1（`--error-exitcode=9 --leak-check=full`）：
  `shared_ptr_bug_align_test`(21)、`shared_ptr_bug_ref_deleter_test`(11)、
  `shared_ptr_bug_void_raw_test`(18)、`shared_ptr_test`(191)、
  `diamond_resource_test`(63)、`shared_atomic_stress_test`（6 线程×3 万次 +
  shared_from_this 并发，1,076,884 checks）全部 0 错误、0 泄漏；
- 负向（历史快照 49 例；当前 84/84）：含新增 `neg_shared_ptr_void_from_raw`（PASS）；
- `port_audit.py`：结构覆盖齐全、可保留改动在门槛内；`check_layout.py`：合规。

### 4.2 el6 GCC 9.1.1

- `python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2 --skip-gcc-tests`
  → 自测 **18/18**、negative **49/49**、layout、port_audit 全部通过；
- 告警：ext_shim_end 的 `-Wvariadic-macros` 已由 §2.5 修复（2 行 → 0）；
  剩余 `unique_ptr.hpp:135` 的 `-Wc++11-compat`（`nullptr` 标识符，g++-9 的
  preprocessor 告警不受 diagnostic pragma 控制）属既有实现、不在本任务写权限内；
  该告警由 unique-dev（task-19）的定点修复覆盖：把 `_Nullptr_obj` +
  `cxx14::nullptr` 对象抽到新 `src/include/cxx14/detail/nullptr_obj.hpp`
  （`#pragma GCC system_header`），`unique_ptr.hpp` 改为 include 该头。Lead 已在
  el6 原型验证该方案使 g++4.4.7/g++-9 双 0 警告；本任务整合后复验即可。
- GCC 6.4 测试集（profile=cxx98，host 编译器 GCC 9.1.1）：
  **137 项，历史快照 68 PASS / FAIL-LIB 0**（其余为测试源码 C++11 / 硬 SKIP），与开发机
  历史数据一致；g++4.4.7 宿主库无法编译 GCC6.4 testsuite 辅助头（环境限制）。

### 4.3 开发机历史数据（仅辅助参考，不作最终依据）

首轮在开发机（g++15/clang22）曾验证：ctest（历史快照 20 项；当前 84/84）、GCC 68/68、负向（历史快照 48 例；当前 84/84）、
ASAN/UBSAN 全绿、TSAN 0 warning、valgrind 无泄漏、与 `std::shared_ptr`（C++14）
49 项语义差分 0 不一致、8 种编译器×标准组合 `-Wdeprecated-declarations -Werror`
0 告警。最终结论以上述 el6 数据为准。

## 5. 复现与回归命令（el6；当时流程，现为三端）

```bash
# 源码同步到 el6:/tmp/shared-dev/ 后，在 el6 上执行：
cd /tmp/shared-dev
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2 --skip-gcc-tests
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2 --skip-gcc-tests

# 只看自我测试/负向细节：
g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I src/include \
    src/tests/shared_ptr_bug_void_raw_test.cpp -o /tmp/void_raw && /tmp/void_raw
python3.11 src/tools/run_negative_tests.py --repo src --cxx g++ --jobs 2

# valgrind（代替 ASAN/UBSAN）
valgrind -q --error-exitcode=9 --leak-check=full /tmp/void_raw

# GCC 6.4 测试集（host 编译器 GCC 9.1.1；g++4.4.7 宿主库不兼容 testsuite util）
python3.11 src/tools/run_gcc_tests.py --profile cxx98 --jobs 2 --cxx /usr/local/bin/g++-9
```

## 6. 已知边界（本轮未改，供后续评估）

以下为纯 C++98 移植的既有边界，不属本次修复范围，也不影响三条验收线：

1. **函数引用型删除器**：`unique_ptr<int, void(&)(int*)>` → `shared_ptr` 在
   GCC 6.4 `std::shared_ptr` 下可编译运行；本移植的 `reference_wrapper` 构造参数是
   `const _Tp&`，对函数类型 `const void(int*)&` 非法，故该用法仍不可用
   （对象引用型删除器已由缺陷 2 修复覆盖）。
2. **C++11 `nullptr` 字面量 + 删除器的构造**：`shared_ptr<int>(nullptr, deleter)`
   这类写法在 C++98 语法下无法表达（移植版 `nullptr_t` 是为内部零指针常量提供
   的类型别名），相关 testsuite 用例按设计 SKIP。
3. **`reinterpret_pointer_cast`**：GCC 6.4 的 C++14 面本就没有（C++17 才有），
   本库不提供，属预期。
