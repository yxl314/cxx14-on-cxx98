# 1.1.1 iterator：const-volatile-mutable 属性审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.1 第一轮（const-volatile-mutable） |
| 模块 | iterator（单公开头 `include/cxx14/iterator/iterator.hpp`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-111-worktrees/iter-memory` / `ver111/iter-memory` |
| 基线 | `11c465f3`（cxx14_on_cxx98 1.1.0） |
| 对照参考 | vendored GCC 6.4 libstdc++：`bits/stl_iterator.h`、`bits/stl_iterator_base_types.h`、`bits/stl_iterator_base_funcs.h`、`bits/stream_iterator.h`、`bits/streambuf_iterator.h`、`bits/range_access.h` |
| 审计维度 | const 对象 / const_iterator 可用性、const 成员函数、返回引用与 const 传播、代理引用、cv 限定、explicit/default/delete、noexcept/constexpr、访问控制、ref 限定、trivial/聚合 |
| 结论 | **P0 × 1 类（已修复）**；P1 = 0；P2 = 4 项文档化边界/全局约定（未改） |
| 测试 | 新增 `tests/unit/iterator/const_qualifier_test.cpp`（5 TEST）；更新 `move_iterator_test.cpp` #22 锁定 |
| 结果 | iterator 单元 11/11、负向 7/7、全量单元+集成+回归+std14 **248/248**、静态门禁全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法用法在 cxx14 直接不可用（**const 对象或 const_iterator 不可用一律 P0**）、或可编译但语义/const 传播错误。
  - **P1**：属性差异影响重载参与、异常规格、const 正确性等可观察行为，但存在明确 C++98 词法替代或影响面受限。
  - **P2**：文档化边界、诊断差异、C++98 不可诚实表达的能力、或正向增强。
- **对照方式**：同一组表达式分别以
  - cxx14 目标档：`g++ -std=c++98 -I include`（库的目标语言档）；
  - GCC 6.4 参考档：`g++ -std=c++14 -nostdinc++ -I third_party/gcc-6.4/include/c++/6 -I third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6`。
  逐项比对 `reference`/`pointer` 类型、const 成员可调用性、解引用/下标是否实例化成功、代理写穿透、cv 偏特化映射。
- 宿主 std 容器（`std::vector`、`std::vector<movable>::const_iterator`）作为真实 const_iterator 来源（与既有测试夹具一致）。

## 2. 审计矩阵

> 等级列：**P0** = 已修复缺陷；**A** = 与 C++14/参考实现一致；**B** = 文档化边界；**P2** = 边界/约定；**N/A** = 该维度不适用。

| # | 维度 | API / 位置 | C++14（GCC 6.4 参考） | cxx14 1.1.0 现状 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | const 对象 → const 成员 | `reverse_iterator::*`（`operator*`/`->`/`[]`/`base`/比较/差） | const 对象可调用；`operator*` 返回 `reference`（不把元素解 const） | 一致 | A | `ConstQualifier.ConstObjectConstMembers`（`const reverse_iterator` 写穿透 `values[2]=42`） |
| 2 | const 对象 → const 成员 | `move_iterator::*` | const 对象可调用；类元素仍可被 `tag<T>` 搬空 | 一致 | A | `ConstQualifier.ConstObjectConstMembers`（`const move_iterator<movable*>` 消费后源为 -1） |
| 3 | const 对象 → const 成员 | `istream_iterator` / `istreambuf_iterator` / `ostreambuf_iterator` | `operator*`/`->`、`equal`、`failed` 均 const | 一致 | A | 同测试三处 const 流迭代器对象 |
| 4 | const_iterator 适配 | `reverse_iterator<const_iterator>` | `reference=const T&`、`pointer=const T*`，可解引用/`->`/`[]` | 一致 | A | `ConstQualifier.ReverseIteratorConstIterator` |
| 5 | const_iterator 适配 | `move_iterator<const_iterator>`、`move_iterator<const T*>`（类元素） | `reference=const T&&`，解引用/下标合法（消费只能拷贝） | **`reference=tag<T>`（丢掉 const）→ `operator*`/`operator[]` 硬错误** | **P0（已修复）** | §3；P0 探针对 1.1.0 基线报 `discards qualifiers` |
| 6 | volatile 类引用 | `move_iterator<volatile T*>`（类元素） | `reference=volatile T&&`，表达式可形成 | 同族：`tag<T>` 绑 `volatile T&` 硬错误 | **P0（同族，已修复）** | `ConstQualifier.MoveIteratorConstClassReferences`（解引用/下标地址可形成） |
| 7 | cv 非类引用 | `move_iterator<const int*>` / `volatile int*` | `const int&&` / `volatile int&&` | 值映射 `int`（move 即拷贝），可解引用 | B（行为等价） | `move_iterator_test.cpp` 保留 `reference=int` 断言 |
| 8 | 代理引用 const 传播 | `move_iterator<proxy_iterator>` | `reference` 非引用时原样保留代理（C++14 conditional 非引用分支） | 原样保留、写穿透 | A（B 载体） | `ConstQualifier.ProxyReferenceConstPropagation` |
| 9 | 代理引用 const 传播 | `reverse_iterator<proxy_iterator>` | `reference` 至少底层 traits 原样；`operator*` 代理写穿透 | 原样保留、写穿透 | A | 同测试（`*reverse_first = 9` 写穿） |
| 10 | 代理 `operator->` | `reverse_iterator<proxy>::operator->` | C++14 `&(operator*())` 对代理 prvalue 本就不合法 | 同（`addressof` 同样拒绝 prvalue） | B | 既有负向 `neg_reverse_iterator_proxy_arrow.cpp` PASS |
| 11 | cv 偏特化 | `iterator_traits<const T*>` / `<volatile T*>` / `<const volatile T*>` | value_type 去 value 层 const、pointer/reference 保留 cv | 一致 | A | `ConstQualifier.IteratorTraitsConstVolatile` |
| 12 | const_iterator traits | `iterator_traits<vector<T>::const_iterator>` | 五件套原样转发（reference=const T&） | 一致 | A | 同测试 |
| 13 | const 成员集合 | `reverse_iterator` / `move_iterator` / 流迭代器 | C++14 声明为 const 的成员全部 const | 逐条一致（无非 const 缺失） | A | 源码逐条对照 + 测试 1–3 |
| 14 | ref 限定 `&`/`&&` | 全部迭代器类 | C++14 迭代器类**无** ref-qualified 成员 | 无 | N/A | 源码对照 |
| 15 | 访问控制 | `current`/`_M_current`/`container`/`iter` protected；流迭代器成员 private | protected/private 口径一致 | 一致 | A | 源码对照（子类/外部访问口径） |
| 16 | delete / private 拷贝 / move-only | 迭代器适配器 | C++14 适配器均可拷贝、无 deleted 特殊成员 | 一致（隐式拷贝/赋值） | A | 既有 `move_iterator_test`/`reverse_iterator_test` 构造/拷贝用例 |
| 17 | explicit | `reverse_iterator(iter)`、`move_iterator(iter)`、`back/front_insert_iterator(cont)` | explicit；`insert_iterator`、流迭代器非 explicit | 一致 | A | 源码对照 |
| 18 | safe-bool | 迭代器类 | 无 `operator bool` / 无 safe-bool 需求 | 无 | N/A | 源码对照 |
| 19 | noexcept | 流迭代器构造、`ostreambuf_iterator::failed` | GCC 6.4 `_GLIBCXX_USE_NOEXCEPT` | 缺 noexcept | P2 | 见 §5-1 |
| 20 | constexpr | `cbegin/cend`、`begin/end(array)`、`istream_iterator()`、`istreambuf_iterator()` | GCC 6.4 constexpr（`_GLIBCXX14_CONSTEXPR`） | 缺 constexpr | P2 | 见 §5-2 |
| 21 | 聚合 / trivial | iterator tags | 空标记类型：trivial/standard-layout/可拷贝 | 一致 | A | 既有 `traits_test` 标签用例 |
| 22 | `iterator_traits` SFINAE（DR2408） | 缺成员迭代器 | SFINAE-friendly（无成员） | 实例化硬错误（1.1.0 即如此） | P2（B/P4） | 既有负向 `neg_iterator_traits_missing_typedef.cpp` PASS；非 const 维度，本轮未改 |

## 3. P0 详情与修复

### 3.1 现象（1.1.0）

`cxx14::move_iterator` 包装**返回 const/volatile 类引用的迭代器**时，解引用与下标无法实例化：

- `move_iterator<const T*>`、`move_iterator<const_iterator>`（`const_iterator::reference = const T&`）；
- 同族：`move_iterator<volatile T*>`、`const volatile T*`。

1.1.0 基线编译错误（`g++ -std=c++98 -I <1.1.0>/include`，探针 `p0_probe.cpp`）：

```
iterator.hpp:1214:16: error: binding reference of type
  'cxx14::tag<movable>::_M_value_type&' {aka 'movable&'} to 'const movable'
  discards qualifiers          # operator*
iterator.hpp:1278:49: error: ... to 'const movable' discards qualifiers   # operator[]
```

### 3.2 根因

`detail::iterator::__move_iterator_ref_of` 对「引用形态的 base_ref」一律：

```
remove_cv<remove_reference<base_ref>::type> → 类 ? tag<T> : T
```

`const_iterator` 的 `reference = const T&` 被去掉 const 后映射为 `tag<T>`；而 `tag<T>` 的构造函数要求 `T&`，`const T&` 无法绑定 → `static_cast<reference>(*_M_current)` 在 `operator*`/`operator[]` 实例化时硬错误。

C++14 的对应返回类型是 `const T&&`（`conditional<is_reference<base_ref>, remove_reference<base_ref>::type&&, base_ref>`），表达式合法，消费端因源为 const 只能拷贝。

### 3.3 修复（1.1.1）

在 `include/cxx14/iterator/iterator.hpp` 的 `__move_iterator_ref_of` 增加「cv 限定类引用」分支：

- `base_ref = const T&` / `volatile T&` / `const volatile T&` 且 `T` 为类 → **原样保留 base_ref**（`const T&` 等）；
- `base_ref` 非引用（代理，如 `_Bit_reference`）→ 原样保留（不变）；
- 其它引用 → 原 `remove_cv` 后 类→`tag<T>` / 非类→`T` 映射（不变）。

新增判定 `__move_iterator_cv_class`（`is_const || is_volatile` 且 `is_class<remove_cv<T>>`）。位置：`iterator.hpp:106-153`（`__move_iterator_cv_class`、`__move_iterator_ref_of` 三偏特化）。

### 3.4 语义

- `const_iterator` / `const 类指针`：**可解引用、可下标**；`reference = const T&`；消费 `T x = *it` 走拷贝，源对象不被搬空 —— 与 C++14 `const T&&` 只能拷贝一致。
- `volatile 类指针`：`reference = volatile T&`，**表达式可形成**（解引用/下标可实例化）；不可被普通拷贝消费，与 C++14 `volatile T&&` 一致；不会静默搬空 volatile 对象。
- 非 const 类引用：仍是 `tag<T>` 移动载体，搬空语义**不变**。
- 非类 const 引用：仍是 `T` 值映射（`const int*` → `reference=int`），**不变**。
- 代理引用：仍是原样保留，**不变**。

修复只改变了 1.1.0 下「本就不可用」的 cv 类引用形态的 `reference`，其余映射零改动，无行为回归。

## 4. 测试与门禁

### 4.1 新增/更新测试

| 文件 | 内容 |
|---|---|
| `tests/unit/iterator/const_qualifier_test.cpp`（新增，242 行 / 5 TEST） | ① `ConstObjectConstMembers`：const `reverse_iterator`/`move_iterator`/三种流迭代器对象调用 const 成员、const 对象写穿透与 `tag<T>` 搬空；② `MoveIteratorConstClassReferences`：**P0 回归**（const 类指针、`std::vector<T>::const_iterator`、volatile 类指针的 reference/解引用/下标/拷贝不搬空）；③ `ReverseIteratorConstIterator`：const_iterator 适配、跨 const 构造、const 比较/差；④ `ProxyReferenceConstPropagation`：move/reverse 代理 reference 原样保留 + 写穿透；⑤ `IteratorTraitsConstVolatile`：`const/volatile/const volatile T*` 与 const_iterator 五件套 |
| `tests/unit/iterator/move_iterator_test.cpp`（更新） | 原 #22「const 类指针 reference = tag<T>（解引用不承诺）」锁定改为「reference = `const T&`，const_iterator 可解引用、消费走拷贝」；非 const/非类映射断言保留 |

### 4.2 命令与结果（串行测试，构建 `-j4`）

```sh
# 构建（桌面 tmp，桌面 worktree）
cmake -S . -B /home/wpx/桌面/tmp/iter-memory-build -G Ninja -DCMAKE_BUILD_TYPE=Release
cd /home/wpx/桌面/tmp/iter-memory-build
ninja -j4                                   # 509/509 通过
ctest                                       # 100% tests passed, 0 failed out of 248
ctest -R unit_iterator                      # 11/11 通过
```

| 项 | 结果 |
|---|---|
| iterator 单元 | 11/11 PASS（含新增 5 TEST） |
| 全量（unit/integration/regression/std14） | **248/248 PASS** |
| iterator 负向 | 7/7 PASS（`tools/run_negative_tests.py --repo . --module iterator`） |
| `tools/test_purity.py --module iterator --gate` | 8 项 FAIL 0 |
| `tools/check_contract_refs.py --module iterator` | 5 项 FAIL 0 |
| `tools/check_test_includes.py --repo .` | PASS（0 细粒度/detail include） |
| `tools/check_license_headers.py --repo .` | total=759 bad=0 |

### 4.3 P0 修复前后对照（同一探针）

| 档 | 结果 |
|---|---|
| `g++ -std=c++98 -I <1.1.0>/include`（基线 `11c465f3`） | **编译失败**：`binding reference ... to 'const movable' discards qualifiers`（`operator*` 与 `operator[]` 两处） |
| `g++ -std=c++98 -I <ver111/iter-memory>/include` | 编译通过、运行 OK |
| `g++ -std=c++14 -I <ver111/iter-memory>/include` | 编译通过、运行 OK（头文件双档自足性未受影响） |

## 5. 剩余差异（P1 / P2）

- **P1：0 项**。本轮 const/volatile/const 成员/代理 const 传播维度未发现仍影响 C++14 合法用法的 P1 级差异。
- **P2-1（noexcept）**：GCC 6.4 的 `istreambuf_iterator` 构造/`equal` 相关、`ostreambuf_iterator` 构造与 `failed()` 带 `_GLIBCXX_USE_NOEXCEPT`；cxx14 全部未声明。C++98 可用 `throw()` 表达，但本库统一约定「公开面不声明异常规格」（同类偏差存在于其他模块），本轮未改。
- **P2-2（constexpr）**：GCC 6.4 `cbegin/cend`、数组 `begin/end`、`istream_iterator()`、`istreambuf_iterator()` 为 constexpr；C++98 无法表达，属已知全局边界。
- **P2-3（iterator_traits DR2408）**：缺成员迭代器在 cxx14 为硬错误（C++14 SFINAE-friendly），1.1.0 即文档化 B/P4 边界并由负向用例锁定；非 const 维度，本轮未改。
- **P2-4（代理 `operator->`）**：`reverse_iterator` 对「代理 prvalue + 自定义 `operator->`」在 C++14 参考实现同样 ill-formed；由负向用例锁定，非缺陷。
- **文档同步（下一轮）**：`docs/test-contract/iterator.md` #22 的文字仍描述旧「reference=tag<T>、解引用不承诺」边界；本轮写范围限于本模块源码 + 测试 + 本报告，未修改契约文档，建议下一轮契约修订时同步为「cv 类引用保留 cv 形态（const T&/volatile T&），消费端拷贝降级」。

## 6. 复现

```sh
# P0 前后对照（任意外部目录）
cat > /tmp/p0_probe.cpp <<'EOF'
#include <cxx14/iterator/iterator.hpp>
#include <cxx14/move/move.hpp>
#include <vector>
struct movable { movable():value(0){} movable(const movable&o):value(o.value){} int value; };
int main(){
  movable values[2];
  cxx14::move_iterator<const movable*> first(values);
  (void)*first; (void)first[0];
  std::vector<movable> v(2);
  cxx14::move_iterator<std::vector<movable>::const_iterator> ci(v.begin());
  (void)*ci;
  return 0;
}
EOF
g++ -std=c++98 -I <1.1.0>/include            /tmp/p0_probe.cpp -o /tmp/p0b   # 1.1.0：编译失败
g++ -std=c++98 -I <ver111/iter-memory>/include /tmp/p0_probe.cpp -o /tmp/p0a  # 1.1.1：编译通过
```

## 7. 变更清单

| 文件 | 变更 |
|---|---|
| `include/cxx14/iterator/iterator.hpp` | `__move_iterator_ref_of` 增加 cv 类引用保留分支（新增 `__move_iterator_cv_class`）；文件头 B 类边界注释同步 |
| `tests/unit/iterator/const_qualifier_test.cpp` | 新增（5 TEST，const/volatile/const_iterator/代理 const 传播） |
| `tests/unit/iterator/move_iterator_test.cpp` | #22 锁定更新为 `const T&` 且可解引用/拷贝消费 |
| `docs/验证/1.1.1/iterator.md` | 本报告 |
