# atomic 模块 · 1.1.4 属性审计报告（explicit / safe-bool / 隐式转换 / move-only）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.4 / **explicit 构造与转换、safe-bool、禁止错误隐式转换、move-only** |
| 模块 | `atomic`（`include/cxx14/atomic/**` + `tests/unit/atomic/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-114-worktrees/atomic` / `ver114/atomic`（基于 1.1.3 tag `4a0f6002` 新建独立 worktree） |
| 参考 | C++14 [atomics.types.generic]/[atomics.types.operations]/[atomics.flag]；**vendored GCC 6.4 `<atomic>`/`bits/atomic_base.h`（C++14 真参考）** 与 GCC 15 std 双列对拍；编译器 **GCC 15 + Clang 22**（C++98/C++14 双模式） |
| 结论 | **P0 = 1（已修复）**：`atomic<T>`/`atomic<bool>`/`atomic<T*>`/`CXX14_ATOMIC_BASE` 的**双 cv 转换运算符**（`operator T() const` + `operator T() const volatile`）在 **Clang `-std=c++98`** 下触发 C++98 [stmt.switch]/2“单一转换函数”规则 ⇒ `switch (atomic<int>)` 等 5 类 switch 语境编译失败（GCC 与 Clang C++14 可用，C++14 合法用法）。1.1.4 将 4 个类的转换运算符合并为**单一 `const volatile` 形态**（非 volatile/const/volatile/const volatile 对象均可调用，1.1.1 volatile 转换语义不变）→ GCC/Clang × C++98/C++14 四配置 48 个语境全部一致。**P0 = 0（其余）**：显式单参构造、值→atomic 隐式拒绝、atomic→值隐式转换、move-only 拷贝封印、重载决议全部与 std 一致（121 表达式 case + 47 trait + 11 C++14 模式 case 对拍）。**P1/B = 2 组**：D 类初始化族（`atomic_flag(bool)`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT`、`atomic_init`，1.1.1 已登记 P1、负向用例锁定）；单一转换运算符的成员指针形态（罕见扩展，B） |
| 验证 | 全量构建（`-j3`）+ `ctest -j3` **308/308 通过**（新增 `atomic_implicit_test` 5 TEST）；负向 atomic 17/17 PASS；g++/clang++ × C++98/C++14 严格档 0 告警；对拍矩阵见 §2 |

## 1. 审计口径与关键事实

- 1.1.4 判级指向：`explicit` 单参构造/转换、safe-bool、C++14 禁止/要求的隐式转换、move-only 拷贝/移动路径。
- 参考：GCC 6.4 头（`-nostdinc++ -I third_party/gcc-6.4/include/c++/6 …`，C++14 真参考）+ GCC 15 std 双 oracle；**编译器覆盖 GCC 15 与 Clang 22**（项目三机严格验证含 macOS Clang）。
- 方法：
  1. **表达式矩阵**：58 + 38 + 21 = **117 case** × 3 列（std15 / std64 / cxx14）：atomic→值转换（全部家族/cv/表达式/赋值返回值/基类）、值→atomic、static_cast、拷贝/move、flag 语境、volatile/重载/三目/数组下标/窄化/自增自减；
  2. **trait 矩阵**：47 项 `is_convertible`/`is_constructible`/copy/move × 3 列；
  3. **转换语境跨编译器矩阵**：48 个语境 × 4 配置（gcc98 / clang98 / gcc14-std / clang14-std），定位 Clang C++98 特有问题；
  4. **C++14 模式探针**：11 项（`= {v}`、`ATOMIC_*_INIT`、`atomic_flag(bool)` 等）× std14 / cxx14 头；
  5. 运行探针 + 新增 gtest（5 TEST）+ 全量 ctest/负向/门禁/严格档。
- 探针（只读资产）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.4-atomic/`（`run_matrix.py`/`run_matrix2.py`/`run_matrix3.py`、`traits_probe.py`、`contexts_probe.py`、`run_cxx14mode.py`、`out/*`）。

## 2. 对拍结果

### 2.1 P0：Clang `-std=c++98` 下 `switch (atomic<T>)` 语境（`out/contexts.txt` → `out/contexts_after.txt`）

48 个转换语境 × 4 配置；**修复前仅 5 个 switch 语境在 clang98 失败**（其余 43 个四配置一致）：

| 语境 | gcc98 | clang98（1.1.3） | gcc14(std) | clang14(std) | clang98（1.1.4） |
|---|---|---|---|---|---|
| `switch (atomic<int>)` | C | **R** | C | C | C |
| `switch (volatile atomic<int>)` | C | **R** | C | C | C |
| `switch (const volatile atomic<int>)` | C | **R** | C | C | C |
| `switch (atomic<bool>)` | C | **R** | C | C | C |
| `switch (CXX14_ATOMIC_BASE<int>)` | C | **R** | C | C | C |
| 其余 43 语境（`int x=a`、`if(a)`、`!a`、`a+1`、`a%2`、`~a`、`a==1`、`arr[a]`、`arr[va]`、`a=(5)`、`a+=1`、重载决议、bool/指针/volatile/const volatile/基类各转换等） | C | C | C | C | C |

修复后 48/48 四配置一致（0 DIFF）。

### 2.2 表达式矩阵（117 case；仅 D 类 1 项 DIFF）

- `out/matrix_after.txt`（58 case）：atomic→值隐式转换全部 COMPILED（int→int/long/double/bool/unsigned、const/volatile/const volatile、bool/指针/void*/const 指针、算术/比较/布尔/三目/switch/数组下标/复合赋值返回值、12 整型特化含 wchar_t 与 long long 载体、基类转换、赋值隐式转换）；值→atomic 隐式全部 REJECTED（`atomic<int> a = 5`、`= true`、`= &v`、参数/返回值/static_cast 拷贝、`f(5)`）；拷贝/move 全部 REJECTED；flag 拷贝/布尔语境/比较全部 REJECTED；**唯一 DIFF**：`atomic_flag f(true)`（std C / cxx R，D 类，见 §4 B1）。
- `out/matrix2_after.txt`（38 case）：volatile/const volatile 形式、指针 const 转换/解引用/算术、重载决议（`f(int)/f(long)`、`f(int)/f(bool)`、`f(void*)/f(bool)`、`f(int*)/f(bool)`、`f(const int*)/f(bool)`、`f(const atomic<int>&)`、`f(atomic<int>&)`、按值传 atomic）、三目、赋值/复合赋值返回值、`*=`/`<<=`（应拒绝）、wchar/char/uchar/short/uint/ulong 转换 —— **0 DIFF**。
- `out/matrix3_after.txt`（21 case）：`swap`/按值返回/prvalue 拷贝初始化/数组初始化/`new`/自赋值（含 volatile/move/const）/volatile 赋值/volatile 与 int& 重载/static_cast<void>/窄化/一元与位运算/自增自减/flag 赋值与 static_cast<bool> —— **0 DIFF**（11 项预期 REJECTED 行三列一致）。

### 2.3 trait 矩阵（47 项，`out/traits_after.txt`）

- 一致（45 项）：`is_convertible<atomic<T> [cv], 值>` = 1（含 const/volatile/const volatile）；`is_convertible<值, atomic<T>>` = 0；`is_convertible<atomic<T>, atomic<T>>` = 0；`is_convertible<atomic<T>, 引用>`（`int&` 0 / `const int&` 1）；`is_constructible<atomic<T>, 值>` = 1（含 double/void* 拒绝）；copy/move constructible/assignable = 0（atomic<int>、atomic_flag、基类）；`is_convertible<atomic_flag, bool>` = 0、`<bool, atomic_flag>` = 0；基类 `is_convertible<base<int>, int>`/`<volatile base<int>, int>`/`<base<int*>, int*>` = 1、`<int, base<int>>` = 0。
- 偏离（2 项，D 类）：`is_constructible<atomic_flag, bool>`、`is_constructible<atomic_flag, int>`：std64/std15 = 1（libstdc++ `atomic_flag(bool)` 扩展），cxx = 0（D 类，见 §4 B1）。

### 2.4 C++14 模式探针（`out/cxx14mode_after.txt`，11 项）

`int x = a`、`atomic<int> a = 5`（R）、`= {5}`、`{5}`、`= {true}`、`= {&v}` 全部与 std14 一致（C/R 相同）；**5 项 DIFF 均为 D 类**：`atomic_flag f = {0}`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT(5)`、`atomic_init(&a, 5)`、`atomic_flag f(true)`（std C / cxx R）。

## 3. P0（已修复）：双 cv 转换运算符导致 Clang C++98 下 `switch` 语境失败

- 位置：`include/cxx14/atomic/atomic.hpp`
  - 整型基类 `CXX14_ATOMIC_BASE<_ITp>`：`operator __int_type() const` + `operator __int_type() const volatile`；
  - 指针基类 `CXX14_ATOMIC_BASE<_PTp*>`：`operator __pointer_type() const` + `const volatile`；
  - `atomic<bool>`：`operator bool() const` + `const volatile`；
  - `atomic<T*>`：`operator __pointer_type() const` + `const volatile`。
- 根因：C++98 [stmt.switch]/2 要求类类型条件“**恰有一个**到整型/枚举的转换函数”（C++11 起改为 contextual implicit conversion，允许重载决议选优）。1.1.1 为补齐 C++14 volatile 读转换同时声明了 const 与 const volatile 两个转换函数：GCC 在 C++98 模式按 C++11 语义选优（接受）；Clang 在 `-std=c++98` 严格按 C++98 规则报 `multiple conversions from switch condition type 'cxx14::atomic<int>' to an integral or enumeration type`（同一类中两个转换函数均到 int）。C++14 合法用法 `switch (std::atomic<int>)` 在 Clang C++98 构建（项目 macOS 严格验证配置）下不可用。
- 修复：4 个类的转换运算符合并为**单一 `const volatile` 形态**（删除非 volatile 转换运算符；保留的 `const volatile` 运算符对非 volatile / const / volatile / const volatile 对象均可调用，实现仍为去 cv 调 `load()`，1.1.1 语义不变）。`atomic_flag` 无转换运算符，不受影响。
  - 依据：单转换函数满足 C++98 [stmt.switch]/2（Clang/GCC 均接受）；`int x = a`、`is_convertible<atomic<T> [cv], T>`、`const int&` 绑定、重载决议、算术/比较/布尔语境全部不变（§2 矩阵复跑与修复前逐行一致）。
- 回归测试：`tests/unit/atomic/implicit_test.cpp::AtomicImplicit.ImplicitConversionFromAtomicValues` 含 `switch (atomic<int>)`、`switch (volatile atomic<int>)`、`switch (const volatile atomic<int>)`、`switch (CXX14_ATOMIC_BASE<int>)`；该测试文件在 **GCC/Clang × C++98 严格档**均编译通过。
- 边界说明（B）：合并后转换运算符的成员指针类型为 `T (atomic<T>::*)() const volatile`（std 同时提供 `const` 版本）；取 `&atomic<int>::operator int` 赋给 `int (atomic<int>::*)() const` 在 C++14 模式 std C / cxx R（罕见扩展用法，登记 B2）。

## 4. P1 / B 登记

| # | 组 | 偏离项 | 说明与判定 | 处置 |
|---|---|---|---|---|
| B1 | **D 类初始化族**（`atomic_flag(bool)`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT`、`atomic_init`） | `atomic_flag f(true)`：std15/std64 C / cxx R；`is_constructible<atomic_flag,bool/int>` std 1 / cxx 0；`atomic_flag f = {0}`、`ATOMIC_FLAG_INIT`、`ATOMIC_VAR_INIT`、`atomic_init`：C++14 模式 std C / cxx R | `atomic_flag(bool)` 是 libstdc++ 实现 `ATOMIC_FLAG_INIT { 0 }` 的**扩展**（C++14 标准未声明该构造；标准仅要求 `ATOMIC_FLAG_INIT` 宏）；`atomic_init`/`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT` 为 C++14 标准项但 C++20 移除。本库按 **D 类（C++20 废弃口径）整体不提供**，见 `docs/API分析/02-atomic.md` D 类、`docs/test-contract/atomic.md` D1/D2/D3，负向用例 `neg_atomic_flag_init_not_provided.cpp` / `neg_atomic_init_not_provided.cpp` 锁定；默认构造确定值（B1/B2）取代之。1.1.1 已登记 P1；本轮写范围不含 `tests/negative`，不能移除负向锁，故保持 D 类 | **P1 延续**（非本轮可修；若未来轮次决定升 A，需同步删除负向用例/契约 D 表/API 分析并加 `atomic_flag(bool)`+宏+`atomic_init`） |
| B2 | 单一转换运算符的成员指针形态 | C++14 模式 `int (atomic<int>::*p)() const = &atomic<int>::operator int;`：std C / cxx R（cxx 仅有 `const volatile` 成员指针） | 1.1.4 P0 修复的代价；标准未要求可取转换函数地址（转换运算符非虚、无地址语义契约）；`is_convertible`/调用语义不变 | **B**（登记；罕见扩展用法） |
| B3 | safe-bool | N/A | atomic 家族**无 safe-bool 类型**：`atomic<int>`/`atomic<bool>`/`atomic<T*>` 向 bool 的转换是 C++14 的**值转换**（`operator T()`，std 同）；`atomic_flag` 无 bool 语境（`is_convertible<atomic_flag,bool>` 0、`if(flag)`/`static_cast<bool>(flag)`/`flag == flag` 均拒绝，std 同）；`test_and_set()` 返回 bool 正常 | **A / N/A** |
| B4 | move-only | A | 拷贝/移动构造与赋值全封（1.1.3：atomic 各特化 + 两个基类）；值→atomic 隐式拒绝（copy ctor deleted 效应，`atomic<T> a = v` 与 std 同为 R）；直构 `atomic<T>(v)`、`static_cast<atomic<T>>(v).load()` 可用；左值/const 源均不可构造 | **A** |

## 5. P2（文档/契约同步，汇总轮处理；本任务写范围外）

1. `docs/test-contract/atomic.md`：新增 1.1.4 测试证据（`implicit_test.cpp`：`AtomicImplicit.*` 5 TEST）；A16/A18/A19 等转换条目可补注“转换运算符单一 `const volatile` 形态（1.1.4，Clang C++98 switch 兼容）”；D1–D3 继续引用负向用例。
2. `docs/API分析/02-atomic.md`：D 类说明可补注 `atomic_flag(bool)` 属 libstdc++ 扩展（C++14 标准仅要求 `ATOMIC_FLAG_INIT`），以及 1.1.4 转换运算符合并。
3. `docs/验证/1.1.1/atomic.md` 的 P1（`atomic_init`/`ATOMIC_*_INIT`/`atomic_flag(bool)`）标注“1.1.4 复核：保持 D 类，非 P0”。

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/atomic/atomic.hpp` | 修改 | 1.1.4 P0：4 个类（整型基类、指针基类、`atomic<bool>`、`atomic<T*>`）的 const/const volatile 双转换运算符合并为单一 `const volatile` 形态（+注释说明） |
| `tests/unit/atomic/implicit_test.cpp` | 新增 | 1.1.4 隐式转换/显式拒绝/重载/switch 语境/move-only/safe-bool/D 类边界回归（5 TEST） |
| `docs/验证/1.1.4/atomic.md` | 新增 | 本报告 |

## 7. 构建与验证（串行，`-j3`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-114-worktrees/atomic \
      -B /home/wpx/桌面/tmp/cxx14-114-build-atomic -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-114-build-atomic -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-114-build-atomic -j3
# 100% tests passed, 0 tests failed out of 308
#   cxx14_test_unit_atomic_implicit_test ... Passed（新增 5 TEST）
#   既有 atomic 11 TU（basic_ops/arithmetic/pointer/types/flag/lockfree/compatibility/
#   concurrency/const_volatile/ref_boundary/special_members）全过
$ python3 tools/run_negative_tests.py --repo . --filter atomic --jobs 3
17 项，FAIL 0 项
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module atomic
全部 PASS
```

严格档（GCC 15 / Clang 22 × `-std=c++98` / `-std=c++14`，`-pedantic-errors -Wall -Wextra -Werror`）：

```text
atomic_strict.cpp（隐式转换 + volatile 转换 + switch 语境 + 基类 switch）：4/4 编译运行通过
implicit_test.cpp：g++ -std=c++98 与 clang++ -std=c++98 严格档均 0 告警
```

对拍资产：
- `out/matrix_after.txt`（58 case，1 D 类 DIFF）、`out/matrix2_after.txt`（38 case，0 DIFF）、`out/matrix3_after.txt`（21 case，0 DIFF）；
- `out/traits_after.txt`（47 trait，2 D 类 DIFF）；
- `out/contexts_after.txt`（48 语境 × 4 配置，0 DIFF；修复前 clang98 5 个 switch 语境 R）；
- `out/cxx14mode_after.txt`（11 项，5 D 类 DIFF）。

## 8. 后续轮次交接

- 汇总轮：§5 文档/契约同步；B1 D 类初始化族是否升 A 由 lead/后续轮次决定（需同步负向用例与契约 D 表）。
- 1.1.5（noexcept/throw）：转换运算符 `throw()`、成员/自由函数异常规范与 `is_nothrow_*` 一致性；B2 成员指针形态不受影响。
- 1.1.6 及以后：atomic 的 implicit-conversion / move-only 面本轮已与 std 全量对齐（除 D 类与 B2）。
