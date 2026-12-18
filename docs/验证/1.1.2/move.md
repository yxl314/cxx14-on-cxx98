# move —— 1.1.2 第一轮属性验证（ref 限定 / 左右值调用 / ref 返回与绑定）

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（属性族：**ref 限定（`&`/`&&`）/ 左右值对象调用 / ref 返回与绑定**） |
| 模块 | `move`（公开头 1 个：`include/cxx14/move/move.hpp` 1293 行；私有 detail 适配头 3 个） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/move` / `ver112/move` |
| 基线 | `b232d8dd`（1.1.1 合并态，tag `1.1.1`） |
| C++14 参考 | vendored GCC 6.4：`third_party/gcc-6.4/include/c++/6/bits/move.h`（`std::move`/`forward`/`move_if_noexcept`/`swap`）、`.../6/utility`（`std::exchange`）；本机 g++ 15.2 `-std=c++14` 标准库 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`（项目 C++98 单一口径）；严格档另以 g++/clang++ `-Wall -Wextra -pedantic -Werror` 验证修复面 0 告警 |
| 审计维度 | ① 自由函数的 ref 返回/绑定与左右值实参边界（move/forward/move_if_noexcept/exchange/swap）；② `tag<T&>` 引用归一在**函数引用/函数类型/数组引用**上的 ref 边界；③ `rvalue<T>` 载体的左右值调用与内部存储构造 |
| 结论 | **P0 = 1（已修复）**：`tag<T&>` 对函数引用/函数类型的构造在 C++98 下二义（`tag(T&)` 与 `tag(T*)` 同时可行），且函数类型地址走 `addressof` 的指针转换在 Clang `-pedantic` 下是扩展；导致 **C++14 合法用法** `std::get<0>(std::move(std::pair<void(&)(), int>))`（返回 `void(&&)()`）在 cxx14 的等价入口 `cxx14::get<0>(cxx14::move(pair<void(&)(), int>))` 硬错误。修复：函数类型取址分派 + 载体存储构造标记（从单参重载集分离），数组/函数引用标签均可构造且严格档 0 告警。其余左右值/ref 边界为 C++98 无 `T&&` 的已登记 B/C 边界（9 项）。**新增 8 TEST**；全量测试无回归 |
| 测试 | 新增 `tests/unit/move/ref_boundary_test.cpp`（8 TEST）；既有 move 9 TU 全绿 |
| 结果 | move 模块 ctest **10/10 PASS**（含新增 TU）；全量 ctest **268/268 PASS**；负向 move **12/12 PASS**；`test_purity` **8/8**；`check_contract_refs` **5/5**；`check_test_includes` PASS；编译对拍矩阵 **13/13 PASS**；修复面严格档（g++/clang++ `-pedantic -Werror`）**0 告警** |
| 探针 | `/home/wpx/桌面/tmp/cxx14-112-probes-move/run_move_ref_probes.py` + `move_ref_probe_matrix.log`（cxx14 C++98 vs std C++14 编译对拍，13 项） |

## 1. 审计口径

- **P 级定义（1.1.2 计划书 §4）**
  - **P0**：必须修复——C++14 合法用法在 cxx14 不可用且**可在 C++98 近似实现**；或 ref 返回/绑定边界造成硬错误。
  - **B（原 P1）**：C++98 不可精确表达（无右值引用/引用折叠），登记边界并写清替代写法。
  - **C**：显式不提供（本库既定 C 类边界，负向用例锁定）。
  - **P2**：测试/契约/文档缺口、契约外误用文档化。
  - **A / N/A**：A = 与 C++14 一致；N/A = C++14 公开面本来没有该维度。
- **ref 限定维度判定（声明级）**：move 模块公开面全部是**自由函数**（`move`/`fwd/forward`/`move_if_noexcept`/`swap`/`exchange`）+ 两个载体类（`tag<T>`/`rvalue<T>`）、定制点 `move_traits`。`grep -cE ")\s*(const\s*)?(&|&&)\s*(noexcept|;|{)"` on `move.hpp` = **0**：无任何成员函数带 ref 限定符；C++14 对应的 `std::move`/`std::forward` 等同样是自由函数 ⇒ **成员 ref-qualifier 维度 = N/A**。本轮的「ref 限定」落点是**引用的返回/绑定与左右值实参边界**（§2.2）。
- **对照方式（声明级 + 编译级 + 测试级）**
  1. **声明级**：逐入口对照 C++14 形参/返回（`bits/move.h:75-124/178-206`、`utility:253-255`）与 cxx14 入口（§2.2 行号）；
  2. **编译级**：13 项 case 分别以 cxx14（`-std=c++98 -I include`）与 std oracle（`-std=c++14`）编译，分类 SAME / CXX14_ONLY / BOUNDARY（§3）；
  3. **测试级**：新增 8 TEST 固化 ref 归一与左右值边界（§4），并跑既有 move 单测/全量套件确认无回归；
  4. **严格档**：修复面在 g++/clang++ `-std=c++98 -Wall -Wextra -pedantic -Werror` 下 0 告警（Clang 对「函数指针↔对象指针」扩展敏感，是本轮修复必须覆盖的编译面）。

## 2. 审计矩阵

### 2.1 ref 限定维度（N/A）与载体成员

| # | 公开面 | C++14 ref 限定 | cxx14 1.1.1 现状 | 判定 | 证据 |
|---|---|---|---|---|---|
| 1 | `move`/`fwd`/`forward`/`move_if_noexcept`/`swap`/`exchange` | 自由函数（无成员 ref 限定面） | 自由函数；`move.hpp` 0 处 `&`/`&&` 成员限定 | N/A | 声明级 grep 0 |
| 2 | `tag<T>`（`get() const`/两个构造） | 本库扩展（C++14 无 tag） | 无 ref 限定；`get() const` 返回 `T&`（契约 #1：const tag 可搬空） | N/A（契约 #1） | 源码 + 既有 `tag_test` |
| 3 | `rvalue<T>`（构造/`release`/`empty() const`） | 本库扩展（C++14 无载体） | 无 ref 限定 | N/A（契约 #4） | 源码 + 既有 `rvalue_test` |
| 4 | `move_traits<T>` 定制点 | 本库扩展 | 静态函数，无 ref 限定 | N/A | 源码 |

### 2.2 ref 返回/绑定与左右值实参边界矩阵

| # | 入口（cxx14 位置 ← REF） | C++14 形参/返回 | cxx14 现状 | 实参类别 | 判定 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `move` ① 平凡 `:687-693` ← `bits/move.h:100-103` | `T&&` → `remove_reference<T>::type&&` | 返回 `T` 副本（“move 即拷贝”） | 非 const/非 volatile 平凡左值 | A | 既有 `move_entries`/探针 |
| 2 | `move` ② 非平凡 `:705-714` | 同上 | `tag<T>`（借用标记） | 非平凡左值 | A(B：契约 #11) | 探针/既有测试 |
| 3 | `move` ③ tag `:722-725` / ④ 载体 `:730-733` | 对 tag/rvalue 无对应 | `tag<T>`（幂等/转基类标记） | `tag<T>`、`rvalue<T>`（含 const 形参） | A(B：契约 #12/#13) | 既有测试 |
| 4 | `move` ⑤ 数组 `:739-749` ← `bits/move.h:100-103` | `T(&&)[N]` 四 cv | 原数组引用 `T(&)[N]` 四 cv（no-op） | 数组左值（四 cv） | A(B：契约 #14) | 探针 5；既有 `ArraysAreNoOpsInAllCvForms` |
| 5 | `move` ⑥ const 左值 `:757-763` | `const T&&` | `const T&`（消费端拷贝） | const 左值 | A(B：契约 #15) | 1.1.1 探针/测试 |
| 6 | `move` ⑦ volatile 左值 `:772-779` | `volatile T&&` | `volatile T&`（no-op） | volatile 左值 | A(B：契约 #16) | 1.1.1 测试 |
| 7 | `move` ⑧ 函数左值 `:789-792` | `Fn&&` | `Fn&`（函数左值引用） | 函数左值 | **A（本轮验证）** | 探针 6；新单测 `MoveForwardArrayAndFunctionReferences` |
| 8 | `move_if_noexcept` `:841-846` ← `bits/move.h:118-124` | `T&`（仅左值）→ `const T&` 或 `T&&` | `const T&` 或 `tag<T>`；数组/函数左值返回 const 引用 | 左值（含数组/函数/const） | A(B：契约 #18) | 探针 8；1.1.1 测试 |
| 9 | `fwd`/`forward`（`:862-895`）← `bits/move.h:75-92` | `remove_reference<T>::type&`/`&&`，显式 `T` | `tag→tag`、`rvalue→tag`、其它左值→`const P&`；数组/函数左值→`const T(&)[N]`/`Fn&` | 左值（含数组/函数） | A(B：单跳，契约 #19) | 探针 7；新单测 |
| 10 | `swap` 泛型 `:1148-1155` + 数组 `:1160-1170` ← `bits/move.h:178-206` | `T&, T&`（左值）/数组逐元素 | 类/联合三档、数组递归；const/volatile/右值实参无匹配 | 左值（类/联合/数组） | A（拒绝面 SAME） | 探针 9/10；新单测 `SwapArrayLvalueBoundary` |
| 11 | `exchange` 拷贝入口 `:1179-1191` / tag 入口 `:1278-1288` ← `utility:253-255` | `T& obj, U&& new_val` | `T&, const T&` / `T&, const tag<T>&`；obj 必须左值非 const | obj 左值；新值 const | A（拒绝面 SAME） | 探针 11；1.1.1 测试 |
| 12 | 裸临时量/字面量作 `move` 实参 | `T&&` 可绑定 | **C 类不提供**（C++98 `T&` 绑不上右值；负向用例锁定） | rvalue/字面量 | C（契约 #25） | 探针 13（BOUNDARY） |
| 13 | `tag<T&>` 引用归一 | 函数/数组右值引用（`void(&&)()`、`T(&&)[N]`） | 函数引用/函数类型/数组引用标签（本轮修复）；对象引用 1.1.1 已覆盖 | **本轮 P0 面** | **P0 已修复** | §2.3；探针 1–4；新单测 |

### 2.3 P0 修复：`tag<T&>` 函数引用/函数类型/数组引用归一

| 项 | 内容 |
|---|---|
| 现象 | `cxx14::get<0>(cxx14::move(cxx14::pair<void (&)(), int>))` 编译失败：`call of overloaded 'tag(void (&)())' is ambiguous`；等价 C++14 用法 `std::get<0>(std::move(std::pair<void(&)(), int>))` 合法（返回 `void(&&)()`，可直接调用）。 |
| 根因 1 | `tag<T>` 的两个单参构造——值引用 `tag(_M_value_type&)`（`:425`）与载体内部存储 `tag(_M_value_type*)`（`:435` 保护）——在**函数左值实参**下同时可行：前者为「函数引用绑定」，后者经「函数→函数指针」转换，重载决议二义 ⇒ `tag<void(&)()>` 不可构造（utility 层 pair 的 tag 版 get 硬错误）。 |
| 根因 2 | 值引用构造用 `cxx14::addressof(v)` 取址；函数类型没有对象地址，`addressof` 的「指针→`char&`」reinterpret 链对函数左值在 Clang `-pedantic` 下是「函数指针↔对象指针」扩展（严格档会被 `-Werror` 拒绝）。 |
| 修复（`include/cxx14/move/move.hpp`） | ① `move_detail::tag_address_of<_Tp, is_function<_Tp>::value>` 取址分派：对象类型仍走 `cxx14::addressof`（保留 BUG-MOVE-001 防 `operator&` 劫持语义），函数类型走内置 `&v`（函数不可能重载一元 `operator&`，得到真实函数指针）；② 新增 `move_detail::tag_storage_tag` 首参，把「载体内部存储构造」从 `tag(T&)` 的单参实参集合分离（`:435`）；③ `rvalue<T>` 的 4 处基类构造改为 `tag<T>(move_detail::tag_storage_tag(), 0)`（`:459/488/498/509`）；④ 头注释登记 1.1.2 ref 边界修复。 |
| 影响面 | 仅标签构造函数形态变化（保护/内部）；对象类型标签路径逐字等价（`addressof` + `mutable T*` 不变）；`rvalue<T>` 载体语义不变（回归单测 `RvalueCarrierSemanticsUnchanged`）。 |
| 验证 | 修复前探针 `P0: pair 函数引用元素的 tag 版 get` FAIL（二义），修复后 ACCEPT；`tag<函数引用>`/`tag<函数类型>`/`tag<数组引用>` 构造+get+调用通过；g++/clang++ `-std=c++98 -Wall -Wextra -pedantic -Werror` 实例化该面 **0 告警**；全量 268/268 无回归。 |

### 2.4 左右值边界登记（C++98 限制）

| # | 边界 | C++14 合法形态 | cxx14 现状与限制 | 替代写法 |
|---|---|---|---|---|
| B-1 | 裸临时量/字面量 `move` | `std::move(42)`/`std::move(T())` | C 类：C++98 `T&` 绑不上右值，显式不提供（负向用例锁定） | 直接用临时量构造；需要“移动交付”时用 `rvalue<T>` 载体 |
| B-2 | `std::forward<T>` 任意 cv/引用组合 | `forward<T>` 显式模板实参（含引用折叠） | 无引用折叠；只提供 tag/rvalue/const P& 三个受限入口 | 单跳转发；跨边界用载体/直接构造 |
| B-3 | `move(x).member()` 成员转发 | `std::move(p).get()`（xvalue 上调用成员） | `cxx14::move(x)` 返回 `tag<T>` 借用标记，无被标记对象的成员转发能力 | 先命名变量再 move，或对 `tag` 用 `get()` |
| B-4 | 标量/指针 `swap` | `std::swap(int&,int&)` | 泛型 `swap` 只覆盖类/联合且排除 const/volatile（契约 #20/#27）；标量用 `std::swap` | `std::swap` |
| B-5 | volatile 标量 `swap` | `std::swap(volatile int&, volatile int&)` 可编译 | `cxx14::swap` 按政策排除 volatile 标量 | `std::swap` |
| B-6 | `exchange` 新值类型/旧值交付 | `exchange(T&, U&&)` 任意 U；返回 `T` | 只提供 `const T&` 拷贝入口与 `const tag<T>&` tag 入口；tag 入口旧值交付 `rvalue<T>` 载体 | 拷贝入口 / tag 入口 + 载体消费 |
| B-7 | `rvalue<T>` 载体可拷贝性 | move-only 载体（`&&` 单次转移） | 公开拷贝 ctor/assign = 复制即转移（源被搬空，无双所有权）；C++98 工厂按值返回要求可访问拷贝构造 | 单次消费/移交语义；live 计数验证 |
| B-8 | `move(数组)` 返回形态 | `T(&&)[N]` | `T(&)[N]`（原样引用；元素可写穿透） | 元素访问/写穿 |
| B-9 | `move(函数)`/`fwd(函数)` 返回形态 | `Fn&&` | `Fn&`（函数左值引用） | 直接调用/取地址 |
| B-10 | `move(const/volatile)` 返回形态 | `const T&&`/`volatile T&&` | `const T&`/`volatile T&`（消费端拷贝/不可消费） | 见 1.1.1 契约 #15/#16 |

## 3. 编译级对拍（13/13 PASS）

`/home/wpx/桌面/tmp/cxx14-112-probes-move/run_move_ref_probes.py`（日志 `move_ref_probe_matrix.log`）：

| # | case | cxx14 | std | 分类 | 结果 |
|---|---|---|---|---|---|
| 1 | **P0**：pair 函数引用元素的 tag 版 get（本轮修复） | ACCEPT | ACCEPT | SAME（修复前 cxx14 FAIL） | PASS |
| 2 | `tag<函数引用>` 构造/get/调用 | ACCEPT | n/a（扩展类型） | CXX14_ONLY | PASS |
| 3 | `tag<函数类型>` 构造/get/调用 | ACCEPT | n/a | CXX14_ONLY | PASS |
| 4 | `tag<数组引用>/tag<数组类型>` 写穿 | ACCEPT | n/a | CXX14_ONLY | PASS |
| 5 | `move(数组)` 绑定同 cv 数组引用 + 元素写穿 | ACCEPT | ACCEPT | SAME | PASS |
| 6 | `move(函数左值)` 绑定函数左值引用 | ACCEPT | ACCEPT | SAME | PASS |
| 7 | `forward` 数组引用（`std::forward<数组引用>` 对照） | ACCEPT | ACCEPT | SAME | PASS |
| 8 | `move_if_noexcept` 数组/函数左值 | ACCEPT | ACCEPT | SAME | PASS |
| 9 | `swap` 左值可交换 / 自交换 | ACCEPT | ACCEPT | SAME | PASS |
| 10 | 负向：`swap` const 实参拒绝 | REJECT | REJECT | SAME | PASS |
| 11 | 负向：`exchange` 的 obj const/右值拒绝 | REJECT | REJECT | SAME | PASS |
| 12 | 负向：`move` 裸临时量/字面量（C 类） | REJECT | ACCEPT | BOUNDARY | PASS |
| 13 | `tag<void(&)()>` 严格档实例化（g++/clang++ `-pedantic -Werror`） | ACCEPT 0 告警 | n/a | — | PASS |

## 4. 测试补充（`tests/unit/move/ref_boundary_test.cpp`，8 TEST）

| TEST | 覆盖 |
|---|---|
| `TagFunctionReferenceConstruction` | `tag<void(&)()>`/`tag<void(&)(int)>`/`tag<long(&)()>` 构造、get 返回同一函数引用、调用、const tag& 视图 |
| `TagFunctionTypeConstruction` | `tag<void()>`/`tag<long()>` 函数类型标签构造与调用 |
| `TagArrayReferenceNormalization` | `tag<int(&)[3]>`/`tag<int[3]>`/`tag<const int(&)[3]>` 构造、get、元素写穿、const 只读；`is_tag<tag<函数/数组引用>>` 为真 |
| `PairFunctionReferenceTagGet` | **P0 回归**：`pair<void(&)(), int>`/`pair<void(&)(int), int>` 的 tag 版 `get<0>(move(pair))` 可构造并调用 |
| `PairArrayReferenceTagGet` | pair 数组引用元素 tag 版 get 与元素写穿 |
| `MoveForwardArrayAndFunctionReferences` | `move`/`fwd`/`forward`/`move_if_noexcept` 对数组/函数左值的引用返回与绑定 |
| `RvalueCarrierSemanticsUnchanged` | 载体存储构造标记（tag_storage_tag）不改变 `rvalue<T>` 构造/复制即转移/移交语义 |
| `SwapArrayLvalueBoundary` | 数组 swap（一维/二维递归/自交换 no-op）左右值边界 |

## 5. P0 / P1 / P2 汇总

| 项 | 数量 | 内容 |
|---|---|---|
| **P0** | **1（已修复）** | `tag<T&>` 函数引用/函数类型/数组引用归一：函数左值实参下标签构造二义 + 函数类型取址走 `addressof` 的指针转换扩展；修复后 C++14 合法 ref 边界（`std::get` on rvalue `pair<void(&)(),V>` 等价入口）可用 |
| **B（原 P1）** | 10 | B-1..B-10：裸临时量 C 类、forward 任意显式形态、`move(x).member()`、标量/volatile 标量 swap、exchange 新值类型/旧值交付、载体可拷贝性、数组/函数/const/volatile 返回形态 |
| **P2** | 2 | ① 契约 `move.md` 未登记 ref/左右值维度 → 本报告承载（未改契约，写范围限定）；② 既有 move 单测无数组/函数引用标签覆盖 → 本轮补 `ref_boundary_test.cpp`（**已修**） |

**不把 B 写成 A**：B-1..B-10 均为 C++98 无右值引用/引用折叠的边界，测试与探针只锁可观察等价或失败面；`tag`/`rvalue` 载体语义按契约 #1/#4 明确标记为 B 载体。

## 6. 复现与结果

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/move \
      -B /home/wpx/桌面/tmp/cxx14-112-build-move -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON
cmake --build /home/wpx/桌面/tmp/cxx14-112-build-move -j4
ctest --test-dir /home/wpx/桌面/tmp/cxx14-112-build-move -L cxx14_module_move -j4   # 10/10 PASS
ctest --test-dir /home/wpx/桌面/tmp/cxx14-112-build-move -j4                       # 268/268 PASS
python3 tools/run_negative_tests.py --repo . --module move --jobs 4                # 12/12 PASS
python3 tools/test_purity.py --repo . --module move                                # 8/8 PASS
python3 tools/check_contract_refs.py --repo . --module move                        # 5/5 PASS
python3 tools/check_test_includes.py --repo .                                      # PASS
python3 /home/wpx/桌面/tmp/cxx14-112-probes-move/run_move_ref_probes.py            # 13/13 PASS
# 严格档（修复面）：
g++     -std=c++98 -I include -Wall -Wextra -pedantic -Werror -fsyntax-only <tag<函数引用> TU>
clang++ -std=c++98 -I include -Wall -Wextra -pedantic -Werror -fsyntax-only <tag<函数引用> TU>
```

| 项 | 结果 |
|---|---|
| 构建（全量目标，`-j4`） | PASS |
| `ctest -L cxx14_module_move` | **10/10 PASS**（含新增 `cxx14_test_unit_move_ref_boundary_test`） |
| 全量 `ctest -j4` | **268/268 PASS** |
| 负向用例（module move） | **12/12 PASS** |
| 测试纯净度门禁 | **8/8 PASS**（R1–R8 违规 0） |
| 契约对账 | **5/5 PASS**（标记无幽灵） |
| 测试包含粒度守卫 | **PASS**（890 条 include / 0 细粒度） |
| 编译对拍矩阵 | **13/13 PASS** |
| 修复面严格档 | g++/clang++ `-pedantic -Werror` **0 告警** |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/move/move.hpp` | **修复**：`move_detail::tag_address_of` 函数类型取址分派；`move_detail::tag_storage_tag` 载体存储构造标记（`tag(T&)` 单参重载集分离）；`rvalue<T>` 4 处基类构造更新；头注释登记 1.1.2 ref 边界修复 |
| `tests/unit/move/ref_boundary_test.cpp` | **新增**：8 个 TEST（函数/数组引用标签 P0 回归、pair tag 版 get、move/forward/move_if_noexcept 引用边界、载体语义回归、数组 swap 左右值） |
| `docs/验证/1.1.2/move.md` | **新增**：本验证报告 |

基线 `b232d8dd`（1.1.1）；分支 `ver112/move`；不 push。
