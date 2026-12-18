# 1.1.2 tuple：ref 限定 / 左右值调用属性审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（ref 限定 `&`/`&&`、左右值调用边界） |
| 模块 | tuple（公开头 1 个：`include/cxx14/tuple/tuple.hpp`；pair 的 tuple 接口按契约 #27 交叉复核） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/tuple` / `ver112/tuple`（基于 1.1.1） |
| 基线 | `b232d8dd`（1.1.1 集成合并；tag `1.1.1`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`third_party/gcc-6.4/include/c++/6/tuple`（1600 行）、`bits/stl_pair.h`；宿主 C++14 标准库（g++-15）作语义 oracle |
| 审计维度 | ref-qualified 成员、右值引用形参/返回（`get(tuple&&)` 等）、tag 载体左右值形态、引用元素（对象引用/数组引用/函数引用）构造与访问、右值 tuple 成员调用、成员签名（无 ref 限定）、左值回归、`forward_as_tuple`/`tuple_cat`/`get<T>` 的右值边界 |
| 结论 | **P0 × 1 类（已修复）**：引用元素经 tag 载体的移动构造对**函数引用元素**（`tuple<T(&)()>`）在 1.1.1 基线硬错（`tag<void()>` 构造二义），并连带转换 tag 构造、pair→tuple tag 构造不可用；GCC 6.4/C++14 这些形态合法。修复为 tuple 内引用元素移动标记载体（`tuple_ref_carrier`），不依赖 move 模块 tag 构造。P1 = 1（`get<T>(tag<tuple>)` 右值按类型取元素缺 carrier，K3 既有 B，待与锁定负向用例同步升级）；P2 = 3（ref 专项测试缺口→补；契约无 ref 维度；引用元素赋值参与约束=B 类既有边界） |
| 测试 | 新增 `tests/unit/tuple/ref_test.cpp`（8 TEST / 288 行，纯 C++98 黑盒） |
| 源码改动 | `include/cxx14/tuple/tuple.hpp` **+33 行**（`tuple_ref_carrier` 载体 + `tuple_move_marker<T&>` 偏特化 + `_Head_base<T&>` 载体构造） |
| 结果 | tuple 单元 + 回归 **14/14 PASS**；全量 ctest **268/268 PASS**；负向 tuple **21/21 PASS**（既有锁定负向用例不回归）；测试纯净度 **8/8 PASS**；新 TU 在 g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 自身告警** |

## 1. 审计口径

- **P 级定义（本轮，与 1.1.2 各模块一致）**
  - **P0**：C++14 合法形态在 cxx14 不可用（含 C++98 可近似实现却被拒绝/硬错）；ref 限定/引用元素语义错误；C++14 有而 cxx14 缺失且可近似实现。
  - **P1**：C++98 可近似但当前未做（或需连带调整锁定资产），登记并给出建议轮次。
  - **P2**：文档化 B 边界、诊断差异、测试/契约缺口、仅影响元数据。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记的 C++98 近似边界；N/A = C++14 公开面无此属性。
- **对照方式（三轨）**
  1. **基线声明级对照**：GCC 6.4 `<tuple>` 的 `get` 重载族（`tuple&` / `const tuple&` / `tuple&&`）、成员 ref 限定、`tuple<int&>`/数组/函数引用元素的合法形态；
  2. **C++14 语义对拍**：同一形态以 `g++-15 -std=c++14`（`std::tuple` oracle）与 cxx14 C++98 tag 载体等价形态逐一比较接受度（30 case × 3 编译器，见 §4.2）；
  3. **C++98 目标档**：`g++-4.8 / g++-15 / clang++-22 -std=c++98 -I include` 编译并运行（引用元素 identity 可观察）；
  4. **P0 前后对照**：同一最小复现分别对 1.1.1 基线头与修复后头编译，捕获诊断差异（§3.2）。
- **探针位置**（只读审计资产，按桌面 tmp 约定、不入库）：
  - `/home/wpx/桌面/tmp/tuple-112-probe/ref_matrix.py` + `out/ref_matrix.txt`（20 case：引用元素/右值载体/否定形态）
  - `/home/wpx/桌面/tmp/tuple-112-probe/ref_more.py` + `out/ref_more.txt`（10 case：函数/数组引用元素扩展、pair 互操作）
  - `/home/wpx/桌面/tmp/tuple-112-probe/p0_case.cpp`（P0 最小复现）

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **1 类（已修复）** | **函数引用元素（`tuple<T(&)()>`）经 tag 载体的移动构造/转换移动构造/pair→tuple tag 构造硬错**（基线诊断 `call of overloaded 'tag(void (&)())' is ambiguous`）；GCC 6.4 `<tuple>` 与 C++14 这些形态合法。修复：tuple 内部以 `tuple_ref_carrier` 类载体替代引用元素的 `tag<T>` 构造（详见 §3） |
| P1 | 1 | `get<T>(tag<tuple>)`（C++14 `get<T>(tuple&&)` 的 C++98 载体）缺 carrier：`get<I>` 有 tag 载体而 `get<T>` 没有，属左右值 API 不对称；C++98 可完整近似（index_of + 现有 tag get），但 1.1.1 已用负向用例 `neg_get_type_on_tag_tuple_not_provided.cpp` 锁定「不提供」，负向目录不在本轮写范围 → 登记 P1，建议下一轮连同负向用例一起升级为 A |
| P2 | 3 | ① ref/左右值专项测试缺口（本轮补 8 TEST）；② 契约无 ref/左右值维度（写范围外，本报告承载）；③ 引用元素的赋值参与约束=D 类近似：`tuple<int(&)[3]>` / `tuple<const int&>` 等 std 拷贝赋值被删除（`is_copy_assignable` = 0），cxx14 为隐式拷贝赋值（trait 报 1、实际赋值函数体硬错）——既有契约 K7 家族 B 边界（1.1.1 已登记 const 元素同族），非本族 P0 |
| B 边界（保持） | 3 类 | K1 `forward_as_tuple` 右值、K2 `tuple_cat` 右值源、K3 `get<T>(右值 tuple)`：C++98 无右值引用，既有负向用例锁定；本轮未改变（K3 升级建议见 P1） |

## 3. P0 详情与修复

### 3.1 现象（1.1.1 基线）

GCC 6.4 `<tuple>` / C++14 支持函数引用元素：

```cpp
void plain_function() {}
std::tuple<void (&)()> value(plain_function);
std::tuple<void (&)()> moved(std::move(value));   // C++14 合法：移动构造绑定原函数
```

cxx14 C++98 的等价形态（tag 载体）：

```cpp
cxx14::tuple<void (&)()> value(plain_function);       // 构造/get 本来就可用
cxx14::tuple<void (&)()> moved(cxx14::move(value));   // 1.1.1：硬错
```

1.1.1 基线诊断（`g++-15 -std=c++98 -I <1.1.1>/include`，探针 `p0_case.cpp`）：

```text
tuple.hpp: In instantiation of 'static cxx14::tag<_U1>
  cxx14::detail::tuple_move_marker<_Head>::make(_U&) [with _U = void();
  _Head = void (&)()]'
  ... required from tuple(const tag<tuple<...> >&)
tuple.hpp:699:43: error: call of overloaded 'tag(void (&)())' is ambiguous
  note: candidate 1: 'cxx14::tag<T>::tag(_M_value_type*) [with T = void()]'
  note: candidate 2: 'cxx14::tag<T>::tag(_M_value_type&) [with T = void()]'
  note: candidate 3: copy ctor
```

同样硬错的连带形态（同一根因，均随修复恢复）：

- 转换 tag 构造：`tuple<void (&)(), long> → tuple<void (&)(), int>`；
- pair→tuple tag 构造：`pair<void (&)(), int>` + `cxx14::move(pair)` → `tuple<void (&)(), int>`；
- 3/8 元混合稀疏形态（函数引用元素位于首位或末位）。

### 3.2 根因

1.1.1 的引用元素移动标记 `tuple_move_marker<_Head>` 对所有元素统一返回 `tag<_U>`（`make(_U&)` 内 `tag<_U>(__x)`），引用元素的 `_Head_base<T&>` 再从 `tag<T>::get()` 绑定 referent。对**函数类型** `T = void()`：由函数左值构造 `tag<void()>` 时，「函数→函数指针」匹配 `tag<T>(T*)`（指针构造）、「函数引用绑定」匹配 `tag<T>(T&)`（引用构造）两条候选均为可行函数 → 二义（访问控制在二义之后才检查，无法靠 protected 规避）。

数组引用元素不受影响（数组左值只能匹配 `tag<int[3]>(int(&)[3])`，`int(*)[3]` 构造不可行），对象引用元素也不受影响（`T*` 构造不可行）。

### 3.3 修复（1.1.2）

**不修改 move 模块**（`tag<T>` 构造二义属 move 模块 ref 任务范围，且本轮写范围仅 tuple），在 tuple 内做局部收口：

1. 新增引用元素移动标记载体 `detail::tuple_ref_carrier<_Head>`（持 `_Head&`，类载体，可按值穿过 `_Tuple_impl` 的定长转发构造，不会让数组/函数引用退化为指针）；
2. `tuple_move_marker<_Head&>` 偏特化：`make` 直接返回 `tuple_ref_carrier<_Head>`，**不再构造 `tag<T>`**（引用元素本就不搬移，只绑定 referent）；
3. `_Head_base<_Idx, _Head&, false>` 增加载体构造：`_M_head_impl(__h.get())` 按 referent 原样绑定。

变更文件：`include/cxx14/tuple/tuple.hpp`（+33 行，三个紧邻位置：`tuple_move_marker` 之后、引用元素 `_Head_base` 特化内）。值元素（非引用）路径**逐字不变**，仍走 `tag` + `move_if_noexcept`。

### 3.4 语义

- **函数引用元素**：tag 移动构造、转换 tag 构造、pair→tuple tag 构造均可用；元素恒绑定原函数，不构造 tag、不产生函数指针临时（修复前连编译都失败）。
- **数组引用元素**：语义不变（此前已可用），现在同样走载体，绑定同一数组、写穿参照有效。
- **对象引用元素（`T&` / `const T&` / `volatile T&`）**：语义不变（绑定同一 referent，不拷贝/不搬移），仅实现路径从 `tag<T>` 改为 `tuple_ref_carrier<T>`。
- **值元素**：零改动（tag 移动语义保持）。
- **C++14 拒绝的形态保持拒绝**：`tuple<int&>` 从右值构造、引用元素 copy/move 赋值（std = deleted）等既有负向用例 21/21 不回归。

## 4. 审计矩阵

> 等级：A = 与 C++14/GCC 6.4 一致；**P0** = 已修复缺陷；P1/P2 = 登记项；B = 既有 B 边界；N/A = C++14 无此属性。

| # | 维度 | C++14（GCC 6.4 参考） | cxx14 1.1.1 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | ref-qualified 成员 | `<tuple>` 成员（swap/operator=）**无** `&`/`&&` ref 限定 | 无 | N/A | 静态对照；`MemberFunctionRefQualifierAbsence` 成员指针精确类型 |
| 2 | 右值 tuple 的 `get<I>` | `get(tuple&&)` 返回 `tuple_element_t&&`（C++14 右值重载） | tag 载体 `get<I>(const tag<tuple>&)` 返回元素左值（调用点再 move），契约 #10 A | A（B 载体） | `FunctionReferenceElementBoundaries`（`get<0>(cxx14::move(value))`） |
| 3 | 对象引用元素 `tuple<T&>` | 移动构造绑定 referent（引用成员） | tag 移动构造绑定原 referent；本族语义一致 | A | `ReferenceElementTagMoveIdentity`；`int_ref_tag_move_ctor` |
| 4 | `const T&` / `volatile T&` 元素 | 同 #3 | 一致 | A | `const_ref_tag_move_ctor` / `volatile_ref_tag_move`；`ReferenceElementTagMoveIdentity` |
| 5 | 数组引用元素 `tuple<T(&)[N]>` | 构造/get（左值/const/tag 右值）/移动构造/`tuple_cat` 保留元素类型/按类型 get 均合法 | 一致（此前已可用；本轮加回归） | A | `ArrayReferenceElementBoundaries`；矩阵 `arr_ref_*` |
| 6 | 多维数组引用 `tuple<T(&)[M][N]>` | 合法 | 一致 | A | `ArrayReferenceElementBoundaries`；矩阵 `arr2d_ref_tag_move` |
| 7 | **函数引用元素 `tuple<T(&)()>`** | 构造/get 合法；**tag 移动构造（等价 C++14 `tuple(tuple&&)`）合法** | 构造/get 可用；**tag 移动构造/转换 tag 构造/pair→tuple tag 构造硬错（tag 二义）** | **P0（已修复）** | §3；`FunctionReferenceElementBoundaries` / `FunctionReferenceElementCompositeBoundaries`；矩阵 `fn_ref_tag_move_ctor` / `fn_ref_pair_tag_ctor` / `fn_ref_converting_tag_ctor` |
| 8 | 函数引用元素 + 多元素/高元数（1/2/3/8 元） | 合法 | 修复后一致 | A | `FunctionReferenceElementCompositeBoundaries`；矩阵 `fn_ref_arity3_mix_tag_move` / `fn_ref_arity8_tag_move` |
| 9 | 返回 `int` 的函数引用 `tuple<int(&)()>` | 合法 | 修复后一致 | A | 测试；矩阵 `fn_ret_int_ref_tag_move` |
| 10 | 函数引用元素 tuple 比较（函数→指针比较） | 合法 | 一致 | A | `FunctionPointerDecayAndComparison` |
| 11 | 函数左值经 `make_tuple` decay 成函数指针元素 | `make_tuple(f)` → `tuple<void(*)()>` | 一致 | A | 同测试；矩阵/`misc_ref` 对拍 |
| 12 | 右值 tuple 的成员调用（`get`/比较/`swap`/赋值） | 成员无 ref 限定，临时量可调用 | 一致 | A | `RvalueObjectMemberCalls` |
| 13 | 成员签名精确（无 ref 限定、`swap`/`operator=`） | — | 成员指针类型 1:1 | A | `MemberFunctionRefQualifierAbsence` |
| 14 | 左值路径回归 | — | get/赋值/swap/tie/tuple_cat 全绿 | A | `LeftValueRegression` |
| 15 | K1 `forward_as_tuple(右值)` | `tuple<T&&>` | 不提供（`T&` 形参，右值硬错，负向锁定） | B（既有 K1） | 负向 tuple 21/21 不回归 |
| 16 | K2 `tuple_cat(右值源)` | 保留 `T&&` 元素 | 不提供（负向锁定） | B（既有 K2） | 同上 |
| 17 | K3 `get<T>(右值 tuple)` | `get<T>(tuple&&)` 返回 `T&&` | **不提供**（`get<I>` 有 tag 载体，`get<T>` 无；负向锁定） | **P1（建议下轮升级 A）** | 矩阵探针 `fn_ref_tag_get_type` 报 `no matching function`；负向 `neg_get_type_on_tag_tuple_not_provided.cpp` |
| 18 | 引用元素赋值参与约束 | `tuple<int(&)[3]>` / `tuple<const T&>` 的拷贝赋值在 std 被删除（trait 0） | cxx14 隐式拷贝赋值（trait 1、实际硬错） | P2③（K7 家族 B） | 矩阵 `arr_ref_copy_assign` / `fn_ref_copy_assign` / `const_ref_copy_assign` 两侧「实际调用均拒绝」一致；trait 差异见 1.1.1 报告 B2 |

## 5. 证据

### 5.1 P0 前后对照

| 版本 | `p0_case.cpp`（函数引用元素 tag 移动构造） |
|---|---|
| 1.1.1 基线 | **编译失败**：`call of overloaded 'tag(void (&)())' is ambiguous`（3 候选，见 §3.1） |
| 1.1.2 修复后 | **编译通过**；`get<0>(moved)` 绑定原函数并可调用（`FunctionReferenceElementBoundaries` 运行断言） |

### 5.2 引用元素/左右值编译+运行矩阵（30 case × 3 编译器）

`ref_matrix.py`（20 case）+ `ref_more.py`（10 case）：std C++14 oracle（g++-15）与 cxx14（`g++-4.8 / g++-15 / clang++-22 -std=c++98`）逐 case 比较 ACCEPT/REJECT：

```text
ref_matrix: cases=20 deviations=0
ref_more:   cases=10 deviations=0
```

覆盖：数组/多维数组/函数/返回 int 函数引用元素的构造、get（左值/const/tag）、tag 移动构造、转换 tag 构造、pair→tuple tag 构造、tuple_cat、按类型 get、引用元素 identity、右值 tuple 成员调用、`make_tuple` decay、以及 std 侧 deleted 形态（引用元素 copy/move 赋值）两侧一致的拒绝。

### 5.3 新增测试 `tests/unit/tuple/ref_test.cpp`（8 TEST / 288 行）

| TEST | 覆盖 |
|---|---|
| `TupleRef.ArrayReferenceElementBoundaries` | 数组/多维数组引用元素：构造、get（左值/const/tag）、tag 移动构造、tuple_cat 保留类型并写穿、按类型 get |
| `TupleRef.FunctionReferenceElementBoundaries` | **P0 回归**：函数引用元素构造/get/const get/tag 右值载体/tag 移动构造/返回 int 函数引用 |
| `TupleRef.FunctionReferenceElementCompositeBoundaries` | **P0 连带面**：函数引用 + 数组引用混合 3 元、8 元（首尾函数引用）、转换 tag 构造、pair→tuple tag 构造、tuple_cat |
| `TupleRef.ReferenceElementTagMoveIdentity` | `int&` / `const int&` / `volatile int&` 元素 tag 移动构造的 referent 恒等（不拷贝） |
| `TupleRef.RvalueObjectMemberCalls` | 右值 tuple 的比较/get/成员 swap/赋值/make_tuple 结果 |
| `TupleRef.MemberFunctionRefQualifierAbsence` | 成员指针精确签名（`swap`/`operator=` 无 `&`/`&&`），并经成员指针调用 |
| `TupleRef.LeftValueRegression` | 左值 get/赋值/swap/tie/tuple_cat 回归 |
| `TupleRef.FunctionPointerDecayAndComparison` | `make_tuple` 函数左值 decay 成 `void(*)()`、函数引用 tuple 比较、值引用 tuple swap |

### 5.4 命令与结果（桌面 tmp 构建目录，串行执行）

```sh
cmake -S /home/wpx/桌面/tmp/cxx14-112-worktrees/tuple \
      -B /home/wpx/桌面/tmp/tuple-112-build -DCMAKE_BUILD_TYPE=Release
cmake --build /home/wpx/桌面/tmp/tuple-112-build -j4
ctest -L cxx14_module_tuple        # 14/14 PASS（含新增 ref_test）
ctest                              # 268/268 PASS
python3 tools/run_negative_tests.py --repo . --module tuple    # 21/21 PASS
python3 tools/test_purity.py --repo . --module tuple --gate    # 8/8 PASS
```

| 项 | 结果 |
|---|---|
| tuple 单元 + 回归（`ctest -L cxx14_module_tuple`） | **14/14 PASS**（新增 `cxx14_test_unit_tuple_ref_test`） |
| 全量 `ctest` | **268/268 PASS** |
| 负向用例（module tuple） | **21/21 PASS**（锁定负向用例不回归） |
| 测试纯净度门禁（module tuple） | **8/8 PASS** |
| 新 TU 自身告警 | g++ 4.8/5/9/15、clang++ 22 的 `-std=c++98 -Wall -Wextra -pedantic` 下 **0 条自身告警** |

## 6. P1 / P2 登记（本轮未改或仅补测试）

| # | 项 | 等级 | 说明 |
|---|---|---|---|
| P1 | `get<T>(tag<tuple>)` 缺 carrier | P1 | C++14 `get<T>(tuple&&)` 的 C++98 载体缺失（`get<I>` 有）；C++98 可完整近似（`index_of` + tag get），但既有负向用例 `neg_get_type_on_tag_tuple_not_provided.cpp` 锁定「不提供」，`tests/negative/` 不在本轮写范围；建议下一轮（ref 载体收口轮）与该负向用例同步升级为 A |
| P2① | ref/左右值专项测试缺口 | P2 | 1.1.1 无引用元素/左右值专项 TU；本轮补 `ref_test.cpp`（8 TEST） |
| P2② | 契约无 ref/左右值维度 | P2 | `docs/test-contract/tuple.md` 未登记 ref-qualified/右值载体/引用元素边界行；写范围限定 `docs/验证/1.1.2/tuple.md`，契约未改 |
| P2③ | 引用元素赋值参与约束（K7 家族） | P2 | `tuple<int(&)[3]>`、`tuple<const T&>` 等的拷贝赋值在 C++14 std 被删除（trait 0）；cxx14 隐式拷贝赋值（trait 1、实际硬错）。与 1.1.1 报告 B2（const 元素）同族，属「特殊成员参与约束」B 边界，非本轮 P0；实际调用两侧一致拒绝 |
| B | K1/K2/K3 右值形态 | B（保持） | `forward_as_tuple` 右值、`tuple_cat` 右值源、`get<T>(右值 tuple)`：C++98 无右值引用，负向用例锁定；本轮未改变（K3 升级见 P1） |

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/tuple/tuple.hpp` | **修复（+33 行）**：新增 `detail::tuple_ref_carrier<_Head>`；`tuple_move_marker<_Head&>` 偏特化（引用元素不经 tag 构造）；`_Head_base<_Idx,_Head&,false>` 载体构造。值元素路径零改动 |
| `tests/unit/tuple/ref_test.cpp` | **新增**：8 TEST / 288 行，引用元素（数组/函数）边界、P0 回归、tag 移动构造 identity、右值 tuple 成员调用、成员签名、左值回归、函数指针 decay/比较 |
| `docs/验证/1.1.2/tuple.md` | **新增**：本验证报告 |

基线 `b232d8dd`（1.1.1）；分支 `ver112/tuple`；不 push。

### 复现命令（探针，桌面 tmp）

```sh
# P0 最小复现（1.1.1 基线失败 / 1.1.2 通过）
g++-15 -std=c++98 -I <baseline>/include p0_case.cpp -c    # error: tag(void (&)()) ambiguous
g++-15 -std=c++98 -I /home/wpx/桌面/tmp/cxx14-112-worktrees/tuple/include p0_case.cpp -c
# 30 case 引用元素/左右值矩阵
python3 /home/wpx/桌面/tmp/tuple-112-probe/ref_matrix.py
python3 /home/wpx/桌面/tmp/tuple-112-probe/ref_more.py
```
