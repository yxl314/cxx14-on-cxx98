# umbrella / version —— 1.1.3 第一轮属性验证（特殊成员 / delete / default / 访问控制）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（属性族：**特殊成员 / `= delete` / `= default` / 访问控制 / trivial 性 / move-only**） |
| 模块 | `umbrella/version`：`include/cxx14/cxx14.hpp`（伞头，52 行，20 个 include）+ `include/cxx14/version.hpp`（版本入口，51 行，8 个 `#define` + 1 个自由函数声明）+ 伞头聚合的 17 个模块聚合头与 2 个公开基础头；实现 TU `src/libs.cpp`（版本函数） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/umbrella-version` / `ver113/umbrella-version` |
| 基线 | `53e99d18`（1.1.2 集成合并，tag `1.1.2`） |
| C++14 参考 | 本模块是本库**扩展配置面/聚合面**，无单个 std 对应；自有面特殊成员/访问维度 **N/A**（无类）；聚合导出类型按各模块 C++14 参考（GCC 6.4）特殊成员/访问语义核对；版本宏/函数按常量表达式与只读指针语义核对 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径）；版本 TU 链接 `src/libs.cpp` |
| 审计维度 | ① 伞头/版本头**自有面**：类声明/特殊成员/访问段/关键字宏化/自由函数；② 伞头**聚合导出**的特殊成员（可拷贝 `=default` 等价、move-only/不可拷贝 `=delete`→private、默认构造、访问控制 protected）矩阵；③ 包含顺序/重复包含下的特殊成员语义；④ 跨模块 1.1.3 P0 经伞头可见的基线形态与合并依赖登记 |
| 结论 | **本模块自有面 P0 = 0**：两个头均**无任何 `class`/`struct`/`enum`/`union` 声明**（结构扫描 0）⇒ 无特殊成员、无 public/protected/private 访问段、无 `=delete`/`=default`；仅 7 个对象式宏 + 1 个公开自由函数 `const char *smart_ptr_module_version();`，且两文件**不宏化任何关键字/访问/特殊成员名**（0 处）⇒ 不存在「删除接口公开可调用」「`=default` 改变 trivial」「访问控制失效」的自有缺陷面。**聚合导出面 23/23 与 C++14 一致**（8 类可拷贝 ACCEPT + 15 项不可拷贝/受保护/只读拒绝）。**源码无改动**。跨模块 1.1.3 P0 的基线形态（smart_ptr/functional/chrono/concurrency/container，共 7 项探针）在 §2.4 登记，由各模块分支修复、合并后伞头消费者自动受益（本分支不重复修复，写范围限定）。P1 = 2；P2 = 3；新增 7 TEST |
| 测试 | 新增 `tests/unit/cxx14/special_members_test.cpp`（7 TEST；先模块聚合头后伞头、伞头重复包含） |
| 结果 | cxx14 模块 ctest **17/17 PASS**（含新增 TU）；全量 ctest **288/288 PASS**；负向 cxx14 **6/6 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；探针矩阵 **30/30 PASS** |
| 探针 | `/home/wpx/桌面/tmp/cxx14-113-probes-umbrella/run_umbrella_special_probes.py` + `umbrella_special_probe_matrix.log`（30 项）；`trait_baseline.cpp` + `trait_baseline.log`（跨模块基线 trait） |

## 1. 审计口径

- **P 级定义（1.1.3 计划书 §2/§4）**
  - **P0**：必须修复——删除接口公开可调用；move-only 可拷贝；`= default` 改变 trivial/aggregate；访问控制失效（含可修复项）。
  - **P1/B**：C++98 不可精确表达，登记 B 类边界并写清限制。
  - **P2**：测试/契约/文档缺口、跨模块依赖登记。
  - **A / B / C / N/A**：A = 与 C++14/契约一致；B = 已登记近似边界；N/A = 该面本来无对象。
- **自有面判定**：`cxx14.hpp` 是纯聚合（20 个 include、无声明）；`version.hpp` 只有 7 个对象式宏 + 1 个自由函数声明。两者**没有类** ⇒ 没有默认/拷贝/赋值/析构等特殊成员，没有访问说明符，没有 `=delete`/`=default` 语法对象 ⇒ 特殊成员/访问维度 **N/A**；可审计的是「不宏化关键字（避免破坏 `=delete`/`=default`/访问关键字）」「自由函数公开可调用/只读指针」「不引入隐藏访问」。
- **聚合面判定**：伞头 import 17 个模块 + 2 个基础头；经伞头单独包含即可观察导出类型的特殊成员/访问语义。以 C++14 语义（可拷贝类型 `=default` 等价；move-only/资源类型 `=delete`→private；protected 特殊成员仅派生可用）为基准做 23 项编译对拍。
- **三轨**：声明级（两文件结构扫描 + include/宏计数）→ 编译级（30 项探针：23 项聚合语义 + 7 项跨模块基线登记）→ 测试级（新增 7 TEST + 全量回归）。

## 2. 审计矩阵

### 2.1 自有面结构扫描（特殊成员/访问 = N/A）

| # | 项 | 实测 | 判定 | 证据 |
|---|---|---|---|---|
| 1 | `cxx14.hpp`/`version.hpp` 非注释 `class`/`struct`/`enum`/`union` 声明数 | **0** | **N/A**（无类 ⇒ 无默认/拷贝/赋值/析构/访问段） | 结构扫描（探针 ①） |
| 2 | `cxx14.hpp` 行数 / include 数 | 52 行 / **20**（version + cstddef + cstdint + 17 模块聚合头） | 纯聚合，无声明 | 结构扫描 |
| 3 | `version.hpp` 行数 / `#define` 数 | 51 行 / **8**（guard + 7 对象式宏） | 仅宏，无类/成员 | 结构扫描 |
| 4 | `version.hpp` 自由函数声明数 | **1**：`const char *smart_ptr_module_version();`（`:47`，`namespace cxx14` 内，外部链接、public） | 无访问限制、无 `=delete`/`=default`；只读指针语义（`char*` 赋值拒绝，探针） | 结构扫描；探针 ②-15 |
| 5 | 两文件宏化 C++ 关键字/访问/特殊成员名（`const`/`delete`/`default`/`private`/`public`/`protected`/`class`/`struct`/`template`/`volatile`/`mutable`） | **0** | 不破坏 `=delete`/`=default`/访问关键字语法（与 1.1.1 版本宏/1.1.2 noexcept 宏化审计同口径） | 结构扫描 |
| 6 | 版本三元组/版本串 | `MAJOR=1/MINOR=1/PATCH=2`、`STRING "1.1.2"`（`version.hpp:25-27/37`）；`#if` 可用性沿用 1.1.1 探针；版本 bump 归发布流程 | A（1.1.2 基线一致；回归硬编码 1.1.2 不在本分支写范围） | 结构扫描；既有 `umbrella_version_test`/`umbrella_macro_test` |
| 7 | 版本函数异常规格（`throw()`） | 无（与 1.1.1 一致） | P1（异常规格族，非本轮属性；维持登记） | 声明对照 |

### 2.2 聚合导出的特殊成员/访问矩阵（23/23 与 C++14 一致）

| # | 类型（经伞头） | C++14 属性 | 基线实测（53e99d18） | 判定 | 证据（探针 ②） |
|---|---|---|---|---|---|
| 1 | `shared_ptr` | 可拷贝（`=default` 等价） | 拷贝构造/赋值 ACCEPT，计数正确 | **A** | ②-1；单测 `UmbrellaCopyableTypeSpecialMembers` |
| 2 | `weak_ptr` | 可拷贝 | 拷贝构造/赋值 ACCEPT | **A** | ②-2；单测 |
| 3 | `bad_weak_ptr` | 隐式拷贝特殊成员 | 拷贝构造/赋值 ACCEPT | **A** | ②-3；单测 |
| 4 | `vector` | 可拷贝 | 拷贝构造/赋值 ACCEPT（副本独立） | **A** | ②-4；单测 `UmbrellaCopyIndependenceAndValueSemantics` |
| 5 | `function` | 可拷贝 | 拷贝构造/赋值 ACCEPT（副本独立） | **A** | ②-5；单测 |
| 6 | `shared_future` | 可拷贝（共享状态） | 拷贝构造/赋值 ACCEPT | **A** | ②-6；单测 |
| 7 | `thread::id` | 可拷贝 | 拷贝 ACCEPT | **A** | ②-7；单测 |
| 8 | `type_index` | 可拷贝 | 拷贝/赋值 ACCEPT | **A** | ②-8；单测 |
| 9 | `unique_ptr` | `= delete` 拷贝（move-only） | 拷贝构造/赋值 REJECT(private) | **A（C++98 private 映射；诊断 B-1）** | ②-9/11；单测 tag 移动 |
| 10 | `unique_ptr<T[]>` | `= delete` 拷贝 | 拷贝构造 REJECT(private) | **A** | ②-10；单测 |
| 11 | `thread` | `= delete` 拷贝（move-only） | 拷贝 REJECT(private) | **A** | ②-12；单测默认/joinable |
| 12 | `mutex` | `= delete` 拷贝 | 拷贝 REJECT(private) | **A** | ②-13；单测 lock/unlock |
| 13 | `lock_guard` | `= delete` 拷贝 | 拷贝 REJECT(private) | **A** | ②-14；单测 RAII |
| 14 | `unique_lock` | `= delete` 拷贝（可移动） | 拷贝 REJECT(private) | **A** | ②-20；单测 owns_lock/unlock |
| 15 | `atomic` | `= delete` 拷贝 | 拷贝 REJECT(private) | **A** | ②-15；单测 load/store/exchange |
| 16 | `atomic_flag` | `= delete` 拷贝 | 拷贝 REJECT(private) | **A** | ②-16；单测 test_and_set/clear（注意 cxx14 默认清零 + 返回旧值，atomic A16 已登记） |
| 17 | `condition_variable` | `= delete` 拷贝 | 拷贝 REJECT(private) | **A** | ②-17；单测 default/notify_one |
| 18 | `promise` | `= delete` 拷贝（move-only） | 拷贝 REJECT(private) | **A** | ②-18；单测 get_future/set_value |
| 19 | `packaged_task` | `= delete` 拷贝（move-only） | 拷贝 REJECT(private)；默认构造可用 | **A** | ②-19；单测默认构造 |
| 20 | `future` | `= delete` 拷贝（move-only） | 拷贝赋值 REJECT(private)；**拷贝构造见 §2.4 待修** | A（赋值）/ 跨模块 pending（构造） | ②-21；§2.4 |
| 21 | `enable_shared_from_this` | 特殊成员 protected | 直接实例化 REJECT(protected)；派生可默认构造/拷贝/`shared_from_this` | **A（访问控制）** | ②-22；单测 `UmbrellaProtectedAccessThroughDerivation` |
| 22 | 版本函数只读指针 | `const char*` | `char*` 赋值 REJECT（非访问错误） | **A** | ②-23；单测 `VersionSurfaceFreeFunctionAndMacros` |
| 23 | 默认构造矩阵（15 类对象） | 可默认构造且空态可观察 | `unique_ptr`/`shared_ptr`/`weak_ptr`/`vector`/`bitset`/`duration`/`error_code`/`exception_ptr`/`thread`/`function`/`future`/`promise`/`packaged_task`/`mutex`/`condition_variable`/`atomic_flag` 默认构造 ACCEPT | **A** | 单测 `UmbrellaDefaultConstructionMatrix` |

> 说明：move-only 类的拷贝拒绝形态为「private 访问错误」（C++98 既定映射）；与 C++14 `deleted` 诊断的差异记 B-1（不写成等价）。

### 2.3 包含顺序 / 重复包含 / 版本面与特殊成员一致性

| 项 | 内容 | 判定 |
|---|---|---|
| 本 TU 顺序 | 先 include 6 个模块聚合头（smart_ptr/container/concurrency/functional/chrono/error）→ 再 include 伞头两次 | 单测 `SpecialMemberSemanticsAfterModuleFirstAndRepeatedInclude` / 全 TU |
| 语义 | 版本宏/函数、拷贝/移动/默认构造语义不因顺序/重复包含改变（ubsan 测试 `cxx14_test_unit_cxx14_special_members_test` 在 288 全量中通过） | **A** |
| 版本/实现一致性 | `smart_ptr_module_version()` 内容嵌入 `CXX14_VERSION_STRING`、指针稳定 | **A** |
| 既有伞头门禁 | `umbrella_version_test`/`umbrella_macro_test`/`umbrella_order_*`/`umbrella_export_test`/`selfsuff_*` 全绿（cxx14 模块 17/17） | **A** |

### 2.4 跨模块 1.1.3 P0 经伞头可见的基线形态（登记，不重复修复）

> 本分支基于 `53e99d18`（1.1.2），**未合并**任何 1.1.3 模块分支修复；以下 7 项探针记录的是伞头消费者在基线看到的形态。对应修复已在各模块 `ver113/*` 分支完成，合并后伞头消费者自动受益。umbrella/version 写范围仅 `cxx14.hpp`/`version.hpp`/`tests/unit/cxx14`/本报告，不重复修复模块头。

| # | 模块 | 经伞头基线形态（探针 ③） | 归属修复分支 / commit | 合并后预期 |
|---|---|---|---|---|
| 1 | smart_ptr | `_Sp_locker` 拷贝可编译（删除接口公开可调用） | `ver113/smart-move` `2aee1e93`（task-67 P0） | REJECT(private) |
| 2 | smart_ptr | `_Sp_counted_ptr` 拷贝可编译 | `ver113/smart-move` `2aee1e93` | REJECT(private) |
| 3 | functional | `_Bind::_M_f` 公开可访问（访问控制失效） | `ver113/func-error-var` `64951d3f` | 私有（REJECT） |
| 4 | functional | `_Bind` 拷贝赋值可用（C++14 隐式删除） | `ver113/func-error-var` `64951d3f` | REJECT(private) |
| 5 | chrono | `seconds(1, 0)` 默认实参越权调用被接受 | `ver113/chrono-atomic-tuple` `0e99f87d` | REJECT |
| 6 | chrono | `seconds(1, (void*)0)` 越权调用被接受 | `ver113/chrono-atomic-tuple` `0e99f87d` | REJECT |
| 7 | concurrency | `future` 拷贝构造可用（move-only 被拷贝） | `ver113/concurrency` `41d44262` | REJECT(private) |
| 8 | container | `vector<bool>::reference` `trivial_copy=0`（C++14=1） | `ver113/container` `b7dd5364` | `trivial_copy=1` |
| 9 | container | `allocator<int>` `trivial_copy_assign=0`（C++14=1） | `ver113/container` `b7dd5364` | `trivial_copy_assign=1` |
| — | smart_ptr | `default_delete<int>` `trivial_ctor=0`（C++14=1） | smart_ptr 1.1.3 报告登记 **B/P1**（C++98 无法同时保留 trivial 默认构造与转换构造模板，**不修**） | 维持 B（记录） |
| — | move / iterator / algorithm | 本族审计 P0=0（各自分支已完成：`fa35c110` / `4e44167d` / `f06468de`） | 无需修复 | 无变化 |

> 基线证据：`umbrella_special_probe_matrix.log`（③ 7 项 `ACCEPT` 均按基线预期 PASS）与 `trait_baseline.log`（`vector<bool>::reference: trivial_copy=0`、`allocator<int>: trivial_copy_assign=0`、`default_delete<int>: trivial_ctor=0`）。

### 2.5 B / P1 登记

| # | 边界 | 类别 |
|---|---|---|
| B-1 | `= delete`（public deleted）→ private 未定义的错误形态差异（`use of deleted function` vs `is private`）；本质均编译期拒绝，按 master scope A5 计 A、诊断差异记 B | B（诊断） |
| B-2 | 聚合的 move-only 类型（`unique_ptr`/`thread`/`mutex`/`atomic`/`promise`/`packaged_task`/`future`）拷贝封印均为 private 未定义，逐个以探针锁定，不写成「公开 deleted」 | B（映射） |
| P1-1 | `smart_ptr_module_version()` 缺 `throw()`（1.1.1 已登记；异常规格族，非本轮） | P1 |
| P1-2 | `default_delete` 默认构造 trivial 性（1.1.3 smart_ptr 报告 P1/B；伞头聚合面同样可见；C++98 不可同时满足） | P1（跨模块继承登记） |
| N/A | 自有面无类 ⇒ 无特殊成员/访问面；版本宏为纯右值表达式（1.1.2 已审计）；版本 bump 归发布流程 | N/A |

## 3. 编译级探针（30/30 PASS）

`/home/wpx/桌面/tmp/cxx14-113-probes-umbrella/run_umbrella_special_probes.py`（日志 `umbrella_special_probe_matrix.log`）：

| 组 | 项 | 结果 |
|---|---|---|
| ① 自有面结构扫描 | class/struct/enum/union 声明数 = 0；关键字宏化 = 0；include = 20；version.hpp #define = 8；自由函数 = 1 | 4/4 PASS |
| ② 可拷贝类型（`=default` 等价） | shared_ptr、weak_ptr、bad_weak_ptr、vector、function、shared_future、thread::id、type_index 拷贝/赋值 | 8/8 PASS |
| ② move-only/不可拷贝（`=delete`→private） | unique_ptr ×3、thread、mutex、lock_guard、atomic、atomic_flag、condition_variable、promise、packaged_task、unique_lock、future 拷贝赋值、esft 直接实例化 | 14/14 PASS |
| ② 版本函数只读指针 | `char*` 赋值拒绝 | 1/1 PASS |
| ③ 跨模块 1.1.3 P0 基线登记 | `_Sp_locker`/`_Sp_counted_ptr`、`_Bind` 成员访问/拷贝赋值、chrono ×2、future 拷贝构造（基线形态） | 7/7 PASS |
| 合计 | | **30/30 PASS** |

## 4. 测试补充（`tests/unit/cxx14/special_members_test.cpp`，7 TEST）

| TEST | 覆盖 |
|---|---|
| `VersionSurfaceFreeFunctionAndMacros` | 版本函数自由函数/只读指针/嵌入版本串；版本宏常量表达式与引用绑定 |
| `UmbrellaCopyableTypeSpecialMembers` | shared_ptr/weak_ptr/bad_weak_ptr/vector/function/shared_future 的默认/拷贝构造/拷贝赋值与副本独立 |
| `UmbrellaMoveOnlyAndNonCopyableTypeSpecialMembers` | unique_ptr/数组 tag 移动；thread、mutex/lock_guard/unique_lock、atomic、atomic_flag、condition_variable、promise/future 默认构造与正常使用 |
| `UmbrellaDefaultConstructionMatrix` | 15 类导出对象默认构造空态（null/空/0/0 计数/未就绪/未加锁/未持有） |
| `UmbrellaProtectedAccessThroughDerivation` | enable_shared_from_this 特殊成员 protected：派生类默认构造/拷贝/`shared_from_this`（直接实例化由探针拒绝） |
| `UmbrellaCopyIndependenceAndValueSemantics` | pair/tuple/bitset/duration/type_index/exception_ptr/system_error 拷贝/赋值独立语义 |
| `SpecialMemberSemanticsAfterModuleFirstAndRepeatedInclude` | 先模块头、后伞头、重复伞头顺序下的版本/特殊成员语义 |

## 5. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0（本模块自有面）** | **0** | 两文件 0 个类声明 ⇒ 无特殊成员/访问/delete/default 面；0 处关键字宏化；仅自由函数 + 对象式宏；版本/聚合语义与基线一致 |
| 跨模块 P0（非本模块，待合并） | 7 项 / 5 模块 | 见 §2.4（smart_ptr ×2、functional ×2、chrono ×2、concurrency ×1、container ×2；均在各自 `ver113/*` 分支修复） |
| **P1** | 2 | 版本函数缺 `throw()`（1.1.1 遗留）；`default_delete` 默认构造 trivial 性（1.1.3 smart_ptr B/P1 跨模块继承） |
| **P2** | 3 | ① special-member/访问/默认构造专项测试缺口 → **本轮补 7 TEST**；② 契约 `cxx14.md` 未单列特殊成员/访问/跨模块基线维度 → 本报告承载（未改契约，写范围限定）；③ 跨模块 1.1.3 P0 合并顺序依赖文档化（§2.4） |

**不把 B 写成 A**：move-only 类型的拷贝拒绝一律按「private 错误形态」登记 B（诊断差异），不写成与 `=delete` 完全等价；`default_delete` trivial 性明确登记 P1/B；跨模块 7 项基线形态明确标为「待合并」，不在本报告冒充已修复。

## 6. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-113-worktrees/umbrella-version \
      -B /home/wpx/桌面/tmp/cxx14-113-build-umbrella -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-113-build-umbrella -j3
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-umbrella -L cxx14_module_cxx14 -j3  # 17/17 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-113-build-umbrella -j3                      # 288/288 PASS
python3 tools/run_negative_tests.py --repo . --module cxx14 --jobs 3                  # 6/6 PASS
python3 tools/test_purity.py --repo . --module cxx14                                  # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module cxx14                          # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                         # PASS
python3 /home/wpx/桌面/tmp/cxx14-113-probes-umbrella/run_umbrella_special_probes.py   # 30/30 PASS
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j3`） | PASS |
| `ctest -L cxx14_module_cxx14` | **17/17 PASS**（含新增 `cxx14_test_unit_cxx14_special_members_test`） |
| 全量 `ctest -j3` | **288/288 PASS** |
| 负向用例（module cxx14） | **6/6 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（新增标记指向 `cxx14:3/8` A 行） |
| 测试包含粒度守卫 | **PASS**（941 条 include / 0 细粒度） |
| 探针矩阵 | **30/30 PASS**（23 聚合语义 + 7 跨模块基线登记） |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/cxx14/special_members_test.cpp` | **新增**：7 个 TEST（版本自由函数面、可拷贝/不可拷贝/默认构造矩阵、protected 派生访问、值类型拷贝独立、模块头先行+重复包含顺序） |
| `docs/验证/1.1.3/umbrella-version.md` | **新增**：本验证报告 |
| `include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp` | **无改动**（自有面特殊成员/访问 = N/A，P0 = 0；跨模块 P0 归各 `ver113/*` 分支） |

基线 `53e99d18`（1.1.2）；分支 `ver113/umbrella-version`；不 push。
