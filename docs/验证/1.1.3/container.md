# 1.1.3 container：特殊成员 / =default / trivial / 访问控制 / move-only 审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.3 第一轮（特殊成员 `=delete`/private 未定义/`=default`/拷贝移动析构/trivial/访问控制/move-only） |
| 模块 | container（公开头 17 个：聚合头 `container.hpp` + 14 容器 + 3 适配器；支撑层 `include/cxx14/detail/container/**`） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-113-worktrees/container` / `ver113/container`（基于 1.1.2 集成 `53e99d18` 新建 worktree） |
| 对照参考 | vendored GCC 6.4 libstdc++（`-nostdinc++` 双编译，列 `std64`）；C++14 [container.requirements]/[array]/[vector.bool]/[unord]/[stack.defn] 等；宿主 C++14 标准库作辅助 oracle |
| 审计维度 | `=delete` / private 未定义 / `=default` / 拷贝·移动·析构特殊成员 / trivial 与 standard-layout / 访问控制（public·protected·private）/ move-only 元素 |
| 结论 | **P0 = 2 类（已修复）**：① `vector<bool>::reference`（`_Bit_reference`）拷贝构造非平凡（std=1 / cxx14=0）；② 容器 `allocator_type`（`allocator`/`new_allocator`/`__allocator_base`）拷贝赋值非平凡（std=1 / cxx14=0）。修复后 `std64` vs `cxx14` 的特殊成员 trait 矩阵仅余 2 类实现定义布局/平凡性差异（§5，P1 登记，不修）。**P0 修复后无 const/访问控制/move-only 缺陷**；`=delete` 在容器公开面 0 处（与 C++14 一致）。 |
| 源码改动 | `include/cxx14/container/vector.hpp`（`_Bit_reference` 拷贝构造 `= default`/隐式）；`include/cxx14/detail/container/allocator.hpp`（3 处 `operator=` 改 `= default`/隐式）。均按 `CXX14_TT_CXX11` 条件分档，C++98 目标档与 C++11+ 语言模式都保持平凡且 0 告警。 |
| 测试 | 新增 `tests/unit/container/special_members_test.cpp`（6 TEST）；新增负向用例 4 个 |
| 结果 | container 单元 **34/34 PASS**（新增 TU 6/6）；全量 ctest **288/288 PASS**；container 负向 **31/31 PASS**（新增 4/4）；purity 8/8、契约 6/6、include 粒度/license/layer/layout 全绿；新 TU 与改动头在 g++4.8/15、clang++ `-std=c++98 -Wall -Wextra -Werror` 与 `-std=c++14 -Wdeprecated-copy` 下 0 告警 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：公共类型的特殊成员/平凡性/访问控制与 C++14 参考矛盾且可修（如本应平凡的拷贝构造/赋值被用户定义成非平凡；`=delete` 失效；move-only 变可拷贝；私有/保护成员被公开）。
  - **P1**：实现定义的类型属性差异（布局/平凡性依赖 GCC 内部结构），或跨模块近似边界；登记不改（不伪造非平凡/非标准布局）。
  - **P2**：文档化边界、诊断差异、测试/契约缺口。
  - **A / B / N/A**：A = 与 C++14/GCC 6.4 一致；B = 既有 C++98 载体边界；N/A = C++14 公开面无此属性。
- **对照方式（四轨）**
  1. **特殊成员 trait 矩阵**：33 个公开类型（17 容器/适配器 + 11 迭代器 + 2 代理 + 嵌套类型） × 15 个 trait（copy/move ctor/assign、trivial 族、dtor、standard-layout、empty、polymorphic），`std64` vs `cxx14`（C++14 语言模式，精确内建）逐行 diff；
  2. **扩展矩阵**：嵌套公开类型（`value_type/allocator_type/key_compare/value_compare/hasher/key_equal/container_type`）、`array<T,0>`、`array<const T,N>`、`array<NoAssign,N>`、`array<PrivCopy,N>`、move-only 元素容器；
  3. **访问控制矩阵**：29 个编译探针（外部访问实现成员、派生类访问 protected 成员、公开嵌套类型/构造可访问性），`std64` vs `cxx14` 三档；
  4. **C++98 目标档与 C++14 模式**：`g++-4.8` / `g++-15` / `clang++` `-std=c++98`；以及 `-std=c++14 -Wdeprecated-copy(-with-user-provided-copy)` 告警面回归。
- **探针位置**（桌面 tmp，只读审计资产，不入库）：
  - `/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.3-container/`
    - `traits_probe.cpp` / `traits_probe2.cpp` / `mo_probe.cpp` / `assert_probe.cpp`
    - `access_probe.py` + `access_results.json`
    - `tp_std64.txt`、`tp_cxx14.txt`（修复前）、`tp_cxx14b.txt`、`tp_cxxc.txt`（修复后）、`tp2_*.txt`、`mo_*.txt`
    - `diff_before_fix.txt`（14 行）、`diff_after_fix.txt`（10 行）

## 2. 结论摘要

| 级别 | 数量 | 结论 |
|---|---|---|
| **P0** | **2 类（已修复）** | ① `_Bit_reference` 拷贝构造非平凡；② `allocator_type` 拷贝赋值非平凡（详见 §4）。修复后 `std64` 对拍只剩 2 类实现定义差异（§5） |
| P1 | 3 类（登记） | ① `list<T>` `is_standard_layout`：std64=0 / cxx14=1（GCC 内部继承链 vs 移植版更简布局，实现定义）；② 无序容器 `local_iterator`/`const_local_iterator` 平凡性：std64 非平凡 / cxx14 平凡（GCC 内部 `_Local_iterator` 继承链，实现定义；cxx14 更平凡，不伪造非平凡）；③ C++98 目标档 `is_copy_constructible/is_copy_assignable` 对 `array<不可拷贝/不可赋值元素,N>` 假阳性（type_traits 模块 `__is_constructible` C++98 近似边界；C++14 模式与 std 一致） |
| P2 | 1 | 特殊成员/trivial/访问控制/move-only 专项测试缺口（既有测试无 `_Bit_reference` 平凡性、allocator_type 平凡性、protected 访问、move-only 拷贝拒绝的成组锁定）→ **本轮补**（§6） |
| B 边界（保持） | 4 类 | ① tag 移动载体（C++14 `C&&` → `C(const tag<C>&)`，1.1.2 已审计）；② `array` 保聚合 → 无隐式逐元素移动构造载体（1.1.2 B）；③ C++98 档「移动即拷贝」trait 约定（A4/B10 既有）；④ 容器实现成员（`_M_impl`/`_M_t`/`_M_h`/`c`）名称与 GCC 不同但访问级别一致（protected/private） |
| N/A | 3 类 | 容器公开面 `=delete` 成员（C++14 容器无 deleted 公开成员）；`mutable`；类级 `final` |

## 3. 审计矩阵

> 等级：**A** = 与 C++14/GCC 6.4 一致；**P0** = 本轮修复；**P1** = 登记；**B** = 既有载体边界；**N/A** = C++14 面无此属性。

### 3.1 `=delete` / private 未定义 / 访问控制

| # | 维度 | C++14/GCC 6.4 事实 | cxx14 现状 | 等级 | 证据 |
|---|---|---|---|---|---|
| 1 | 容器公开面 `= delete` 成员 | C++14 容器**没有** deleted 公开成员（全部可拷贝；拷贝构造均声明存在） | `grep -rn "= *delete" include/cxx14/container/*.hpp` = **0**（仅注释）；`include/cxx14/detail/container/**` 仅 `allocated_ptr`（内部类型，私有未定义拷贝赋值，GCC 原文 `= delete`） | A | 源码扫描（§9） |
| 2 | private 未定义封印拷贝的公开类型 | 容器/适配器/代理均无（`vector<bool>::reference`、迭代器均可拷贝） | 公开容器头 12 个 `private:` 段均不声明公开类的拷贝/赋值封印（仅内部 helper/未使用 typedef） | A | `grep private:` + 上下文审查；trait 矩阵（§3.2） |
| 3 | 外部访问实现成员 | `v._M_impl`、`v._M_impl._M_start`、`v._M_allocate(...)`、`l._M_impl`、`m._M_t`、`s._M_t`、`um._M_h`、`stack::c`、`queue::c` 均不可访问（protected/private） | 全部 REJECT，与 std64 一致 | A | `access_probe.py` 29 case（`outside_*` 全部 REJECT 对齐） |
| 4 | 派生类访问 protected 实现成员 | `vector/list/deque/map/set/unordered_map` 的 `_M_impl`/`_M_t`/`_M_h`、`_M_allocate`、`_M_get_*allocator`、适配器 `c` 在派生类中可访问 | 全部 ACCEPT，与 std64 一致 | A | `access_probe.py` `derived_*` 9 case |
| 5 | 公开嵌套类型/构造可访问性 | `vector<int>::reference`、`vector<bool>::reference` 默认/双参构造、`array::_M_elems`（聚合成员）、容器拷贝构造/赋值可用 | 全部 ACCEPT，与 std64 一致 | A | `access_probe.py` `public_*`/`*_copy_*` 5 case |
| 6 | 私有/保护辅助类型名不可命名 | `vector<int>::_Base`、`_Tp_alloc_type` 等内部 typedef 外部不可访问 | 全部 REJECT，与 std64 一致 | A | `access_probe.py` `outside_vector_Base_type` / `outside_vector_Tp_alloc_type` |

### 3.2 `=default` / 拷贝·移动·析构 / triviality（33 类型 × 15 trait 对拍）

`std64` = vendored GCC 6.4 `<c++/6>` + `-nostdinc++`；`cxx14` = 本库 `-std=c++14`（精确内建）。
修复前 diff 14 行 / 修复后 diff 10 行（`diff_before_fix.txt` / `diff_after_fix.txt`）。

| # | 类型/成员 | 修复前 std64 vs cxx14 | 修复后 | 等级 | 证据 |
|---|---|---|---|---|---|
| 7 | `vector<bool>::reference`（`_Bit_reference`）拷贝构造 | `tcc/tmc`：std=1 / cxx14=**0**（用户提供 `_Bit_reference(const _Bit_reference&) throw()`） | **1/1 对齐**（C++11+ `= default`、C++98 隐式） | **P0→A** | `diff_before_fix.txt` 第 19 行；`diff_after_fix.txt` 无此行；§4.1 |
| 8 | `_Bit_reference` 拷贝赋值/析构/trivially-copyable | `tca=0, td=1, tc=0` 两侧一致（拷贝赋值用户提供、按位代理） | 一致 | A | `tp_std64.txt`/`tp_cxxc.txt` 第 19 行 |
| 9 | `C::allocator_type`（`allocator` / `new_allocator` / `__allocator_base`）拷贝赋值 | `tca/tma`：std=1 / cxx14=**0**（用户提供 `operator=`；1.0.8 为消 deprecated-copy 告警） | **1/1 对齐**（C++11+ `= default`、C++98 隐式） | **P0→A** | `traits_probe2.cpp` 第 3/8 行；§4.2 |
| 10 | `allocator_type` 拷贝构造/析构/empty | `tcc=0, td=0, emp=1` 两侧一致（用户提供拷贝构造/析构，空分配器） | 一致 | A | `tp2_std64.txt`/`tp2_cxxb.txt` |
| 11 | `allocator<void>` | 平凡、空、standard-layout（tc=1, triv=1, emp=1） | 一致 | A | `/tmp` `av.cpp` 对拍（std64 与 cxx14 逐值相同） |
| 12 | 17 容器/适配器：拷贝构造/拷贝赋值/移动入口/析构可用性 | 全部 `cc=ca=mc=ma=1` | 一致 | A | `traits_probe.cpp` 1–13 行；`ContainerSpecialMembersAvailable`（运行期拷贝/赋值/析构） |
| 13 | 17 容器/适配器：`tc=0, td=0, triv=0`（用户提供析构/拷贝 → 非平凡） | 一致 | 一致 | A | 同上 |
| 14 | `array<int,3>` / `array<int,0>` | `triv=1, tc=1, tcc=1, tca=1, td=1, sl=1` | 一致；聚合初始化 `{{1,2,3}}` 可用 | A | `traits_probe2.cpp` 12–13 行；`ArrayAggregateAndTriviality` |
| 15 | `array<const int,2>` 拷贝赋值 | `ca=0, tca=0`（C++14 模式） | 一致 | A | `traits_probe2.cpp` 14 行 |
| 16 | `array<NoAssign,2>` 拷贝赋值 | `ca=0`（C++14 模式） | 一致 | A | `traits_probe2.cpp` 15 行 |
| 17 | 嵌套公开类型：`key_compare/value_compare/hasher/key_equal/container_type/value_type` | 全部一致（如 `value_compare`：`tc=1, triv=0`；`key_compare`：`triv=1`） | 一致 | A | `traits_probe2.cpp` 4–10 行 |
| 18 | `list<T>` `is_standard_layout` | std64=**0** / cxx14=**1** | 保持（P1 登记） | **P1** | `diff_after_fix.txt` 第 4 行；§5.1 |
| 19 | 无序容器 `local_iterator` / `const_local_iterator` triviality | std64 全 0 / cxx14 全 1 | 保持（P1 登记） | **P1** | `diff_after_fix.txt` 第 25–26 行；§5.2 |
| 20 | 迭代器/反向迭代器 triviality（`vector/deque/list/map/unordered` 的 iterator、const_iterator、reverse_iterator、`vector<bool>` 的 `_Bit_iterator`/`_Bit_const_iterator`） | 全部一致（如 `vector<int>::iterator`：`tc=1`；`reverse_iterator`：`tc=0`；`vector<bool>::iterator`：`tc=1`） | 一致 | A | `traits_probe.cpp` 14–24、27–28 行 |
| 21 | C++98 目标档「移动即拷贝」trait | `mc/ma` = `cc/ca`（A4/B10 既有约定） | 一致 | B（既有） | `assert_probe.cpp`（C++98 档 mc=ma=1） |
| 22 | `= default` 使用面 | 修复前公开容器头无 `= default`（C++98 纯写法）；修复后仅 2 处**条件** `= default`（`CXX14_TT_CXX11` 时） | 2 处条件默认化；C++98 档不出现 `= default` 语法 | A | 源码 diff；`grep` |

### 3.3 move-only 元素与拷贝拒绝

| # | 场景 | C++14/GCC 6.4 | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 23 | `vector<PrivCopy>` 拷贝构造 trait | `cc=1`（拷贝构造声明存在，非 deleted；实例化元素拷贝才失败） | `cc=1` 一致（C++14 与 C++98 档） | A | `mo_probe.cpp` `vector<PrivCopy>` 行；`MoveOnlyElementContainerTraits` |
| 24 | `list<PrivCopy>` 拷贝构造 trait | `cc=1` | 一致 | A | 同上 |
| 25 | `vector<PrivCopy>` / `list<PrivCopy>` 实际拷贝 | 元素不可拷贝 → 编译失败（私有/删除拷贝构造） | 编译失败（元素私有拷贝构造） | A | 负向 `neg_container_move_only_element_copy.cpp` |
| 26 | `array<PrivCopy,2>` 实际拷贝 | 编译失败（隐式拷贝构造 defined as deleted） | 编译失败（元素私有拷贝构造；C++98 档错误形态为 private 而非 deleted） | A（诊断形态 B） | 负向 `neg_container_array_move_only_copy.cpp` |
| 27 | `array<PrivCopy,2>` 拷贝 trait（C++14 模式） | `cc=0, ca=0` | `cc=0, ca=0` 一致 | A | `mo_probe.cpp`（C++14 模式） |
| 28 | `array<PrivCopy,2>` 拷贝 trait（C++98 目标档） | 期望 `cc=0, ca=0` | **`cc=1, ca=1`（假阳性）** | **P1**（type_traits 近似，§5.3） | `mo_probe.cpp` `cxx14 C++98` 列 |
| 29 | `vector<PrivCopy>` 可正常构造/析构 | 可用 | 可用（`vector<PrivCopy> v(2)`） | A | `MoveOnlyElementContainerTraits` |
| 30 | `array` 移动构造（move-only 元素） | 隐式逐元素移动可用 | 无 tag 移动构造载体（保聚合性，1.1.2 B 登记） | B（既有） | 1.1.2 报告 §3.3/§5 B2 |

### 3.4 访问控制专项（29 case，`std64` vs cxx14 三档 0 偏离）

| # | 类别 | case 数 | 结果 | 证据 |
|---|---|---|---|---|
| 31 | 外部访问实现成员/类型（`_M_impl`/`_M_impl._M_start`/`_M_allocate`/`_M_get_*allocator`/`_Base`/`_Tp_alloc_type`/`_M_t`/`_M_h`/`c`） | 13 | 两侧全部 REJECT | `access_results.json` |
| 32 | 派生类访问 protected（vector/list/deque/map/set/unordered_map 的 `_M_impl`/`_M_t`/`_M_h`/`_M_allocate`/`_M_get_Node_allocator`；stack/queue 的 `c`） | 9 | 两侧全部 ACCEPT | 同上 |
| 33 | 公开嵌套类型/代理构造/拷贝赋值（`vector<int>::reference`、`vector<bool>::reference` 默认与双参构造、`array::_M_elems`、stack/queue 拷贝） | 7 | 两侧全部 ACCEPT | 同上 |

## 4. P0 修复详情

### 4.1 P0-1：`vector<bool>::reference`（`_Bit_reference`）拷贝构造平凡化

- **差异**：`std64` `is_trivially_copy_constructible<std::vector<bool>::reference>` = **1**、
  `is_trivially_move_constructible` = 1；修复前 cxx14 = **0 / 0**。
- **根因**：`_Bit_reference` 有用户提供的拷贝赋值，C++11 起隐式拷贝构造被弃用；
  1.0.x 为消除 clang `-Wdeprecated-copy-with-user-provided-copy` 显式写了
  `_Bit_reference(const _Bit_reference&) throw() { ... }` → 拷贝构造非平凡。
- **修复**（`include/cxx14/container/vector.hpp`）：

```cpp
#if CXX14_TT_CXX11
    // C++11+：= default 显式默认化（消 deprecated-copy 告警，且保持平凡）
    _Bit_reference(const _Bit_reference&) = default;
#endif
    // C++98：不声明 → 隐式成员逐位拷贝，天然平凡
```

- **效果**：C++98 目标档（g++-4.8 / g++-15 / clang++）`is_trivially_copy_constructible`
  由 `__has_trivial_copy`/`__is_trivially_constructible` 判 **1**；C++14 模式判 **1**；
  与 `std64` 完全一致。语义不变（仍拷贝位指针 + 掩码）；`-Wdeprecated-copy` 0 告警。
- **验证**：`ContainerSpecialMembers.VectorBoolReferenceTrivialCopy`；
  `diff_before_fix.txt` 第 19 行 → `diff_after_fix.txt` 无此行。

### 4.2 P0-2：容器 `allocator_type` 拷贝赋值平凡化

- **差异**：`std64` `is_trivially_copy_assignable<std::allocator<int>>` = **1**、
  `is_trivially_move_assignable` = 1；修复前 cxx14（`vector<int>::allocator_type`、
  `unordered_map<int,int>::allocator_type` 等全部容器） = **0 / 0**。
- **根因**：`new_allocator` / `__allocator_base` / `allocator` 三处 `operator=` 均为
  用户定义（1.0.8 BUG-108-B-CORE-01 为消 `-Werror=deprecated-copy` 而写），
  使无状态分配器的拷贝赋值非平凡；而 GCC 6.4 `std::allocator` 的拷贝赋值是隐式平凡。
- **修复**（`include/cxx14/detail/container/allocator.hpp`，3 处同型）：

```cpp
#if CXX14_TT_CXX11
      allocator& operator=(const allocator&) = default;
#endif
      // C++98：不声明 → 隐式逐成员赋值，天然平凡
```

- **效果**：`C::allocator_type` 的 `tca/tma` 在 C++98 目标档与 C++14 模式均为 **1**，
  与 `std64` 一致；拷贝构造/析构仍用户提供（`tcc=0, td=0`，与 std::allocator 一致）；
  `allocator<void>` 保持平凡（仅 typedef）；`cxx14::allocator`（memory 模块经 using
  转发同一实体）自动受益。`-Wdeprecated-copy` 0 告警。
- **验证**：`ContainerSpecialMembers.AllocatorTypeTrivialCopyAssignment`（17 容器）；
  `traits_probe2.cpp` 第 3/8 行修复前后 diff。

> **归属说明**：`detail/container/allocator.hpp` 是 container 模块的支撑层（`memory` 模块的
> `cxx14::allocator` 只是 `using ::cxx14::container::allocator;` 转发；1.1.1 memory 轮已注明
> 「实体在容器支撑层」）。本轮作为 container 模块内实现修复；不影响 memory 模块公开面签名。

## 5. P1 登记（本轮不修）

### 5.1 `list<T>` 的 `is_standard_layout`（P1，布局实现定义）

| 项 | 值 |
|---|---|
| `std64`（GCC 6.4） | `is_standard_layout<std::list<int>>` = **0**（`_List_base` 内部继承链/`_List_impl` 布局） |
| cxx14 | **1**（移植版 `list` 布局更简，满足标准布局规则） |
| 判定 | 容器布局属实现定义；C++14 标准不要求容器 standard-layout（libc++/MSVC 亦各不相同）；cxx14 为「更标准布局」而非功能缺陷。**不修**：无法在不克隆 GCC 内部继承结构的前提下对齐，且会改变布局/ABI。 |
| 证据 | `diff_after_fix.txt` 第 4 行；`traits_probe.cpp` 第 4 行 |

### 5.2 无序容器 `local_iterator` / `const_local_iterator` 平凡性（P1，实现定义）

| 项 | 值 |
|---|---|
| `std64`（GCC 6.4） | `tc=0, tcc=0, tmc=0, tca=0, tma=0, td=0`（`_Local_iterator` 经 `_Hash_code_storage`/`__aligned_buffer` 等内部继承链，非平凡可复制/析构） |
| cxx14 | `tc=1, tcc=1, tmc=1, tca=1, tma=1, td=1`（简单指针迭代器，平凡） |
| 判定 | 标准不约束迭代器 triviality；GCC 的非平凡性是其内部实现的副产品（libc++/MSVC 不一定同形）；cxx14 更平凡属正向差异。**不修**（不伪造非平凡）。 |
| 证据 | `diff_after_fix.txt` 第 25–26 行；`traits_probe.cpp` 第 25–26 行 |

### 5.3 C++98 目标档 `array<不可拷贝/不可赋值元素,N>` 的 `is_copy_*` 假阳性（P1，type_traits 近似）

| 项 | 值 |
|---|---|
| C++14 语言模式 / std64 | `array<PrivCopy,2>`：`cc=0, ca=0`；`array<PrivAssign,2>`：`ca=0` |
| cxx14 C++14 模式 | 一致（`cc=0, ca=0`） |
| cxx14 C++98 目标档 | `cc=1, ca=1`（假阳性）——`is_copy_constructible/is_copy_assignable` 在 C++98 档经 `__is_constructible`/近似探针判定，对「聚合成员不可拷贝/不可赋值」不敏感 |
| 判定 | **type_traits 模块**（task-66）近似边界，非容器缺陷；C++14 模式精确对齐；1.1.0 契约已登记 N1/N2 类假阳性。登记给 type_traits 轮决定是否在 C++98 档补聚合元素递归探针。 |
| 证据 | `mo_probe.cpp` 三列输出（`mo_std64.txt` / `mo_c14.txt` / `mo_c98.txt`） |

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 特殊成员/trivial/访问控制/move-only 专项测试缺口：既有容器测试无 `_Bit_reference` 平凡性、`allocator_type` 平凡性、protected 访问拒绝、move-only 元素拷贝拒绝的成组锁定 | **本轮修复**：新增 `tests/unit/container/special_members_test.cpp`（6 TEST）+ 4 个负向用例（§7） |
| P2-2 | 1.1.1 报告登记的「`vector<bool>::reference` 平凡拷贝构造」P1 待本族修复 | **本轮已修复**（§4.1） |
| P2-3 | `list` standard-layout / local_iterator triviality / C++98 array trait 近似未在契约中登记 | 写范围外（`docs/test-contract/`），记录于 §5 供后续契约修订 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/container/vector.hpp` | 修改 | `_Bit_reference` 拷贝构造：C++11+ `= default`、C++98 隐式（恢复平凡；消 deprecated-copy 告警） |
| `include/cxx14/detail/container/allocator.hpp` | 修改 | `new_allocator`/`__allocator_base`/`allocator` 的 `operator=`：C++11+ `= default`、C++98 隐式（恢复平凡拷贝赋值） |
| `tests/unit/container/special_members_test.cpp` | 新增 | 6 TEST：`_Bit_reference` 平凡拷贝 + 代理写穿；17 容器 `allocator_type` 平凡赋值；array 聚合/平凡；17 容器特殊成员可用性；公开嵌套类型；move-only 元素 trait |
| `tests/negative/container/neg_container_protected_impl_access.cpp` | 新增 | 外部访问 `vector::_M_impl` 必须失败（protected） |
| `tests/negative/container/neg_container_adapter_protected_c.cpp` | 新增 | 外部访问 `stack::c` 必须失败（protected） |
| `tests/negative/container/neg_container_move_only_element_copy.cpp` | 新增 | `vector<PrivCopy>` 拷贝必须失败（元素私有拷贝） |
| `tests/negative/container/neg_container_array_move_only_copy.cpp` | 新增 | `array<PrivCopy,2>` 拷贝必须失败 |
| `docs/验证/1.1.3/container.md` | 新增 | 本报告 |

## 8. 测试与门禁结果

构建目录：`/home/wpx/桌面/tmp/cxx14-113-container-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，`cmake --build . -j3`，测试串行）。

| 项 | 命令 | 结果 |
|---|---|---|
| container 单元 | `ctest -R unit_container --output-on-failure` | **34/34 PASS**（新增 TU 6/6） |
| 全量单元+集成+回归+std14 | `ctest` | **288/288 PASS** |
| container 负向 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --module container --jobs 4` | **31/31 PASS**（新增 4/4） |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module container --gate` | 8 项，FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module container` | 6 项，FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（939 条 cxx14 include，0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=807 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（158 头，违规 0，悬空 0） |
| 布局 | `python3 tools/check_layout.py --repo .` | PASS |
| 严格档（新 TU，g++-4.8/15、clang++ C++98 `-Wall -Wextra -Werror`） | `g++ -std=c++98 -Wall -Wextra -Werror -fsyntax-only …` | 0 告警（3 编译器） |
| C++14 告警面 | `g++/clang++ -std=c++14 -Wall -Wextra -Werror -Wdeprecated-copy(-with-user-provided-copy)` | 0 告警 |

## 9. 复现（关键探针）

```sh
P=/home/wpx/桌面/tmp/cxx14-probe-reports/probes/1.1.3-container
REPO=/home/wpx/桌面/tmp/cxx14-113-worktrees/container
G64=$REPO/third_party/gcc-6.4/include/c++/6
G64A=$REPO/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6

# 1) 特殊成员 trait 矩阵（33 类型 × 15 trait）：std64 vs cxx14
g++-15 -std=c++14 -w -nostdinc++ -I $G64 -I $G64A $P/traits_probe.cpp -o /tmp/tp_s && /tmp/tp_s > /tmp/tp_s.txt
g++-15 -std=c++14 -w -I $REPO/include -DCXX14_SIDE $P/traits_probe.cpp -o /tmp/tp_c && /tmp/tp_c > /tmp/tp_c.txt
diff /tmp/tp_s.txt /tmp/tp_c.txt       # 修复前：14 行差异（diff_before_fix.txt）；修复后：10 行（diff_after_fix.txt）

# 2) 扩展矩阵（嵌套类型/array 元素变体/move-only）
g++-15 -std=c++14 -w -nostdinc++ -I $G64 -I $G64A $P/traits_probe2.cpp -o /tmp/tp2_s && /tmp/tp2_s > /tmp/tp2_s.txt
g++-15 -std=c++14 -w -I $REPO/include -DCXX14_SIDE $P/traits_probe2.cpp -o /tmp/tp2_c && /tmp/tp2_c > /tmp/tp2_c.txt
diff /tmp/tp2_s.txt /tmp/tp2_c.txt     # 修复后仅 list 标准布局 1 行

# 3) 访问控制矩阵（29 case）
python3 $P/access_probe.py             # 0 偏离

# 4) C++98 目标档断言稳定性（g++4.8 / g++15 / clang++）
g++-4.8 -std=c++98 -w -I $REPO/include $P/assert_probe.cpp -o /tmp/ap48 && /tmp/ap48
g++-15  -std=c++98 -w -I $REPO/include $P/assert_probe.cpp -o /tmp/ap15 && /tmp/ap15
clang++ -std=c++98 -w -I $REPO/include $P/assert_probe.cpp -o /tmp/apc  && /tmp/apc

# 5) 负向（31 项）
python3 $REPO/tools/run_negative_tests.py --repo $REPO --cxx g++ --module container --jobs 4
```
