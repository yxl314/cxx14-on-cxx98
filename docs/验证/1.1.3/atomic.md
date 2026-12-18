# atomic 模块 · 1.1.3 属性审计报告（特殊成员 / delete-default / 访问控制 / move-only）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.3 / **特殊成员（move-only 拷贝封印、delete/default、析构）、访问控制** |
| 模块 | `atomic`（`include/cxx14/atomic/**` + `tests/unit/atomic/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/atomic` / `ver113/atomic`（基于 1.1.2 tag `53e99d18` 新建独立 worktree） |
| 参考 | C++14 [atomics.types.generic]；vendored GCC 6.4 `<atomic>`/`bits/atomic_base.h`（`__atomic_base` 拷贝三连 `= delete`）；GCC 15 std oracle |
| 结论 | **P0 = 1（已修复）**：公开实现基类 `CXX14_ATOMIC_BASE<T>` / `CXX14_ATOMIC_BASE<T*>` 隐式可拷贝/可赋值（拷贝构造、拷贝赋值、volatile 拷贝赋值、`= 5` 拷贝初始化均可编译），而 std `__atomic_base` 三连 `= delete`。1.1.3 封印两个基类，并因 `using __base_type::operator=;` 不能命名私有成员，将 12 个 integral 特化的值赋值改为显式转发（非 volatile / volatile 两档）。**1.1.2 报告 B1（基类封印）本轮已解决**。P1/B = 3 项登记；P2 = 2 项（契约/文档同步） |
| 验证 | 全量构建（`-j3`）+ `ctest -j3` **288/288 通过**（新增 `atomic_special_members_test` 6 TEST；既有 atomic 10 TU 全过）；负向 atomic 17/17 PASS；g++/clang++ 严格档 0 告警；与 std trait 对拍逐值一致 |

## 1. 审计口径与关键事实

- 1.1.3 判级口径：**move-only 变成可拷贝 = P0**；`=delete` 失效 = P0；访问控制/内部实现泄漏 = P2。
- 1.1.2 轮已封印：`atomic<bool>`、`atomic<T*>`、`atomic_flag`、12 个 integral 特化自身的拷贝赋值/拷贝构造（含 volatile 拷贝赋值），以及 `atomic<T>` 的各类 cv 赋值边界。**遗留缺口**：`CXX14_ATOMIC_BASE<T>` 及其 `T*` 偏特化两个**公开实现基类**仍是隐式可拷贝的普通类（无任何拷贝封印）；1.1.2 因 `using __base_type::operator=;` 会命名私有成员而未能在基类加封印（当时登记 B1）。
- 方法：
  1. 特殊成员 trait 对拍：`std::__atomic_base<int>` / `<int*>` / `atomic<int>` vs `cxx14::CXX14_ATOMIC_BASE<int>` / `<int*>` / `atomic<int>`；
  2. P0 三档编译矩阵（std14 / 1.1.2 / 1.1.3）：基类拷贝构造、拷贝赋值、`= 5` 拷贝初始化、volatile 拷贝赋值（const 源 / volatile 源）、指针基类拷贝；
  3. 值构造/值赋值/复合赋值回归（转发 operator= 后行为不变）；
  4. 访问控制/默认构造/析构运行检查 + 全量 ctest/负向/门禁/严格档。
- 探针（只读资产）：`/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.3-atomic/`（`traits_*`、`cases/`、`out/tr_std.txt`、`out/tr_113.txt`、`out/p0_matrix.txt`）。

## 2. 对拍结果

### 2.1 特殊成员 trait 对拍（std C++14 vs cxx14 1.1.3，逐值一致）

```text
std  __atomic_base<int>  : cc=0 ca=0 ctor_lv=0 ctor_clv=0 assign_vol_from_const=0 assign_vol_from_vol=1
std  __atomic_base<int*> : cc=0 ca=0 ctor_lv=0 ctor_clv=0 assign_vol_from_const=0 assign_vol_from_vol=1
std  atomic<int>         : cc=0 ca=0 ctor_int=1 conv_from_int=0 dtor_ok=1
cxx14 CXX14_ATOMIC_BASE<int>  : cc=0 ca=0 ctor_lv=0 ctor_clv=0 assign_vol_from_const=0 assign_vol_from_vol=1
cxx14 CXX14_ATOMIC_BASE<int*> : cc=0 ca=0 ctor_lv=0 ctor_clv=0 assign_vol_from_const=0 assign_vol_from_vol=1
cxx14 atomic<int>             : cc=0 ca=0 ctor_int=1 conv_from_int=0 dtor_ok=1
```

（std `is_move_constructible<atomic<int>>`=0、`is_copy_constructible`=0；cxx14 同值。）

### 2.2 P0 三档矩阵（`out/p0_matrix.txt`）

```text
CASE                           std14      atomic112    atomic113
base_copy_ctor                 REJECTED   COMPILED     REJECTED     <- P0 修复
base_copy_assign               REJECTED   COMPILED     REJECTED     <- P0 修复
base_copyinit_value            REJECTED   COMPILED     REJECTED     <- P0 修复（`= 5`）
base_vol_assign_const          REJECTED   COMPILED     REJECTED     <- P0 修复
base_vol_assign_vol            COMPILED   COMPILED     COMPILED     <- std 同法（值赋值）
ptr_base_copy_ctor             REJECTED   COMPILED     REJECTED     <- P0 修复
base_value_assign              n/a        n/a          COMPILED     <- 转发保持
atomic_copy_ctor               n/a        n/a          REJECTED     <- 既有封印保持
atomic_value_assign            n/a        n/a          COMPILED     <- 转发保持
atomic_vol_assign_const        n/a        n/a          REJECTED     <- 既有封印保持
```

## 3. P0（已修复）：`CXX14_ATOMIC_BASE` 公开实现基类可拷贝/可赋值

- 位置：`include/cxx14/atomic/atomic.hpp`
  - `CXX14_ATOMIC_BASE<_ITp>`（整型基类，`atomic<int>` 等 12 特化与 `atomic_fetch_*` 自由函数的公开基类）；
  - `CXX14_ATOMIC_BASE<_PTp*>`（指针基类，`atomic<T*>` 的 `_M_b` 成员类型）。
- C++14 属性：GCC 6.4 `bits/atomic_base.h` 的 `__atomic_base`（整型与指针两个主/偏特化）均声明
  `__atomic_base(const __atomic_base&) = delete; __atomic_base& operator=(const __atomic_base&) = delete; __atomic_base& operator=(const __atomic_base&) volatile = delete;`。
- 1.1.2 现状：两个基类无任何拷贝封印 → `CXX14_ATOMIC_BASE<int> a(1); CXX14_ATOMIC_BASE<int> b(a);`、`a = b;`、`CXX14_ATOMIC_BASE<int> b = 5;`（拷贝初始化经隐式拷贝构造）、`volatile base a; const base b; a = b;` 全部编译通过；对 `atomic<int>` 的公开继承使基类可直接由 `atomic<int>*` 取得（`atomic_compatibility_test` 的公开继承契约），用户可借此绕过 `atomic` 的封印复制/赋值内部状态 → “move-only 变成可拷贝”，判 P0。
- 修复：
  1. 整型基类与指针基类各补 private 未定义三连封印：`CXX14_ATOMIC_BASE(const CXX14_ATOMIC_BASE&);`、`CXX14_ATOMIC_BASE& operator=(const CXX14_ATOMIC_BASE&);`、`CXX14_ATOMIC_BASE& operator=(const CXX14_ATOMIC_BASE&) volatile;`（C++98 的 `= delete` 等价形态）；
  2. **消除 `using __base_type::operator=;`**：基类出现私有拷贝赋值后，12 个 integral 特化中的 `using __base_type::operator=;` 会因“using 声明命名私有成员”而非法（GCC/Clang 实测）。改为在每个特化显式转发两档值赋值：
     ```cpp
     __integral_type operator=(__integral_type __i) throw()
     { return __base_type::operator=(__i); }
     __integral_type operator=(__integral_type __i) volatile throw()
     { return __base_type::operator=(__i); }
     ```
     返回类型/返回新值语义与 GCC `using __base_type::operator=;` 的可观察行为一致；各特化既有的 private 拷贝赋值（含 volatile，1.1.2 补）继续封印 `atomic<T>` 自身拷贝。
  3. `atomic<bool>`/`atomic<T*>` 以成员 `_M_base`/`_M_b` 包装基类、值赋值自行转发，不受影响。
- 兼容性保持：
  - 值赋值/复合赋值/前后缀自增自减（继承自基类）仍可用（非 volatile 与 volatile 两档）；`atomic<int> a; a = 5; ++a; a += 1;`、`volatile atomic<int> va; va = 6; va += 2;`、`atomic<T*>` 指针赋值、`atomic<bool>` 赋值全部通过；
  - 基类自身值赋值仍可用（`CXX14_ATOMIC_BASE<int> ib(4); ib = 6; ib += 1;`），仅拷贝路径被封印；
  - `atomic_fetch_*` 以 `CXX14_ATOMIC_BASE<T>*` 为形参的公开签名不变；`is_base_of`/派生→基类指针转换（公开继承契约）不变；
  - 全量 288 测试通过，无回归。
- 回归测试：`tests/unit/atomic/special_members_test.cpp`
  - `CopyAndMoveAreSealed`：基类（整型/指针）+ `atomic<int/bool/T*>/atomic_flag` 的拷贝/移动/const 源构造 trait 全假；
  - `CvCopyAssignmentBoundary`：基类与 `atomic<int>` 的 volatile 赋值边界（const/非 const 左值源拒绝、volatile 源与值赋值可用）；
  - `ValueConstructionAndAssignmentStillWork`、`CopyInitAndConversionBoundaries`、`DefaultConstructionAndDestruction`。

## 4. 访问控制与 delete/default 审计

| 项 | C++14 std / GCC 6.4 | cxx14 1.1.3 | 判定 |
|---|---|---|---|
| `atomic<bool>::_M_base` | private（GCC15） | private（1.0.x 起） | 一致 |
| `atomic<T*>::_M_b` | **public**（GCC15 `struct atomic<_Tp*>` 中 `__base_type _M_b;` 位于 `public:`；GCC 实现如此） | public | 与参考实现同形，B（不收紧） |
| `CXX14_ATOMIC_BASE` / `CXX14_ATOMIC_FLAG_BASE` 公开实现名 | GCC 在 `std` 公开 `__atomic_base` / `__atomic_flag_base`（内部名） | 同名同形（`CXX14_` 前缀） | 与参考实现同形，B（公开继承/自由函数形参依赖） |
| `detail::atomic_ops` / `atomic_lock_pool` / 后端原语 | 内部 | 位于 `detail` 命名空间 | 一致 |
| 拷贝封印形态 | `= delete` | private 未定义声明 | 诊断不同（`private` vs `deleted`），同为编译期拒绝，P2（1.1.5/汇总） |
| 默认构造语义 | `atomic<T>()` 不初始化（C++14）；`atomic_flag()` 值未指定 | 零初始化；`atomic_flag` 默认 clear | 文档化 B（既定差异，见 docs/API分析/02-atomic.md；本报告 §5 B3） |
| 析构 | 全部 public、trivial/noexcept | 全部 public；运行期构造-析构全家族通过 | 一致（`is_destructible` 的 C++98 近似见 1.1.3 type_traits 任务） |
| 1.1.1 遗留 P1 | `atomic_init`/`ATOMIC_VAR_INIT`/`ATOMIC_FLAG_INIT`/`atomic_flag(bool)` C++14 提供 | 仍未提供（D 类口径） | 仍登记 P1（非本轮属性族；见 1.1.1 atomic 报告） |

## 5. P1 / B 登记

| # | 边界 | 说明 | 处置 |
|---|---|---|---|
| B1 | `CXX14_ATOMIC_BASE`/`CXX14_ATOMIC_FLAG_BASE` 为公开实现名 | 与 GCC `std::__atomic_base`/`__atomic_flag_base` 同形；公开继承帮助 `atomic_compatibility_test` 的 GCC 兼容面；无法在不改公开签名的前提下隐藏 | B（与参考实现同形） |
| B2 | `atomic<T*>::_M_b` 公开 | GCC15 的 `atomic<_Tp*>` 同样把 `_M_b` 放在 struct 公开区（与整型特化 `__integral_type`/`__base_type` 同）；本库未额外收紧 | B（与参考实现同形） |
| B3 | 默认构造零初始化 / `atomic_flag` 默认 clear | C++14 std：`atomic<T>` 默认构造不初始化、`atomic_flag` 默认值未指定；本库默认零/clear | B（文档化既定偏差，不属 1.1.3 可修项；既有契约与测试固化） |
| B4 | 拷贝封印诊断形态 | private 未定义 vs `= delete`：同向拒绝、诊断文本不同 | P2（1.1.5/汇总登记） |

## 6. P2（文档/契约同步，汇总轮处理；本任务写范围外）

1. `docs/API分析/02-atomic.md`、`docs/test-contract/atomic.md`：仍按 1.1.0 口径写“volatile 原子操作不提供（D4）”；1.1.1 已提供 volatile 全操作族、1.1.2 补 integral 特化 volatile 拷贝赋值封印、1.1.3 补基类拷贝封印——需同步并重算契约/负向计数。
2. 建议新增负向门禁用例：`tests/negative/atomic/neg_volatile_atomic_store_not_provided.cpp` 已在 1.1.1 删除；本轮建议补 `neg_atomic_base_copy_ctor.cpp`（`CXX14_ATOMIC_BASE<int> b(a)` 必须编译失败）。`tests/negative/` 不在本轮写范围，故未提交；以 trait 断言 + 桌面探针 `cases/base_copy_*` 作等价证据，请 lead 决定是否补入。

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/atomic/atomic.hpp` | 修改 | 1.1.3 P0：整型基类 + 指针基类补 private 拷贝/拷贝赋值/volatile 拷贝赋值三连封印；12 个 integral 特化以显式转发 operator=（非 volatile/volatile）替代 `using __base_type::operator=;` |
| `tests/unit/atomic/special_members_test.cpp` | 新增 | 1.1.3 特殊成员/访问控制/cv 赋值边界回归（6 TEST） |
| `docs/验证/1.1.3/atomic.md` | 新增 | 本报告 |

## 8. 构建与验证（串行，`-j3`）

```bash
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/atomic \
      -B /home/wpx/桌面/tmp/cxx14-113-build-atomic -G Ninja -DCMAKE_BUILD_TYPE=
cmake --build /home/wpx/桌面/tmp/cxx14-113-build-atomic -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-atomic -j3
# 100% tests passed, 0 tests failed out of 288
#   cxx14_test_unit_atomic_special_members_test ... Passed（新增 6 TEST）
#   既有 atomic 10 TU（basic_ops/arithmetic/pointer/types/flag/lockfree/compatibility/
#   concurrency/const_volatile/ref_boundary）全过
$ python3 tools/run_negative_tests.py --repo . --filter atomic --jobs 3
17 项，FAIL 0 项
$ python3 tools/test_purity.py / check_test_includes.py / check_license_headers.py / check_contract_refs.py --module atomic
全部 PASS
```

严格档（GCC 15 / Clang 22；含功耗区间之外的值赋值/复合赋值/volatile 探针）：

```text
$ g++/clang++ -std=c++98 -pedantic-errors -Wall -Wextra -Werror ...  -> 0 warning
$ g++/clang++ -std=c++14 ...                                       -> 0 warning
```

## 9. 后续轮次交接

- 汇总轮：§6 文档同步；决定是否补 `neg_atomic_base_copy_ctor.cpp` 负向用例。
- 1.1.5（noexcept/throw）：atomic 成员/自由函数异常规范与 `is_nothrow_*` 一致性；拷贝封印诊断形态（P2 B4）。
- 1.1.4/explicit：`atomic_flag(bool)`/`ATOMIC_FLAG_INIT` 相关转换（1.1.1 遗留 P1）。
