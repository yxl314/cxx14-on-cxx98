# smart_ptr —— 1.1.3 第一轮属性验证（特殊成员 / delete / default / 访问控制）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（属性族：**特殊成员 / `= delete` / `= default` / 访问控制 / trivial 性**） |
| 模块 | `smart_ptr`（公开头 5 个：`unique_ptr.hpp`/`shared_ptr.hpp`/`shared_ptr_base.hpp`/`shared_ptr_atomic.hpp`/`smart_ptr.hpp`；`detail/smart_ptr` 私有适配头 + `detail/default_delete.hpp` 实体） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/smart-move` / `ver113/smart-move` |
| 基线 | `53e99d18`（1.1.2 集成合并，tag `1.1.2`） |
| C++14 参考 | vendored GCC 6.4：`bits/{unique_ptr,shared_ptr,shared_ptr_base,shared_ptr_atomic}.h`（`= delete` / `= default` / 访问段）；本机 g++ 15.2 `-std=c++14` 标准库（trivial/可构造性 traits oracle） |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径） |
| 审计维度 | ① `= delete` → private 未定义：拷贝封印是否**编译期**拒绝（不得公开可调用）；② `= default`/隐式特殊成员与 **trivial 性**；③ 访问控制（public/protected/private、额外公开辅助名）；④ move-only / 可拷贝性与默认构造 |
| 结论 | **P0 = 1 类（2 处，已修复）**：`_Sp_locker` 与 `_Sp_counted_ptr` 的拷贝构造/赋值声明误留在 **public 段**（GCC 6.4 为 `= delete`）⇒ 拷贝在**语法层可调用**、失败延迟到链接期（违反「删除接口不得公开可调用」）；修复为 private 声明未定义（编译期拒绝，与 `_Sp_counted_base`/`unique_ptr` 同口径）。**B/P1 = 1**：`default_delete` 默认构造 trivial 性（C++14 `constexpr … = default` trivial；C++98 因转换构造模板抑制隐式默认构造，无法同时保留 trivial 默认构造与跨类型转换构造，登记 B）。**P2 = 3**（额外公开嵌套辅助名、`=delete` 公开删除 vs private 未定义的诊断形态差异、special-member 测试缺口本轮补）。**新增 8 TEST**；探针 15/15（修复前 11/15）。 |
| 测试 | 新增 `tests/unit/smart_ptr/special_members_test.cpp`（8 TEST）；既有 smart_ptr 16 TEST 全绿 |
| 结果 | smart_ptr 模块 ctest **17/17 PASS**（含新增 TU）；全量 ctest **288/288 PASS**；负向 smart_ptr **24/24 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；探针矩阵 **15/15 PASS**（修复后） |
| 探针 | `/home/wpx/桌面/tmp/cxx14-113-probes-smart/run_special_members_probes.py` + `special_members_before_fix.log`（修复前 11/15，4 FAIL 即 P0）/ `special_members_after_fix.log`（修复后 15/15） |

## 1. 审计口径

- **P 级定义（1.1.3 计划书 §4）**
  - **P0**：必须修复——删除接口公开可调用；move-only 可拷贝；`= default` 改变 trivial/aggregate；访问控制失效（含本库可修复项）。
  - **P1/B**：C++98 不可精确表达，登记 B 类边界并写清限制。
  - **P2**：测试/契约/文档缺口、诊断差异、额外公开面登记。
  - **A / B / C / N/A**：A = 与 C++14/GCC 6.4 等价（含 C++98 既定映射）；B = 已登记近似边界；N/A = C++14 无此维度。
- **对照方式（三轨）**
  1. **声明级**：逐类对照 GCC 6.4 的 `= delete` / `= default` / 访问段（`unique_ptr.h:359-360/637-638/802`、`shared_ptr_base.h:202-203/382-383`、`shared_ptr_atomic.h:45-47`、`shared_ptr.h:107/271/477/483`、`unique_ptr.h:57/88`）；
  2. **编译级**：15 项探针（9 项必须编译期拒绝 + 6 项必须可编译）——修复前后各跑一次，记录错误形态（`private` / 无匹配 / 可编译）；
  3. **trivial/可构造性对拍**：`__has_trivial_constructor/copy/destructor`、`__is_constructible/assignable`（cxx14）vs `std::is_trivially_*`/`is_*`（std C++14）。
- **既有负向用例**（`tests/negative/smart_ptr/`，24 条）继续锁定 `unique_ptr` 拷贝构造/赋值、`make_unique<T[N]>`、`enable_shared_from_this` 等的错误形态。

## 2. 审计矩阵

### 2.1 `= delete` → private 未定义 / 访问控制矩阵

| # | 接口（GCC 6.4 参考） | C++14 属性 | cxx14 1.1.2 现状 | 修复 / 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | `unique_ptr(const unique_ptr&)` / `operator=`（`unique_ptr.h:359-360`） | public `= delete` | private 声明未定义（`unique_ptr.hpp:652-653`） | **A**（C++98 既定映射：`=delete`→private 未定义；错误形态 private vs deleted 记 B-诊断） | 探针 1/2（REJECT(private)）；负向 `neg_unique_ptr_copy_ctor/assign` |
| 2 | `unique_ptr<T[]>` 拷贝（`unique_ptr.h:637-638`） | public `= delete` | private 声明未定义（`unique_ptr.hpp:973-974`） | **A** | 探针 3；负向 |
| 3 | `make_unique<T[N]>`（`unique_ptr.h:802`） | `= delete`（变参） | 省略号重载 + 依赖静态断言（`unique_ptr.hpp:1321-1329`） | **A**（编译期拒绝；负向 NEG-07） | 探针 10（REJECT）；负向 `neg_unique_ptr_known_bound_array` |
| 4 | `_Sp_counted_base` 拷贝（`shared_ptr_base.h:202-203`） | public `= delete` | private 声明未定义 | **A**（修复前即正确，对照基准） | 探针 4（REJECT(private)） |
| 5 | **`_Sp_counted_ptr` 拷贝构造/赋值（`shared_ptr_base.h:382-383`）** | public `= delete` | **public 声明未定义**（`shared_ptr_base.hpp` 原 608-609 位于 public 段） | **P0 → 已修复**：移入 `private:`（`shared_ptr_base.hpp:609-614`） | 探针 5/6：修复前 **ACCEPT** → 修复后 REJECT(private) |
| 6 | **`_Sp_locker` 拷贝构造/赋值（`shared_ptr_atomic.h:46-47`）** | public `= delete` | **public 声明未定义**（`shared_ptr_atomic.hpp` 原 92-93 位于 public 段） | **P0 → 已修复**：移入 `private:`（`shared_ptr_atomic.hpp:98-103`） | 探针 7/8：修复前 **ACCEPT** → 修复后 REJECT(private) |
| 7 | `enable_shared_from_this` 默认/拷贝/赋值/析构（`shared_ptr.h:557-570`） | protected | protected（`shared_ptr.hpp:722-731`） | **A**（直接实例化拒绝；派生类可用） | 探针 9；单测 `EnableSharedFromThisProtectedMembers` |
| 8 | `bad_weak_ptr` 默认构造/析构/`what()`（`shared_ptr_base.h:68-74`） | public（隐式默认构造；虚析构/`what`） | public 同形（dtor/what `throw()`） | **A** | 探针 13；单测 `BadWeakPtrSpecialMembers` |
| 9 | 数据成员访问：`unique_ptr::_M_t`/`_Pointer`/`_Ops`、`__shared_ptr::_M_ptr`/`_M_refcount`、`__weak_ptr::_M_ptr`/`_M_refcount`、`enable_shared_from_this::_M_weak_this`、`_Sp_counted_base::_M_use_count`/`_M_weak_count`、`_Sp_locker::_M_key1/2` | private（或 protected） | 同形 private（GCC 同段位：`shared_ptr_base.h:1178-1179/1483-1484` 等） | **A** | 声明级对照（`shared_ptr_base.hpp:1745-1755/2055-2056/2038-2056`） |
| 10 | 额外公开嵌套辅助名：`default_delete<T>/<T[]>::_Conv_enable`（`default_delete.hpp:65/104`）、`unique_ptr<T[]>::_Raw_enable`/`_Reset_enable`（`unique_ptr.hpp:772/945`）、顶层 `cxx14::get(_Ref_tuple)` 重载（D3） | GCC 6.4 用函数模板默认实参 / 无此公开名 | 公开（实现细节暴露） | **P2** 登记（本族「访问控制」卫生项；不改变行为，本轮不改） | `grep` 对照 |
| 11 | `_Sp_locker` 其余成员（显式 `const void*` 构造、析构） | public | public | **A** | 原子测试回归 |

### 2.2 `= default` / 隐式特殊成员 / trivial 性矩阵

| # | 类型 / 成员 | C++14（GCC 6.4 / std） | cxx14 1.1.2 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | `default_delete<T>` 默认构造（`unique_ptr.h:57`） | `constexpr default_delete() noexcept = default`（**trivial** + noexcept） | 用户提供 `default_delete() { }`（**non-trivial**；无 `throw()`） | **P1/B**（C++98 限制：转换构造模板属用户声明构造，抑制隐式默认构造；若删默认构造则不可默认构造 ⇒ 无法同时得到 trivial 默认构造 + 跨类型转换；注：C++14 侧 `= default` 与转换模板并存） | triviality 对拍：cxx14 `__has_trivial_constructor=0` vs std `is_trivially_default_constructible=1`；copy/dtor 两侧均 1 |
| 2 | `default_delete<T[]>` 默认构造（`unique_ptr.h:88`） | 同上（trivial） | 同上（`default_delete.hpp:90`，non-trivial） | **P1/B** | 同上（`__has_trivial_constructor=0` vs std 1） |
| 3 | `shared_ptr` 默认构造（`shared_ptr.h:99-101`） | `constexpr shared_ptr() noexcept`（用户提供，非 `= default`） | 用户提供（`shared_ptr.hpp:214-215`） | **A**（trivial=0 两侧一致） | triviality 对拍 0/0；单测 `SharedPtrDefaultedCopyAndMove` |
| 4 | `shared_ptr` 拷贝构造/赋值（`shared_ptr.h:107/271`） | `= default`（noexcept） | 隐式生成（未用户声明） | **A**（等价；trivial 0/0） | 探针 11；单测 `SharedPtrDefaultedCopyAndMove` |
| 5 | `weak_ptr` 默认构造（`shared_ptr.h:477`） | `constexpr weak_ptr() noexcept = default` | 用户提供（`shared_ptr.hpp:630`） | **A（等价）**：基类 `__weak_ptr` 默认构造非 trivial ⇒ 两侧 trivial=0/0；语义一致 | 探针 12；trivial 0/0；单测 `WeakPtrDefaultedSpecialMembers` |
| 6 | `weak_ptr` 拷贝构造/赋值（`shared_ptr.h:483` 等） | `= default`（noexcept） | 隐式生成 | **A**（trivial 0/0） | 探针 12；单测 |
| 7 | `bad_weak_ptr` 特殊成员 | 隐式默认/拷贝/赋值；虚析构/`what` | 隐式同形；dtor/what `throw()` | **A**（trivial 0/0 两侧一致） | 探针 13；单测 `BadWeakPtrSpecialMembers` |
| 8 | `enable_shared_from_this` 特殊成员 | protected user-provided（`shared_ptr.h:559-570`） | protected user-provided（`shared_ptr.hpp:722-731`） | **A** | 探针 9；单测 |
| 9 | `unique_ptr` 默认构造（`unique_ptr.h:158-161`） | user-provided + `static_assert(!is_pointer<D>)` | 同形（`unique_ptr.hpp:755-758`） | **A** | 单测 `UniquePtrMoveOnlyThroughTag` |
| 10 | 聚合性 | `default_delete` 在 C++14 含用户提供转换构造模板 ⇒ 非聚合 | 用户声明构造 ⇒ 非聚合 | **A（均非聚合）** | 声明级对照 |

### 2.3 move-only / 可拷贝性矩阵

| # | 类型 | C++14 | cxx14 1.1.2 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | `unique_ptr<T>` | move-only（`= delete` 拷贝；move ctor/assign） | 拷贝 private（编译期拒绝）；tag 移动（源置空、删除器转移） | **A(B：tag 载体)** | 探针 1/2/15；单测 `UniquePtrMoveOnlyThroughTag`、`UniquePtrMoveTransfersDeleter` |
| 2 | `unique_ptr<T[]>` | move-only | 同形 | **A** | 探针 3；单测 |
| 3 | `shared_ptr<T>`/`weak_ptr<T>` | 可拷贝/可赋值 | 可拷贝/可赋值；tag 移动转移 | **A** | 探针 11/12；单测 |
| 4 | `enable_shared_from_this<T>` | 可拷贝（protected） | 同形（直接实例化拒绝） | **A** | 探针 9；单测 |
| 5 | `bad_weak_ptr` | 可拷贝 | 可拷贝 | **A** | 探针 13；单测 |
| 6 | `_Sp_counted_ptr` / `_Sp_locker` / `_Sp_counted_base` | 不可拷贝（`= delete`） | **修复前 `_Sp_counted_ptr`/`_Sp_locker` 语法可拷贝（P0）**；修复后均不可拷贝 | **P0 → 已修复** | 探针 4–8 before/after |

## 3. P0 修复详情

| 项 | 内容 |
|---|---|
| 缺陷 | `_Sp_locker`（`shared_ptr_atomic.hpp`）与 `_Sp_counted_ptr`（`shared_ptr_base.hpp`）的拷贝构造/赋值声明位于 **public** 段且**无定义**：调用方（含内部代码误用/用户代码）可**通过编译**，错误延迟到链接期（undefined reference）；GCC 6.4 对应为 `= delete`（**编译期**拒绝）。违反 1.1.3 风险项「删除接口公开可调用」与 master scope「`=delete` 必须 public 不可调用」。 |
| 基线证据 | `special_members_before_fix.log`：探针 5/6/7/8 = `ACCEPT`（语法层可编译）；对照 `_Sp_counted_base`（已 private）探针 4 = `REJECT(private)`。 |
| 修复 | `include/cxx14/smart_ptr/shared_ptr_base.hpp`：`_Sp_counted_ptr` 拷贝构造/赋值移入 `private:`（新 `:609-614`）；`include/cxx14/smart_ptr/shared_ptr_atomic.hpp`：`_Sp_locker` 拷贝构造/赋值移入 `private:`（新 `:98-103`）；均保留声明不定义（C++98 等价 `=delete`），并注明 GCC 原文与 1.1.3 修复原因。 |
| 行为影响 | 内部无拷贝路径（`_Sp_locker` 仅作局部 RAII 锁、`_Sp_counted_ptr` 由 `new` 创建后经基类指针管理），原子自由函数与全部现有单测无回归；对象布局/ABI 不变。 |
| 修复后证据 | `special_members_after_fix.log`：**15/15 PASS**（探针 5/6/7/8 由 ACCEPT 变 `REJECT(private)`，错误形态与 `_Sp_counted_base`/`unique_ptr` 一致）。 |

## 4. 探针矩阵（修复前后）

`/home/wpx/桌面/tmp/cxx14-113-probes-smart/run_special_members_probes.py`：

| # | case | 期望 | 修复前 | 修复后 |
|---|---|---|---|---|
| 1 | `unique_ptr` 拷贝构造拒绝 | REJECT(private) | REJECT(private) PASS | PASS |
| 2 | `unique_ptr` 拷贝赋值拒绝 | REJECT(private) | REJECT(private) PASS | PASS |
| 3 | `unique_ptr<T[]>` 拷贝构造拒绝 | REJECT(private) | REJECT(private) PASS | PASS |
| 4 | `_Sp_counted_base` 拷贝拒绝（对照） | REJECT(private) | REJECT(private) PASS | PASS |
| 5 | **`_Sp_counted_ptr` 拷贝构造封印** | REJECT(private) | **ACCEPT FAIL** | REJECT(private) PASS |
| 6 | **`_Sp_counted_ptr` 拷贝赋值封印** | REJECT(private) | **ACCEPT FAIL** | REJECT(private) PASS |
| 7 | **`_Sp_locker` 拷贝构造封印** | REJECT(private) | **ACCEPT FAIL** | REJECT(private) PASS |
| 8 | **`_Sp_locker` 拷贝赋值封印** | REJECT(private) | **ACCEPT FAIL** | REJECT(private) PASS |
| 9 | `enable_shared_from_this` 直接实例化拒绝 | REJECT | REJECT PASS | PASS |
| 10 | `make_unique<T[N]>` 已知长度拒绝 | REJECT | REJECT PASS | PASS |
| 11 | `shared_ptr` 拷贝构造/赋值可编译 | ACCEPT | ACCEPT PASS | PASS |
| 12 | `weak_ptr` 默认构造/拷贝/赋值可编译 | ACCEPT | ACCEPT PASS | PASS |
| 13 | `bad_weak_ptr` 默认构造/拷贝可编译 | ACCEPT | ACCEPT PASS | PASS |
| 14 | `default_delete` 默认构造/拷贝/转换可编译 | ACCEPT | ACCEPT PASS | PASS |
| 15 | `unique_ptr` 默认构造 + tag move（move-only 正向） | ACCEPT | ACCEPT PASS | PASS |

> 修复前 **11/15**（4 FAIL = 本轮 P0）；修复后 **15/15**。

## 5. 测试补充（`tests/unit/smart_ptr/special_members_test.cpp`，8 TEST）

| TEST | 覆盖 |
|---|---|
| `UniquePtrMoveOnlyThroughTag` | `unique_ptr`/`unique_ptr<T[]>` 默认构造 + tag 移动（源置空）+ 数组下标；拷贝封印由探针/负向用例锁定 |
| `DefaultDeleteSpecialMembers` | `default_delete` 默认构造/拷贝构造/赋值/跨类型转换/调用；作为 `unique_ptr` 默认删除器（默认构造前置条件） |
| `SharedPtrDefaultedCopyAndMove` | `shared_ptr` 默认构造、拷贝构造/赋值（计数递增）、tag 移动（源置空） |
| `WeakPtrDefaultedSpecialMembers` | `weak_ptr` 默认构造、来自 `shared_ptr`、拷贝/赋值、失效语义 |
| `BadWeakPtrSpecialMembers` | `bad_weak_ptr` 默认构造/拷贝/赋值、`what()`、按 `std::exception` 捕获 |
| `EnableSharedFromThisProtectedMembers` | protected 特殊成员（派生类构造/拷贝 + `shared_from_this`；直接实例化由探针拒绝） |
| `AtomicOperationsStillWorkAfterLockerSeal` | `_Sp_locker` 拷贝封印后原子 load/store/exchange/CAS 正常（内部仅非拷贝路径） |
| `UniquePtrMoveTransfersDeleter` | tag 移动携带删除器、状态型删除器旧值恰删 1 次 |

## 6. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0** | **1 类（2 处，已修复）** | `_Sp_locker`、`_Sp_counted_ptr` 拷贝构造/赋值 public 声明未定义 → 语法可调用（链接期失败）；修复为 private 声明未定义（编译期拒绝） |
| **P1/B** | 1 | `default_delete<T>`/`<T[]>` 默认构造 trivial 性（C++14 trivial；C++98 无法同时保留 trivial 默认构造与跨类型转换构造模板） |
| **B（诊断）** | 1 | `= delete`（public deleted）→ private 未定义的错误形态差异（`use of deleted function` vs `is private`）；本质均编译期拒绝，按 master scope A5 计 A、诊断差异记 B |
| **P2** | 3 | ① 额外公开嵌套辅助名 `_Conv_enable`/`_Raw_enable`/`_Reset_enable` 与顶层 `cxx14::get(_Ref_tuple)`（D3）访问卫生；② special-member/triviality 专项测试缺口 → **本轮补 8 TEST**；③ 既有负向用例已覆盖 `unique_ptr` 拷贝/已知长度数组（24/24 PASS，无需新增） |

**不把 B 写成 A**：`=delete`→private 未定义按既定 C++98 映射计 A，但其错误形态与公开删除不同，单独登记；`default_delete` trivial 性明确登记 P1/B 并写明 C++98 不可同时满足的原因。

## 7. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/smart-move \
      -B /home/wpx/桌面/tmp/cxx14-113-build-smart -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-113-build-smart -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-smart -L cxx14_module_smart_ptr -j3  # 17/17 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-smart -j3                          # 288/288 PASS
python3 tools/run_negative_tests.py --repo . --module smart_ptr --jobs 3               # 24/24 PASS
python3 tools/test_purity.py --repo . --module smart_ptr                               # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module smart_ptr                       # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                          # PASS
python3 /home/wpx/桌面/tmp/cxx14-113-probes-smart/run_special_members_probes.py        # 15/15 PASS
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j3`） | PASS |
| `ctest -L cxx14_module_smart_ptr` | **17/17 PASS**（含新增 `cxx14_test_unit_smart_ptr_special_members_test`） |
| 全量 `ctest -j3` | **288/288 PASS** |
| 负向用例（module smart_ptr） | **24/24 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（标记无幽灵） |
| 测试包含粒度守卫 | **PASS**（934 条 include / 0 细粒度） |
| 探针矩阵 | **修复前 11/15（4 FAIL = P0）→ 修复后 15/15 PASS** |

## 8. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/smart_ptr/shared_ptr_base.hpp` | **P0 修复**：`_Sp_counted_ptr` 拷贝构造/赋值声明移入 `private:`（GCC `= delete` → private 未定义；编译期拒绝） |
| `include/cxx14/smart_ptr/shared_ptr_atomic.hpp` | **P0 修复**：`_Sp_locker` 拷贝构造/赋值声明移入 `private:`（同上） |
| `tests/unit/smart_ptr/special_members_test.cpp` | **新增**：8 个 TEST（delete/default/访问控制/move-only 逐项回归） |
| `docs/验证/1.1.3/smart_ptr.md` | **新增**：本验证报告 |

基线 `53e99d18`（1.1.2）；分支 `ver113/smart-move`；不 push。
