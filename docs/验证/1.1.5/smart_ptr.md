# smart_ptr 模块 · 1.1.5 属性审计报告（noexcept / throw / 异常规范）

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.5 / **异常规范（noexcept / `CXX14_DETAIL_NOEXCEPT` 申报与真实性）** |
| 模块 | `smart_ptr`（公开头 `include/cxx14/smart_ptr/{smart_ptr,unique_ptr,shared_ptr,shared_ptr_base,shared_ptr_atomic}.hpp`；自有 `detail/{default_delete,allocator_include,tuple_include,variadic_pp_include,pre47_compat_include}.hpp`；`move` 的 tag/rvalue 载体与 `memory` 暴露面只读对拍，边界见 §1） |
| 参考 | C++14 [unique.ptr]（含 [unique.ptr.single]、[unique.ptr.dltr]）、[util.smartptr.shared]、[util.smartptr.weak]、[util.smartptr.ownerless]、[util.smartptr.hash]、[util.smartptr.enab]、[util.smartptr.shared.atomic]、[default.delete]；**vendored GCC 6.4 libstdc++**（`third_party/gcc-6.4/include/c++/6`，唯一基准）＋宿主 `g++ 13.3.0 -std=c++14` 作第二观察列（参考漂移单列）；编译器 `g++ 13.3.0` / `clang++ 18.1.3` |
| 结论 | **P0 = 6 类（已修复）**：`default_delete` 构造；`unique_ptr` 主模板；`unique_ptr<T[]>` 数组特化；`shared_ptr` 主体与转换/辅助；`weak_ptr`；`enable_shared_from_this` + `_Sp_locker` + 内部计数/控制块（`_Sp_counted_*`/`__shared_count`/`__weak_count`/`__shared_ptr`/`__weak_ptr`）。1.1.4 基线除 `bad_weak_ptr::what()/~` 外几乎全未标异常规范；GCC 6.4 与 C++14 标准在 `unique_ptr` 移动/析构/`reset`、`shared_ptr`/`weak_ptr` 拷贝/移动/赋值/`swap`、比较、转换、`owner_less`、`hash`、`enable_shared_from_this`、`_Sp_locker` 等处均为**无条件 noexcept**。**先红后绿**：C++14 探针 137 行，基线 **102 MISMATCH** → 修后 **0 MISMATCH**；trait 探针 20 项 16 → 4（剩余 4 项为 B-10 tag 载体边界）。**P2 = 3（已做）**：新增 C++14 标准模式回归 `tests/cxx14/smart_ptr/` 三个目标（`smart_ptr_noexcept_test.cpp` 12 TEST、`smart_ptr_compare_order_test.cpp` 3 TEST、`smart_ptr_constructible_test.cpp` 6 TEST）；`unique_ptr_test.cpp` 两项契约冲突断言改死亡测试并补行为证据、`smart_ptr_internal_atomic_test.cpp` override 对齐；C++98 测试去 std oracle。**B 新登记 7 项（B-8…B-12、B-14、B-15；B-13 随 E 修复闭环保留编号）**，既有 B-1…B-7 不变；**自审回退 4 处误标**（见 §2.4）。**附加库修复**：`shared_ptr`/`weak_ptr` 异型转换构造缺 C++14 `_Convertible` 约束（E 缺陷，lead `3915314fc` 已修）；**B-15** 为该约束的数组边界编译器分歧（`g++13` 与 `clang18` 的 `is_convertible<int(*)[3], int(*)[]>` 不一致）。**契约冲突**：`docs/test-contract/smart_ptr.md` U4/U8/R2-S2 与 C++14 `unique_ptr` 无条件 noexcept 冲突，已按标准改测试并回报 lead，契约文字（非模块写域）待集成同步。 |
| 测试 | smart_ptr 相关 **21/21** 目标通过（14 unit + 4 regression + 3 C++14；共 183 TEST）；负向 smart_ptr **24/24 FAIL 0**；探针基线 102/137 → 修后 0/137（`-std=c++14`，严格档 `-pedantic-errors -Wall -Wextra -Werror` 0 告警）；trait 20 项 16 → 4（B-10）；严格档 40 个改动测试文件 0 告警（`warn_sweep.log`） |
| 验证 | 最终集成全量 ctest **374/374**（`g++ 13.3.0` / `clang++ 18.1.3` 干净严格档）；本模块 G6 范围 **94/94**（smart_ptr unit 14 + regression 4 + cxx14 3 = 21 目标/183 TEST）、追加复验 45/45 与 23/23（`ctest_g6_final.log` / `ctest_g6_clang.log` / `ctest_fix_gpp.log` / `ctest_fix_clang.log`）；负向 smart_ptr 24/24；探针 137/0；铁面门禁 15 项 0 FAIL、`check_test_includes`/`platform_guard`/`layer_guard`/`check_contract_refs` PASS、`check_license_headers` bad=0 |

## 1. 审计口径与范围边界

- 判级（`接口属性审查范围.md` §3）：
  - **P0**：标准/GCC 6.4 为**无条件 noexcept** 而 cxx14 缺失（退化）；条件 noexcept 被写成无条件不抛规范（体内可抛）；不抛规范体内含可抛调用而 C++14 应传播；trait 声称 nothrow 但实际可抛。
  - **P1/B**：C++98 载体导致的近似/不可表达；跨模块归属项；宿主/标准库参考漂移。
  - **P2**：载体辅助操作如实标注、测试与文档同步。
  - **真实性红线**：不得伪标 `CXX14_DETAIL_NOEXCEPT`/`noexcept`；该规范只用于「体内恒不抛」或「标准明定无条件 noexcept（可抛即按契约 terminate，与 GCC 同）」。GCC 6.4 无 noexcept 处一律不标。
  - **拼写口径（最终态）**：库内所有无条件不抛声明统一为 `CXX14_DETAIL_NOEXCEPT`（`detail/platform/compiler/noexcept_spec.hpp`：C++98 展开 `throw()`；C++11+/MSVC≥1900 展开 `noexcept`；全库 56 头/1,664 处（含定义头 3 处）统一，详见 `umbrella-version.md`）。本报告 §2 参考对照与自审回退表中的 `throw()` 指 C++98 朴素拼写；§3–§6 的修复在最终代码中均以 `CXX14_DETAIL_NOEXCEPT` 存在。
- **审计边界**：
  - 本模块写域/所有者：`include/cxx14/smart_ptr/**`（含 `detail/default_delete.hpp`、`detail/*_include.hpp`）、`tests/unit/smart_ptr/**`、`tests/regression/smart_ptr/**`、`tests/cxx14/smart_ptr/**`、`docs/验证/1.1.5/smart_ptr.md`。
  - 只读对拍：`cxx14::move(x)` 返回的 `tag<T>`/`rvalue<T>` 载体（`move` 模块；其语义直接决定 C++14 `noexcept(...)` 探针写法与 trait 边界，见 B-10）；`cxx14::default_delete` 在 `memory/memory.hpp` 的转发别名（`default_delete` 唯一实现源在本模块，1.1.4 memory 报告的跨模块项由 P0-1 闭环）。
  - 不提供 / 非本轮：C++20 `atomic<shared_ptr>`；`unique_ptr(nullptr_t)` 构造（B-9）；数组 `unique_ptr` 跨类型移动（B-8）。
- 参考真值清单（GCC 6.4，`third_party/gcc-6.4/include/c++/6/bits`）：
  - `unique_ptr.h` noexcept 行：`58 67 89 102`（`default_delete` 主/数组 × 默认/转换构造 4 处）；`159 171 188 199 205 210 224 230 247 267 276 294 302 307 312 316 323 337 347`（`unique_ptr` 主模板：默认/指针/带删除器构造、移动/转换移动构造、析构、移动/转换移动赋值、`release`/`reset`/`swap`/`get`/`get_deleter`/`operator bool`/`operator->`/`==`/`!=` 等）；`430 446 464 479`（哈希与比较辅助）；`485 489 493 515 535 544 562 567 572 576 583 609 618 625 639 651 656 668 673 759`（数组特化与 `hash`）；**无 noexcept**：`operator*`（285）、数组 `~unique_ptr`（498，未显式标，隐式仍 noexcept）、`operator[]`、`unique_ptr` 间 `==/!=/</<=/>/>=`、与 `nullptr` 的 `</<=/>/>=`、`make_unique`、`allocate_shared`/`make_shared`。
  - `shared_ptr.h` noexcept 行：`80 108 111 214 225 233 242 269 271 275 283 291`（`shared_ptr` 默认/指针/删除器/别名/转换/移动/析构/赋值等）；`328 333 338 344 349 354 360 368 373 379 384 389 395 400 405 411 416 421`（`== != < <= > >=`，含与 `nullptr`）；`431 437 442 447`（自由 `swap` 与三种 `*_pointer_cast`）；`468 471 474 477 480 483 487 491 499 506 510 517 524`（`weak_ptr` 全部构造/赋值/`lock`/`swap`）；`551 553 556`（`enable_shared_from_this` 构造/拷贝/赋值；析构未标）；`573 580 589`（`get_deleter`）；`636`（`owner_less` 特化）；**无 noexcept**：`shared_ptr(pointer)`/`shared_ptr(pointer, deleter[, alloc])`（需分配控制块）、`operator=(const tag<unique_ptr>&)`（299，构造控制块可抛 `bad_alloc`）、`reset(pointer[, deleter[, alloc]])`、`make_shared`/`allocate_shared`。
  - `shared_ptr_base.h` noexcept：`72 74 113 117 123 127 131 144 173 177 195 304 316 321 329 368 372 376 380 392 396 400 440 444 445 454 458 461 464 468 476 505 507 525 528 535 544 554 564 654 660 668 683 691 695 699 703 707 712 726 729 736 743 747 754 766 778 788 796 800 804 809 849 856 860 874 917 921 922 926 930 938 969 973 982 990 1005 1029 1036 1043 1050 1054 1058 1066 1071 1140 1157 1168 1173 1178 1184 1189 1194 1200 1208 1213 1219 1224 1229 1235 1240 1245 1251 1256 1261 1268 1283 1295 1305 1315 1333 1337 1356 1361 1365 1370 1375 1379 1388 1396 1406 1415 1419 1423 1428 1433 1437 1441 1450 1471 1478 1482 1486 1505 1507 1510 1527 1534 1544 1573`（`_Sp_counted_base` 两特化、`_Sp_counted_ptr`/`_deleter`/`_ptr_inplace`、`__shared_count`/`__weak_count`、`__shared_ptr`/`__weak_ptr`、`owner_less`、`hash`）；**无 noexcept**：`_M_add_ref_copy`（134/299）、`_M_add_ref_lock_nothrow`（未标异常规范，实际可能自旋）。
  - `shared_ptr_atomic.h` noexcept：仅 `55 56`（`_Sp_locker` 两构造）；atomic_* 6 个自由函数无 noexcept（用例已标无）。
- 方法：
  1. 逐头通读 + GCC 6.4 全量 `noexcept` 行清单与逐项语义核对（含「体内是否可能抛」：控制块分配可抛 `bad_alloc` 的入口不得标）；
  2. C++14 三列探针 `noexcept_probe.cpp`（137 行：`cxx14` / GCC 6.4 基准 / 宿主 std 观察；宿主漂移处用 `GCCROW` 锁 GCC 6.4 真值）；trait 对拍 `trait_probe.cpp`（20 项）与 `trait_move_probe.cpp`（tag 形态），均为 C++14 `tests/cxx14/smart_ptr/` 之外的独立探针资产；
  3. 先红后绿：`git archive 84acc17ae include` 快照 `baseline_include/` + 同一 137 行探针 = 红；工作树头 = 绿；`-std=c++14 -pedantic-errors -Wall -Wextra -Werror` 严格档；
  4. C++14 std 对拍统一在 `tests/cxx14/smart_ptr/`：`smart_ptr_noexcept_test.cpp`（noexcept 矩阵）、`smart_ptr_compare_order_test.cpp`（`std::less` 对拍）、`smart_ptr_constructible_test.cpp`（构造/转换/赋值约束对拍）；C++98 测试只用公开头与可移植直接断言，零平台/编译器/配置宏、零能力分档，无 `#if`（include guard 除外）、无跳过/放宽；
  5. 跑 smart_ptr 全部 unit/regression、C++14 三目标、负向 smart_ptr（C++98 单一口径）与门禁。

## 2. 对拍结果

### 2.1 参考真值 vs 1.1.4 现状 vs 1.1.5 处置

| 实体/位置 | GCC 6.4 基准 | 1.1.4 现状（C++14 `noexcept`） | 1.1.5 处置 |
|---|---|---|---|
| `default_delete` 主/数组 × 默认/转换构造（`detail/default_delete.hpp:54/69/90/108`） | `unique_ptr.h:58/67/89/102` noexcept | **false** ×4 | **P0-1** 4 构造补 `CXX14_DETAIL_NOEXCEPT` → true |
| `unique_ptr` 主模板：默认/指针/带删除器构造、移动/转换移动构造、析构、移动/转换移动/空指针赋值、`*`/`->`/`get`/`get_deleter`/safe-bool/`release`/`reset`/`swap`/`==·!= nullptr`/`hash`（`unique_ptr.hpp:450…641` 等） | `unique_ptr.h:159…759` noexcept | **false**（21 行探针红） | **P0-2** 补 `CXX14_DETAIL_NOEXCEPT`（30 处）→ true；`operator*` 按 GCC 285 **不标**（B-11）；`reset(pointer)` 无条件 noexcept（删除器抛出即 terminate，与 GCC 同，行为证据见 §5） |
| `unique_ptr` 间比较、`nullptr` 关系比较（`< <= > >=`）、`operator[]`、`make_unique` | 无 noexcept（`unique_ptr.h:285/641-750`） | 无 | **保持不标**（探针/测试锁 FALSE） |
| `unique_ptr<T[]>` 数组特化：默认/指针/移动/转换移动构造、移动/空指针赋值、`release`/`reset`/`swap`/`get`/`get_deleter`/`==·!= nullptr`/`hash` | `unique_ptr.h:485…759` noexcept | **false**（15 行探针红） | **P0-3** 补 `CXX14_DETAIL_NOEXCEPT`（数组段 12 处）；`~unique_ptr()` 保持不显式标（GCC 498 未标；隐式仍 noexcept(true)）；`operator[]` 不标 |
| `shared_ptr`：默认/别名/转换/移动构造、析构、拷贝/转换/移动/空指针赋值、`get`/`reset()`/`swap`/`use_count`/`unique`/safe-bool/`*`/`->`/`owner_before`、`== != < <= > >=`（含 `nullptr`）、自由 `swap`（`shared_ptr.hpp:214/321/340…607`） | `shared_ptr.h:80…431` noexcept | **false**（29 行探针红） | **P0-4** 补 `CXX14_DETAIL_NOEXCEPT`；`shared_ptr(pointer[, deleter])` 保持不标（分配控制块可抛，与 GCC 同）；`reset(pointer)` 不标（与 GCC 同）；`operator=(const tag<unique_ptr>&)` 保持不标（GCC 299 无 noexcept，自审回退） |
| `static/dynamic/const_pointer_cast`、`get_deleter`、`owner_less<shared_ptr/weak_ptr>`、`hash<shared_ptr>`（`shared_ptr.hpp:613-623/176/738/955`） | `shared_ptr.h:437/442/447/573/580/589/636` noexcept | **false**（7 行探针红） | **P0-4** 补 `CXX14_DETAIL_NOEXCEPT` |
| `weak_ptr` 全部：默认/拷贝/移动/转换/从 shared tag 构造、拷贝/移动/转换/从 shared 赋值、`reset()`、`lock`/`expired`/`use_count`/`owner_before`/`swap`、自由 `swap`（`shared_ptr.hpp:637-735`；`reset` 继承 `shared_ptr_base.hpp:2033`） | `shared_ptr.h:468…524` noexcept；`reset` 来自 `__weak_ptr`（`shared_ptr_base.h:1437`） | **false**（21 行探针红） | **P0-5** 补 `CXX14_DETAIL_NOEXCEPT` |
| `enable_shared_from_this` 默认/拷贝构造、赋值（`shared_ptr_base.hpp:2101/2103/2106`） | `shared_ptr.h:551/553/556` noexcept（析构未标） | **false**（3 行探针红） | **P0-6** 补 `CXX14_DETAIL_NOEXCEPT`；析构保持不标 |
| `_Sp_locker` 两构造（`shared_ptr_atomic.hpp:93/94/113/121`） | `shared_ptr_atomic.h:55/56` noexcept | **false**（2 行探针红） | **P0-6** 补 `CXX14_DETAIL_NOEXCEPT` |
| 原子自由函数 `atomic_is_lock_free/load/store/exchange/compare_exchange_*` | 无 noexcept（`shared_ptr_atomic.h`） | 无 | 保持（探针锁 FALSE） |
| 内部计数/控制块 `_Sp_counted_base` 两特化、`_Sp_counted_ptr/_deleter/_ptr_inplace`、`__shared_count/__weak_count`、`__shared_ptr/__weak_ptr`、辅助比较/转换/`swap`、`hash`（`shared_ptr_base.hpp:344…2257`） | `shared_ptr_base.h:72…1573` 清单 | 仅 `bad_weak_ptr::what()/~` 已标 | **P0-6** 按清单补 `CXX14_DETAIL_NOEXCEPT`（134 行 diff）；`_M_add_ref_copy`、`_M_add_ref_lock_nothrow` 不标（回退误标） |
| `bad_weak_ptr::what()/~` | noexcept | 已有（原 `throw()`，统一为宏） | 保持 |

### 2.2 探针矩阵（C++14，`-std=c++14`）

- 探针：`noexcept_probe.cpp`，**137 行**（`cxx14` / GCC 6.4 基准 / 宿主 g++13 std 观察；`GCCROW` 行仅比 GCC 6.4）。
- **基线红**（`baseline_include/` = `git archive 84acc17ae include`）：`probe_before_final.log` → **checked=137 failures=102**；分布：`default_delete` 4、`unique_ptr` 21、`unique_ptr<T[]>` 15、`shared_ptr` 组 35（主体 29 + casts/get_deleter/hash/owner_less 6）、`weak_ptr` 组 22、`esft` 3、`_Sp_locker` 2。
- **修后绿**：`probe_after.log` → **checked=137 failures=0**（`PROBE_EXIT=0`）。
- **严格档**：`g++ -std=c++14 -pedantic-errors -Wall -Wextra -Werror -I include noexcept_probe.cpp` → 0 告警（`strict_compile.log`，`STRICT_EXIT=0`）。
- **trait 对拍**（`trait_probe.cpp`，20 项）：基线 16 MISMATCH → 修后 4（`trait_before.log` / `trait_after.log`）；剩余 4 项均为 `unique_ptr` 的 `is_nothrow_move_constructible`（`int`/`int[]`/带抛删除器）与 `is_nothrow_move_assignable`（`int`）；`is_nothrow_constructible<unique_ptr, const tag<unique_ptr>&>` 为 true、`noexcept(tag 移动)` 为 true，属 tag 载体边界 B-10（`trait_move_probe.cpp` 26 行锁定）。`shared_ptr`/`weak_ptr` 的 default/copy/move/dtor trait 全绿。
- **标准未规定项（契约选择）**：`unique_ptr<T[]>::operator[]`、`default_delete::operator()`、`unique_ptr` 间/与 `nullptr` 的关系比较（`< <= > >=`）、`make_unique`、`allocate_shared` 在 C++14 标准未要求 noexcept；GCC 6.4 均不标（`unique_ptr.h:285/498/641-750`）。按「标准未规定/契约选择」处置：`tests/cxx14/smart_ptr/` 直接断言 cxx14 侧 `false` 并登记本项，不建 std 对拍（不同标准库实现不一致：MSVC/libc++ 部分标 noexcept，libstdc++/GCC 6.4 不标）。

### 2.3 构造/转换约束对拍与 E 缺陷修复

- **E 缺陷（已修复）**：`shared_ptr`/`weak_ptr` 异型转换构造缺 C++14 `_Convertible` 约束，导致向下转换 trait 过宽；lead 在 integration 以 `3915314fc` 修复，G6 复验通过。详见 §4.1。
- 断言计数：`smart_ptr_constructible_test.cpp` 6 TEST；`smart_ptr_compare_order_test.cpp` 3 TEST；原生 C++14 `std::shared_ptr`/`std::weak_ptr`/`std::unique_ptr`/`std::less` 对拍。
- 其余 standard-mandated 项：`std::less<__shared_ptr<...>>` 与 `std::less<shared_ptr<...>>` 对拍（E 修复后恢复），数组边界 B-15 见 §4。

### 2.4 自审回退（参考核对后撤销的误标）

| 位置 | 曾误标 | GCC 6.4 真值 | 处置 |
|---|---|---|---|
| `unique_ptr::operator*`（`unique_ptr.hpp:587`） | `throw()` | `unique_ptr.h:285` 无 noexcept（宿主 GCC13 已加，属漂移） | 回退（最终不标）；探针 `GCCROW(..., false)`、测试 `EXPECT_FALSE`；B-11 |
| `unique_ptr<T[]>::~unique_ptr()`（`unique_ptr.hpp:843`） | `throw()` | `unique_ptr.h:498` 未显式标（隐式 dtor 仍 noexcept(true)） | 回退（不显式标）；测试 `noexcept` 仍 TRUE |
| `shared_ptr::operator=(const tag<unique_ptr<_Tp1,_Del>>&)`（`shared_ptr.hpp:417`） | `throw()` | `shared_ptr.h:299` 无 noexcept（构造控制块可抛） | 回退；探针 `GCCROW(..., false)`、测试 `EXPECT_FALSE` |
| `_Sp_counted_base::_M_add_ref_copy`（`shared_ptr_base.hpp:366/525`） | `throw()` | `shared_ptr_base.h:134/299` 无 noexcept | 回退 |

## 3. P0（已修复）

### P0-1 `default_delete` 构造缺无条件 noexcept
- 位置：`include/cxx14/smart_ptr/detail/default_delete.hpp:54/69/90/108`（主/数组 × 默认/转换）。
- 参考：GCC 6.4 `bits/unique_ptr.h:58/67/89/102` 均 noexcept；C++14 [unique.ptr.dltr] 默认/转换构造 noexcept。
- 红：基线 4 行探针 `cxx14=false`。
- 修复：4 构造补 `CXX14_DETAIL_NOEXCEPT`（体内仅空/成员搬运，恒不抛；最终文件 4 处宏）。顺带闭环 1.1.4 memory 报告登记的跨模块项（`default_delete` 唯一实现源在本模块）。
- 绿：4 行探针 TRUE；`unique_ptr` 默认/指针构造依赖的删除器默认构造随之 noexcept。

### P0-2 `unique_ptr` 主模板缺无条件 noexcept
- 位置：`include/cxx14/smart_ptr/unique_ptr.hpp` 主模板段（`:450` 默认、`:462/477/488` 指针/删除器构造、`:505/518` 移动/转换移动构造、`:534` 析构、`:626` release、`:636` reset、`:641` swap 及 `operator->`/`get`/`get_deleter`/safe-bool/空指针赋值/`==·!= nullptr`/`hash` 等，共 30 处）。
- 参考：GCC 6.4 `unique_ptr.h:159…759`；C++14 [unique.ptr.single] 移动构造/移动赋值/析构/`reset`/`swap` 均无条件 noexcept；`get`/`get_deleter`/`operator->`/`operator bool`/`release` 亦 noexcept；`operator*` **非** noexcept（285）。
- 红：基线 21 行探针 `cxx14=false`。
- 修复：按 GCC 清单逐入口补 `CXX14_DETAIL_NOEXCEPT`；**不标**：`operator*`、`unique_ptr` 间比较、与 `nullptr` 的 `< <= > >=`、`make_unique`；`reset(pointer)` 按标准无条件 noexcept（`CXX14_DETAIL_NOEXCEPT` 申报真实：删除器抛出时按标准 terminate，不是伪标；行为由死亡测试锁定）。
- 附带行为修复：`_Unique_ptr_ops::reset` 释放顺序改为「取出并清空旧指针 → 删除旧指针 → 写入新指针」；在 `CXX14_DETAIL_NOEXCEPT` 边界栈展开时对象不再持旧指针（避免二次删除），GCC/Clang/MSVC 行为一致（`reset_throwing_deleter_terminates` 验证旧值先释放且仅一次）。
- 绿：21 行探针 TRUE；`noexcept(unique_ptr<int>(tag))` 与 `noexcept(unique_ptr<int>::~unique_ptr())` 均 TRUE；`unique_ptr_test` 16 TEST 全过（含死亡测试）。

### P0-3 `unique_ptr<T[]>` 数组特化缺无条件 noexcept
- 位置：`include/cxx14/smart_ptr/unique_ptr.hpp:757` 默认、数组指针/移动/转换移动构造、移动/空指针赋值、`:925` release、reset、`:964` swap、`get`/`get_deleter`/`==·!= nullptr`/`hash` 等（12 处）。
- 参考：GCC 6.4 `unique_ptr.h:485…759`；C++14 [unique.ptr.single] 数组特化同族 noexcept；`operator[]`、`~unique_ptr()`（数组）未标。
- 红：基线 15 行探针 `cxx14=false`。
- 修复：按清单补 `CXX14_DETAIL_NOEXCEPT`；`operator[]` 与显式数组析构不标（隐式析构仍 noexcept(true)）；数组跨类型移动/赋值不支持（B-8）。
- 绿：15 行探针 TRUE；`unique_ptr_test` 数组族与 `unique_ptr_array_test` / `unique_ptr_make_test` 全过。

### P0-4 `shared_ptr` 主体与转换/辅助缺无条件 noexcept
- 位置：`include/cxx14/smart_ptr/shared_ptr.hpp`（`:214` 默认、`:321` aliasing、`:340/345` tag 移动/转换、拷贝/转换拷贝、析构、`:390` 起赋值、`get`/`reset()`/`swap`/`use_count`/`unique`/`operator bool`/`*`/`->`/`owner_before`、`:494-597` 六比较与 `nullptr` 比较（`:607` 自由 swap）、`:176` `get_deleter`、`:613-623` casts、`:738` `owner_less`、`:955` hash 等），共 55 处 `CXX14_DETAIL_NOEXCEPT`（`grep -c` 校验 55）。
- 参考：GCC 6.4 `shared_ptr.h:80…636`；C++14 [util.smartptr.shared] 拷贝/移动构造、拷贝/移动赋值、析构、`swap`、比较、`owner_before`、`get`/`operator bool`/`use_count`/`unique`、casts、`get_deleter`、`owner_less` 均 noexcept。
- 红：基线 `shared_ptr` 主体 29 行 + 辅助 6 行 = 35 行探针 `cxx14=false`。
- 修复：补 `CXX14_DETAIL_NOEXCEPT`；**保持不标**：`shared_ptr(pointer[, deleter[, alloc]])`（分配控制块可抛）、`reset(pointer[, deleter[, alloc]])`、`operator=(const tag<unique_ptr>&)`（见 §2.4）；alias 构造按 GCC 214 补 `CXX14_DETAIL_NOEXCEPT`（体内仅指针赋值）。
- 绿：35 行探针 TRUE；`shared_ptr_test` / `shared_ptr_make_test` / `shared_ptr_cast_compare_owner_test` / `shared_ptr_deleter_alloc_test` / `special_members_test` 全过。

### P0-5 `weak_ptr` 缺无条件 noexcept
- 位置：`include/cxx14/smart_ptr/shared_ptr.hpp:637-735` + `shared_ptr_base.hpp:1928-2066/2033`（`__weak_ptr::reset`）。
- 参考：GCC 6.4 `shared_ptr.h:468…524`、`shared_ptr_base.h:1437`；C++14 [util.smartptr.weak] 全部特殊成员/赋值/`swap`/`lock`/`expired`/`use_count`/`owner_before`/`reset` 均 noexcept。
- 红：基线 21 行探针 `cxx14=false`；另有 `owner_less<weak_ptr>` 1 行（见 P0-4）。
- 修复：全组补 `CXX14_DETAIL_NOEXCEPT`；`lock()` 实现为 `shared_ptr<T>(*this, ::std::nothrow)`（`:722`），走 `__shared_count(const __weak_count&, nothrow_t)`→`_M_add_ref_lock_nothrow()`（`shared_ptr_base.hpp:1230/1234`），过期返回空、不抛 `bad_weak_ptr`，故 `CXX14_DETAIL_NOEXCEPT` 真实；过期 `lock()` 返回空由行为测试锁定。
- 绿：22 行探针 TRUE；`weak_ptr_test` 与 `explicit_conversion_test`（1.1.4 P0 的 tag 入口）全过。

### P0-6 `enable_shared_from_this` / `_Sp_locker` / 内部计数链缺 noexcept
- 位置：`shared_ptr_base.hpp:2101/2103/2106`（esft 默认/拷贝/赋值；析构未标）；`shared_ptr_atomic.hpp:93/94/113/121`（`_Sp_locker` 两构造）；`shared_ptr_base.hpp` 内部 `_Sp_counted_base` 两特化、`_Sp_counted_ptr/_deleter/_ptr_inplace`、`__shared_count`（`:1011/1017` 等）、`__weak_count`（`:1132` 等）、`__shared_ptr`（`:1348` 等）、`__weak_ptr`、`_Sp_less/_Sp_owner_less`、`hash`、`__shared_count`/`__weak_count` 构造与析构、`_M_release`/`_M_dispose`/`_M_destroy`/`_M_weak_release` 等（新增 134 处 `CXX14_DETAIL_NOEXCEPT`（最终文件 135 行含 1 行注释），diff +134/-133）。
- 参考：GCC 6.4 `shared_ptr.h:551/553/556`、`shared_ptr_atomic.h:55/56`、`shared_ptr_base.h:72…1573`。
- 红：基线 esft 3 行 + `_Sp_locker` 2 行 `cxx14=false`；内部链经 `make_shared`/`allocate_shared`/weak 路径间接使用，`shared_ptr` 无抛路径与析构/赋值 noexcept 真实性依赖它们。
- 修复：esft 3 处 + `_Sp_locker` 4 处 + 内部链按 GCC 清单补 `CXX14_DETAIL_NOEXCEPT`；`_M_add_ref_copy`、`_M_add_ref_lock_nothrow` 不标（§2.4）；`_M_add_ref_lock`（抛 `bad_weak_ptr`）保持不标。
- 绿：5 行探针 TRUE；`smart_ptr_internal_atomic_test` 通过（其 `bare_counted_block` override 以 C++98 合法字面 `throw()` 对齐基类异常规范）；`shared_ptr_make_test`/`allocate_shared` 行为不变。

## 4. P1 / B 登记与附加库修复

### 4.1 E 缺陷：异型转换构造缺 `_Convertible` 约束（lead `3915314fc` 已修复）

- 修前现象（`g++13.3` 与 `clang18` 相同；C++14）：向下转换 `D : B` 的 `is_constructible<shared_ptr<D>, shared_ptr<B>>`、`is_convertible<shared_ptr<B>, shared_ptr<D>>`、`is_constructible<weak_ptr<D>, weak_ptr<B>>`、`is_convertible<weak_ptr<B>, weak_ptr<D>>`、`is_constructible<weak_ptr<D>, shared_ptr<B>>` 均为 cxx14=1/std=0；向上/同型/cv/void up 两侧一致（1/1）。
- 修复内容（`include/cxx14/smart_ptr/shared_ptr.hpp`）：`detail::smart_ptr::__sp_convertible_tag`（`:161`）与 `__sp_convertible_enable<_From,_To>`（`:163-166`，`enable_if<is_convertible<_From*, _To*>::value, __sp_convertible_tag>`；C++98 函数模板不能带默认模板实参，用默认标签形参承载 SFINAE）；为 shared_ptr/weak_ptr 的 8 个异型转换构造加约束：`shared_ptr` 拷贝/tag/weak explicit/tag 转换（`:351/:366/:381/:393`）、`weak_ptr` 自 shared/tag/weak/tag 转换（`:674/:685/:694/:704`）。赋值模板按 GCC 6.4/N4140 保持无约束（B-14）。
- 标准与参考：C++14 [util.smartptr.shared.cons] p3/p19、[util.smartptr.weak.cons] p3/p6；GCC 6.4 `bits/shared_ptr.h:100` `_Convertible`，`:224/241`（shared_ptr 转换/移动构造）、`:470/476/482/494`（weak_ptr 转换构造），`bits/shared_ptr_base.h:868/925/937/1355/1360/1369`。
- 复验（`tests/cxx14/smart_ptr/smart_ptr_constructible_test.cpp`，`g++13.3` 与 `clang18`）：
  * 向下 5 组全部 cxx14=0/std=0（严格 `== std`）：`is_convertible<shared_ptr<Base>, shared_ptr<Derived>>`、`is_constructible<shared_ptr<Derived>, shared_ptr<Base>>`、`is_constructible<weak_ptr<Derived>, weak_ptr<Base>>`、`is_convertible<weak_ptr<Base>, weak_ptr<Derived>>`、`is_constructible<weak_ptr<Derived>, shared_ptr<Base>>`；
  * 向上（shared←shared、weak←weak、weak←shared、shared←weak）、同型、cv、void 方向（`shared_ptr<Base>`←`shared_ptr<Derived>`、`shared_ptr<void>`←`shared_ptr<Derived>`、`shared_ptr<Derived>`←`shared_ptr<void>`=0）与无关类型两向均严格等于 std；
  * tag 载体（`tag<shared_ptr<Base>>`/`tag<weak_ptr<Base>>` 等）对拍 std 右值/const 引用；
  * 赋值：向上对拍通过；向下按 GCC 6.4 直接断言 cxx14=true（B-14，不要求等于 libstdc++13 的 0）。
- 期望矩阵（修前 → 修后；`g++13.3` 与 `clang18` 一致）：

| 表达式（`cxx14::` 与 `std::` 对拍） | 参考 GCC 6.4 | 宿主 std13 | 修前 cxx14 | 修后 cxx14 | 结论 |
|---|---|---|---|---|---|
| `is_convertible<shared_ptr<B>, shared_ptr<D>>` | 0（`_Convertible`） | 0 | 1 | **0（==std）** | 已修复 |
| `is_constructible<shared_ptr<D>, shared_ptr<B>>` | 0 | 0 | 1 | **0（==std）** | 已修复 |
| `is_convertible<weak_ptr<B>, weak_ptr<D>>` | 0 | 0 | 1 | **0（==std）** | 已修复 |
| `is_constructible<weak_ptr<D>, weak_ptr<B>>` | 0 | 0 | 1 | **0（==std）** | 已修复 |
| `is_constructible<weak_ptr<D>, shared_ptr<B>>` | 0 | 0 | 1 | **0（==std）** | 已修复 |
| 向上：`is_constructible<shared_ptr<B>, shared_ptr<D>>`、`is_convertible<shared_ptr<D>, shared_ptr<B>>`、`is_constructible/convertible<weak_ptr<B>, weak_ptr<D>>`、`is_constructible/convertible<weak_ptr<B>, shared_ptr<D>>`、`is_constructible<shared_ptr<B>, weak_ptr<D>>` | 1 | 1 | 1 | **1（==std）** | 保持 |
| 同型、cv、void up、无关类型 | 按 std | 同左 | 一致 | **==std** | 保持 |
| `is_assignable<shared_ptr<B>&, shared_ptr<D>>`（向下） | 1（GCC 6.4 赋值模板无约束） | 0 | 1 | **1（=GCC 6.4，不==std）** | B-14 宿主漂移 |
| `is_assignable<weak_ptr<B>&, weak_ptr<D>>`（向下） | 1（无约束） | 0 | 1 | **1（=GCC 6.4，不==std）** | B-14 宿主漂移 |
| `unique_ptr` 转换（`ctor<unique<B>,unique<D>>` 0/1、`conv<unique<D>,unique<B>>` 0/1） | 0（C++98 tag 限制） | 1 | 0 | 0 | 1.1.4 B 类 tag 边界，非本轮缺陷 |

### 4.2 B 表

| 编号 | 归属 | 内容 | 现状 / 处置 |
|---|---|---|---|
| 既有 B-1…B-7 | smart_ptr（1.1.4 已登记） | safe-bool 隐式 bool；`unique_ptr` copy-init/按值返回；`unique_ptr(nullptr_t)` 构造不提供；tag 不穿透 `const&` 非构造入口；诊断形态（约束硬错、private vs deleted）；数组安全转换（1.1.4 B-7） | 不变 |
| **B-8** | smart_ptr（C++98 限制） | `unique_ptr<Base[]>` 自 `unique_ptr<Derived[]>` 转换移动构造/赋值（C++14 合法） | cxx14 SFINAE 拒绝（`__safe_conversion_up` 对数组元素不成立）；非异常规范问题；与既有 B-7 同族 |
| **B-9** | smart_ptr（C++98 限制） | `noexcept(unique_ptr<T>(nullptr))` 无对应形态（`unique_ptr(nullptr_t)` 构造按契约 B-3/C2 不提供） | 空指针经 `= 0` / `= nullptr` 赋值（已 `CXX14_DETAIL_NOEXCEPT`）或 `reset()` |
| **B-10** | smart_ptr × move（跨模块） | `is_nothrow_move_constructible<unique_ptr<T>>` / `is_nothrow_move_assignable<unique_ptr<T>>` 为 false | 因 `move(x)` 返回 `tag<T>` 而不绑定 `T&&`，type_traits 按 `T(T&&)` 判定；`noexcept(tag 移动)` 为 true、`is_nothrow_constructible<T, const tag<T>&>` 为 true；与 1.1.2/1.1.4 move 报告同源，不改 trait 也不伪造 |
| **B-11** | smart_ptr（参考漂移） | 宿主 GCC13 比 GCC 6.4 多标的 noexcept：`unique_ptr::operator*`（宿主 true / 6.4 false）；`make_unique` 两侧均 false | 按 GCC 6.4 基准不标；探针 `GCCROW` 锁定；不跟宿主 |
| **B-12** | smart_ptr（契约冲突，跨文档） | `docs/test-contract/smart_ptr.md` U4（移动构造删除器拷贝抛出→传播且源不变）、U8（`reset` 删除器抛出→传播）、R2-S2 的异常传播文字与 C++14/GCC 6.4 `unique_ptr` 无条件 noexcept 冲突 | 已按标准改测试为死亡测试（§5）并回报 lead；契约文字属根文档写域，未改；建议 U4/U8 改为 terminate 契约并保留「旧值先释放/未删除」行为断言 |
| **B-13** | smart_ptr（已闭环） | 原 E 缺陷编号：`shared_ptr`/`weak_ptr` 异型转换构造缺 `_Convertible` 约束 | 随 lead `3915314fc` 修复闭环，保留编号记录（详见 §4.1） |
| **B-14** | smart_ptr（宿主漂移） | `shared_ptr`/`weak_ptr` 赋值模板向下转换 trait：GCC 6.4=1、libstdc++13=0 | 按 GCC 6.4 参考保持无约束，不要求 std 对拍；测试直接断言 true 并登记 |
| **B-15** | smart_ptr（E 约束数组边界的编译器分歧） | E 修复用 GCC 6.4 `_Convertible` 的 `is_convertible<_From*, _To*>` 判据；对数组指针 `int(*)[3]` → `int(*)[]`，`g++13` 的 `is_convertible` 为 true、`clang18` 为 false（`/tmp/arr_conv.cpp` 探针；clang 仅允许 `static_cast` 路径，libstdc++13 `std::shared_ptr` 的 `_Compatible` 正用 `static_cast` 而两编译器均放行）。结果：`clang18` 下 `shared_ptr<int[3]>` 隐式/显式转 `shared_ptr<int[]>` 被 E 约束拒绝（`g++13` 接受，std 两编译器接受）；`std::less<shared_ptr<int[]>>()(shared_ptr<int[]>, shared_ptr<int[3]>)` 形态在 `clang18` 编译失败 | 库侧约束未改（属 lead E 修复范围）；`smart_ptr_compare_order_test.cpp` 的泛型 `std::less<shared_ptr<int[]>>` 行改为同型数组对拍（`dynamic_array`/`first`），异型数组直接 `operator<` 行保留；登记为编译器分歧，后续如需统一在 E 约束层处理 |

## 5. P2（已做）与测试改动

- **C++14 标准模式回归**（自动注册进 ctest，标签 `cxx14_public;cxx14_std14;cxx14_module_smart_ptr`；仅含公开头 + gtest + 标准头）：
  - `tests/cxx14/smart_ptr/smart_ptr_noexcept_test.cpp`（12 TEST）：`SmartPtrNoexcept.DefaultDelete`、`UniquePtrConstructionMoveDestroy`、`UniquePtrObserversModifiers`、`UniquePtrComparisonsHashFactory`、`UniquePtrArray`、`SharedPtrConstructionDestroy`、`SharedPtrAssignObservers`、`SharedPtrComparisonsCastsHash`、`WeakPtr`、`EnableSharedFromThis`、`AtomicFreeFunctions`、`TypeTraits`；覆盖 `default_delete`、`unique_ptr` 主/数组、`shared_ptr`/`weak_ptr` 全族、`esft`/`_Sp_locker`/`make_shared`/`allocate_shared`/atomic 自由函数，`noexcept` 矩阵与 std 对拍 + 直接 FALSE 断言（含 B-11、B-9、标准未规定项）；含 C++14 纯右值临时量比较（`unique_ptr`/`shared_ptr` 与 `nullptr`）。
  - `tests/cxx14/smart_ptr/smart_ptr_compare_order_test.cpp`（3 TEST）：`SmartPtrCompareOrder.InternalSharedOrderedMatchesStdLess`、`InternalSharedNullOrderedMatchesStdLess`、`ArraySharedOrderedMatchesStdLess`；`__shared_ptr` 有序/空指针 8 重载、数组 `shared_ptr<T[]>/<T[N]>/<const int[]>` 与 `std::less<int*>`/`<const int*>`/`<CompareBase*>`/泛型 `std::less<__shared_ptr<T,Lp>>`/`std::less<shared_ptr<int[]>>` 对拍（同型数组；B-15 异型直接 `operator<`）。
  - `tests/cxx14/smart_ptr/smart_ptr_constructible_test.cpp`（6 TEST）：`SmartPtrCxx14Constructible.RawPointerConstructionMatchesStd`、`WeakPointerConstructionMatchesStd`、`DowncastConversionsAreConstrainedAndMatchStd`、`UpcastAndQualificationConversionsMatchStd`、`DowncastAssignmentFollowsGcc64Reference`、`DefaultAndCopyConstructibleMatchesStd`；覆盖裸指针/数组/`nullptr`/weak_ptr、派生↔基向下（E 修复复验）、向上（含 tag）、同型、cv、void、无关类型、赋值（B-14）与 `std::shared_ptr`/`std::weak_ptr`/`std::unique_ptr` 对拍。
- **契约冲突处置（`tests/unit/smart_ptr/unique_ptr_test.cpp`，16 TEST）**：
  - `reset_throwing_deleter_terminates`：删除器先释放旧值再抛 `int`；C++14 `reset` 无条件 noexcept ⇒ `std::terminate`；自装 terminate handler 断言旧值已释放且只释放一次（`g_reset_deleter_calls == 1`）并以退出码 51 退出（否则 52）。`EXPECT_EXIT(..., ExitedWithCode(51), "")`。
  - `move_assign_throwing_deleter_copy_terminates`：移动赋值链上删除器拷贝抛出（`throwing_assign_deleter` 在 `operator=` 函数体抛）⇒ 无条件 noexcept ⇒ `std::terminate`；terminate handler 断言已进入移动赋值且目标旧值已先删除（`armed() && g_move_deleter_calls >= 1`），退出码 55（否则 56）。`EXPECT_EXIT(..., ExitedWithCode(55), "")`。
  - 保留“旧值先释放/未删除”的行为证据；其余 14 TEST 不变。
- **内部测试对齐**：`tests/unit/smart_ptr/smart_ptr_internal_atomic_test.cpp` `bare_counted_block::_M_dispose() throw()`、`_M_get_deleter(...) throw()`，匹配 `_Sp_counted_base` 虚函数新规范（否则 C++98 编译报 looser exception spec）。
- **C++98 测试去 std oracle（铁面口径）**：
  - `tests/unit/smart_ptr/const_volatile_test.cpp`：`std::string(text).empty()` oracle → `EXPECT_TRUE(text[0] != '\0')`（1 行）。
  - `tests/regression/smart_ptr/hunt_r1_c4_01_test.cpp`、`_02`、`_03`：删 `std::less` 对拍 oracle 与 `<functional>`，保留代数/地址调整直接断言并改注释指向 `tests/cxx14/smart_ptr/smart_ptr_compare_order_test.cpp`。
  - `tests/unit/smart_ptr/ref_move_only_test.cpp` 的 `RvalueOperandComparisons`：C++98 下 `unique_ptr` 私有拷贝构造使纯右值临时量绑 `const&` 不可移植，改具名对象覆盖同一 `const&` 形参路径；C++14 纯右值临时量比较由 `smart_ptr_noexcept_test.cpp` 覆盖（`UniquePtrComparisonsHashFactory` 内 5 行断言）。
- **文档**：本报告；`docs/test-contract/smart_ptr.md`（非模块写域）待集成时按 B-12 同步。

## 6. 变更文件

| 文件 | 变更 | 行数（`git diff --numstat`，G6 修复范围） |
|---|---|---|
| `include/cxx14/smart_ptr/detail/default_delete.hpp` | P0-1：4 构造补 `CXX14_DETAIL_NOEXCEPT` | +4 / -4 |
| `include/cxx14/smart_ptr/unique_ptr.hpp` | P0-2/P0-3：主模板+数组按 GCC 清单补 `CXX14_DETAIL_NOEXCEPT`；回退 `operator*`/数组析构；`reserve` 顺序修正 | +45 / -41 |
| `include/cxx14/smart_ptr/shared_ptr.hpp` | P0-4/P0-5：`shared_ptr`/`weak_ptr`/casts/`get_deleter`/`owner_less`/`hash` 补 `CXX14_DETAIL_NOEXCEPT`；`operator=(tag<unique_ptr>)` 不标 | +56 / -54 |
| `include/cxx14/smart_ptr/shared_ptr_base.hpp` | P0-6：esft + 内部计数/控制块/`__shared_ptr`/`__weak_ptr` 补 `CXX14_DETAIL_NOEXCEPT`；`_M_add_ref_copy` 回退 | +134 / -133 |
| `include/cxx14/smart_ptr/shared_ptr_atomic.hpp` | P0-6：`_Sp_locker` 声明+定义补 `CXX14_DETAIL_NOEXCEPT` | +4 / -4 |
| `tests/unit/smart_ptr/smart_ptr_internal_atomic_test.cpp` | override 异常规范对齐 | +2 / -2 |
| `tests/unit/smart_ptr/unique_ptr_test.cpp` | 两项无 noexcept 契约断言改死亡测试 + 行为证据 | +57 / -45 |
| `tests/unit/smart_ptr/const_volatile_test.cpp` | 去 `std::string` oracle | 1 行 |
| `tests/regression/smart_ptr/hunt_r1_c4_0{1,2,3}_test.cpp` | 去 `std::less` oracle | 直接断言 |
| `tests/cxx14/smart_ptr/smart_ptr_noexcept_test.cpp` | 新增 12 TEST | 新文件（最终 556 行） |
| `tests/cxx14/smart_ptr/smart_ptr_compare_order_test.cpp` | 新增 3 TEST | 新文件（161 行） |
| `tests/cxx14/smart_ptr/smart_ptr_constructible_test.cpp` | 新增 6 TEST | 新文件（307 行） |
| `docs/验证/1.1.5/smart_ptr.md` | 本报告 | — |

无共享文件改动（`detail/platform/**`、`functional_hash.hpp`、`pair.hpp`、`move/**`、`type_traits/**`、`CMakeLists.txt`、版本/伞头/`src/**` 均未动；`shared_ptr.hpp` 的 E 约束由 lead `3915314fc` 在 integration 修复，不计入本模块行数）。未新建/改动其他 worktree。

## 7. 构建与验证

- 构建目录：`/home/honor/桌面/tmp/cxx14-iron-g6-build`（g++ 13.3.0，Ninja，`-j2`）与 `/home/honor/桌面/tmp/cxx14-iron-g6-clang-build`（clang++ 18.1.3）；命令 `cmake -S . -B <build> -G Ninja -DCMAKE_CXX_COMPILER=...` / `cmake --build <build> -j2 --target <list>` / `ctest --test-dir <build> -R <regex> --output-on-failure -j2`。
- 验证结果：
  - **G6 范围 94/94**（g++ 13.3.0 与 clang++ 18.1.3，含 smart_ptr unit 14 + regression 4 + cxx14 3 = 21 目标，183 TEST；`ctest_g6_final.log` / `ctest_g6_clang.log`）。
  - **追加复验**（lead 追修后，`af3658a57` 之上）：g++13.3 与 clang++ 18.1.3 各自重跑 smart_ptr/回归/unit_cxx14 子集 **45/45**；`smart_ptr_constructible_test`、`smart_ptr_compare_order_test`、`type_traits_cxx14_class_matrix_test` 与 `unit_type_traits_aligned_test` 4 目标两编译器 **23/23**（`ctest_fix_gpp.log` / `ctest_fix_clang.log`）。
  - **负向**：`python3 tools/run_negative_tests.py --repo . --filter smart_ptr --jobs 2` → **24 项，FAIL 0**（`negative_after_fix.log`）。
  - **探针（先红后绿）**：基线 `git archive 84acc17ae include` → `noexcept_probe`: checked=137 failures=102；工作树 → checked=137 failures=0；trait 20 项 16 → 4（B-10）；严格档 0 告警（`probe_before_final.log` / `probe_after.log` / `strict_compile.log` / `trait_before.log` / `trait_after.log`）。
  - **告警清扫**：40 个改动测试文件在 `g++ -Wall -Wextra -Werror -pedantic-errors`（C++98/C++14 各自标准模式）语法检查 0 告警（`warn_sweep.log`）。
  - **最终集成验证**：干净严格档全量 ctest **374/374**（`g++ 13.3.0` 与 `clang++ 18.1.3`；含最终 `CXX14_DETAIL_NOEXCEPT` 统一与测试小修复复验）；负向全通过；门禁 15 项 0 FAIL。
  - **铁面门禁**：`test_purity --gate` 15 项 0 FAIL（R1–R15）；`check_test_includes` PASS；`platform_guard --gate` PASS；`layer_guard --gate` PASS；`check_contract_refs` PASS；`check_license_headers` bad=0。
- 探针与日志固定资产：`/home/honor/桌面/tmp/cxx14-115-probes/smart_ptr/`（`noexcept_probe.cpp`、`trait_probe.cpp`、`trait_move_probe.cpp`、`baseline_include/`、`patch_shared_ptr.py`、`patch_shared_ptr_base.py` 及各 `*.log`）。
- 未跑：全量 ctest（按模块任务口径只编/跑相关目标 + 负向过滤）；全量由 lead 在 integration 合并后执行。

## 8. 后续交接与残余风险

1. **契约同步（lead/集成）**：`docs/test-contract/smart_ptr.md` U4/U8/R2-S2 与 C++14 `unique_ptr` 无条件 noexcept 冲突（B-12）；已把两项断言改死亡测试并保留行为证据，契约文字未动。
2. **B-10（tag 载体 × trait）**：`is_nothrow_move_constructible/assignable<unique_ptr>` 仍为 false；如需 trait 层与 `noexcept(tag 移动)` 一致，需 move/type_traits 跨模块评估（非 1.1.5 异常规范 P0；1.1.2/1.1.4 已登记同源 B）。
3. **B-8（数组转换移动）**：属 `__safe_conversion_up` 能力限制，与 noexcept 无关；若未来放宽，需同步补数组转换移动构造/赋值 noexcept 与测试。
4. **B-11（参考漂移）**：`unique_ptr::operator*` 宿主 GCC13 已 noexcept 而 GCC 6.4 无；本轮按 GCC 6.4 不标。若基准升级需重审。
5. **B-14/B-15（宿主漂移与编译器分歧）**：赋值向下转换 trait 按 GCC 6.4 保留无约束；E 约束数组边界 `int(*)[3]`→`int(*)[]` 在 g++13/clang18 的 `is_convertible` 分歧已登记，测试用同型数组对拍 + 异型直接 `operator<` 规避，库侧约束未改；若后续统一需在 E 约束层处理。
6. **标准未规定项**：`operator[]`、`default_delete::operator()`、关系比较、`make_unique`/`allocate_shared` 属「标准未规定/契约选择」——统一在 `tests/cxx14/smart_ptr/` 直接断言 cxx14 侧（按 GCC 6.4 选择），不建跨标准库 noexcept 对拍（宿主实现互不一致）；新增测试沿用该处置。
7. 未改动 `memory`（`default_delete` 唯一实现源在本模块，1.1.4 memory 报告的跨模块项已由 P0-1 闭环）；未改动 `move`/`type_traits`/`CMakeLists.txt`/版本/伞头/`src/**`；未跑全量 ctest。

## 9. 整改历史（已废止）

- 本节仅存已废止历史，不作为结论依据：1.1.4 及 1.1.5 早期报告中的「五机汇总轮补充」「宿主适配/跨平台适配」过程段（旧脚注①~④、`docs/验证/1.1.5-five-machine.md` 过程记录、旧「铁面测试整改（G6）」过程流水、旧「删 std 对拍/仅断言本库侧/分档跳过」叙述）；旧计数（550 行/4 TEST/8 项门禁/104 等）与旧行号均已按最终事实更新为正文口径。
- 旧历史中仍有效的最终事实已全部并入正文：`unique_ptr<int[]>::operator[]`/`default_delete::operator()` 属标准未规定（§2.2/§8-6）；`_Unique_ptr_ops::reset` 释放顺序（§3 P0-2）；死亡测试最终形态 `move_assign_throwing_deleter_copy_terminates` 退出码 55/56（§5）；`smart_ptr_compare_order_test.cpp` 为 3 TEST（§5）。
