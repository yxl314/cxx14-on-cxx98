# 1.1.2 iterator：左右值解引用与 ref 边界审计

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（ref 限定） |
| 模块 | iterator（单公开头 `include/cxx14/iterator/iterator.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/iter-memory` / `ver112/iter-memory`（基于 1.1.1 `b232d8dd`） |
| 对照参考 | vendored GCC 6.4 libstdc++：`bits/stl_iterator.h`、`bits/stl_iterator_base_funcs.h`、`bits/range_access.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h` |
| 审计维度 | 迭代器/代理的左值右值解引用、`operator*`/`operator[]`/`operator->` 返回类型与值类别、数组/函数引用边界、ref-qualified 成员边界、临时（右值）对象调用 |
| 结论 | **P0 × 1 类（已修复）**：`move_iterator` 对数组/函数引用按值映射成数组/函数类型 →「函数返回数组/函数」硬错误（C++14 合法解引用不可用）；P1 = 3 类（tag 载体值类别、`reverse_iterator<move_iterator>` 箭头、代理箭头），登记不改；P2 = 1（测试缺口→本轮补） |
| 测试 | 新增 `tests/unit/iterator/ref_boundary_test.cpp`（6 TEST，纯 C++98，GLOB 自动注册） |
| 结果 | iterator 单元 12/12 PASS；全量 ctest **268/268 PASS**；iterator 负向 7/7 PASS；测试纯净度 8/8；契约对账 5/5；test includes / license / layer guard 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法用法在 cxx14 不可用（解引用/下标/箭头硬错误）、返回类型或值类别错误到破坏可用性、代理引用写穿透丢失。
  - **P1**：C++98 无法精确表达的载体近似（右值引用 → tag/左值引用降级、数组/函数右值引用 → 左值引用），已有文档化载体且行为等价或可降级使用 → 登记。
  - **P2**：文档化边界、诊断差异、测试/契约缺口。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 已登记 C++98 载体边界；N/A = C++14 公开面无此属性。
- **对照方式**
  1. **C++14 值类别对拍**：同一表达式以 `-std=c++14`（cxx14 + vendored GCC 6.4 标准库头）与 std 对照，逐项检查 `decltype(*it)`/`decltype(it[n])`/`decltype(it.operator->())` 的引用类别与可绑定性；
  2. **C++98 目标档压测**：`g++ -std=c++98 -I include` 用「具名引用绑定 + 地址比较」验证同一批解引用形态；
  3. **ref-qualified 成员**：对 GCC 6.4 的 4 个迭代器头逐行检索 `&`/`&&` 限定（结论：C++14 迭代器类**无** ref-qualified 成员），并实测临时对象上的 const/非 const 成员调用。
- **探针位置**（桌面 tmp、不入库）：
  - `/tmp/it112_ba_arr.cpp`、`/tmp/it112_ba_fn.cpp`：数组/函数引用前后对照；
  - `/tmp/it112_std.cpp`、`/tmp/it112_ba_std.cpp`：C++14 std 对照；
  - `/tmp/it112_fix.cpp`：修复后完整矩阵（数组 const/volatile、函数引用、组合、既有映射回归）。

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **1 类（已修复）** | `move_iterator` 的 `reference` 对**数组引用 / 函数引用**按值映射成数组/函数类型，导致 `operator*`/`operator[]` 形成「函数返回数组/函数」硬错误（C++14 reference 为 `T(&&)[N]` / `R(&&)(Args)`，合法解引用）；`reverse_iterator<move_iterator<row*>>` 组合同样不可用 |
| P1 | 3 类 | ① `move_iterator` 类元素/非类元素/cv 类元素的 tag/值/左值引用载体（C++14 为 `T&&` xvalue，值类别差异）；② `reverse_iterator<move_iterator<类*>>::operator->` 不可用（tag 载体 prvalue 无法取址；C++14 合法）；③ `reverse_iterator<代理>::operator->`（GCC 6.4 同样 ill-formed，非缺陷） |
| P2 | 1 | 左值/右值解引用与 ref 边界专项测试缺口 → **本轮补** `ref_boundary_test.cpp`（6 TEST） |
| N/A | 1 | `&`/`&&` ref-qualified 成员：C++14 迭代器类无此成员（GCC 6.4 逐行检索），cxx14 亦无；临时对象成员调用边界已实测 |

## 3. 审计矩阵

### 3.1 解引用/下标的值类别（`decltype(*it)` / `decltype(it[n])`）

| # | 迭代器形态 | C++14（GCC 6.4） | cxx14 1.1.1 现状 | cxx14 1.1.2 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `T*` / `reverse_iterator<T*>` | `T&`（左值） | `T&` | `T&` | A | `RefBoundary.DereferenceValueCategoryBoundary` |
| 2 | `reverse_iterator<const_iterator>` | `const T&` | `const T&` | `const T&` | A | 既有 `ReverseIteratorConstIterator` |
| 3 | `move_iterator<T*>`（类 T） | `T&&`（xvalue） | `tag<T>`（prvalue） | 不变 | B | 既有 `MoveIterator.TagMoveSemantics` |
| 4 | `move_iterator<T*>`（非类 T） | `T&&`（xvalue） | `T`（prvalue，move 即拷贝载体） | 不变 | B | 既有 `TagMoveSemantics` |
| 5 | `move_iterator<const T*>`（类 T） | `const T&&` | `const T&`（1.1.1 修复） | 不变 | B | 既有 1.1.1 测试 |
| 6 | `move_iterator<volatile T*>`（类 T） | `volatile T&&` | `volatile T&` | 不变 | B | 同上 |
| 7 | **`move_iterator<row*>`（数组引用，`row=int[3]`）** | **`row&&` / `int(&&)[3]`** | **`row`（数组类型）→ `operator*`/`operator[]` 硬错误** | **`row&`（保留数组左值引用）** | **P0（已修复）** | §4；`RefBoundary.MoveIteratorArrayReference` |
| 8 | **`move_iterator<const row*>`** | `const row&&` | 同上硬错误 | `const row&` | **P0（同族，已修复）** | `RefBoundary.MoveIteratorCvArrayReference` |
| 9 | **`move_iterator<函数引用迭代器>`** | `R(&&)(Args)` | **`R()`（函数类型）→「函数返回函数」硬错误** | **`R(&)()`** | **P0（同族，已修复）** | `RefBoundary.MoveIteratorFunctionReference` |
| 10 | `move_iterator<代理迭代器>`（non-ref base_ref） | 代理类型（prvalue） | 代理类型（prvalue） | 不变 | A | `RefBoundary.DereferenceValueCategoryBoundary` |
| 11 | `reverse_iterator<代理迭代器>` | 代理类型（prvalue） | 代理类型（prvalue） | 不变 | A | 同上 |
| 12 | `istream_iterator<T>::operator*` | `const T&` | `const T&` | 不变 | A | 既有 `stream_iterators_test` |
| 13 | `istreambuf_iterator<C>::operator*` | `C`（prvalue） | `C` | 不变 | A | 同上 |
| 14 | `back/front/insert_iterator::operator*` | `iterator&` | `iterator&` | 不变 | A | 既有 `insert_iterators_test` |
| 15 | `reverse_iterator<move_iterator<row*>>` 组合 | `row&&` → 组合后可用 | move_iterator reference 为数组类型 → 组合也硬错误 | `row&`，`operator*`/`operator->` 可用 | **P0（同族，已修复）** | `RefBoundary.ReverseIteratorOverArrayAndMoveIterator` |

> `operator[]` 的返回类型与 `operator*` 同族（`reference`）；v2 表格项对两者同时成立。

### 3.2 `operator->` 边界

| # | 形态 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 16 | `reverse_iterator<normal>::operator->` | `pointer`（底层指针） | 一致（`__addressof(operator*())`，DR 2188） | A | 既有 `OperatorArrowUsesAddressof` |
| 17 | `move_iterator<normal>::operator->` | `pointer = _Iterator`（DR 680） | 一致 | A | `RefBoundary.MoveIteratorArrayReference`（数组形态亦为底层迭代器） |
| 18 | `reverse_iterator<move_iterator<row*>>::operator->` | 可用（`row*`） | 1.1.1 硬错误 → 修复后可用 | **P0 同族（已修复）** | `ReverseIteratorOverArrayAndMoveIterator` |
| 19 | `reverse_iterator<move_iterator<类*>>::operator->` | 可用（`T*`，`&(T&&)`） | 不可用（tag<T> prvalue 无法取址） | P1（§5-2） | 探针对照 |
| 20 | `reverse_iterator<代理>::operator->` | GCC 6.4 `&(prvalue)` 亦 ill-formed | 一致（负向锁定） | B | 既有负向 `neg_reverse_iterator_proxy_arrow.cpp` |

### 3.3 ref-qualified 成员边界

| # | 形态 | C++14 | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 21 | 迭代器类成员 `&`/`&&` 限定 | **无**（GCC 6.4 `stl_iterator.h`/`stream_iterator.h`/`streambuf_iterator.h`/`stl_iterator_base_funcs.h` 检索无命中） | 无 | N/A | 源码检索 |
| 22 | 临时（右值）对象调用 const 成员 | 允许（无 ref 限定） | 允许：`reverse_iterator<int*>(p).base()`、`*reverse_iterator<int*>(p)`、`move_iterator<int*>(p).base()/operator->()`、`ostreambuf_iterator<char>(os).failed()` | A | `RefBoundary.RefQualifiedMemberBoundary` |
| 23 | 临时对象调用非 const 成员 | 允许 | 允许：`*back_inserter(v) = 5`、`*istreambuf_iterator<char>(is)` | A | 同上 |

## 4. P0 详情与修复

### 4.1 现象（1.1.1 基线 `b232d8dd`）

`move_iterator` 包装**返回数组引用/函数引用**的迭代器时，解引用与下标无法实例化：

```cpp
typedef int row[3];
row rows[2] = {{1,2,3},{4,5,6}};
cxx14::move_iterator<row*> it(rows);
row& r = *it;        // 1.1.1：编译失败
row& r1 = it[1];     // 1.1.1：编译失败
```

1.1.1 基线编译错误（`g++ -std=c++98 -I <1.1.1>/include`，8 处 error）：

```
iterator.hpp:1246:7: error: function returning an array      # operator*
iterator.hpp:1306:7: error: function returning an array      # operator[]
no match for 'operator*' (operand type is 'cxx14::move_iterator<int (*)[3]>')
no match for 'operator[]' (operand types are ... and 'int')
```

函数引用迭代器同族：`function returning a function`。C++14 std 对照（`std::move_iterator<row*>`）编译并运行通过（reference = `int(&&)[3]`）。

### 4.2 根因

`detail::iterator::__move_iterator_ref_of` 对「引用形态的 base_ref」在非 cv 类场景执行：

```
remove_cv<remove_reference<base_ref>::type> → 类 ? tag<T> : T
```

- 数组引用 `base_ref = int(&)[3]` → `remove_cv/remove_reference` 得 `int[3]`，`is_class` 为假 → `reference = int[3]` → **函数返回数组类型**（非法返回类型）；
- 函数引用 `base_ref = void(&)()` → `reference = void()` → **函数返回函数类型**（非法）；
- 代理（non-reference）与 cv 类引用分支不受影响。

### 4.3 修复（1.1.2）

`__move_iterator_cv_class` 扩展为 `__move_iterator_keep_ref`，在「保留原引用形态」判定中加入**数组引用 / 函数引用**：

```cpp
value = ((is_const<_Tp>::value || is_volatile<_Tp>::value)
         && is_class<_M_value_type>::value)   // 1.1.1：cv 类引用
        || is_array<_Tp>::value               // 1.1.2：数组引用
        || is_function<_Tp>::value;           // 1.1.2：函数引用
```

`reference` 对这两类 base_ref 原样保留（`T(&)[N]` / `R(&)()`）。位置：`iterator.hpp:110-155`（`__move_iterator_keep_ref`、`__move_iterator_ref_of` 三偏特化），文件头 B 类边界注释同步。

### 4.4 语义

- 数组/函数引用的 `reference` = 原左值引用，`operator*`/`operator[]` **可实例化**，可写穿（数组）/可调用（函数），地址与底层元素一致。
- C++14 对应 `T(&&)[N]` / `R(&&)(Args)`（数组/函数右值引用）；C++98 无法表达右值引用，保留左值引用是「移动即拷贝、不可搬移」的等价降级（数组/函数本就不可移动）。C++14 模式消费者用 `auto&&` 绑定仍可用。
- 组合 `reverse_iterator<move_iterator<row*>>` 的 reference/pointer 均为有意义类型，`operator*`/`operator->` 恢复可用。
- 非数组/函数/cv 类/代理映射**零改动**：非类 const 仍为值、非 const 类仍为 `tag<T>`、代理原样保留（测试断言锁定）。

## 5. P1 登记（本轮未改）

| # | 差异 | C++14 | cxx14 | 结论/原因 | 证据 |
|---|---|---|---|---|---|
| P1-1 | `move_iterator` 普通类元素的解引用值类别 | `T&&`（xvalue） | `tag<T>`（prvalue） | C++98 无右值引用；tag 为本库文档化移动载体（契约 #21）。`T&& r = *mi` 这类 C++14 写法无法映射，但 `T x = *mi` / tag 消费路径完整 | 既有 `move_iterator_test` |
| P1-2 | `move_iterator` cv 类引用 / 非类元素 | `const T&&` / `T&&` | `const T&`（1.1.1）/ `T` | 同 P1-1 载体降级；可读/可拷贝 | 既有 1.1.1 测试；`DereferenceValueCategoryBoundary` |
| P1-3 | `reverse_iterator<move_iterator<类*>>::operator->` | 可用（`&(T&&)` → `T*`） | 不可用（tag<T> prvalue 无法绑定 `__addressof`） | 由 P1-1 派生；C++14 合法但 C++98 载体无对应形态；`operator*` 仍可用 | 探针对照 |
| P1-4 | `reverse_iterator<代理>::operator->` | GCC 6.4 同样 ill-formed（`&(prvalue)`） | 一致 | 与参考实现一致；负向锁定，非缺陷 | 既有负向用例 |
| P1-5 | 数组/函数引用 C++14 模式的 `T(&&)[N]` 显式绑定 | 支持 | 不支持（保留左值引用） | C++98 无右值引用；`auto&&` / 左值引用可用 | 本轮 P0 修复的载体边界 |

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 左值/右值解引用与 ref 边界专项测试缺口（1.1.1 覆盖了 const 传播，但未覆盖数组/函数引用、组合解引用、临时对象 ref 边界） | **本轮修复**：新增 `tests/unit/iterator/ref_boundary_test.cpp`（6 TEST） |
| P2-2 | 契约 `docs/test-contract/iterator.md` #21/#22 的 reference 载体说明未列数组/函数引用 | 写范围外（`docs/test-contract/`），记录于 §4 供后续契约修订 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/iterator/iterator.hpp` | 修改 | `__move_iterator_cv_class` → `__move_iterator_keep_ref`，增加数组/函数引用保留分支；文件头 B 类边界注释同步（+24/−13） |
| `tests/unit/iterator/ref_boundary_test.cpp` | 新增 | 左值右值解引用/ref 边界专项测试（6 TEST，纯 C++98，GLOB 自动注册） |
| `docs/验证/1.1.2/iterator.md` | 新增 | 本报告 |

## 8. 测试与门禁结果

| 项 | 命令 | 结果 |
|---|---|---|
| iterator 单元 | `ctest -R unit_iterator`（构建 `-j4`、测试串行） | **12/12 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **268/268 PASS** |
| iterator 负向 | `python3 tools/run_negative_tests.py --repo . --module iterator` | 7/7 PASS |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module iterator --gate` | 8 项 FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module iterator` | 5 项 FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=781 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（违规 0） |

构建目录：`/home/wpx/桌面/tmp/iter-memory-112-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，构建 `-j4`，串行 ctest）。

## 9. 复现（P0 前后对照）

```sh
# 数组引用解引用/下标/写穿
cat > /tmp/it112_ba_arr.cpp <<'EOF'
#include <cxx14/iterator/iterator.hpp>
typedef int row[3];
int main(){
  row rows[2] = {{1,2,3},{4,5,6}};
  cxx14::move_iterator<row*> it(rows);
  row& r = *it; (void)r;
  row& r1 = it[1]; (void)r1;
  (*it)[0] = 42;
  const row* crows = rows;
  cxx14::move_iterator<const row*> cit(crows);
  const row& cr = *cit; (void)cr;
  return rows[0][0] == 42 ? 0 : 1;
}
EOF
g++ -std=c++98 -I /home/wpx/桌面/tmp/cxx14-111-base/include /tmp/it112_ba_arr.cpp 2>&1 | grep -c error:   # 1.1.1：8
g++ -std=c++98 -I <1.1.2 worktree>/include /tmp/it112_ba_arr.cpp -o /tmp/ba && /tmp/ba   # 编译并运行通过

# C++14 std 对照（reference = int(&&)[3]）
cat > /tmp/it112_ba_std.cpp <<'EOF'
#include <iterator>
typedef int row[3];
int main(){ row rows[2]={{1,2,3},{4,5,6}}; std::move_iterator<row*> it(rows);
  auto&& r=*it; (void)r; auto&& r1=it[1]; (void)r1; return 0; }
EOF
g++ -std=c++14 /tmp/it112_ba_std.cpp -o /tmp/ba_std && /tmp/ba_std   # 通过
```
