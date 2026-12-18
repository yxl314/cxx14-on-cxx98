# 1.1.2 utility：pair / get 左右值调用与 ref 边界审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（ref 限定） |
| 模块 | utility（公开头 `include/cxx14/utility/utility.hpp` 212 行、`index_sequence.hpp` 200 行） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/utility` / `ver112/utility`（基于 1.1.1 `b232d8dd`，新建独立 worktree） |
| 对照参考 | vendored GCC 6.4 libstdc++：`<utility>`（`get` / `tuple_size` / `tuple_element` / `piecewise_construct` / `integer_sequence`）、`bits/stl_pair.h` |
| 审计维度 | `pair`/`get` 左值/右值调用形态、引用元素折叠（ref 返回/绑定）、const pair 右值、`forward`/`move` 左右值调用（utility 聚合可达性）、ref-qualified 成员 |
| 结论 | **P0 × 1 类（已修复）**：引用元素的右值 get 被套成 `tag<T&>` 而非 C++14 引用折叠后的 `T&`，`int& r = get<0>(move(pair<int&,U>))` 等合法绑定失败；同轮补齐契约 #41 登记 B 的按类型右值 `get<T>(pair&&)` 载体；P1 = 3 类（非引用元素 tag 载体、C++14 `std::move` 形态、forward/move 完美转发边界）；P2 = 1（测试缺口→本轮补） |
| 测试 | 新增 `tests/unit/utility/ref_value_test.cpp`（6 TEST）；更新 `get_test.cpp` / `const_volatile_mutable_test.cpp` 的引用元素 tag 断言 |
| 结果 | utility 单元 9/9 PASS（新增 TU 6/6）；全量 ctest **268/268 PASS**；utility 负向 12/12 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法调用在 cxx14 不可用/绑定失败（rvalue `get` 的引用折叠错误、右值重载缺失导致合法调用无匹配）。
  - **P1**：C++98 无法精确表达的载体近似（C++14 `T&&` → tag/左值引用降级、完美转发受限），有文档化载体且可降级使用。
  - **P2**：文档化边界、测试/契约缺口、仅属性元数据差异。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = C++14 `<utility>` 公开面无此属性。
- **对照方式**
  1. **C++14 对拍**：同一表达式以 `-std=c++14`（cxx14 + vendored GCC 6.4 标准库头）与 `std::` 对照，用 `decltype`/`is_same` 检查返回类型与值类别；
  2. **C++98 目标档压测**：`g++ -std=c++98 -I include` 以「具名引用绑定 + 地址比较」验证同一批调用（tag 载体用 `tag<T>` 具名变量锁定）；
  3. **前后对照**：1.1.1 基线（`cxx14-111-base/include`）与 1.1.2 修复后同探针编译结果对照；
  4. **move/forward**：审计 move 模块入口表（`move.hpp:640-780`、`810-860`）在 utility 聚合头下的可达形态，与 C++14 `std::move`/`std::forward` 语义对照（语义 owner 为 move 模块，本轮不越界修改）。
- **探针位置**（桌面 tmp、不入库）：
  - `/tmp/util112/std.cpp`：C++14 std 对照（引用折叠 / 按类型右值 get）；
  - `/tmp/util112/ba_ref.cpp`、`/tmp/util112/ba_bytype.cpp`：P0 前后对照；
  - `/tmp/util112/verify.cpp`：修复后全矩阵（索引/按类型、引用/非引用/const、const pair 右值、map value_type 形态）。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **1 类（已修复）** | 引用元素的右值 `get` 返回 `tag<T&>` / `tag<const T&>`，而 C++14 `get<I>(pair&&)` 的返回类型是 `tuple_element::type&&`，引用元素经引用折叠得到**原引用**（`int&` / `const int&`）。因此 C++14 合法的 `int& r = get<0>(std::move(pair<int&,U>))` 在 cxx14 绑定失败（1.1.1 基线 error），引用元素也无法直接写穿 |
| **B→A 补齐** | 1 项 | 按类型右值 `get<T>(pair&&)`（契约 #41 登记为 B「C++98 载体未提供」）：本轮补齐 tag 载体（非引用元素 → `tag<T>`；引用元素 → `T&`），C++14 合法调用从「无匹配」变为可用 |
| P1 | 3 类 | ① 非引用元素的右值 `get` 仍为 `tag<T>`（C++14 `T&&` 的 C++98 载体，`T&&` 绑定不可映射）；② C++14 语言模式下 `get<I>(std::move(p))` 命中 `const pair&` 重载返回 `const T&`（C++98 目标应使用 `cxx14::move`/tag 协议）；③ `forward`/`move` 为受限载体（移动语义 owner = move 模块，utility 仅聚合可达） |
| P2 | 1 | 左右值调用/ref 边界专项测试缺口 → **本轮补** `ref_value_test.cpp`（6 TEST）；契约 #19/#41 文字需随本修复同步（写范围外） |
| N/A | 2 | ref-qualified 成员：C++14 `<utility>` 公开类型（pair / piecewise_construct_t / integer_sequence）**无** ref-qualified 成员；`pair` 的 rvalue 构造/赋值实体在容器支撑层（契约 #9/#13 B，owner container），本轮只审计公开 `<utility>` 面 |

## 3. 审计矩阵

### 3.1 `get` 左右值调用形态（`<cxx14/utility/utility.hpp>`）

| # | 调用形态 | C++14（GCC 6.4） | cxx14 1.1.1 | cxx14 1.1.2 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `get<I>(pair&)` | `tuple_element::type&` | 一致（`__pair_lref` 折叠） | 不变 | A | `UtilityRefValue.LvalueConstAndConstRvalueGet` |
| 2 | `get<I>(const pair&)` | `const tuple_element::type&` | 一致（`__pair_param` 折叠） | 不变 | A | 同上 |
| 3 | `get<T>(pair&)` | `T&` | 一致 | 不变 | A | 同上 |
| 4 | `get<T>(const pair&)` | `const T&` | 一致 | 不变 | A | 同上 |
| 5 | **`get<I>(pair&&)`，非引用元素** | `T&&` | `tag<T>` 载体 | 不变（`tag<T>`，B） | B | `IndexRvalueGetNonReferenceElements` |
| 6 | **`get<I>(pair&&)`，引用元素** | `type&&` → 引用折叠为 `T&` / `const T&` | **`tag<T&>`** → `int&` 绑定失败 | **`T&` / `const T&`（referent 引用）** | **P0（已修复）** | §4；`IndexRvalueGetReferenceElements` |
| 7 | **`get<T>(pair&&)`，非引用元素** | `T&&` | **无匹配（缺失）** | `tag<T>` 载体（B） | B→A 补齐 | `ByTypeRvalueGetNonReferenceElements` |
| 8 | **`get<T>(pair&&)`，引用元素** | `T&&` → 折叠为 `T&` | **无匹配（缺失）** | `T&`（referent 引用） | B→A 补齐 | `ByTypeRvalueGetReferenceElements` |
| 9 | `get<I>(const pair&&)` | 绑定 `const pair&` → `const T&` | 一致 | 不变 | A | `LvalueConstAndConstRvalueGet`（`move(const pair&)` 降级） |
| 10 | `get<T>` 的 T 在 pair 中重复出现 | 二义（编译期错误） | 二义 | 二义（索引/按类型均同 std） | A | 既有负向 `get_type_ambiguous_pair.cpp` |
| 11 | `get<I>(pair&&)`，`pair<const K,V>`（map value_type） | `const K&&` / `V&&` | `tag<const K>` / `tag<V>` | 不变（非引用元素 B 载体） | B | `IndexRvalueGetNonReferenceElements` |
| 12 | `get<I>(pair&&)`，`pair<const E&, U>` | `const E&`（折叠） | `tag<const E&>` | `const E&` | **P0 同族（已修复）** | `IndexRvalueGetReferenceElements` |

### 3.2 引用元素折叠 / const 绑定

| # | 场景 | C++14 | cxx14 1.1.2 | 等级 | 证据 |
|---|---|---|---|---|---|
| 13 | `pair<int&,long>` 的 `get<0>`（lvalue/const/右值） | `int&`（三种形态） | 一致（右值形态本轮修复） | A（P0 修复） | `IndexRvalueGetReferenceElements`、`ByTypeRvalueGetReferenceElements` |
| 14 | `pair<const int&,int>` 的 `get<0>` | `const int&` | 一致 | A | 同上（`ref_kind` 精确区分 const/非 const） |
| 15 | 引用元素经右值 get 写穿 referent | 可写（引用折叠） | 一致（`int& r = get<0>(move(p)); r = 42` 改原对象） | A（P0 修复） | `ba_ref.cpp` |
| 16 | `pair<const K,V>` 右值 get | `const K&&` / `V&&` | `tag<const K>` / `tag<V>`（B 载体） | B | `IndexRvalueGetNonReferenceElements` |
| 17 | `const pair` 对象 | 只读 const 元素引用 | 一致 | A | 既有 1.1.1 `ConstVolatileMutable` 测试 |
| 18 | `const pair` 作为右值（`move(const pair&)`） | 绑定 const& → `const T&` | 一致 | A | `LvalueConstAndConstRvalueGet` |

### 3.3 `forward` / `move` 左右值调用（utility 聚合可达；语义 owner = move 模块）

| # | 形态 | C++14 | cxx14（move.hpp） | 等级 | 证据 |
|---|---|---|---|---|---|
| 19 | `move(T&)` 非平凡类 | `T&&` | `tag<T>`（tag 载体） | B（move owner） | move 入口表 ②，契约 utility #26 |
| 20 | `move(T&)` 平凡/非类 | `T&&` | `T` 值副本（move 即拷贝） | B | move 入口表 ① |
| 21 | `move(const T&)` / `move(volatile T&)` | `const T&&` / `volatile T&&` | `const T&` / `volatile T&`（降级） | B | move 入口表 ⑥/⑦ |
| 22 | `forward<T>(tag/rvalue)` | `forward<T>` 任意 T | 仅 tag/rvalue 两受限入口 + `forward<P>(const P&)` | B | move.hpp `810-860` |
| 23 | 完美转发任意引用组合 | 支持（引用折叠） | 不支持（C++98 无引用折叠） | B（move owner） | move.hpp 注释与 `forward` 实现 |
| 24 | ref-qualified 成员（`&`/`&&`） | `<utility>` 公开类型无 | 无 | N/A | 源码对照 |
| 25 | `pair` rvalue 构造/赋值（`pair(U1&&,U2&&)`、`operator=(pair&&)`） | 标准形态 | tag 转发构造/赋值载体（契约 #9/#13 B，owner container，写范围外） | B | 契约 #9/#13；本模块仅经 `get`/tag 消费 |

## 4. P0 详情与修复

### 4.1 现象（1.1.1 基线 `b232d8dd`）

`get<I>` 的右值形态以 `tag<pair>` 载体承接；对**引用元素**，实现直接对元素类型套 `tag`：

```cpp
int x = 1;
cxx14::pair<int&, long> p(x, 2L);
int& r = cxx14::get<0>(cxx14::move(p));   // 1.1.1：绑定失败
```

1.1.1 基线 error：

```
error: invalid initialization of non-const reference of type 'int&'
       from an rvalue of type 'cxx14::tag<int&>'
```

按类型右值形态更严重：`get<int>(cxx14::move(p))` **无匹配重载**（契约 #41 登记为 B「C++98 载体未提供」）。

C++14 对照（GCC 6.4）：`std::get<0>(std::move(p))` 返回 `int&`（`tuple_element::type&&` 对引用元素引用折叠为原引用），`std::get<int>(std::move(q))` 返回 `int&&`；`ba_ref.cpp`/`ba_bytype.cpp`/`ba_std.cpp` 均编译运行通过。

### 4.2 根因

`get<Int>(const tag<pair<T1,T2>>&)` 返回 `tag<tuple_element::type>`；`get<T>` 只有左值/const 形态、没有右值形态。C++14 `get(pair&&)` 的返回类型是 `tuple_element::type&&`：

- 非引用元素：`T&&` → C++98 载体 `tag<T>`（既有设计，B）；
- **引用元素**：`T& &&` → **`T&`**（引用折叠），不是 `tag<T&>`；套 tag 既不符合 C++14 语义，也导致 `int&` 绑定失败（`tag<T&>` 只能经 `.get()` 使用）。

### 4.3 修复（1.1.2）

在 `utility.hpp` 的 `detail` 中新增「右值 get 返回类型 + 分派」基础设施（`iterator.hpp` 式引用折叠载体）：

```cpp
// tuple_element::type&& 的 C++98 载体：引用元素 → 原引用；非引用元素 → tag<T>。
template <typename _Tp, bool = is_reference<_Tp>::value>
struct __pair_rvalue_get_result
{ typedef tag<_Tp> type; };
template <typename _Tp>
struct __pair_rvalue_get_result<_Tp, true>
{ typedef _Tp type; };
```

- **索引形态**：`get<Int>(const tag<pair>&)` 按 `is_reference<tuple_element::type>` 分派——
  引用元素走 `__pair_get<Int>::__get`（返回 `__pair_lref` 折叠后的 `T&`），非引用元素走
  `__move_get`（`tag<T>`）；
- **按类型形态（本轮补齐）**：新增 `get<T>(tag<pair<T,Up>>)` / `get<T>(tag<pair<Up,T>>)`
  两个重载，按 `is_reference<T>` 分派到 first/second 的 `T&` 或 `tag<T>`；
- 左值 / const / 非引用元素 / 代理映射**零改动**。

位置：`utility.hpp:144-208`（trait + 分派）、`utility.hpp:224-242`（索引右值 get）、
`utility.hpp:276-296`（按类型右值 get）。

### 4.4 语义

- 引用元素的右值 get 返回 **referent 原引用**（`int&` / `const int&` / `volatile int&`），与 C++14 引用折叠一致，可直接写穿（非 const）。
- 非引用元素的右值 get 仍返回 `tag<T>` 载体：与索引右值的既有 tag 协议一致，C++14 `T&&` 的 C++98 等价（B）。
- `pair<const K,V>` 的 `const K` 元素（非引用）返回 `tag<const K>`；`pair<const E&,U>` 的 const 引用元素返回 `const E&`。
- `get<T>(tag<pair<T,T>>)` 两重载都匹配 → 与 std 相同的二义（编译期错误）。
- 地址/写穿透可观察：`int& r = get<0>(move(pair<int&,U>)); r = 42;` 修改底层 referent（修复前后对照见 §9）。

## 5. P1 登记（本轮未改）

| # | 差异 | C++14 | cxx14 | 结论/原因 | 证据 |
|---|---|---|---|---|---|
| P1-1 | 非引用元素右值 get 返回值类别 | `T&&`（xvalue） | `tag<T>`（prvalue 载体） | C++98 无右值引用；tag 为契约 #19 文档化载体，`T&&` 绑定无法映射，tag 消费路径完整 | `IndexRvalueGetNonReferenceElements`；`verify.cpp` |
| P1-2 | C++14 语言模式 `get<I>(std::move(p))` | 返回 `T&&`/`const T&&` | `std::move` 结果绑定 `const pair&` → 返回 `const T&` | 库目标为 C++98：右值调用协议是 `cxx14::move`（tag）；`std::move` 形态属 C++14 宿主互操作边界（B） | `/tmp/util112/std.cpp` vs `verify.cpp` |
| P1-3 | `forward` / `move` 完美转发 | 任意 T/引用组合（引用折叠） | 单跳保类别转发：tag/rvalue/const P& 三形态；move ①/②/⑥/⑦ 载体 | C++98 无引用折叠；语义 owner = move 模块（utility 聚合头仅可达），本轮不越界修改 | move.hpp 入口表与 `forward` 实现；契约 utility #26/#28 |
| P1-4 | `pair` rvalue 构造/赋值 | `pair(U1&&,U2&&)` / `operator=(pair&&)` | tag 转发构造/赋值三段形态（契约 #9/#13 B） | 实体在容器支撑层（owner container），写范围外；本轮只审计 `<utility>` 公开 get 面 | 契约 #9/#13 |

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | pair/get 左右值调用与 ref 返回/绑定专项测试缺口（1.1.1 覆盖 const 传播，但未覆盖右值 get 的引用折叠、按类型右值形态） | **本轮修复**：新增 `tests/unit/utility/ref_value_test.cpp`（6 TEST）；更新 `get_test.cpp` / `const_volatile_mutable_test.cpp` 中引用元素的旧 `tag<T&>` 断言 |
| P2-2 | 契约 `docs/test-contract/utility.md` #19/#41 的文字仍描述「tag 载体」通用形态（未区分引用元素折叠 / 按类型右值已补齐） | 写范围外（`docs/test-contract/`），记录于 §4 供下一轮契约修订 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/utility/utility.hpp` | 修改 | 新增 `__pair_rvalue_get_result` 与右值 get 分派；索引右值 get 引用元素改返回原引用；补齐按类型右值 `get<T>(tag<pair>)` 两个重载（+97/−4） |
| `tests/unit/utility/ref_value_test.cpp` | 新增 | 左右值调用与 ref 边界专项测试（6 TEST，纯 C++98，GLOB 自动注册） |
| `tests/unit/utility/get_test.cpp` | 更新 | 引用元素 `get<0>(tag<pair<int&,int>>)` 断言从 `tag<int&>` 改为 `int&` referent 引用 |
| `tests/unit/utility/const_volatile_mutable_test.cpp` | 更新 | const/非 const 引用元素断言从 `tag<...>` 改为 referent 引用绑定 |
| `docs/验证/1.1.2/utility.md` | 新增 | 本报告 |

## 8. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| utility 单元 | `ctest -R unit_utility`（构建 `-j4`、测试串行） | **9/9 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **268/268 PASS** |
| utility 负向 | `python3 tools/run_negative_tests.py --repo . --module utility` | 12/12 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module utility --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module utility` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=781 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |

构建目录：`/home/wpx/桌面/tmp/utility-112-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j4`，串行 ctest）。

## 9. 复现（P0 前后对照）

```sh
# 引用元素右值 get：C++14 引用折叠 → int&
cat > /tmp/ba_ref.cpp <<'EOF'
#include <cxx14/utility/utility.hpp>
int main(){ int x = 1; cxx14::pair<int&, long> p(x, 2L);
  int& r = cxx14::get<0>(cxx14::move(p)); r = 42; return x == 42 ? 0 : 1; }
EOF
g++ -std=c++98 -I /home/wpx/桌面/tmp/cxx14-111-base/include /tmp/ba_ref.cpp   # 1.1.1：绑定失败
g++ -std=c++98 -I <1.1.2 worktree>/include /tmp/ba_ref.cpp -o /tmp/ba_ref && /tmp/ba_ref   # 通过

# 按类型右值 get（1.1.1 缺失 → 1.1.2 补齐）
cat > /tmp/ba_bytype.cpp <<'EOF'
#include <cxx14/utility/utility.hpp>
int main(){ cxx14::pair<int,double> q(3, 4.0);
  cxx14::tag<int> t = cxx14::get<int>(cxx14::move(q)); (void)t;
  int y = 5; cxx14::pair<int&, long> rp(y, 6L);
  int& r = cxx14::get<int&>(cxx14::move(rp)); r = 50; return y == 50 ? 0 : 1; }
EOF
g++ -std=c++98 -I /home/wpx/桌面/tmp/cxx14-111-base/include /tmp/ba_bytype.cpp  # 1.1.1：no matching function
g++ -std=c++98 -I <1.1.2 worktree>/include /tmp/ba_bytype.cpp -o /tmp/ba_bytype && /tmp/ba_bytype
```
