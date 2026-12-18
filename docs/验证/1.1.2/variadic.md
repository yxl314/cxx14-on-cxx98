# variadic —— 1.1.2 ref 限定属性审查与修复

| 项 | 内容 |
|---|---|
| 版本/轮次 | 1.1.2 / 第一轮（属性族：**ref 限定**：左右值转发、引用边界） |
| 模块 | `variadic`（`include/cxx14/variadic/**`、`tests/unit/variadic/**`） |
| 工作区 | worktree `/home/wpx/桌面/tmp/cxx14-112-worktrees/variadic`，分支 `ver112/variadic`，基线 `b232d8dd`（1.1.1 集成，tag `1.1.1`） |
| 审查清单 | `接口属性审查范围.md` §2.2（ref 限定）/§2.12（返回类型）/§5；`docs/1.1.2计划书.md` 风险项：“右值对象错误调用非 ref 重载；const 左值/右值边界错误；ref 限定被完全忽略” |
| C++14 参照 | C++14 变参构造语义 `new T(std::forward<A>(a)...)`（转发引用折叠）；GCC 6.4 `<functional>/<tuple>` 仅作类型层参照 |
| 被测侧 | g++ 15.2.0 `-std=c++98 -I include`；探针另用 Clang 交叉验证 |
| 结论 | **P0 = 1（已修复）**：`variadic::construct<T, TL>` 的值元素实参只有 `const A&` 族，**非 const 左值实参丢失左值性** → C++14 合法构造（目标形参 `A&`/`volatile A&`/`A(&)[N]`/`M&`）被拒绝。已补 1~8 元「左值实参族」（含 `in_place`），按 C++14 转发折叠近似；右值/const 左值仍走 `const&` 族。P1/B 4 项、P2 2 项登记。 |

---

## 0. C++14 参照语义（先固定 ref 面）

C++14 的变参构造（`emplace`/`make_shared` 等的底层）等价于：

```cpp
template<class T, class... A> T* fwd(A&&... a) { return new T(std::forward<A>(a)...); }
```

- 非 const 左值实参 → 转发引用折叠为 `A&` → 目标构造函数按**非 const 左值**接收；
- 右值实参 → `A&&`（可移动/绑定右值引用形参）；
- const 左值实参 → `const A&`；
- 逐位置独立折叠（同一调用可混合左值/右值实参）。

C++98 无转发引用，本库 1.1.1 及以前 `construct<T, typelist<A1..>>` 的值元素一律
`const A&`（`construct_param`），引用元素才保留 `A&`——**左值折叠缺失**是本轮 P0。

## 1. P0：construct 值元素的左值实参丢失左值性（已修复）

### 1.1 缺陷

- **位置**：`include/cxx14/variadic/variadic.hpp`，`variadic::construct<T, TL>` 的 1~8 元偏特化（`param1..paramN = construct_param<Ai>::type`，值元素为 `const Ai&`）。
- **C++14 合法、cxx14 拒绝**（探针 `ref_matrix.py`，C++14 `fwd` 参照 vs cxx14 C++98）：
  1. `T(int&)` + 非 const 左值（`new T(lvalue)` 合法）；
  2. `T(int&)` × 8 元全左值；
  3. `T(int(&)[3])` + 非 const 数组（C++14 转发折叠后数组不加 const）；
  4. `T(volatile int&)` + volatile 左值（C++14 折叠后绑定 volatile A&）；
  5. `T(int C::*&)` + 成员指针左值；
  6. `T(W&)` + 类左值；
  7. `in_place` 路径同样拒绝左值折叠。
  **修复前矩阵差异 9 项**（7 项纯左值 + 2 项混合左右值）。

### 1.2 修复

`variadic.hpp` 中每个 1~8 元偏特化新增「左值实参族」（0 元无实参不涉及）：

- `detail::construct_param_lvalue<A>`：值元素 `A&`、`const A` → `const A&`、`volatile A` → `volatile A&`、`const volatile A` → `const volatile A&`、引用元素 `A&`、数组 `A(&)[N]`、函数 `R(&)(A...)`、成员指针 `M&`（类/其它类型 `A&`）；
- 偏特化内新增 `lparam1..lparamN` 公开 typedef（左值族形参类型）与函数模板：
  ```cpp
  template <typename _P1, ...>
  static typename detail::enable_if<_M_lvalue_ok<_P1,...>::value, T*>::type
  apply(_P1& a1, ...);          // 以及 in_place(void*, _P1& ...)
  ```
  `_M_lvalue_ok` 要求每个推导类型与 `lparamN` 去引用后**完全一致** → 仅非 const 左值且元素类别允许引用绑定时参与（右值/const 左值由 `_Pk&` 无法绑定或 SFINAE 落回 `const&` 族）；
- 既有非模板 `const&` 族保留：右值/const 左值仍按 `const A&` 接收（C++98 不模拟移动，登记 B）；非模板与模板特化同序时非模板优先，避免歧义（实测 `lvalue→A&`、`const lvalue/rvalue→const&` 选择稳定，Clang 17 交叉验证通过）；
- `detail` 命名空间补最小 `same` / `remove_ref` / `enable_if`（模块保持不依赖 type_traits）。

### 1.3 证据

| 场景 | 修复前 | 修复后 | C++14 参照（std） |
|---|---|---|---|
| `construct<T(int&), typelist<int>>::apply(nonconst_lvalue)` | ✗（拒绝） | ✓（写穿原对象） | ✓ |
| 8 元 × `T(8×int&)` 全非 const 左值 | ✗ | ✓ | ✓ |
| `T(int(&)[3])` + 非 const 数组 | ✗ | ✓ | ✓ |
| `T(volatile int&)` + volatile 左值 | ✗ | ✓ | ✓ |
| `T(int C::*&)` + 成员指针左值 | ✗ | ✓ | ✓ |
| `T(W&)` + 类左值 | ✗ | ✓ | ✓ |
| `in_place` + 左值族 | ✗ | ✓ | ✓ |
| `T(int&)` + const 左值 / 右值 | ✗（应拒绝） | ✗（仍拒绝） | ✗ |
| 右值 → `T(const int&)` / `T(int)` | ✓ | ✓（回归） | ✓ |
| 混合左值+右值 → `T(int&, int)` | ✗ | ✗（B，见 P1-1） | ✓ |

- 探针：`/home/wpx/桌面/tmp/variadic-112-probes/ref_matrix.py`（15 case；修复前差异 9 项 → 修复后 2 项，均为混合左右值 B 边界）。
- 回归：`variadic_forward_test.cpp`（原“值元素按 const A& 转发”断言更新为转发折叠两族语义）、`variadic_construct_test`、`hunt_r2_construct/edge`、`const_volatile_test`、`variadic_tag_test` 全 PASS；新增 `tests/unit/variadic/lvalue_forward_test.cpp`（11 TEST）。

## 2. cv/ref 载体与 ref 边界矩阵

| # | 载体/场景 | C++14 转发语义 | cxx14 现状 | 判级 |
|---|---|---|---|---|
| 1 | 值元素 + 非 const 左值 | `A&` | 左值族 `A&` | **P0 已修** |
| 2 | 值元素 + 右值 | `A&&`（移动） | `const A&`（拷贝，不移动） | B（P1-2） |
| 3 | 值元素 + const 左值 | `const A&` | `const A&` | — |
| 4 | 引用元素 `A&` + 左值 | `A&` | `A&`（不变） | — |
| 5 | 引用元素 `A&` + 右值 | 目标 `A&` 拒绝 | 拒绝 | — |
| 6 | 数组元素 + 非 const 数组左值 | `A(&)[N]` | 左值族 `A(&)[N]`（1.1.2 前 `const A(&)[N]`） | P0 已修 |
| 7 | volatile 元素 + volatile 左值 | `volatile A&` | 左值族 `volatile A&`（1.1.2 前 `const volatile A&`） | P0 已修（非 volatile 左值仍 B，见 P1-3） |
| 8 | 成员指针元素 + 非 const 左值 | `M&` | 左值族 `M&` | P0 已修 |
| 9 | 函数元素 `R(A...)` | `R(&)(A...)` | 同（函数不可加 cv） | — |
| 10 | 类类型元素 + 非 const 左值 | `A&` | 左值族 `A&` | P0 已修 |
| 11 | `tag<X>` 载体元素 + 非 const 左值 | 左值折叠 | 左值族 `tag<X>&`（1.1.2 前仅 `const tag<X>&`；目标 ctor 通常写 const tag&，行为不变） | P2 文档 |
| 12 | `tag<X>` 载体元素 + `move(x)`（`rvalue<X>`） | 右值转发 | `const tag<X>&`（rvalue 经转换绑定，契约 #27） | — |
| 13 | cv 限定类型表作 construct 输入 | 无 std 对应 | 不支持（契约 §6，incomplete type 硬错误） | B（1.1.1 保持） |
| 14 | cv 限定类型表作变换输入（push_*） | 无 std 对应 | 不支持 | B（1.1.1 保持） |
| 15 | construct 目标构造函数的 ref 限定 | 构造函数不能 ref-qualified | 无此面（N/A） | — |
| 16 | 逐位置混合左值/右值实参 | 逐位置独立折叠 | 全落 `const&` 族（左值被 const 化） | P1-1 B |

## 3. P1 登记（B 类边界，本版不修）

1. **混合左右值实参的逐位置折叠**：`T(int&, int)` 用 `(lvalue, rvalue)` 调用时，C++14 可折叠为 `int&, int`；本库只有“全左值族 / 全 const& 族”两族，混合调用落 const& 族 → 首参 `const int&` 不能绑 `int&` → 拒绝。逐位置折叠需 2^N 个重载族（N≤8，共 510 个），不可行 → 登记 B。探针 `ref_matrix.py: lv_int_ref2 / mix_int_ref`。
2. **右值实参的移动语义**：C++14 右值转发为 `A&&` 可绑定右值引用形参/触发移动构造；C++98 不模拟移动，右值统一按 `const A&` 拷贝；移动/独占语义由 `tag<X>` 载体 + 目标 `T(const tag<X>&)` 承担（契约 #27）。
3. **volatile 元素的非 volatile 左值**：C++14 允许非 volatile 左值经限定转换绑定 `volatile A&`；本库左值族按精确类型匹配（非 volatile 左值落 `const volatile A&` 族），目标要求 `volatile A&` 时仍失败 → B。
4. **cv 限定类型表只支持查询**（1.1.1 登记保持）：`push_front/push_back/concat`/`construct` 无 cv 表特化，使用处 incomplete type 硬错误；C++14 无对应标准设施，属扩展边界。

## 4. P2

1. **测试/注释**：
   - 新增 `tests/unit/variadic/lvalue_forward_test.cpp`（11 TEST：T(int&)、8 元全左值、数组、volatile、成员指针、类左值、in_place、`paramN/lparamN` 契约、右值/const 左值回归、按值拷贝回归、混合回退）；
   - `tests/unit/variadic/variadic_forward_test.cpp` 的“值元素按 const A& 转发”断言更新为「转发折叠两族」语义（非 const 左值→int&，右值/const 左值→const&）；
   - `variadic.hpp` 文件头与「已知局限」注释同步 1.1.2 左右值两族口径。
   - variadic 单元测试由 **10 TU/48 TEST** 增至 **11 TU/59 TEST**。
2. **契约建议（契约文件不在本轮写作用域）**：`docs/test-contract/variadic.md` #21 的「值元素 → const A&」应更新为「非 const 左值 → A& / 右值与 const 左值 → const A&（逐位置混合不模拟）」；#20 的公开元数据类型补 `lparam1..lparamN`（新增公开 typedef）；#24/#25 的 `const A(&)[N]`/`const volatile A&` 文字应补左值族例外（`A(&)[N]`/`volatile A&`）。

## 5. 文件与验证

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/variadic/variadic.hpp` | 修改 | 8 个 1~8 元偏特化新增左值实参族（`lparamN` + `apply/in_place` 模板）；detail 补 `same/remove_ref/enable_if/construct_param_lvalue`；头注释同步 |
| `tests/unit/variadic/variadic_forward_test.cpp` | 修改 | 值元素转发语义更新为左右值两族 |
| `tests/unit/variadic/lvalue_forward_test.cpp` | 新增 | ref 轮左值转发回归（11 TEST） |
| `docs/验证/1.1.2/variadic.md` | 新增 | 本报告 |

验证（Ubuntu26 / GCC 15.2，`-j4` 串行）：

```text
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DCXX14_BUILD_TESTS=ON
cmake --build build -j4
ctest --test-dir build -j4
python3 tools/check_contract_refs.py --repo . --module variadic   # 5 项 PASS
python3 tools/test_purity.py --repo . --module variadic --gate    # 8 项 PASS
```

### 验证记录（2026-12-18，本机实际输出）

```text
$ cmake --build build -j4
[100%] Built target cxx14_test_cxx14_type_traits_type_traits_cxx14_transform_other_test

$ ctest --test-dir build -j4
100% tests passed, 0 tests failed out of 268
（含新增 cxx14_test_unit_variadic_lvalue_forward_test #191）

$ python3 tools/check_contract_refs.py --repo . --module variadic
小结：5 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 tools/test_purity.py --repo . --module variadic --gate
小结：8 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）

$ python3 /home/wpx/桌面/tmp/variadic-112-probes/ref_matrix.py
（修复前）差异 9 项 →（修复后）差异 2 项；2 项均为混合左右值实参 B 边界
```

variadic 单元测试面：**11 TU / 59 TEST 全 PASS**（基线 1.1.1 为 10 TU / 48 TEST + 新增 `lvalue_forward_test.cpp` 11 TEST）；全库 ctest 268/268 通过（其它模块使用 variadic::construct 的路径无回归）。
