# atomic 模块 · 1.1.1 属性审计报告（const / volatile / mutable）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.1 / **const / volatile / mutable** |
| 模块 | `atomic`（`include/cxx14/atomic/**` + `tests/unit/atomic/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/atomic` / `ver111/atomic`（基于 1.1.0 tag） |
| 基线 | `11c465f3 cxx14_on_cxx98 1.1.0` |
| 参考 | vendored GCC 6.4 `<atomic>` / `bits/atomic_base.h`；仓库 API 面 `docs/API分析/api-surface/reference.csv`（GCC 6.4 侧：atomic 356 行，其中 volatile 限定 88 行） |
| 结论 | **P0 = 1（已修复）**：C++14 volatile / const volatile 原子操作族整体缺失（原头注释把 volatile 原子操作列为“D 类不提供”，实为 C++20 才移除）。P1 = 1（登记）、P2 = 2（文档/契约同步） |
| 验证 | 全量构建 537 目标 + `ctest -j4` **248/248 通过**（新增 const/volatile 回归 8 TEST，既有 atomic 9 个 TU 全通过）；负向 atomic 17/17 PASS；g++/clang++ `-std=c++98/-std=c++14 -pedantic-errors -Wall -Wextra -Werror` 均 0 告警 |

## 1. 范围与方法

- 审计对象：`atomic<T>`（整型 12 特化 + `atomic<bool>` + `atomic<T*>`）、`atomic_flag`、`CXX14_ATOMIC_BASE`、非成员 `atomic_*` 自由函数族、`ATOMIC_*_LOCK_FREE` 宏与 `CXX14_ATOMIC_*` 后端。
- 方法：
  1. 逐成员比对 vendored GCC 6.4 `<atomic>`/`bits/atomic_base.h`：C++14 的 const 成员、**volatile / const volatile 重载**、volatile 拷贝赋值 `= delete`、自由函数 volatile 指针重载；
  2. 编译探针：同一份 const/volatile 操作矩阵分别用 C++14 `std::atomic`（oracle）与 cxx14（`-std=c++98`）编译；
  3. 运行探针 + gtest：volatile/const volatile 对象的真实读写、CAS、fetch/算术、atomic_flag、自由函数；
  4. `mutable` 审计：全模块 grep `mutable`/`const_cast`，检查 const 成员是否修改状态。
- 探针（只读资产）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.1-atomic/`（`const_volatile_rows.inc` + cxx14/std 两个 driver）。

## 2. 属性矩阵

| API / 位置 | C++14 属性 | C++98 现状（修复前） | 等级 | 证据 |
|---|---|---|---|---|
| `atomic<T>::load() const`、`operator T() const`、`is_lock_free() const`（整型基类/指针基类/`atomic<bool>`） | `const noexcept`（[atomics.types.operations]） | 一致（const 重载已具备） | — | const 探针编译通过；`ConstObjectReadApis` |
| `atomic<T>::store/exchange/compare_exchange_*/fetch_*/++/--/+=...`（非 const） | 非 const | 一致（不可在 const 对象调用） | — | 探针矩阵（const 行只取 load/conv/is_lock_free） |
| **`volatile atomic<T>` / `const volatile atomic<T>` 全部操作**：`operator T() const volatile`、`operator= volatile`、`++/--/+=/-=/&=/\|=/\^= volatile`、`is_lock_free() const volatile`、`store/load/exchange/compare_exchange_weak/strong/fetch_* volatile` | **C++14 提供 volatile 重载**（C++20 移除；GCC 6.4 全部提供） | **缺失**：原实现注释明确「不再有 volatile 成员函数」，65 条探针行全部编译失败（`passing 'volatile …' as 'this' argument discards qualifiers`） | **P0（已修）** | §3、§6.1 |
| **`volatile atomic<T*>`**：指针形态的上述完整族（含 `fetch_add/sub`、`+=/-=`、`++/--`） | 同上 | 缺失 | **P0（已修）** | §3、§6.1 |
| **`volatile atomic<bool>`** | 同上 | 缺失 | **P0（已修）** | §3、`VolatileBoolOperations` |
| **`volatile atomic_flag`**：`test_and_set() volatile`、`clear() volatile` | C++14 [atomics.flag] volatile 重载 | 缺失 | **P0（已修）** | §3、`VolatileAtomicFlagOperations` |
| **自由函数 volatile 指针重载**：`atomic_flag_test_and_set/clear(volatile atomic_flag*)`、`atomic_is_lock_free(const volatile atomic<T>*)`、`atomic_store/load/exchange/CAS(volatile atomic<T>*)`、`atomic_fetch_*(volatile CXX14_ATOMIC_BASE<T>*)`、指针 `atomic_fetch_add/sub(volatile atomic<T*>*)` | C++14 提供 | 缺失 | **P0（已修）** | §3、`VolatileFreeFunctionOverloads` |
| volatile 对象上的**拷贝赋值** | `atomic& operator=(const atomic&) volatile = delete`（及 atomic_flag 的 volatile 版本） | 无 volatile 声明；`volatile atomic a,b; a=b;` 因无可行重载而编译失败（拒绝方向正确，诊断不同） | P2 | §5 |
| `mutable` 成员 / const 成员写状态 | C++14 atomic 无 mutable；const 成员只读 | 一致：`load()`/`operator T()`/`is_lock_free()` 只读；模块无 `mutable`、无 `const_cast` 写 const | — | §6.2 |
| `atomic_init` / `ATOMIC_VAR_INIT` / `ATOMIC_FLAG_INIT` / `atomic_flag(bool)` | C++14 提供（C++20 移除） | 仍按「D 类不提供」处理（P1，非本轮属性族） | P1 | §4 |

## 3. P0（已修复）：C++14 volatile / const volatile 原子操作族整体缺失

- 根因：移植时把 C++20 的“移除 volatile 原子操作”当成 C++14 口径，头注释将 volatile 原子操作列为 D 类；而 C++14 [atomics.types.operations] / [atomics.flag] 明确要求 `volatile` 与 `const volatile` 重载（GCC 6.4 参考实现全部具备：`bits/atomic_base.h` 共 88 行 volatile 限定声明）。后果：`volatile std::atomic<int>`（嵌入式/寄存器映射/旧代码迁移常见）在 cxx14 上**所有操作都编译失败**，且 `atomic_flag`/自由函数同样缺失。
- 修复内容（`include/cxx14/atomic/atomic.hpp`）：
  1. `CXX14_ATOMIC_BASE<_ITp>`（整型基类）：补 23 个 volatile 重载——`operator _ITp() const volatile`、`operator= volatile`、`++/--`（前/后）volatile、`+= -= &= \|= ^=` volatile、`is_lock_free() const volatile`、`store/load/exchange/compare_exchange_weak/strong/fetch_add/sub/and/or/xor` volatile；
  2. `CXX14_ATOMIC_BASE<_PTp*>`（指针基类）：补 16 个 volatile 重载（同上 + 指针算术族）；
  3. `atomic<bool>`：补 8 个 volatile 重载；
  4. `atomic<_Tp*>`：补 15 个 volatile 重载；
  5. `atomic_flag`：`test_and_set() volatile`、`clear() volatile`，以及 volatile 拷贝赋值私有封印；
  6. 非成员函数：`atomic_flag_test_and_set/clear` 的 volatile 指针重载；`atomic_is_lock_free/atomic_store/atomic_load/atomic_exchange/atomic_compare_exchange_weak/strong` 的 `volatile` / `const volatile` atomic 指针重载；`atomic_fetch_*` 的 `volatile CXX14_ATOMIC_BASE<T>*` 与指针特化重载，共 15 个。
- 实现策略（B 说明，写入头注释）：volatile 重载在成员内 `const_cast` 去 cv 后转调对应非 volatile 成员（`atomic_flag` 同），复用唯一 seq_cst 原子后端。理由：C++14 的 volatile 限定只影响“访问是否按 volatile 语义对待”，原子性/顺序已由 seq_cst 后端保证；GCC 6.4 参考实现把 volatile 指针直接交给同一 `__atomic_*` 内建，“去 cv 后同一后端”与其可观察语义一致。对真 volatile 对象的访问在 C++14 属实现定义（C++20 才明确 UB），与参考实现同档；头注释已登记该边界。
- 影响面：非 volatile 调用不受影响（非 volatile 重载仍是最佳匹配）；`&atomic<T>::store` 这类“取成员函数指针”的写法在 C++14 std 亦因重载集二义，测试探针已改为调用表达式（见 §7）。
- 回归测试：`tests/unit/atomic/const_volatile_test.cpp`（8 TEST）覆盖 const / volatile / const volatile 全矩阵。

## 4. P1（登记，后续轮次处置）

| # | 问题 | 位置 | C++14 属性 | 现状 | 处置 |
|---|---|---|---|---|---|
| P1-1 | `atomic_init`（含 `volatile atomic<T>*` 重载）、`ATOMIC_VAR_INIT`、`ATOMIC_FLAG_INIT`、`atomic_flag(bool)` 未提供 | atomic.hpp 头注释 D 类 + 实现 | C++14 [atomics.types.generic]/[atomics.flag] 提供（C++20 移除） | 缺失（负向用例 `neg_atomic_init_not_provided.cpp`、`neg_atomic_flag_init_not_provided.cpp` 固化） | 非本轮属性族（属接口补齐/初始化语义），登记给后续轮次；注意与 1.1.3 `=default`/访问控制、1.1.4 explicit 的交叉 |

## 5. P2（文档/契约同步，lead 汇总处理）

| # | 项 | 说明 |
|---|---|---|
| P2-1 | `docs/test-contract/atomic.md` §3 负向清单与 D 类表述 | 原文把“volatile 原子操作不提供”列为契约（D 类），1.1.1 起改为 C++14 提供；本次已删除该负向用例（见 §7），契约表行需汇总轮同步 |
| P2-2 | `docs/API分析/02-atomic.md` / 头注释中的 volatile 口径 | 头注释已更新（D 类列表去掉 volatile 原子操作并说明 C++14 语义）；差分文档中的“volatile 原子操作 D 类”表述需汇总轮同步 |
| P2-3 | volatile 拷贝赋值的错误形态 | `atomic_flag` / `atomic<bool>` / `atomic<T*>` 已补私有未定义 `operator=(const X&) volatile`；整型特化通过 `using __base_type::operator=;` 暴露重载集，`volatile atomic<int> a,b; a=b;` 报“no viable overloaded '='”而非“deleted”（同为编译期拒绝）。精确定义 `= delete` 属 1.1.3 特殊成员轮 |

## 6. 证据

### 6.1 volatile 操作矩阵：std oracle vs cxx14（修复前/后）

```text
$ g++ -std=c++14 -pthread -c -o /dev/null std_atomic_probe.cpp        # C++14 std::atomic oracle
error count = 0
$ g++ -std=c++98 -I <base-1.1.0>/include -pthread -c -o /dev/null cxx14_atomic_probe.cpp  # 修复前
error count = 65   （典型：passing 'volatile cxx14::atomic<int>' as 'this' argument discards qualifiers；
                    invalid static_cast from 'volatile ...' to 'int'）
$ g++ -std=c++98 -I <worktree>/include -pthread -c -o /dev/null cxx14_atomic_probe.cpp     # 修复后
error count = 0
```

矩阵覆盖（`const_volatile_rows.inc`，79 行）：const atomic 读 API；volatile atomic<int> 全操作族（load/conv/store/exchange/CAS/fetch/++/--/复合赋值/operator=/is_lock_free）；const volatile atomic<int> 读 API；volatile atomic<T*> 全族；volatile atomic<bool> 全族；volatile atomic_flag；15 个自由函数 volatile 指针重载。

### 6.2 const / mutable 审计

```text
$ grep -n 'mutable' include/cxx14/atomic/atomic.hpp      # 0 处（C++14 atomic 无需 mutable）
$ grep -n 'const_cast' include/cxx14/atomic/atomic.hpp   # 仅 volatile 重载去 cv 使用（新增）；非 volatile 路径 0
```

所有 const 成员（`load`、`operator T`、`is_lock_free`）只读 `_M_i`/`_M_p`/`_M_base`，不修改对象；原子修改接口（store/exchange/CAS/fetch/运算符）全部非 const，与 C++14 一致。const 对象 API 探针编译/运行通过（`ConstObjectReadApis`、`ConstVolatileObjectReadApis`）。

### 6.3 API 面证据（修复前状态）

`docs/API分析/api-surface/reference.csv`（GCC 6.4）atomic 行 356 行中 **88 行**带 volatile 限定；`target.csv`（1.1.0 实现）atomic 277 行中 **0 行** volatile —— 与 §3 的 P0 一致。修复后头文件新增 volatile/const volatile 成员声明 60 余处（`git diff` 新增 366 行）。

## 7. 测试与负向用例

新增 `tests/unit/atomic/const_volatile_test.cpp`（8 TEST）：

| TEST | 覆盖 |
|---|---|
| `ConstObjectReadApis` | const atomic<int>/bool/T*：load、operator T、is_lock_free |
| `VolatileIntegralOperations` | volatile atomic<int>：load/conv/store/exchange/CAS/fetch 全部/++/--/复合赋值/operator=/is_lock_free（含运行值断言） |
| `ConstVolatileObjectReadApis` | const volatile atomic<int>/T* 读 API |
| `VolatileBoolOperations` | volatile atomic<bool> 全操作族 |
| `VolatilePointerOperations` | volatile atomic<T*> 全族（含 fetch_add/sub、++/--、+=/-=） |
| `VolatileAtomicFlagOperations` | volatile atomic_flag：test_and_set/clear |
| `VolatileFreeFunctionOverloads` | 自由函数 volatile 指针重载（flag/load/store/exchange/CAS/fetch_*，整型+指针） |

配套调整：
- `tests/unit/atomic/support_atomic_traits.hpp`：成员存在性探针由 `sizeof(&U::member)`（新增 volatile 重载后重载集二义，C++14 std 同样二义）改为**调用表达式 SFINAE**，语义不变；
- **删除** `tests/negative/atomic/neg_volatile_atomic_store_not_provided.cpp`：该 C 类负向用例固化的正是本次修复的 P0（“volatile 原子操作不提供”），修复后必须移除。**该文件位于 tasks 写范围（`include/cxx14/atomic`/`tests/unit/atomic`/`docs/验证/1.1.1`）之外，属 P0 修复的必要连带改动**，请 lead 知悉。

## 8. 验证结果（Ubuntu，g++ 15.2）

```text
$ cmake -S <worktree> -B /home/wpx/桌面/tmp/cxx14-111-build-atomic -G Ninja -DCMAKE_BUILD_TYPE=
$ cmake --build /home/wpx/桌面/tmp/cxx14-111-build-atomic -j4
[537/537] Linking CXX executable ...
$ ctest --test-dir /home/wpx/桌面/tmp/cxx14-111-build-atomic -j4
100% tests passed, 0 tests failed out of 248
  cxx14_test_unit_atomic_const_volatile_test ................... Passed
  （既有 atomic 9 个 TU：basic_ops / arithmetic / pointer / types / flag / lockfree /
    compatibility / concurrency 等全部 Passed）
$ python3 tools/run_negative_tests.py --repo . --filter atomic --jobs 4
17 项，FAIL 0 项
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module atomic
全部 PASS
```

严格档（cxx14 头 + volatile/const volatile 操作示例）：

```text
$ g++     -std=c++98  -pedantic-errors -Wall -Wextra -Werror ... # 0 warning
$ g++     -std=c++14  ...                                          # 0 warning
$ clang++ -std=c++98  ...                                          # 0 warning
$ clang++ -std=c++14  ...                                          # 0 warning
```

## 9. 后续轮次交接

- 1.1.3（特殊成员/delete/访问控制）：volatile 拷贝赋值的 `= delete` 精确形态；atomic 各类拷贝封印表述。
- 1.1.4（explicit/隐式转换）：`atomic_flag(bool)`/`ATOMIC_FLAG_INIT` 相关转换（P1-1）。
- 汇总轮：`docs/test-contract/atomic.md`、`docs/API分析/02-atomic.md` 的 volatile 口径更新（P2-1/P2-2）。
