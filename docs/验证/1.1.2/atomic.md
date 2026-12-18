# atomic 模块 · 1.1.2 属性审计报告（ref 限定 / 左右值调用 / const& 边界 / volatile 互操作）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.2 / **ref 限定（`&`/`&&`、const&/const&&、左右值调用、volatile 互操作）** |
| 模块 | `atomic`（`include/cxx14/atomic/**` + `tests/unit/atomic/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/atomic` / `ver112/atomic`（基于 1.1.1 tag `b232d8dd` 新建独立 worktree） |
| 参考 | C++14 [atomics.types.generic]/[atomics.types.operations]/[atomics.flag]；vendored GCC 6.4 `<atomic>`/`bits/atomic_base.h`（C++14 分支） |
| 结论 | **P0 = 1（已修复）**：12 个 integral 特化的 `atomic& operator=(const atomic&) volatile = delete` 在 1.1.1 遗漏（bool/指针/flag 已封印），导致 `volatile atomic<int> a; atomic<int> b; a = b;`（及 const 源）经“值转换 + `operator=(int) volatile`”静默编译——C++14 该重载 deleted，属“C++14 明确禁止但 cxx14 可调用”。P1/B = 3 项登记；P2 = 2 项（文档/契约同步） |
| 验证 | 全量构建 + `ctest -j4` **268/268 通过**（新增 `atomic_ref_boundary_test` 5 TEST）；负向 atomic 17/17 PASS；**240 项表达式 cv/左右值对拍 std 0 mismatch**；g++/clang++ 严格档 0 告警 |

## 1. 审计口径与关键事实

- **C++14 `std::atomic` 没有 `&`/`&&` ref-qualified 成员**：逐头检查 vendored GCC 6.4 `<atomic>`/`bits/atomic_base.h`，ref-qualified 成员数为 0 ⇒ “ref 限定缺失”不适用；本轮 ref 语义落在：无 ref 限定成员在**左值/右值对象**上的可调用性、`const&`/`const&&` 边界（const 对象只读、const 源不可拷贝/构造）、**volatile 互操作**（volatile 对象全操作族、volatile↔非 volatile 的构造/赋值/绑定）。
- 方法：
  1. **全表达式对拍矩阵**：atomic<int>/bool/int*/flag × cv{plain,const,volatile,const volatile} × 操作集（load/store/exchange/CAS/fetch/++/--/复合赋值/operator=/转换/is_lock_free）× 左值/右值对象 = **240 个 case**，同一源码分别以 C++14 std（oracle）与 cxx14（`-std=c++98`）编译，比较 COMPILED/REJECTED；
  2. **cv 构造/赋值边界矩阵**：21 个 case（拷贝、const 源、volatile 源、const→volatile 赋值、volatile→volatile 赋值等）三档对照（std14 / 1.1.1 / 1.1.2）；
  3. **编译期 trait 对拍**：`is_copy_constructible/is_copy_assignable/is_constructible<..., cv 源>/is_assignable<volatile&, ...>` 逐项比 std；
  4. 运行探针 + gtest 验证 volatile 赋值/读取/构造的运行语义。
- 探针（只读资产）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.2-atomic/`（`wide/` 240 对、`cases/` 边界对、`run_wide.sh`、`run_matrix.sh`、`out/`）。

## 2. 对拍结果

### 2.1 全表达式矩阵（240 case）：std 与 cxx14 编译结果 **0 mismatch**

```text
$ ./run_wide.sh
cases=240 mismatches=0
```

覆盖：`atomic<int>` 21 项操作、`atomic<bool>` 8 项、`atomic<int*>` 15 项、`atomic_flag` 2 项；每种类型 × 4 种 cv 对象（const / volatile / const volatile / 普通）× 左值调用 + 普通对象的右值临时量调用。结论：**左右值调用、const 边界、volatile 全操作族的可编译性/不可编译性与 C++14 std 完全一致**。

### 2.2 编译期 trait 对拍（C++14 std vs cxx14，1.1.2）

```text
atomic<int>:      cc=0 ca=0 ctor_const=0 ctor_vol=1 ctor_cv=1 assign_const=0 assign_from_const_vol=0
atomic<bool>:     cc=0 ca=0 ctor_vol=1 ctor_cv=1
atomic<int*>:     cc=0 ca=0 ctor_vol=1
atomic_flag:      cc=0 ca=0 ctor_vol=0
```

cxx14 输出与 std **逐值相同**（cc/ca=不可拷贝；const 源不可构造；volatile/const volatile 源经“值构造 + 转换运算符”可构造——这是 C++14 std 本身的陷阱式行为，本库对拍一致；flag 无值转换 ⇒ volatile 源不可构造）。

### 2.3 cv 赋值/构造边界矩阵（1.1.1 → 1.1.2，P0 修复证据）

```text
CASE                             std14      atomic111  atomic112
assign_int_from_const            REJECTED   COMPILED   REJECTED   <- P0 修复
assign_int_from_nonconst         REJECTED   COMPILED   REJECTED   <- P0 修复
assign_int_from_volatile         COMPILED   COMPILED   COMPILED   <- std 同法（值转换）
assign_bool_from_const           REJECTED   REJECTED   REJECTED   <- 1.1.1 已封印
assign_ptr_from_nonconst         REJECTED   REJECTED   REJECTED   <- 1.1.1 已封印
assign_flag_from_volatile        REJECTED   REJECTED   REJECTED
V4_volatile_assign_from_atomic   COMPILED   COMPILED   COMPILED
R1_rvalue_load / R3_rvalue_assign_value / R4_rvalue_flag_test_and_set  COMPILED 三档一致
C1_const_store / C2_const_fetch_add / C3_const_assign_value / C4_const_flag  REJECTED 三档一致
```

## 3. P0（已修复）：integral 特化缺 `operator=(const atomic&) volatile` 封印

- 位置：`include/cxx14/atomic/atomic.hpp` 的 12 个 integral 显式特化（`char/signed char/unsigned char/short/unsigned short/int/unsigned int/long/unsigned long/long long/unsigned long long/wchar_t`）。
- C++14 属性：[atomics.types.generic] 要求每个 `atomic<T>` 特化声明 `atomic& operator=(const atomic&) volatile = delete`（std 与 vendored GCC 6.4 均如此）。
- 1.1.1 现状：`atomic<bool>`、`atomic<T*>`、`atomic_flag` 已补私有未定义 volatile 拷贝赋值（1.1.1 volatile 轮），但 **12 个 integral 特化遗漏**。后果：对 `volatile atomic<int> a; atomic<int> b;`（或 const 源）执行 `a = b` 时，被删除的 volatile 拷贝赋值不存在 ⇒ 重载决议落到 `operator=(int) volatile` + RHS 的 `operator int() const` 值转换 ⇒ **静默编译且按“取值再赋值”执行**，与 C++14 的 deleted 行为不一致（P0：C++14 明确禁止但 cxx14 可调用）。
- 修复：12 个 integral 特化 private 区各补一行 `atomic& operator=(const atomic&) volatile;`（私有未定义 = C++98 的 deleted 等价形态），与 bool/指针/flag 口径一致。
- 不变式保持：
  - `volatile atomic<T> a, b; a = b;`（volatile 源）仍走值转换赋值（std 同法 COMPILED）；
  - `a = 5`（值赋值）不受影响；
  - `const`/非 const 非 volatile 源的赋值被编译期拒绝（private 诊断），`is_assignable<volatile A&, const A&>` 由 1 变 0，与 std 一致；
  - 240 项全表达式矩阵仍 0 mismatch；268/268 测试通过。
- 回归测试：`tests/unit/atomic/ref_boundary_test.cpp::AtomicRefBoundary.VolatileAssignmentBoundary`。

## 4. P1 / B 登记

| # | 边界 | C++14 std | cxx14 现状 | 处置 |
|---|---|---|---|---|
| B1 | `CXX14_ATOMIC_BASE<T>`（公开基类）的 volatile 拷贝赋值未封印 | 内部 `__atomic_base` 有 `volatile = delete` | 基类未声明。实验证实：若在基类声明私有 volatile 拷贝赋值，12 个特化的 `using __base_type::operator=;` 会因“命名私有成员”直接编译错误（GCC/Clang 均实测） | B：不在基类封印；用户侧 `atomic<T>` 特化已全部封印。基类不是 std 公开类型，登记 B（1.1.3 特殊成员轮可评估替代封印形态） |
| B2 | const&& / volatile&& cv 限定右值语境 | C++11 可写 `std::move(cv_obj)` 得到 const&&/volatile&& | C++98 无右值引用：`cxx14::move(const T&)` 返回 `const T&`（const 降级），const 成员调用语义一致；const/volatile 对象**修改**成员均不可用（与 std 一致） | B：C++98 结构性边界；测试以 `cxx14::move(ca).load()` 覆盖 const&& 只读语境 |
| B3 | volatile 源赋值/构造的“值转换”路径 | std 亦允许（`volatile atomic<int> a, b; a = b`、`atomic<int> c(va)`） | cxx14 对拍一致（COMPILED，运行语义=取值再写） | 一致，无需动作；作为已知 C++14 陷阱在测试中显式覆盖 |

## 5. P2（文档/契约同步，汇总轮处理；本任务写范围外）

1. `docs/API分析/02-atomic.md` §1/§2 与 `docs/test-contract/atomic.md` D4/负向清单第 12 行仍写着“volatile 原子操作不提供（C++20 废弃口径）”——1.1.1 已补齐 volatile 全操作族并删除对应负向用例，本轮再补上 integral 特化的 volatile 拷贝赋值封印。文档需改为：C++14 volatile 重载提供、C++20 语义差异登记 B。
2. `docs/test-contract/atomic.md` 契约/负向计数（当前写 47 行 / 16 条负向）与实际（1.1.1 起 15 条负向 + 新增 const/volatile/ref 测试 TU）需汇总轮重算。

## 6. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/atomic/atomic.hpp` | 修改 | 12 个 integral 特化补私有未定义 `atomic& operator=(const atomic&) volatile;`（+12 行） |
| `tests/unit/atomic/ref_boundary_test.cpp` | 新增 | 1.1.2 ref/cv/左右值边界回归（5 TEST） |
| `docs/验证/1.1.2/atomic.md` | 新增 | 本报告 |

新增 `ref_boundary_test.cpp` 覆盖：拷贝/const/volatile 构造 trait 矩阵；**volatile 赋值边界（P0 回归）** + volatile 值赋值/volatile 源赋值的运行语义；右值临时对象的成员调用（load/store/++/fetch/exchange/CAS/flag）；const/const&& 只读调用（含 const volatile）；volatile 互操作（读取、构造自 volatile 源、算术、指针/bool 形态）。

## 7. 构建与验证（串行，`-j4`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/atomic \
      -B /home/wpx/桌面/tmp/cxx14-112-build-atomic -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-112-build-atomic -j4
ctest --test-dir /home/wpx/桌面/tmp/cxx14-112-build-atomic -j4
# 100% tests passed, 0 tests failed out of 268
#   cxx14_test_unit_atomic_ref_boundary_test .... Passed（新增 5 TEST）
#   cxx14_test_unit_atomic_const_volatile_test .. Passed（1.1.1 回归保持）
#   既有 atomic 9 个 TU 全过
$ python3 tools/run_negative_tests.py --repo . --filter atomic --jobs 4
17 项，FAIL 0 项
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module atomic
全部 PASS
```

严格档（GCC 15 / Clang 22，cxx14 头 + cv 探针）：

```text
$ g++/clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror ...  -> 0 warning
$ g++/clang++ -std=c++14 ...                                       -> 0 warning
```

## 8. 后续轮次交接

- 汇总轮：§5 文档同步（volatile 原子操作口径、契约/负向计数）。
- 1.1.3（特殊成员/delete/访问控制）：`CXX14_ATOMIC_BASE` 基类封印形态（B1）；volatile 拷贝赋值的私有声明 vs `= delete` 诊断差异（P2）。
- 本模块 ref/左右值/const&/volatile 可编译性面已与 C++14 std **240 项 0 mismatch**，后续仅需随 std 语义轮次复查。
