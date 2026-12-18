# umbrella / version —— 1.1.2 第一轮属性验证（ref 限定 / 左右值调用 / ref 返回与绑定）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（属性族：**ref 限定（`&`/`&&`）/ 左右值对象调用 / ref 返回与绑定**） |
| 模块 | `umbrella/version`：`include/cxx14/cxx14.hpp`（伞头，52 行）+ `include/cxx14/version.hpp`（版本入口，51 行）+ 伞头聚合的 17 个模块聚合头与 2 个公开基础头；实现 TU `src/libs.cpp`（版本函数） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/umbrella-version` / `ver112/umbrella-version` |
| 基线 | `b232d8dd`（1.1.1 集成合并，tag `1.1.1`） |
| C++14 参考 | 本模块是**本库扩展配置面/聚合面**，无单个 std 对应（`version` 无 std 设施，伞头不引入语义）；ref/左右值属性以 C++14 同类规则对照：宏展开为纯右值常量表达式、`const char*` 只读指针返回、伞头导出的 free-function 左右值调用（`std::move/forward/swap/exchange/ref` 的可观察语义） |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径）；版本 TU 链接 `src/libs.cpp` |
| 审计维度 | ① `cxx14.hpp`/`version.hpp` 自身的 ref 限定与左右值属性（成员 ref-qualifier、`T&&` 形参、引用返回）；② 伞头**聚合导出**接口的左右值/ref 调用边界（move/forward/swap/exchange/ref/cref/get）；③ 版本宏 prvalue 的 const 引用绑定与版本函数指针 const 语义；④ 包含顺序/重复包含下的 ref 语义 |
| 结论 | **本模块自有面 P0 = 0**：两个头均**无任何成员函数、无 `T&&` 形参、无引用返回**（`smart_ptr_module_version()` 返回 `const char*` 只读指针；版本宏全部为纯右值整型/字符串字面量）⇒ ref-qualifier 维度 **N/A**，无「C++14 要求而 cxx14 缺失」的 ref 限定；可观察等价（版本宏可绑 const 引用、版本函数结果只读）全部满足。伞头聚合导出的 15 项左右值/ref 调用矩阵 **15/15 PASS**（与 C++14 一致）。**源码无改动**。P1 = 1（版本函数缺 `throw()`，登记）；P2 = 3；跨模块已知 P0（`tag<T&>` 函数引用，属 move 模块）由 **task-59 move 分支**修复，本基线尚未合并、报告登记依赖 |
| 测试 | 新增 `tests/unit/cxx14/ref_boundary_test.cpp`（10 TEST；只 include 模块聚合头/伞头 + 标准头） |
| 结果 | cxx14 模块 ctest **14/14 PASS**（含新增 TU）；全量 ctest **268/268 PASS**；负向 cxx14 **6/6 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；编译对拍矩阵 **15/15 PASS** |
| 探针 | `/home/wpx/桌面/tmp/cxx14-112-probes-umbrella/run_umbrella_ref_probes.py` + `umbrella_ref_probe_matrix.log`（cxx14 C++98 vs std C++14，15 项） |

## 1. 审计口径

- **P 级定义（1.1.2 计划书 §4）**
  - **P0**：C++14 合法的左值/右值/ref 用法在 cxx14 不可用且**可在 C++98 近似实现**；C++14 有 ref-qualified 成员而 cxx14 缺失（或反之误暴露）；引用返回/传播错误。
  - **P1/B**：C++98 不可精确表达（无右值引用/引用折叠），登记边界与替代写法。
  - **P2**：测试/契约/文档缺口、跨模块依赖登记。
  - **A / N/A**：A = 与 C++14 一致；N/A = C++14 公开面本来没有该维度。
- **ref 限定维度判定（声明级）**：`cxx14.hpp` 是纯聚合（20 个 include，无任何声明）；`version.hpp` 只有 7 个对象式宏 + 1 个自由函数声明 `const char *smart_ptr_module_version();`。两文件**没有类/成员函数**，因此没有成员 ref-qualifier；也没有 `T&&` 形参、没有引用返回 ⇒ **ref 限定维度 = N/A**（不存在「ref 限定被忽略」的缺陷面）。
- **ref 属性的真实落点**：
  1. **版本层**：宏展开为纯右值（`const int& v = CXX14_VERSION;`、`const char* const& r = CXX14_VERSION_STRING;` 等 const 引用绑定）；版本函数返回 `const char*` 只读指针（非引用；`char*` 赋值编译期拒绝）；
  2. **聚合层**：伞头导出的 17 个模块中与 ref/左右值直接相关的 free-function 接口（`cxx14::move` 的 const/volatile/数组/函数降级、`fwd/forward(const P&)`、`move_if_noexcept(const T&)`、`swap` 左值类/数组、`exchange` 左值 obj、`ref/cref` 左值绑定、`get` 左值引用/右值 tag 载体）经伞头单独包含即可用，且左右值接受面与 C++14 一致（15 项编译对拍）。
- **对照方式（三轨）**：声明级（两文件逐行；伞头 include 顺序/重复包含）+ 编译级（15 项 cxx14 vs std 对拍，负向 4 项）+ 测试级（新增 10 TEST，含先模块头后伞头/重复包含的 TU 顺序）。

## 2. 审计矩阵

### 2.1 `umbrella/version` 自身 ref 属性（N/A + 版本层可观察等价）

| # | 维度 | cxx14 声明/位置 | C++14 同类规则 | cxx14 1.1.1 现状 | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 1 | 成员 ref-qualified（`&`/`&&`） | `cxx14.hpp`/`version.hpp` 无类/成员 | 无 std 对应（扩展面） | 两文件无任何成员函数 ⇒ 无 ref 限定面 | N/A | 源码对照（伞头 52 行纯聚合；版本头 7 宏 + 1 函数） |
| 2 | `T&&` 形参 / 引用返回 | 同 #1 | 无 std 对应 | 无 `&&` 形参；唯一函数返回 `const char*`（指针，非引用） | N/A | 声明级（`version.hpp:47`） |
| 3 | 版本宏 prvalue 的 const 引用绑定 | `version.hpp:25-41`（MAJOR/MINOR/PATCH/ENCODE/VERSION/STRING/ATLEAST） | 宏展开为常量表达式（prvalue）；可绑 const 引用/用于常量表达式 | `const int&`/`const bool&` 可绑；值/编码/字符串一致；`#if` 可用 | **A（版本层）** | 单测 `VersionMacrosInRefAndConstContexts`；探针 1；版本 `#if` 探针（1.1.1 资产） |
| 4 | 版本函数返回 `const char*` | `const char *smart_ptr_module_version();`：`version.hpp:47`；实现 `src/libs.cpp:19-23` | 只读指针返回（C++14 对照 `const char*` 返回 API，如 `what()`/`c_str()`） | 返回 `const char*`；可绑 `const char* const&`/`const char* const`；`char*` 赋值拒绝；同一字面量指针稳定 | **A（const/ref 面）** / **P1（异常规格缺）** | 单测 `VersionFunctionPointerConstAndRefBinding`；探针 2/3 |
| 5 | 版本函数异常规格 | 同 #4 | C++98 可用 `throw()`（函数不抛） | 无 `throw()`/`noexcept` | P1 | §5 登记 |
| 6 | 伞头聚合顺序下的 ref 语义 | `cxx14.hpp:22-50` | 顺序无关、重复包含幂等 | 先模块头（move/utility）后伞头、伞头重复包含两次：版本宏/函数与 ref 接口语义不变 | A | 单测 `RefSemanticsAfterModuleFirstAndRepeatedInclude`（TU 顶部即该顺序） |
| 7 | 伞头不引入 ref 相关可变状态 | `cxx14.hpp` 全文件 | — | 无全局/静态对象、无引用数据成员 | A | 源码对照 |

### 2.2 伞头聚合导出的左右值/ref 调用矩阵（15 项编译对拍）

| # | 聚合导出接口 | C++14 左右值形态 | cxx14 经伞头 | 分类 | 判定 |
|---|---|---|---|---|---|
| 1 | `cxx14::move` 平凡左值 | `std::move` 右值引用 | 按值副本（move 即拷贝） | SAME | A |
| 2 | `move` const 左值 | `const T&&` | `const T&`（消费端拷贝） | SAME | A(B：契约 #15) |
| 3 | `move` volatile 左值 | `volatile T&&` | `volatile T&`（no-op） | SAME | A(B：契约 #16) |
| 4 | `move` 数组四 cv | `T(&&)[N]` | `T(&)[N]` 原样引用 | SAME | A(B：契约 #14) |
| 5 | `move` 函数左值 | `Fn&&` | `Fn&` | SAME | A |
| 6 | `fwd`/`forward(const P&)` | 显式 `T` 的 `const&` 转发 | `const P&`（数组→`const T(&)[N]`、函数→`Fn&`） | SAME | A(B：单跳，契约 #19) |
| 7 | `move_if_noexcept(const T&)` | `const T&&`/`const T&` | `const T&` 拷贝回退；数组/函数左值可绑 | SAME | A(B：契约 #18) |
| 8 | `swap` 左值类/数组/pair/unique_ptr + 自交换 | `std::swap`（左值） | cxx14 三档/数组递归/自交换 no-op | SAME | A |
| 9 | `swap` 右值/const 实参 | 无匹配拒绝 | 无匹配拒绝 | NEG_SAME | A |
| 10 | `exchange` 左值 obj（拷贝入口 + tag 入口） | `std::exchange`（左值 obj） | 拷贝入口 `const T&`；tag 入口载体交付 | SAME | A(B：契约 #22/#23) |
| 11 | `exchange` const/右值 obj | 无匹配拒绝 | 无匹配拒绝 | NEG_SAME | A |
| 12 | `ref`/`cref` 左值/const 左值 | `std::ref/cref` 左值绑定、写穿 | `reference_wrapper<T>` 绑定、`get()` 写穿 | SAME | A |
| 13 | `ref` 右值实参 | 删除/无匹配拒绝 | 无匹配拒绝 | NEG_SAME | A |
| 14 | `get` 左值引用/const 引用/右值 tag 载体 | `T&`/`const T&`/`T&&` | `T&`/`const T&`/`tag<T>` 延迟转移 | SAME | A(B：契约 tag 载体) |
| 15 | `using std::swap; swap(a,b)` 惯用法（cxx14 类左值） | ADL + using 声明 | ADL 命中 `cxx14::swap`，无与 `std::swap` 二义 | SAME | A |

> 负向 4 项（swap 右值、exchange const/右值 obj、ref 右值、版本函数只读指针）两侧一致拒绝；15/15 PASS（探针日志 `umbrella_ref_probe_matrix.log`）。

### 2.3 跨模块已知 P0 登记（非本模块缺陷，不重复修复）

| 项 | 内容 |
|---|---|
| 形态 | 伞头聚合面暴露的 `cxx14::get<0>(cxx14::move(cxx14::pair<void (&)(), int>))` 在**1.1.1 基线**硬错误（move 模块 `tag<T&>` 函数引用二义）；C++14 对应 `std::get<0>(std::move(std::pair<void(&)(), int>))` 合法（函数右值引用）。 |
| 归属 | 根因在 **move 模块**（`tag<T>` 的 `tag(T&)`/`tag(T*)` 单参构造在函数左值实参下二义 + 函数类型取址扩展），已由 **1.1.2 task-59 move 分支**修复（`move_detail::tag_address_of` 分派 + `move_detail::tag_storage_tag` 分离载体构造）。 |
| 本分支处置 | umbrella 写范围仅 `cxx14.hpp`/`version.hpp`/`tests/unit/cxx14`，不重复修复 move 头；本基线（`b232d8dd`）尚未合并 move 分支修复，故本 TU **不断言**该形态，仅在报告与探针中登记；合并后该形态恢复为 SAME（move 分支已用同形态单测 `PairFunctionReferenceTagGet` 锁定）。 |
| 证据 | 探针 case 15 `[跨模块已知 P0]`（cxx14=REJECT / std=ACCEPT，按 BOUNDARY 记录）；move 分支 commit `ba29e1a2`。 |

### 2.4 边界登记（B/C，汇总自各模块 ref 报告）

| # | 边界 | 类别 |
|---|---|---|
| B-1 | 裸临时量/字面量作 `move` 实参（`std::move(42)` 合法，cxx14 C 类不提供） | C（契约 #25） |
| B-2 | `forward<T>` 任意 cv/引用组合（无引用折叠，只提供单跳/受限入口） | B（契约 #19/#26） |
| B-3 | `move(x).member()` 成员转发（tag 借用标记无被标记对象成员转发） | B（tag 载体） |
| B-4 | 标量/volatile 标量 `swap`（cxx14::swap 政策只覆盖类/联合；用 std::swap） | C/B（契约 #20/#27） |
| B-5 | `exchange` 新值跨类型 / 旧值交付形态（`const T&` 与 `const tag<T>&` 两入口） | B（契约 #22/#23） |
| B-6 | `rvalue<T>` 载体可拷贝（复制即转移）；数组/函数/const/volatile 返回形态与 C++14 `&&` 不同 | B（契约 #4/#14/#15/#16） |

## 3. 编译级对拍（15/15 PASS）

`/home/wpx/桌面/tmp/cxx14-112-probes-umbrella/run_umbrella_ref_probes.py`（日志 `umbrella_ref_probe_matrix.log`）：

| 组 | case | cxx14 | std | 结果 |
|---|---|---|---|---|
| 版本层 | 版本宏 prvalue 绑 const 引用（VERSION/ENCODE/ATLEAST） | ACCEPT | n/a（扩展宏） | PASS |
| 版本层 | 版本函数结果绑 `const char* const&`/`const char* const` | ACCEPT | ACCEPT | PASS |
| 版本层 | 版本函数结果不可绑 `char*`（只读指针） | REJECT | REJECT | PASS |
| 聚合层 | `move` 数组四 cv + 函数左值引用绑定 | ACCEPT | ACCEPT | PASS |
| 聚合层 | `fwd/forward(const)`、`move_if_noexcept(const)` | ACCEPT | ACCEPT | PASS |
| 聚合层 | `swap` 左值类/数组/pair/unique_ptr + 自交换 | ACCEPT | ACCEPT | PASS |
| 聚合层 | `swap` 右值实参拒绝 | REJECT | REJECT | PASS |
| 聚合层 | `exchange` 左值 obj（拷贝 + tag 入口） | ACCEPT | ACCEPT | PASS |
| 聚合层 | `exchange` const/右值 obj 拒绝 | REJECT | REJECT | PASS |
| 聚合层 | `ref/cref` 左值/const 左值绑定写穿 | ACCEPT | ACCEPT | PASS |
| 聚合层 | `ref` 右值实参拒绝 | REJECT | REJECT | PASS |
| 聚合层 | `get` 左值引用写穿 + 右值 tag 载体 | ACCEPT | ACCEPT | PASS |
| 聚合层 | `get` const pair 写穿拒绝 | REJECT | REJECT | PASS |
| 聚合层 | `using std::swap; swap(cxx14 类)` 惯用法 | ACCEPT | ACCEPT | PASS |
| 跨模块 | pair 函数引用 tag get（move 分支修复，本基线未合并） | REJECT | ACCEPT | BOUNDARY（登记） |

## 4. 测试补充（`tests/unit/cxx14/ref_boundary_test.cpp`，10 TEST）

| TEST | 覆盖 |
|---|---|
| `VersionMacrosInRefAndConstContexts` | 版本宏 prvalue 绑 `const int&`/`const bool&`/`const char* const&`；编码/ATLEAST/字符串一致 |
| `VersionFunctionPointerConstAndRefBinding` | 版本函数返回 `const char*`：绑 const 指针/const 指针引用、指针稳定、内容嵌入版本串 |
| `UmbrellaMoveLvalueRefBoundaries` | 经伞头：`move` 平凡/const/volatile/数组四 cv/函数左值引用 |
| `UmbrellaForwardAndMoveIfNoexceptRefBoundaries` | 经伞头：`fwd/forward(const)`、`move_if_noexcept(const)` 的 ref 返回/绑定（含数组/函数） |
| `UmbrellaSwapLvalueBoundary` | 经伞头：类/数组/pair/unique_ptr 左值 swap、自交换 no-op |
| `UmbrellaExchangeLvalueAndTagEntry` | 经伞头：`exchange` 拷贝入口 const 新值 + tag 入口载体交付 |
| `UmbrellaReferenceWrapperLvalueBoundary` | 经伞头：`ref/cref` 左值/const 左值绑定、写穿、wrapper 复制 |
| `UmbrellaPairGetLvalueRvalueBoundary` | 经伞头：左值引用写穿、const 只读、右值 tag 载体 |
| `RefSemanticsAfterModuleFirstAndRepeatedInclude` | 先模块头后伞头 + 重复伞头包含下的版本/ref 语义 |
| `UsingStdSwapIdiomOnCxx14Lvalues` | `using std::swap; swap(...)` 对 cxx14 类左值可用（无 ADL 二义） |

## 5. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0（本模块自有面）** | **0** | 伞头/版本头无成员函数、无 `&&` 形参、无引用返回 ⇒ ref-qualifier 维度 N/A；版本宏 prvalue 绑定、版本函数只读指针、伞头聚合导出的 15 项左右值/ref 调用全部与 C++14 一致，无「C++14 合法且可近似而缺失」项 |
| 跨模块 P0（非本模块） | 1（已由 task-59 修复） | move `tag<T&>` 函数引用二义经伞头聚合面暴露；本分支不重复修复，报告登记依赖（§2.3） |
| **P1** | 1 | `smart_ptr_module_version()` 缺 `throw()`（函数不抛、C++98 可表达；全库统一「文档化异常保证」策略，登记不改） |
| **P2** | 3 | ① ref 专项测试缺口 → **本轮补 10 TEST**；② 契约 `cxx14.md` 未登记 ref/左右值维度 → 本报告承载（未改契约，写范围限定）；③ 跨模块 ref P0 合并依赖文档化（§2.3） |
| B/C 边界 | 6 | B-1..B-6（与各模块 ref 报告一致，见 §2.4） |

## 6. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/umbrella-version \
      -B /home/wpx/桌面/tmp/cxx14-112-build-umbrella -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-112-build-umbrella -j4
ctest --test-dir /home/wpx/桌面/tmp/cxx14-112-build-umbrella -L cxx14_module_cxx14 -j4  # 14/14 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-112-build-umbrella -j4                      # 268/268 PASS
python3 tools/run_negative_tests.py --repo . --module cxx14 --jobs 4                 # 6/6 PASS
python3 tools/test_purity.py --repo . --module cxx14                                 # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module cxx14                         # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                        # PASS
python3 /home/wpx/桌面/tmp/cxx14-112-probes-umbrella/run_umbrella_ref_probes.py     # 15/15 PASS
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j4`） | PASS |
| `ctest -L cxx14_module_cxx14` | **14/14 PASS**（含新增 `cxx14_test_unit_cxx14_ref_boundary_test`） |
| 全量 `ctest -j4` | **268/268 PASS** |
| 负向用例（module cxx14） | **6/6 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（标记无幽灵） |
| 测试包含粒度守卫 | **PASS**（892 条 include / 0 细粒度） |
| 编译对拍矩阵 | **15/15 PASS**（14 SAME/NEG_SAME + 1 跨模块 BOUNDARY 登记） |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `tests/unit/cxx14/ref_boundary_test.cpp` | **新增**：10 个 TEST（版本宏 const 引用绑定、版本函数只读指针、伞头聚合导出 move/forward/swap/exchange/ref/get 左右值边界、模块头先行+重复包含下的 ref 语义、`using std::swap` 惯用法） |
| `docs/验证/1.1.2/umbrella-version.md` | **新增**：本验证报告 |
| `include/cxx14/cxx14.hpp`、`include/cxx14/version.hpp` | **无改动**（本模块自有面 ref 族 P0 = 0；P1/P2 已登记；跨模块 P0 归 task-59） |

基线 `b232d8dd`（1.1.1）；分支 `ver112/umbrella-version`；不 push。
