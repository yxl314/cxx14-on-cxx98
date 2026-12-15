# 1.0.3 core 模块 API 差异 A/B/C/D 深度分类

> 任务：task-3 / task-9 · 分支 `feat/103-class-core`（worktree `/home/wpx/桌面/tmp/cxx14-worktrees/103-class-core`，基线 `main@bec4d740`）。
> 范围：`algorithm`、`container`、`iterator`、`memory`、`tuple`、`utility`、`cstddef`、`cstdint`、`typeindex`。
> 输入：`docs/API分析/api-surface/diff/differences.csv`（4002 行，其中本范围 **1725** 行：全部 5 类 diff_type）、`diff/summary.md`、`extra-audit.md`、`docs/test-contract/<模块>.md`；必要时核对 `include/` 与 `third_party/gcc-6.4/` 参考头并做编译探测。
> 产物：`classification/core.csv`（逐行机器可读，1725 行，1:1 覆盖 differences.csv 的本范围全部行）与本文件。只改动 classification/ 下这两个文件。
> 生成日期：2026-12-15。

## 1. 执行摘要

- **覆盖**：本范围 differences.csv 共 **1725** 行，core.csv **1725** 行，无遗漏、无重复（逐行保留 `reference_declaration`/`target_declaration`，按重载组共用同一理由时仍逐行输出）。
- **分类合计**：A **696** / B **852** / C **98** / D **79**；A+B+C+D = **1725** == 分配差异行 **1725**（闭合自检见 §12）。
- **1.0.3 复核硬性口径（lead 要求）**：C++17 及更高标准设施、以及超出 C++14 参考面的超标准 API，**一律不得判 A/B**，只能在 C（C++98 不可模拟）或 D（废弃/政策不提供）中说明。本表据此把 `is_always_equal`、`new_allocator`、`cxx14::memory::`/`cxx14::container::` 组织名、B6 归一入口、`seq_at`/`integer_sequence` 载体名、`priority_queue::value_compare`、`_Bit_reference` 自由 swap、内部符号（`_Rb_tree`/`_Deque_iterator`/friend 优化重载/extern template）等全部改判 **D**；`get(array&&)` 右值重载由 B 改判 **C**。
- **可执行动作**：
  - **需 1.0.4 实现的 A 项：23 行 / 3 组**（容器 allocator-extended 构造 19、`uses_allocator<queue/stack/priority_queue>` 3、适配器 alloc 构造 kind 错位 1）；其余 A 行为“已等价提供/表示差异”，无需改源码。
  - **需 1.0.5 处理的 B 项：852 行**（变参→0~8 元、tag 移动载体、透明比较器 SFINAE、tuple/pair 右值 get、`array` 左值 get 配对等；边界已逐组写清，见 §5）。
  - **C（C++98 不可诚实模拟，不提供）：98 行**：initializer_list 为主（容器 56 / 算法 6 / 迭代器 2）、tuple allocator-extended 构造 29 + pair piecewise 1、memory `rebind_alloc` 2、`tuple_element_t` 1、**array 右值 `get(array&&)` 1**。
  - **D（废弃/C++17+/超标准/政策不提供）：79 行**：SD-6 特性宏 10、C++17 `is_always_equal` 4、内部符号/实现细节 17（`container` `_Rb_tree`+`_Deque_iterator`+friend 14、`iterator` friend 1、`memory` extern template 2）、内部名泄漏 4、废弃/移除 18（`std::iterator` 6、`raw_storage_iterator` 8、`random_shuffle` 2、临时缓冲 2）、超标准扩展名 26（`cxx14::memory::` 8、`cxx14::container::` 4、B6 3、`seq_at`/intseq 载体 7、`_Bit_reference` swap 3、`priority_queue::value_compare` 1）。
  - **target_only 需剔除/迁移：4 行**（`iterator_detail`、`container_adaptor_detail`、`tuple_element_index_out_of_bounds_*` ×2）；其余 674 行 target_only 为定长展开/tag 载体/标准表示差异，非多余面（§8.2）。
- **与现有契约**：**无“A/B 与契约判定冲突”的语义争议**；但 lead 的 1.0.3 口径使 **9 组契约判定需要复核/改判**（多为把扩展名由 A/B 收紧为 D，见 §9.1），另有 2 组契约**覆盖缺口**（G1/G2，C++11 allocator-aware 构造，本可 A 实现，属 1.0.4）。
- **diff 工具口径问题（不属真实 API 差异）**：**263 行**归一化 artifact（noexcept/constexpr 尾空格 168 + 模板形参命名 80 + 输入迭代器约束 15）+ **33 行**同名重载多重集配对错位（见 §9.3）。

## 2. 判定口径与逐行方法

| 类 | 含义（与 test-contract/README 一致） | 本任务动作 |
|---|---|---|
| **A** | 语义等价：target 已提供同一语义（含“参考面抽取口径/表示差异”），或差量可在 C++98 等价实现 | 已等价 → 无需动作；缺面 → **1.0.4 实现** |
| **B** | 有边界近似：提供但存在可写明的边界（元数上限、tag 载体、平台/接口近似） | 保留 + 边界登记，**1.0.5** 复核 |
| **C** | C++98 不可诚实模拟（如 initializer_list 语法、alias template、变参解包） | **不提供** + 负向用例固化 |
| **D** | 废弃/移除/政策不提供（C++17+、SD-6 宏、内部名泄漏） | **不提供** / **剔除** |

逐行规则：
1. 以 differences.csv 每行的 `ref_declaration` 为判定对象，对照 `include/` 实际实现、`docs/test-contract/` 契约行与 `extra-audit.md` 分组结论；族内同理由可共用，但每行独立落 CSV。
2. 参考面抽取口径造成的“伪 reference_only”（实体定义在 `detail/`、公开头只做 `using` 转发，抽取器不展开）按 A/已等价处理，证据含公开 `using` 行与契约行。
3. `target_only` 行按“定长展开/tag 载体/公开扩展/FLAG 内部名”判定：只有内部名泄漏与 policy 禁项归 D（剔除）；其余保留。
4. 变参→0~8 元定长、右值→tag 载体、透明比较器 SFINAE 等系统性近似一律 **B**（不写 A）。
5. 对疑似缺面做编译探测（正/负向），结果见 §11。

## 3. 统计

### 3.1 按模块 × 差异类型（行）

| 模块 | reference_only | target_only | signature_mismatch | kind_mismatch | module_mismatch | 合计 |
|---|---:|---:|---:|---:|---:|---:|
| algorithm | 47 | 0 | 85 | 0 | 0 | 132 |
| container | 91 | 503 | 374 | 9 | 0 | 977 |
| iterator | 15 | 52 | 22 | 0 | 0 | 89 |
| memory | 107 | 13 | 0 | 8 | 0 | 128 |
| tuple | 97 | 125 | 29 | 2 | 0 | 253 |
| utility | 22 | 8 | 9 | 5 | 2 | 46 |
| cstddef | 4 | 0 | 0 | 2 | 0 | 6 |
| cstdint | 85 | 0 | 0 | 0 | 0 | 85 |
| typeindex | 0 | 0 | 9 | 0 | 0 | 9 |
| **合计** | 468 | 701 | 528 | 26 | 2 | **1725** |

### 3.2 按模块 × A/B/C/D（行）

| 模块 | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| algorithm | 112 | 9 | 6 | 5 | 132 |
| container | 264 | 631 | 57 | 25 | 977 |
| iterator | 72 | 3 | 2 | 12 | 89 |
| memory | 99 | 2 | 2 | 25 | 128 |
| tuple | 28 | 193 | 30 | 2 | 253 |
| utility | 21 | 14 | 1 | 10 | 46 |
| cstddef | 6 | 0 | 0 | 0 | 6 |
| cstdint | 85 | 0 | 0 | 0 | 85 |
| typeindex | 9 | 0 | 0 | 0 | 9 |
| **合计** | 696 | 852 | 98 | 79 | **1725** |

### 3.3 按差异类型 × A/B/C/D（行）

| diff_type | A | B | C | D | 合计 |
|---|---:|---:|---:|---:|---:|
| reference_only | 268 | 92 | 56 | 52 | 468 |
| target_only | 74 | 600 | 0 | 27 | 701 |
| signature_mismatch | 341 | 147 | 40 | 0 | 528 |
| kind_mismatch | 11 | 13 | 2 | 0 | 26 |
| module_mismatch | 2 | 0 | 0 | 0 | 2 |
| **合计** | 696 | 852 | 98 | 79 | **1725** |

## 4. A 类清单

### 4.1 需 1.0.4 实现的 A 项（23 行，完整清单）

| # | 模块 | 差异类型 | 接口（参考声明） | 缺面/动作 | 证据 |
|---:|---|---|---|---|---|
| 1 | container | kind_mismatch | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> explicit priority_queue(const _Alloc& __a)` | 实现 allocator 扩展构造（见容器适配器 A 组）；配对错位登记工具口径 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:451; tgt=include/cxx14/container/priority_queue.hpp:131 |
| 2 | container | reference_only | `unordered_map(size_type __n, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/unordered_map.h:225; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 3 | container | reference_only | `unordered_map(size_type __n, const hasher& __hf, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/unordered_map.h:229; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 4 | container | reference_only | `unordered_multimap(size_type __n, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/unordered_map.h:1214; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 5 | container | reference_only | `unordered_multimap(size_type __n, const hasher& __hf, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/unordered_map.h:1218; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 6 | container | reference_only | `unordered_multiset(size_type __n, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/unordered_set.h:901; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 7 | container | reference_only | `unordered_multiset(size_type __n, const hasher& __hf, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/unordered_set.h:905; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 8 | container | reference_only | `unordered_set(size_type __n, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/unordered_set.h:219; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 9 | container | reference_only | `unordered_set(size_type __n, const hasher& __hf, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/unordered_set.h:223; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 10 | container | reference_only | `template<typename _InputIterator> map(_InputIterator __first, _InputIterator __last, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_map.h:239; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 11 | container | reference_only | `template<typename _InputIterator> multimap(_InputIterator __first, _InputIterator __last, const allocator_type& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_multimap.h:236; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 12 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> priority_queue(const _Compare& __x, const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:455; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 13 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> priority_queue(const _Compare& __x, const _Sequence& __c, const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:459; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 14 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> priority_queue(const priority_queue& __q, const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:468; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 15 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> explicit queue(const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:156; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 16 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> queue(const _Sequence& __c, const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:160; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 17 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> queue(const queue& __q, const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:168; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 18 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> explicit stack(const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_stack.h:154; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 19 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> stack(const _Sequence& __c, const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_stack.h:158; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 20 | container | reference_only | `template<typename _Alloc, typename _Requires = _Uses<_Alloc>> stack(const stack& __q, const _Alloc& __a)` | 实现（1.0.4）：补 allocator 扩展构造族并同步 uses_allocator 特化 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_stack.h:166; docs/test-contract/container-associative.md §1#2/#13/#27-29（构造族，缺 alloc 形态） |
| 21 | container | reference_only | `template<typename _Tp, typename _Seq, typename _Alloc> struct uses_allocator<queue<_Tp, _Seq>, _Alloc> : public uses_allocator<_Seq, _Alloc>::type { }` | 实现（1.0.4）：补 uses_allocator<queue/stack/priority_queue> 偏特化 + allocator 扩展构造 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:351; extra-audit §4.6（target-only 0 行；此处为 reference_only 缺面） |
| 22 | container | reference_only | `template<typename _Tp, typename _Seq, typename _Alloc> struct uses_allocator<stack<_Tp, _Seq>, _Alloc> : public uses_allocator<_Seq, _Alloc>::type { }` | 实现（1.0.4）：补 uses_allocator<queue/stack/priority_queue> 偏特化 + allocator 扩展构造 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_stack.h:328; extra-audit §4.6（target-only 0 行；此处为 reference_only 缺面） |
| 23 | container | reference_only | `template<typename _Tp, typename _Sequence, typename _Compare, typename _Alloc> struct uses_allocator<priority_queue<_Tp, _Sequence, _Compare>, _Alloc> : public uses_alloc…` | 实现（1.0.4）：补 uses_allocator<queue/stack/priority_queue> 偏特化 + allocator 扩展构造 | ref=third_party/gcc-6.4/include/c++/6/bits/stl_queue.h:625; extra-audit §4.6（target-only 0 行；此处为 reference_only 缺面） |

说明：4.1 的 3 组缺面均属 **C++11** 标准设施（C++14 沿用），C++98 可等价实现，经负向编译探测确认（§11.1）：`map(InputIt,InputIt,const Alloc&)`、`unordered_set(size_type,const Alloc&)`、`queue(const Alloc&)` 当前无匹配重载；`uses_allocator<queue<int>,allocator<int>>::value` 实测 0（std 为 1）。

### 4.2 已等价提供的 A 项（673 行，按组；逐行见 core.csv）

| 模块 | 组 | 行数 | 说明（等价依据） | 代表条目 |
|---|---|---:|---|---|
| algorithm | algorithm-param-names | 80 | 仅模板形参命名/返回类型拼写差异（_FIter/_IIter/_RAIter 等与语义等价名），规范化后签名同一；算法语义逐行移植（契约 algorithm 表 A 行） | `std::adjacent_find`, `std::adjacent_find`, `std::all_of` |
| algorithm | algorithm-support-layer | 32 | 公开算法实体定义在 detail/container/algorithm.hpp（GCC stl_algobase/stl_algo 逐段改造），由 algorithm.hpp include 后 cxx14:: 下公开… | `std::binary_search`, `std::binary_search`, `std::copy` |
| container | container-ctor-representation | 10 | 构造族重载配对错位/形参命名或 =default 表示差异（如 copy+alloc 形参名 __m/__x、unordered 默认构造 =default）；对应构造形态 target 均已提供，语义等价 | `std::map::map<_Key, _Tp, _Compare, _Alloc>`, `std::multimap::multimap<_Key, _Tp, _Compare, _Alloc>`, `std::multiset::multiset<_Key, _Compare, _Alloc>` |
| container | container-inputiter-constraint | 15 | C++14 输入迭代器约束（_RequireInputIter / enable_if 模板默认实参）在 C++98 以模板形参 SFINAE 近似表达；合法实参语义一致（契约各构造/assign/insert A 行） | `std::deque::assign`, `std::deque::deque<_Tp, _Alloc>`, `std::deque::insert` |
| container | container-pairing-artifact | 16 | array 的 `get(array&)`/`get(const array&)` 由 target 等价提供；reference_only/签名差异属重载配对错位，左值形态语义等价 | `std::get`, `std::unordered_map::unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>`, `std::unordered_map::unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>` |
| container | container-representation | 27 | 仅形参名/constexpr/=default 等表示差异；签名规范化后语义同一 | `std::hash`, `std::tuple_element`, `std::tuple_size` |
| container | container-standard-member | 1 | vector<bool> 的 hash 特化友元前置声明；标准 [unord.hash]/hash<vector<bool>> 语义由 target 等价提供（reference 抽取表示差异） | `cxx14::hash` |
| container | container-swap-pairing | 1 | 容器/适配器自由 swap 以模板形态提供（配对错位或 target 侧为 inline 模板）；语义等价（契约各容器 swap A 行） | `std::swap` |
| container | container-template-params | 13 | 容器类模板默认模板实参拼写差异：std::allocator/std::less/std::hash/std::equal_to 换成本库等价实体（detail::container::allocator / less … | `std::deque`, `std::forward_list`, `std::list` |
| container | global-noexcept-artifact | 158 | 仅 noexcept/constexpr/inline 等 C++98 不可表达限定符、或空白/命名空间前缀拼写差异：签名与运行期语义同一；noexcept 以文档化异常保证替代、constexpr 编译期求值承诺不在本… | `std::array::at`, `std::array::back`, `std::array::begin` |
| cstddef | cstddef-host-macro | 2 | 宿主 C 标准宏透传：cxx14/cstddef.hpp 直接 include 宿主 <cstddef>，NULL/offsetof 与 <cstddef> 一致全局可用；reference 行来自 C 头，属抽取口径重… | `NULL`, `offsetof` |
| cstddef | cstddef-max-align | 2 | cxx14::max_align_t 已等价提供（using detail::max_align_t，实参对齐不小于 C++11 std::max_align_t）；reference 的 C 头 struct/type… | `max_align_t`, `max_align_t` |
| cstddef | cstddef-represent | 2 | 同一实体（cxx14::size_t/ptrdiff_t = using ::std::…）的表示差异：C 头为 typedef、本库为 using 转发，类型同一；契约 cxx14.md #19 判 A | `ptrdiff_t`, `size_t` |
| cstdint | cstdint-host-macro | 57 | 宿主 <stdint.h> 宏透传（detail/platform/compiler/stdint_limits.hpp 以宿主为单一事实源，#ifndef 兜底；旧 glibc 宏门控由 detail 头临时定义 __… | `INT16_C`, `INT16_MAX`, `INT16_MIN` |
| cstdint | cstdint-host-type | 28 | 同一宿主 typedef：28 个定宽/least/fast/ptr/max 类型统一 cxx14:: 别名（using detail::…），并与宿主 <stdint.h> 全局 typedef 同型；referenc… | `int16_t`, `int32_t`, `int64_t` |
| iterator | global-noexcept-artifact | 1 | 仅 noexcept/constexpr/inline 等 C++98 不可表达限定符、或空白/命名空间前缀拼写差异：签名与运行期语义同一；noexcept 以文档化异常保证替代、constexpr 编译期求值承诺不在本… | `std::ostreambuf_iterator::failed` |
| iterator | iterator-other-refonly | 2 | reference_only 为宿主标准库实现细节/抽取表示差异，公开语义已由 target 等价提供 | `std::copy`, `std::find` |
| iterator | iterator-representation | 18 | C++14 auto/decltype 返回类型与 class 基类（std::iterator 改直接声明）在 C++98 以显式返回类型/类型选择器表达；合法 range/适配器语义等价（契约 #12/#21/#28… | `std::istreambuf_iterator`, `std::ostreambuf_iterator`, `std::begin` |
| iterator | iterator-standard-member | 2 | istreambuf_iterator 的 `=default` 拷贝构造/析构是标准隐式成员（C++98 隐式声明等价）；reference 只是实现拼写差异（契约 #26/#27 A） | `std::istreambuf_iterator::istreambuf_iterator<_CharT, _Traits>`, `std::istreambuf_iterator::~istreambuf_iterator<_CharT, _Traits>` |
| iterator | iterator-typedefs | 48 | 标准成员类型（迭代器/迭代器适配器的五件套）或 C++14 cbegin/cend 等公开入口；reference 经 std::iterator 基类/内部基类继承未展开成独立行（extra-audit §4.5 NA… | `cxx14::cbegin`, `cxx14::cbegin`, `cxx14::cend` |
| iterator | iterator-valarray | 1 | std::valarray 是宿主 <valarray> 的类型（GCC iterator/range 头 include 链带入），本库不重写 valarray 而提供其 begin/end/cbegin/cend/c… | `std::valarray` |
| memory | memory-alloc-provided | 85 | 实体已由 target 等价提供：cxx14::allocator/new_allocator（detail/container/allocator.hpp 逐字改造）、cxx14::allocator_traits（d… | `std::allocator`, `std::allocator_traits`, `std::allocator` |
| memory | memory-kind-using | 8 | kind_mismatch 为 using 转发（target）vs 直接定义（reference）的表示差异：pointer_traits（struct→using）、pointer_safety（enum class… | `std::pointer_traits`, `std::pointer_safety`, `std::align` |
| memory | memory-pointer-safety | 3 | pointer_safety 枚举值：target 以 C++98 enum-class 模拟载体提供（struct pointer_safety + enum _enum {relaxed,preferred,stri… | `std::pointer_safety::preferred`, `std::pointer_safety::relaxed`, `std::pointer_safety::strict` |
| memory | memory-uses-allocator | 3 | 标准名 allocator_arg/allocator_arg_t/uses_allocator 的顶层暴露；reference 因未映射 bits/uses_allocator.h 漏采（extra-audit §4.… | `cxx14::allocator_arg`, `cxx14::allocator_arg_t`, `cxx14::uses_allocator` |
| tuple | tuple-get-lvalue-a | 4 | tuple get<I>/get<T> 左值/const 形态由 target 等价提供（变参→0~8 定长展开在固定索引下语义一致；契约 #10/#11 A） | `std::get`, `std::get`, `std::get` |
| tuple | tuple-pair-a | 23 | pair 类/成员类型/field 由 target 的 pair（::std::pair 复用 + C++98 载体）等价提供；reference 行为 C++14 形态的表示差异（contract utility #… | `std::pair`, `std::pair::pair<_T1, _T2>`, `std::pair::first` |
| tuple | tuple-representation | 1 | piecewise_construct_t 构造：reference `explicit ... = default` vs target 显式空构造，语义等价（C++98 无 =default） | `std::piecewise_construct_t::piecewise_construct_t` |
| typeindex | global-noexcept-artifact | 9 | 仅 noexcept/constexpr/inline 等 C++98 不可表达限定符、或空白/命名空间前缀拼写差异：签名与运行期语义同一；noexcept 以文档化异常保证替代、constexpr 编译期求值承诺不在本… | `std::hash::operator()`, `std::type_index::hash_code`, `std::type_index::name` |
| utility | utility-addressof | 1 | addressof 由 cxx14::addressof 等价提供（detail/container/addressof.hpp 唯一实现，绕过重载 operator&）；C++98 语义一致（memory 契约 #31… | `std::addressof` |
| utility | utility-get-a | 6 | pair 左值/const get<I> 与 get<T> 形态由 target 等价提供（契约 #17/#18 A）；reference_only 属重载配对错位 | `std::get`, `std::get`, `std::get` |
| utility | utility-module-mismatch | 2 | tuple_element::type 的模块归属/表示差异（reference 归 utility，target 实体在 variadic/type_traits 模块）：tuple 协议语义等价（契约 utility… | `std::tuple_element::type`, `std::tuple_element::type` |
| utility | utility-pair-swap | 1 | pair 的自由 swap 转发成员 swap，标准 [pair]/[utility.swap] 语义（契约 #14 A）；reference 无同名行属抽取归属差异 | `cxx14::swap` |
| utility | utility-tuple-protocol | 6 | tuple_element/tuple_size 的 cv 偏特化/主模板：target 在 type_traits/variadic 模块提供等价 tuple 协议（含 cv/引用保留，tuple 契约 #12/#13… | `std::tuple_element`, `std::tuple_element`, `std::tuple_size` |
| utility | utility-tuple-spec-pairing | 5 | tuple_element/tuple_size 偏特化：reference 为 pair/cv 特化，target 行是 _Index_range 编码特化（diff 配对错位）；pair 2 元特化与 cv 特化由 … | `std::tuple_element`, `std::tuple_element`, `std::tuple_element` |

> 口径提示：4.2 中 **263 行**是 diff 工具归一化 artifact（`global-noexcept-artifact` 168、`algorithm-param-names` 80、`container-inputiter-constraint` 15），**33 行**是重载多重集配对错位（`container-pairing-artifact` 15、`container-ctor-representation` 10、`tuple-pair-a` 比较算子 6、`utility-get-a` 1、`container-swap-pairing` 1）；这些行本身不要求改库，但建议 task-1 修工具口径（§8.3）。

## 5. B 类清单（852 行，按组）

| 模块 | 组 | 行数 | 边界（必须随实现写明） |
|---|---|---:|---|
| algorithm | algorithm-minmax-value | 6 | `min/max` 族：两值形态语义等价；`minmax` 两值返回按值 `pair<T,T>`（C++98 pair 不能持引用）；initializer_list 形态另为 C。 |
| algorithm | algorithm-move-tag | 2 | `move`/`move_backward` 经 `tag<T>` 载体；类元素须实现 tag 移动赋值，move-only 元素受限（契约 §2 已知差异）。 |
| algorithm | algorithm-shuffle | 1 | 引擎接口 = `gen(n)` 返回 `[0,n)`（非 URBG）；形参须非 const 左值（无转发引用）。 |
| container | container-emplace | 499 | `emplace*`：0~8 元上限；实参混临时量时整组退回 `const&` 档（B8）；9 元起硬错。 |
| container | container-kindmix-tag | 6 | kind 差异由 target 用 tag 载体表达 C++11 右值形态（insert(value_type&&) ↔ insert(const tag<value_type>&)）；C++98 无右值引用，语义等价、语法不同。 |
| container | container-tag-rvalue | 90 | `T&&/X&&` 以 `tag<T>` 载体提供；调用点写 `cxx14::move(x)`；`+alloc` 按运行期 allocator 相等性分派；不等分配器时源容器状态“有效未指定”与 std 可观察不同（HUNT-R1-C1-05）。 |
| container | container-transparent | 36 | 透明比较器成员模板 SFINAE；依赖编译器成员模板特化能力；仅有序容器，无序异构查找（C++20）不提供。 |
| iterator | iterator-tag-carrier | 3 | 插入迭代器 `operator=(T&&)` → `operator=(const tag<T>&)`；宿主 std 容器不接受 tag 载体（互操作边界）。 |
| memory | memory-smartptr-forward | 2 | `default_delete`/`make_unique` 仅保证聚合头可达性，完整语义归 smart_ptr。 |
| tuple | tuple-arity-b | 75 | tuple 类/构造/赋值/swap/比较：0~8 元上限、9+ 元硬错；固定元数内逐元素语义与标准一致。 |
| tuple | tuple-cat-arity-b | 55 | `tuple_cat` 源数 ≤2、总元数 ≤8；0~8 元 54 组合展开；右值源无 tag 重载。 |
| tuple | tuple-creation-arity-b | 27 | `make_tuple`/`tie`/`forward_as_tuple` 0~8 元；`forward_as_tuple` 仅左值、元素类型 `tuple<T&>` 而非 `tuple<T&&>`。 |
| tuple | tuple-element-arity-b | 2 | `tuple_element` 变参偏特化 → 0~8 元定长；9+ 元硬错。 |
| tuple | tuple-get-rvalue-b | 2 | 右值 `get` 以 tag 形态返回元素左值；`get<T>(tuple&&)` 不提供（用 get<I>+move）。 |
| tuple | tuple-pair-rvalue-b | 12 | pair 的 C++14 右值/转发入口以 tag 转发三段形态覆盖；不伪造 `T&&`；`make_pair` 按值形参（move-only 走 tag）。 |
| tuple | tuple-size-arity-b | 1 | `tuple_size` 变参偏特化 → 0~8 元定长；9+ 元硬错。 |
| tuple | tuple-swap-arity-b | 2 | tuple 自由 `swap` 0~8 元定长；成员 swap 语义一致。 |
| tuple | tuple-tag-move-b | 17 | 移动/转发形态用 `tag<tuple>` 载体；moved-from 源元素被搬空；引用元素须绑定原 referent。 |
| utility | utility-exchange-b | 1 | `exchange` 转发形态以 tag/rvalue 两入口提供；自交换保护保留。 |
| utility | utility-forward-b | 4 | `move/forward/move_if_noexcept` 走 `tag<T>`/`rvalue<T>` 与单跳转发；平凡类型 move 为拷贝。 |
| utility | utility-get-tag-b | 3 | pair 右值 `get` 以 `get(const tag<pair<…>>&)` 载体提供。 |
| utility | utility-intseq-b | 1 | `integer_sequence` 值包 → 惰性区间编码 + `static const size`；O(1) 实例化深度。 |
| utility | utility-intseq-carrier-b | 5 | `make_*/index_sequence*` alias template → struct 载体（`type`/`__type`）；越界/负长度硬错。 |

> B 类边界汇总口径：0~8 元定长（container emplace/tuple 全族）、`tag<T>` 移动载体（container/iterator/tuple/utility）、透明查找 SFINAE、minmax 按值 pair、shuffle 引擎 gen(n)、tuple/pair 右值 get 的 tag 形态。全部为 test-contract 已登记或需补登的文档化边界；**不得当作 A 类等价**。C++17+/超标准条目（`is_always_equal`、array 右值 get 等）**不在 B 内**：前者 D、后者 C（见 §1 口径与 §9.1b）。

## 6. C 类清单（98 行，C++98 不可诚实模拟 → 不提供）

| 模块 | 组 | 行数 | 接口族（qualname） |
|---|---|---:|---|
| algorithm | algorithm-initlist | 6 | `std::max`、`std::min`、`std::minmax` |
| container | container-array-rvalue-c | 1 | `std::get` |
| container | container-initlist | 56 | `std::unordered_multiset::unordered_multiset<_Value, _Hash, _Pred, _Alloc>`、`std::unordered_set::unordered_set<_Value, _Hash, _Pred, _Alloc>`、`std::deque::deque<_Tp, _Alloc>`、`std::forward_list::forward_list<_Tp, _Alloc>`、`std::unordered_map::unordered_map<_Key, _Tp, _Hash, _Pred, _Alloc>`、`std::unordered_multimap::unordered_multimap<_Key, _Tp, _Hash, _Pred, _Alloc>`、`std::deque::assign`、`std::deque::operator=` 等 41 个限定名 |
| iterator | iterator-initlist | 2 | `std::rbegin`、`std::rend` |
| memory | memory-rebind-alloc-c | 2 | `std::allocator_traits::rebind_alloc` |
| tuple | tuple-alloc-ctor-c | 29 | `std::uses_allocator`、`std::tuple::tuple<type-parameter-0-0, type-parameter-0-1>`、`std::tuple::tuple<type-parameter-0-0...>` |
| tuple | tuple-piecewise-c | 1 | `std::pair::pair<_T1, _T2>` |
| utility | utility-alias-c | 1 | `std::tuple_element_t` |

说明：
- 容器 initializer_list 构造/assign/operator=/insert 共 56 行（含 kind_mismatch 2 行），负向用例已固化（`tests/negative/container/*initializer_list*`）。
- 算法 `min/max/minmax(initializer_list)` 6 行（`neg_minmax_initializer_list_not_provided.cpp`）；迭代器 initializer_list range access 2 行（`neg_initializer_list_range_not_provided.cpp`）。
- tuple allocator-extended 构造 29 行（C++11 uses_allocator；`neg_allocator_extended_ctor_not_provided.cpp`）、pair piecewise 构造 1 行（`pair_piecewise_ctor_not_provided.cpp`）。
- **array 右值 `get(array&&)/get(const array&&)` 1 行**：C++14 右值重载依赖右值引用，C++98 不可诚实模拟且 target 未提供 tag 形态 → C；左值/const 两形态为 A（配对 artifact）。
- memory `allocator_traits::rebind_alloc` 2 行（C++14 alias template；`neg_allocator_traits_rebind_alloc_not_provided.cpp`）；utility `tuple_element_t` 1 行（C++14 alias template）。

## 7. D 类清单（79 行，废弃/政策不提供）

| # | 模块 | 行类型 | 条目 | 判定依据 | 动作 |
|---:|---|---|---|---|---|
| 1 | algorithm | reference_only | `__cpp_lib_robust_nonmodifying_seq_ops` | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族（政策：C++17 及以后排除） | 不提供（如需特性检测由消费方按标准版本自行判断；与本库“无 __cpp_lib_* 宏”政策一致） |
| 2 | algorithm | reference_only | `std::random_shuffle` | random_shuffle：C++14 起弃用、C++17 移除（[alg.random.shuffle]）；algorithm.hpp:1227-1228 明确 [D 类删除] 不实现不转发 | 不提供（负向 tests/negative/algorithm/neg_random_shuffle_not_provided.cpp 已锁定；用 shuffle + 随机引擎替代） |
| 3 | algorithm | reference_only | `std::random_shuffle` | random_shuffle：C++14 起弃用、C++17 移除（[alg.random.shuffle]）；algorithm.hpp:1227-1228 明确 [D 类删除] 不实现不转发 | 不提供（负向 tests/negative/algorithm/neg_random_shuffle_not_provided.cpp 已锁定；用 shuffle + 随机引擎替代） |
| 4 | algorithm | reference_only | `std::get_temporary_buffer` | get_temporary_buffer/return_temporary_buffer：C++17 移除（[depr.temporary.buffer]）；本库 D 类不提供，仅保留 __ 前缀内部临时缓冲设施 | 不提供（algorithm.hpp:299 / detail/container/memory.hpp:44 注释登记为本库 D 类） |
| 5 | algorithm | reference_only | `std::return_temporary_buffer` | get_temporary_buffer/return_temporary_buffer：C++17 移除（[depr.temporary.buffer]）；本库 D 类不提供，仅保留 __ 前缀内部临时缓冲设施 | 不提供（algorithm.hpp:299 / detail/container/memory.hpp:44 注释登记为本库 D 类） |
| 6 | container | reference_only | `std::swap` | `_Bit_reference` 自由 `swap` 三形态是 libstdc++ 对 `std::vector<bool>` 位代理的扩展（C++14 标准未要求 `swap` 代理重载）；`_Bit_reference` 本身也是内部类 | 不提供（超标准 libstdc++ 扩展）：位代理交换可写 `bool b = vb[i]; vb[i] = vb[j]; vb[j] = b;`；不给负向用例绑定内部名 |
| 7 | container | reference_only | `std::swap` | `_Bit_reference` 自由 `swap` 三形态是 libstdc++ 对 `std::vector<bool>` 位代理的扩展（C++14 标准未要求 `swap` 代理重载）；`_Bit_reference` 本身也是内部类 | 不提供（超标准 libstdc++ 扩展）：位代理交换可写 `bool b = vb[i]; vb[i] = vb[j]; vb[j] = b;`；不给负向用例绑定内部名 |
| 8 | container | reference_only | `std::swap` | `_Bit_reference` 自由 `swap` 三形态是 libstdc++ 对 `std::vector<bool>` 位代理的扩展（C++14 标准未要求 `swap` 代理重载）；`_Bit_reference` 本身也是内部类 | 不提供（超标准 libstdc++ 扩展）：位代理交换可写 `bool b = vb[i]; vb[i] = vb[j]; vb[j] = b;`；不给负向用例绑定内部名 |
| 9 | container | reference_only | `__cpp_lib_generic_associative_lookup` | SD-6 特性检测宏（__cpp_lib_generic_associative_lookup），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 10 | container | reference_only | `std::move` | deque 迭代器专用 move/move_backward 重载是 GCC 6.4 内部优化特化（非标准公开 API/内部符号）；按 1.0.3 口径不当作本库应提供的公开面（通用 cxx14::move/move_backward 已可 | 不提供（内部优化特化，不纳入 std 兼容公开面） |
| 11 | container | reference_only | `std::move` | deque 迭代器专用 move/move_backward 重载是 GCC 6.4 内部优化特化（非标准公开 API/内部符号）；按 1.0.3 口径不当作本库应提供的公开面（通用 cxx14::move/move_backward 已可 | 不提供（内部优化特化，不纳入 std 兼容公开面） |
| 12 | container | reference_only | `std::move_backward` | deque 迭代器专用 move/move_backward 重载是 GCC 6.4 内部优化特化（非标准公开 API/内部符号）；按 1.0.3 口径不当作本库应提供的公开面（通用 cxx14::move/move_backward 已可 | 不提供（内部优化特化，不纳入 std 兼容公开面） |
| 13 | container | reference_only | `std::move_backward` | deque 迭代器专用 move/move_backward 重载是 GCC 6.4 内部优化特化（非标准公开 API/内部符号）；按 1.0.3 口径不当作本库应提供的公开面（通用 cxx14::move/move_backward 已可 | 不提供（内部优化特化，不纳入 std 兼容公开面） |
| 14 | container | reference_only | `std::operator!=` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 15 | container | reference_only | `std::operator!=` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 16 | container | reference_only | `std::operator<` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 17 | container | reference_only | `std::operator<=` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 18 | container | reference_only | `std::operator==` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 19 | container | reference_only | `std::operator==` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 20 | container | reference_only | `std::operator==` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 21 | container | reference_only | `std::operator==` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 22 | container | reference_only | `std::operator>` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 23 | container | reference_only | `std::operator>=` | 参考实现内部容器符号（`_Rb_tree` 迭代器/树比较、`unordered_*` friend 比较声明）是 libstdc++ 内部实现名，非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现符号，不纳入 std 兼容公开面）；公开语义（容器比较）已由 target 自由函数提供 |
| 24 | container | target_only | `cxx14::container` | cxx14::container 命名空间与 allocator/new_allocator/less using 是**超标准组织名/内部契约面**（非 std 公开 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提 | 不提供（超标准组织名）：如保留须按“内部契约面/扩展”单独登记，不计入 std 兼容公开面；cxx14.md §10 与 extra-audit §4.4.3 的保留口径需复核 |
| 25 | container | target_only | `cxx14::priority_queue::value_compare` | `priority_queue::value_compare` 不是 C++14 标准成员（[priority.queue] 23.6.4 无该 typedef；libstdc++ 以 SGI 扩展提供，GCC 6.4 无）→ 超标准 AP | 不提供（超标准 libstdc++ 扩展 typedef）：如保留须按“扩展”登记；契约 container-associative #29 的 A 判定需复核 |
| 26 | container | target_only | `cxx14::container::allocator` | cxx14::container::allocator/new_allocator/less 是**超标准组织名/内部契约面**（非 std 公开 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“内部契约面/扩展”单独登记；cxx14.md §10 与 extra-audit §4.4.3 的保留口径需复核 |
| 27 | container | target_only | `cxx14::container::less` | cxx14::container::allocator/new_allocator/less 是**超标准组织名/内部契约面**（非 std 公开 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“内部契约面/扩展”单独登记；cxx14.md §10 与 extra-audit §4.4.3 的保留口径需复核 |
| 28 | container | target_only | `cxx14::container::new_allocator` | cxx14::container::allocator/new_allocator/less 是**超标准组织名/内部契约面**（非 std 公开 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“内部契约面/扩展”单独登记；cxx14.md §10 与 extra-audit §4.4.3 的保留口径需复核 |
| 29 | container | target_only | `cxx14::container_adaptor_detail` | 内部实现命名空间 container_adaptor_detail（queue/stack 适配器比较器 __queue_equal/__queue_less 等）泄漏到公开面；政策：内部实现应移入 detail::container，不属 | 剔除/迁移（1.0.3 建议移入 detail::container；extra-audit §4.2 L5；需同步 queue.hpp/stack.hpp 内部限定） |
| 30 | container | target_only | `cxx14::tuple_element::tuple_element_index_out_of_bounds_369` | 静态断言诊断 typedef（名字含 __LINE__）作为类域 type_alias 泄漏到公开面；政策：仅编译期诊断名不应成为公开 API，应改 private/改用 detail 静态断言 helper | 剔除/降可见性（1.0.3：改 private 段；extra-audit §4.2 L11） |
| 31 | iterator | reference_only | `std::iterator` | std::iterator 基类：C++17 弃用、C++20 移除（[iterator.tags] 历史）；本库 D 类不提供，输入/输出迭代器五件套改为直接声明（iterator.hpp:1526/1661 注释） | 不提供（负向 tests/negative/iterator/neg_iterator_base_not_provided.cpp 已锁定） |
| 32 | iterator | reference_only | `std::iterator::difference_type` | std::iterator 基类：C++17 弃用、C++20 移除（[iterator.tags] 历史）；本库 D 类不提供，输入/输出迭代器五件套改为直接声明（iterator.hpp:1526/1661 注释） | 不提供（负向 tests/negative/iterator/neg_iterator_base_not_provided.cpp 已锁定） |
| 33 | iterator | reference_only | `std::iterator::iterator_category` | std::iterator 基类：C++17 弃用、C++20 移除（[iterator.tags] 历史）；本库 D 类不提供，输入/输出迭代器五件套改为直接声明（iterator.hpp:1526/1661 注释） | 不提供（负向 tests/negative/iterator/neg_iterator_base_not_provided.cpp 已锁定） |
| 34 | iterator | reference_only | `std::iterator::pointer` | std::iterator 基类：C++17 弃用、C++20 移除（[iterator.tags] 历史）；本库 D 类不提供，输入/输出迭代器五件套改为直接声明（iterator.hpp:1526/1661 注释） | 不提供（负向 tests/negative/iterator/neg_iterator_base_not_provided.cpp 已锁定） |
| 35 | iterator | reference_only | `std::iterator::reference` | std::iterator 基类：C++17 弃用、C++20 移除（[iterator.tags] 历史）；本库 D 类不提供，输入/输出迭代器五件套改为直接声明（iterator.hpp:1526/1661 注释） | 不提供（负向 tests/negative/iterator/neg_iterator_base_not_provided.cpp 已锁定） |
| 36 | iterator | reference_only | `std::iterator::value_type` | std::iterator 基类：C++17 弃用、C++20 移除（[iterator.tags] 历史）；本库 D 类不提供，输入/输出迭代器五件套改为直接声明（iterator.hpp:1526/1661 注释） | 不提供（负向 tests/negative/iterator/neg_iterator_base_not_provided.cpp 已锁定） |
| 37 | iterator | reference_only | `__cpp_lib_make_reverse_iterator` | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 38 | iterator | reference_only | `std::copy` | istreambuf_iterator 的 friend copy/find 重载是 libstdc++ 内部优化特化（非标准公开 API/内部符号）；按 1.0.3 口径不当作本库应提供的公开面（通用算法语义等价可用） | 不提供（内部优化重载，不纳入 std 兼容公开面） |
| 39 | iterator | target_only | `cxx14::iterator_category_t` | B6 tag/类别归一入口是**超标准公开扩展名**（非 std C++14 公开 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准扩展名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 iterator #39/#40 的 A 判定需复核 |
| 40 | iterator | target_only | `cxx14::normalize_iterator_tag` | B6 tag/类别归一入口是**超标准公开扩展名**（非 std C++14 公开 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准扩展名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 iterator #39/#40 的 A 判定需复核 |
| 41 | iterator | target_only | `cxx14::normalize_iterator_category` | B6 tag/类别归一入口是**超标准公开扩展名**（非 std C++14 公开 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准扩展名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 iterator #39/#40 的 A 判定需复核 |
| 42 | iterator | target_only | `cxx14::iterator_detail` | 内部实现命名空间 iterator_detail（range 探测/宿主 tag 归一内部设施）泄漏到公开面；政策：detail 为内部命名空间，应移入 detail::iterator 并保留 B6 公开归一入口不变 | 剔除/迁移（1.0.3 建议移入 detail::iterator；extra-audit §4.2 L7；需同步 iterator.hpp 内部限定与测试） |
| 43 | memory | reference_only | `std::allocator::is_always_equal` | is_always_equal（allocator::/allocator_traits::）是 **C++17** 设施（GCC 6.4 以 C++14 扩展提前提供）；按 1.0.3 复核口径 C++17+ 设施不得为 A/B，也不属本 | 不提供（C++17 设施）：现有实现若保留须按“扩展”单独登记，不计入 C++14 兼容公开面；契约 memory #16 的 B 判定需复核 |
| 44 | memory | reference_only | `std::allocator::is_always_equal` | is_always_equal（allocator::/allocator_traits::）是 **C++17** 设施（GCC 6.4 以 C++14 扩展提前提供）；按 1.0.3 复核口径 C++17+ 设施不得为 A/B，也不属本 | 不提供（C++17 设施）：现有实现若保留须按“扩展”单独登记，不计入 C++14 兼容公开面；契约 memory #16 的 B 判定需复核 |
| 45 | memory | reference_only | `std::allocator_traits::is_always_equal` | is_always_equal（allocator::/allocator_traits::）是 **C++17** 设施（GCC 6.4 以 C++14 扩展提前提供）；按 1.0.3 复核口径 C++17+ 设施不得为 A/B，也不属本 | 不提供（C++17 设施）：现有实现若保留须按“扩展”单独登记，不计入 C++14 兼容公开面；契约 memory #16 的 B 判定需复核 |
| 46 | memory | reference_only | `std::allocator_traits::is_always_equal` | is_always_equal（allocator::/allocator_traits::）是 **C++17** 设施（GCC 6.4 以 C++14 扩展提前提供）；按 1.0.3 复核口径 C++17+ 设施不得为 A/B，也不属本 | 不提供（C++17 设施）：现有实现若保留须按“扩展”单独登记，不计入 C++14 兼容公开面；契约 memory #16 的 B 判定需复核 |
| 47 | memory | reference_only | `__cpp_lib_allocator_is_always_equal` | SD-6 特性检测宏（__cpp_lib_allocator_is_always_equal 等），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 48 | memory | reference_only | `__cpp_lib_allocator_traits_is_always_equal` | SD-6 特性检测宏（__cpp_lib_allocator_is_always_equal 等），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 49 | memory | reference_only | `__cpp_lib_incomplete_container_elements` | SD-6 特性检测宏（__cpp_lib_allocator_is_always_equal 等），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 50 | memory | reference_only | `std::allocator` | extern template 实例化声明是 libstdc++ 实现细节、非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现细节，不纳入 std 兼容公开面） |
| 51 | memory | reference_only | `std::allocator` | extern template 实例化声明是 libstdc++ 实现细节、非标准公开 API（超标准/内部符号）；按 1.0.3 口径不当作本库应提供的公开面 | 不提供（内部实现细节，不纳入 std 兼容公开面） |
| 52 | memory | reference_only | `std::raw_storage_iterator` | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | 不提供（负向/头注释登记；需要原语存储迭代用 detail 设施） |
| 53 | memory | reference_only | `std::raw_storage_iterator::raw_storage_iterator<_OutputIterator, _Tp>` | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | 不提供（负向/头注释登记；需要原语存储迭代用 detail 设施） |
| 54 | memory | reference_only | `std::raw_storage_iterator::base` | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | 不提供（负向/头注释登记；需要原语存储迭代用 detail 设施） |
| 55 | memory | reference_only | `std::raw_storage_iterator::operator*` | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | 不提供（负向/头注释登记；需要原语存储迭代用 detail 设施） |
| 56 | memory | reference_only | `std::raw_storage_iterator::operator++` | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | 不提供（负向/头注释登记；需要原语存储迭代用 detail 设施） |
| 57 | memory | reference_only | `std::raw_storage_iterator::operator++` | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | 不提供（负向/头注释登记；需要原语存储迭代用 detail 设施） |
| 58 | memory | reference_only | `std::raw_storage_iterator::operator=` | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | 不提供（负向/头注释登记；需要原语存储迭代用 detail 设施） |
| 59 | memory | reference_only | `std::raw_storage_iterator::operator=` | raw_storage_iterator：C++17 废弃/移除（[storage.iterator] 历史），memory.hpp 头注释明确“明确不做”；本库 D 类不提供 | 不提供（负向/头注释登记；需要原语存储迭代用 detail 设施） |
| 60 | memory | target_only | `cxx14::memory` | cxx14::memory:: 命名空间别名集是**超标准组织扩展**（非 std 公开名）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| 61 | memory | target_only | `cxx14::memory::allocator` | cxx14::memory:: 命名空间别名集是**超标准组织扩展**（非 std 公开名）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| 62 | memory | target_only | `cxx14::memory::allocator_arg` | cxx14::memory:: 命名空间别名集是**超标准组织扩展**（非 std 公开名）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| 63 | memory | target_only | `cxx14::memory::allocator_arg_t` | cxx14::memory:: 命名空间别名集是**超标准组织扩展**（非 std 公开名）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| 64 | memory | target_only | `cxx14::memory::allocator_traits` | cxx14::memory:: 命名空间别名集是**超标准组织扩展**（非 std 公开名）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| 65 | memory | target_only | `cxx14::memory::new_allocator` | cxx14::memory:: 命名空间别名集是**超标准组织扩展**（非 std 公开名）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| 66 | memory | target_only | `cxx14::memory::uses_allocator` | cxx14::memory:: 命名空间别名集是**超标准组织扩展**（非 std 公开名）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| 67 | memory | target_only | `cxx14::new_allocator` | new_allocator 是 GNU ext（非 C++14 std 公开名，超标准 API）；按 1.0.3 口径不得当作本库应提供的公开面 → 政策不提供/不承诺 | 不提供（超标准 GNU 扩展名）：如保留须按“扩展”登记；契约 memory #10 的 B 判定需复核 |
| 68 | tuple | reference_only | `__cpp_lib_tuples_by_type` | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 69 | tuple | target_only | `cxx14::tuple_element::tuple_element_index_out_of_bounds_1575` | 静态断言诊断 typedef（名字含 __LINE__）作为类域 type_alias 泄漏到公开面；政策：仅编译期诊断名不应成为公开 API，应改 private/改用 detail 静态断言 helper | 剔除/降可见性（1.0.3：改 private 段；extra-audit §4.2 L11；同步 array.hpp） |
| 70 | utility | reference_only | `__cpp_lib_exchange_function` | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 71 | utility | reference_only | `__cpp_lib_integer_sequence` | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 72 | utility | reference_only | `__cpp_lib_tuple_element_t` | SD-6 特性检测宏（__cpp_lib_*），非 C++14 标准接口；本库不提供特性检测宏族 | 不提供（政策：C++17 及以后排除） |
| 73 | utility | target_only | `cxx14::seq_at` | seq_at（及其成员 integral_constant_type/value_type/value）是 **C++98 实现载体名/超标准公开名**（C++14 std 无对应接口）；按 1.0.3 口径不得当作本库应提供的公开面 →  | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记，不计入 std 兼容公开面；契约 utility #37 的 B 判定需复核 |
| 74 | utility | target_only | `cxx14::index_sequence_for::type` | make_*/index_sequence_for 的 `::type`/`__type` 成员是 **C++98 结构载体名/超标准公开名**（C++14 std 以 alias template 直接给出，无 `::type` 成员）； | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记；契约 utility #33-#36 的 B 判定需复核 |
| 75 | utility | target_only | `cxx14::make_index_sequence::type` | make_*/index_sequence_for 的 `::type`/`__type` 成员是 **C++98 结构载体名/超标准公开名**（C++14 std 以 alias template 直接给出，无 `::type` 成员）； | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记；契约 utility #33-#36 的 B 判定需复核 |
| 76 | utility | target_only | `cxx14::make_integer_sequence::type` | make_*/index_sequence_for 的 `::type`/`__type` 成员是 **C++98 结构载体名/超标准公开名**（C++14 std 以 alias template 直接给出，无 `::type` 成员）； | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记；契约 utility #33-#36 的 B 判定需复核 |
| 77 | utility | target_only | `cxx14::seq_at::integral_constant_type` | seq_at（及其成员 integral_constant_type/value_type/value）是 **C++98 实现载体名/超标准公开名**（C++14 std 无对应接口）；按 1.0.3 口径不得当作本库应提供的公开面 →  | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记，不计入 std 兼容公开面；契约 utility #37 的 B 判定需复核 |
| 78 | utility | target_only | `cxx14::seq_at::value_type` | seq_at（及其成员 integral_constant_type/value_type/value）是 **C++98 实现载体名/超标准公开名**（C++14 std 无对应接口）；按 1.0.3 口径不得当作本库应提供的公开面 →  | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记，不计入 std 兼容公开面；契约 utility #37 的 B 判定需复核 |
| 79 | utility | target_only | `cxx14::seq_at::value` | seq_at（及其成员 integral_constant_type/value_type/value）是 **C++98 实现载体名/超标准公开名**（C++14 std 无对应接口）；按 1.0.3 口径不得当作本库应提供的公开面 →  | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记，不计入 std 兼容公开面；契约 utility #37 的 B 判定需复核 |

## 8. target_only 与需剔除项

### 8.1 需剔除/迁移（4 行，均为 target_only + 内部名泄漏）

| 模块 | 条目 | 依据 | 动作 |
|---|---|---|---|
| container | `cxx14::container` | `container-extension-d` | 不提供（超标准组织名）：如保留须按“内部契约面/扩展”单独登记，不计入 std 兼容公开面；cxx14.md §10 与 extra-audit §4.4.3 的保留口径需复核 |
| container | `cxx14::priority_queue::value_compare` | `container-extension-d` | 不提供（超标准 libstdc++ 扩展 typedef）：如保留须按“扩展”登记；契约 container-associative #29 的 A 判定需复核 |
| container | `cxx14::container::allocator` | `container-extension-d` | 不提供（超标准组织名）：如保留须按“内部契约面/扩展”单独登记；cxx14.md §10 与 extra-audit §4.4.3 的保留口径需复核 |
| container | `cxx14::container::less` | `container-extension-d` | 不提供（超标准组织名）：如保留须按“内部契约面/扩展”单独登记；cxx14.md §10 与 extra-audit §4.4.3 的保留口径需复核 |
| container | `cxx14::container::new_allocator` | `container-extension-d` | 不提供（超标准组织名）：如保留须按“内部契约面/扩展”单独登记；cxx14.md §10 与 extra-audit §4.4.3 的保留口径需复核 |
| container | `cxx14::container_adaptor_detail` | `container-leak` | 剔除/迁移（1.0.3 建议移入 detail::container；extra-audit §4.2 L5；需同步 queue.hpp/stack.hpp 内部限定） |
| container | `cxx14::tuple_element::tuple_element_index_out_of_bounds_369` | `container-leak` | 剔除/降可见性（1.0.3：改 private 段；extra-audit §4.2 L11） |
| iterator | `cxx14::iterator_category_t` | `iterator-extension-d` | 不提供（超标准扩展名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 iterator #39/#40 的 A 判定需复核 |
| iterator | `cxx14::normalize_iterator_tag` | `iterator-extension-d` | 不提供（超标准扩展名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 iterator #39/#40 的 A 判定需复核 |
| iterator | `cxx14::normalize_iterator_category` | `iterator-extension-d` | 不提供（超标准扩展名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 iterator #39/#40 的 A 判定需复核 |
| iterator | `cxx14::iterator_detail` | `iterator-leak` | 剔除/迁移（1.0.3 建议移入 detail::iterator；extra-audit §4.2 L7；需同步 iterator.hpp 内部限定与测试） |
| memory | `cxx14::memory` | `memory-extension-d` | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| memory | `cxx14::memory::allocator` | `memory-extension-d` | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| memory | `cxx14::memory::allocator_arg` | `memory-extension-d` | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| memory | `cxx14::memory::allocator_arg_t` | `memory-extension-d` | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| memory | `cxx14::memory::allocator_traits` | `memory-extension-d` | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| memory | `cxx14::memory::new_allocator` | `memory-extension-d` | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| memory | `cxx14::memory::uses_allocator` | `memory-extension-d` | 不提供（超标准组织名）：如保留须按“扩展”单独登记，不计入 std 兼容公开面；契约 memory #40 的 B 判定需复核 |
| memory | `cxx14::new_allocator` | `memory-extension-d` | 不提供（超标准 GNU 扩展名）：如保留须按“扩展”登记；契约 memory #10 的 B 判定需复核 |
| tuple | `cxx14::tuple_element::tuple_element_index_out_of_bounds_1575` | `tuple-leak` | 剔除/降可见性（1.0.3：改 private 段；extra-audit §4.2 L11；同步 array.hpp） |
| utility | `cxx14::seq_at` | `utility-extension-d` | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记，不计入 std 兼容公开面；契约 utility #37 的 B 判定需复核 |
| utility | `cxx14::index_sequence_for::type` | `utility-extension-d` | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记；契约 utility #33-#36 的 B 判定需复核 |
| utility | `cxx14::make_index_sequence::type` | `utility-extension-d` | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记；契约 utility #33-#36 的 B 判定需复核 |
| utility | `cxx14::make_integer_sequence::type` | `utility-extension-d` | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记；契约 utility #33-#36 的 B 判定需复核 |
| utility | `cxx14::seq_at::integral_constant_type` | `utility-extension-d` | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记，不计入 std 兼容公开面；契约 utility #37 的 B 判定需复核 |
| utility | `cxx14::seq_at::value_type` | `utility-extension-d` | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记，不计入 std 兼容公开面；契约 utility #37 的 B 判定需复核 |
| utility | `cxx14::seq_at::value` | `utility-extension-d` | 不提供（超标准载体名）：如保留须按“C++98 载体/扩展”登记，不计入 std 兼容公开面；契约 utility #37 的 B 判定需复核 |

### 8.2 target_only 其余 674 行处置

| 模块 | 类 | 组 | 行数 | 处置 |
|---|---|---|---:|---|
| container | A | container-representation | 21 | 保留（等价表示，非多余面） |
| container | A | container-standard-member | 1 | 保留（等价表示，非多余面） |
| container | B | container-emplace | 468 | 保留（B 边界已登记） |
| container | B | container-tag-rvalue | 6 | 保留（B 边界已登记） |
| container | D | container-extension-d | 5 | 剔除/迁移 |
| container | D | container-leak | 2 | 剔除/迁移 |
| iterator | A | iterator-typedefs | 48 | 保留（等价表示，非多余面） |
| iterator | D | iterator-extension-d | 3 | 剔除/迁移 |
| iterator | D | iterator-leak | 1 | 剔除/迁移 |
| memory | A | memory-uses-allocator | 3 | 保留（等价表示，非多余面） |
| memory | B | memory-smartptr-forward | 2 | 保留（B 边界已登记） |
| memory | D | memory-extension-d | 8 | 剔除/迁移 |
| tuple | B | tuple-arity-b | 46 | 保留（B 边界已登记） |
| tuple | B | tuple-cat-arity-b | 54 | 保留（B 边界已登记） |
| tuple | B | tuple-creation-arity-b | 24 | 保留（B 边界已登记） |
| tuple | D | tuple-leak | 1 | 剔除/迁移 |
| utility | A | utility-pair-swap | 1 | 保留（等价表示，非多余面） |
| utility | D | utility-extension-d | 7 | 剔除/迁移 |

结论：target_only 共 701 行，其中 **27 行为超标准扩展名/内部名泄漏 → 政策不提供（D，需剔除或按扩展单独登记）**；其余 **674 行不应删除**——定长展开（emplace/tuple）与 tag 载体是 C++98 实现机制的公开形态（B），标准成员类型/标准名是 reference 抽取漏采（A）。

## 9. 与现有契约 / diff 工具 / 抽取口径的冲突与缺口

### 9.1 契约覆盖缺口（需 1.0.4 同步补契约行）

| # | 缺口 | 影响 | 建议 |
|---|---|---|---|
| G1 | `container` 契约构造族未覆盖 C++11 allocator-extended 构造：`map/multimap(InputIt,InputIt,const Alloc&)`、`unordered_*(size_type,const Alloc&)` / `(size_type,const hasher&,const Alloc&)`、`queue/stack/priority_queue` alloc 构造族 | 19 行 A（本可等价实现，当前无匹配重载，编译探测确认） | 1.0.4 实现并补 container 契约行（含异常/分配器语义）；同步 `uses_allocator` 特化 |
| G2 | `uses_allocator<queue/stack/priority_queue>` 偏特化未登记/未实现 | 3 行 A；实测 `uses_allocator<queue<int>,allocator<int>>::value == 0`（std 为 1），影响 allocator-aware 泛型代码 | 与 G1 同批实现并补契约 |
| G3 | `cxx14::container::allocator/new_allocator/less` 内部契约面（cxx14.md §10）在模块契约中无显式条目 | 4 行 D（内部契约名/超标准组织名，政策不提供） | 若源码保留则契约补“内部契约面（不承诺稳定）”，并明确不计入 std 兼容公开面 |
| G4 | `max_align_t` 平台对齐（MSVC=8；macOS arm64 过对齐 16 > libc++ 8）仅 07-cstddef §2 备注，cxx14 契约 #19 未展开 | 2 行 A（含 B 备注） | 维持 A + B 备注；建议在 cxx14 契约 #19 加脚注 |

> 注：与契约“语义判定”一致的部分：memory `rebind_alloc`=C（#18）、`raw_storage_iterator`=D（#43）、tuple allocator ctor=C（#30）、`std::iterator`=D（迭代器契约 #5）、`random_shuffle`=D、initializer_list=C（算法 #99 / 容器 #115）、typeindex=A。与本次 1.0.3 口径**需要复核改判**的契约条目见 §9.1b（lead 已明确：C++17+/超标准 API 不得为 A/B）。

### 9.1b 按 1.0.3 口径需复核/改判的契约条目（C++17+/超标准 API 不得 A/B）

| # | 契约/审计条目 | 契约原判 | 本表判定 | 原因 |
|---|---|---|---|---|
| R1 | `docs/test-contract/memory.md` #16 `allocator_traits::is_always_equal` | B | **D** | 属 **C++17** 设施（GCC6.4 提前以扩展提供）；按 1.0.3 口径不得 A/B |
| R2 | `memory.md` #10 `cxx14::new_allocator`（GNU ext） | B | **D** | 超标准 GNU 扩展名，非 C++14 std 公开面 |
| R3 | `memory.md` #40 `cxx14::memory::` 别名集 | B | **D** | 超标准组织扩展名；如保留须按扩展单独登记 |
| R4 | `docs/test-contract/cxx14.md` §10 `cxx14::container::allocator/new_allocator/less` | 内部契约面（保留） | **D** | 超标准组织名，不纳入 std 兼容公开面（保留源码≠承诺 std 面） |
| R5 | `docs/test-contract/iterator.md` #39/#40 B6 归一入口 | A（公开扩展） | **D** | 超标准公开扩展名（非 std C++14 名） |
| R6 | `docs/test-contract/utility.md` #32–#38 `seq_at` / `integer_sequence` 载体名（`::type`/`__type`） | B（C++98 载体） | **D** | 超标准载体名（C++14 std 无对应具名成员） |
| R7 | `docs/test-contract/container-associative.md` #29 `priority_queue::value_compare` | A（“标准成员类型”） | **D** | **契约误判**：C++14 [priority.queue] 23.6.4 无 `value_compare`，该 typedef 是 libstdc++ SGI 扩展 |
| R8 | `docs/test-contract/container-sequences.md` #11 array `get` “4 版 A” | A | **C**（右值 2 版） | C++14 右值 `get(array&&)` 依赖右值引用，C++98 不可模拟且未提供 tag 形态 |
| R9 | `extra-audit.md` §4.4.3/§4.4.4 EXT “保留” | 保留 | **D（不纳入 std 兼容面）** | 保留源码与“计入公开面”是两件事：1.0.3 口径下这些名字不得作为 std 兼容面承诺 |

> 说明：R1–R9 不是“实现与契约语义冲突”，而是 **公开面政策收紧**；建议 1.0.4/1.0.5 前由 lead 统一修订契约口径（保留实现 + 标注“扩展/内部、不计 std 兼容面”）。

### 9.2 与 `extra-audit.md` 的衔接

- extra-audit 的 LEAK 组（`iterator_detail`、`container_adaptor_detail`、tuple/array 静态断言 typedef）在本分类中为 D 类需剔除（§8.1）；其余 LEAK 组（`atomic_pointer_ops`、`unique_ptr_detail`、`native_*` 等）不在本任务模块范围。
- extra-audit §4.5 NA 组（iterator 继承 typedef、`priority_queue::value_compare`、allocator_arg 等 reference 漏采）在本分类中按 A/已等价处理（iterator-typedefs 48、container-standard-member 2、memory-uses-allocator 3 等）。

### 9.3 diff 工具口径问题（建议 task-1 修，不影响本分类结论）

| # | 现象 | 行数 | 根因 | 建议 |
|---|---|---:|---|---|
| T1 | 同签名被报 `signature_mismatch` | 168 | `_strip_noexcept`（`tools/api_surface_diff.py:133`）删除 `noexcept`/`throw()` 后未重新压空白；`constexpr` 未从 qualifiers 归一 | 删词后再做空白/标点归一；qualifiers 比较忽略 `constexpr` |
| T2 | 仅模板形参命名不同被报 mismatch | 80 | 规范化只替换 `type-parameter-N-M` 占位符，未归一模板形参标识符（`_FIter` vs `_ForwardIterator`） | 对模板形参名做按位置的重命名归一 |
| T3 | 输入迭代器约束被报 mismatch | 15 | `_RequireInputIter`/`enable_if` 默认模板实参未归一 | constraints/template_params 比较忽略 SFINAE 载体差异或登记白名单 |
| T4 | 同名重载多重集配对错位 | 33 | 配对策略（多重集排序配对）在同名重载族大小不等时错位（如 initializer_list ↔ tag、vector<T> ↔ vector<bool>、std::swap 族） | 按“参数族”分层配对或对 mismatch 行标注配对置信度 |
| T5 | 参考面内部符号进入 diff | 14（container-internal-symbol）+5（iterator-internal-opt） | GCC 头内部 `_Rb_tree`/friend/优化重载被抽取 | reference 抽取过滤内部名/或按内部符号标注 |

## 10. 分模块结论

| 模块 | A | B | C | D | 合计 | 结论 |
|---|---:|---:|---:|---:|---:|---|
| algorithm | 112 | 9 | 6 | 5 | 132 | 32 行 C++98 算法在 detail 支撑层并由 `algorithm.hpp` 公开（探测 32/32 通过，§11.1）；initializer_list/minmax 族与 `random_shuffle`/临时缓冲/SD-6 宏按 C/D 处理；B 为 move tag 载体、shuffle 引擎、min/max 族。 |
| container | 264 | 631 | 57 | 25 | 977 | 主体是 emplace 0~8 元（499）与 tag 右值载体（91）、透明查找 36；A-实现 19 allocator-extended + 3 uses_allocator + 1 kind 行（C++11 设施）；C 为 initializer_list 56 + array 右值 get 1；D 为内部符号 14 + 内部名泄漏 2 + 超标准扩展 8 + SD-6 宏 1。 |
| iterator | 72 | 3 | 2 | 12 | 89 | `std::iterator` 基类及五件套 6 行 D（C++17 弃用）；SD-6 宏 1；内部 friend 优化 1；`iterator_detail` 泄漏 1；B6 扩展 3 行 D；其余 A 为 target_only 标准成员/range 入口（reference 漏采）与表示差异。 |
| memory | 99 | 2 | 2 | 25 | 128 | allocator/allocator_traits/pointer_traits/uninitialized_* 已等价（using 转发，抽取不展开，A）；`raw_storage_iterator` 8 + SD-6 宏 3 + C++17 `is_always_equal` 4 + extern template 2 + 扩展名 8 = D；`rebind_alloc` C；其余 B 为标准名转发（default_delete/make_unique 可达性）。 |
| tuple | 28 | 193 | 30 | 2 | 253 | B 主要是 0~8 元定长/tag 载体（tuple/cat/creation/get/pair）；C 为 allocator-extended 构造 29 + pair piecewise 1；D 为 SD-6 宏 1 + 静态断言 typedef 泄漏 1。 |
| utility | 21 | 14 | 1 | 10 | 46 | move/forward/exchange/get(tag)/integer_sequence（引用侧 C++14 设施）为 B；pair/tuple 协议已等价（含 module 归属 2 行）；`tuple_element_t` C；seq_at/intseq 载体名 7 + SD-6 宏 3 = D。 |
| cstddef | 6 | 0 | 0 | 0 | 6 | 6 行全 A：`size_t/ptrdiff_t` using 转发（kind 表示差异）、`NULL/offsetof` 宿主宏透传、`max_align_t` = cxx14 等价类型（平台对齐 B 备注）。 |
| cstdint | 85 | 0 | 0 | 0 | 85 | 85 行全 A：28 类型 + 57 宏均为宿主 `<stdint.h>` 单一事实源的重复抽取；cxx14:: 别名已 matched、全局名经 detail 头透传（探测通过）；旧 glibc 宏门控为 B 备注。 |
| typeindex | 9 | 0 | 0 | 0 | 9 | 9 行全 A：全部为 noexcept/空白/`::std::` 前缀的 diff 工具归一 artifact；hash_code/name/比较语义 A（契约 A1–A12）。 |

## 11. 证据与复现

### 11.1 编译探测（本次实际执行，g++ 15.2，`-std=c++98 -pedantic`）

| # | 探测内容 | 结果 | 结论 |
|---|---|---|---|
| P1 | `cxx14::` 下 32 个 C++98 算法（copy/fill/find/count/equal/binary_search/堆算法/边界算法/min/max/minmax 等）各形态调用 | **通过** | algorithm-support-layer 32 行 A 成立 |
| P2 | `cxx14::map<int,int>(int*,int*,allocator<int>)` | **无匹配重载** | G1 缺面（1.0.4） |
| P3 | `cxx14::queue<int>(allocator<int>)` | **无匹配重载** | G1 缺面 |
| P4 | `cxx14::unordered_set<int>(9, allocator<int>)` | **无匹配重载** | G1 缺面 |
| P5 | `cxx14::swap(vector<bool>::reference, vector<bool>::reference)` | **无匹配重载**（libstdc++ 扩展；本表判 **D**：超标准扩展，不需实现） | D 政策确认（非缺面） |
| P6 | `cxx14::uses_allocator<queue<int>,allocator<int>>::value` | **0**（std 为 1） | G2 缺面 |
| P7 | `cxx14/cstddef.hpp` + `cxx14/cstdint.hpp` 后使用全局 `size_t/ptrdiff_t/NULL/offsetof/int8_t/INT64_C/…/WINT_MAX` 与 `cxx14::` 别名 | **通过** | cstddef/cstdint 全 A（宿主透传）成立 |

### 11.2 复现与校验

- 输入：`python3 tools/api_surface_diff.py --repo . --check`（校验 differences.csv 不陈旧）。
- 本分类为逐行映射（分类器按 (module, diff_type, kind, qualname, mismatch_fields, 声明特征) 规则匹配，全部 1725 行命中且唯一；规则见本文件 §2，逐行理由/证据在 core.csv）。分类脚本未提交（纪律：只改 classification/ 产物）。
- 行数对账：`core.csv` 数据行 1725 == differences.csv 中 9 模块行数；各模块/差异类型计数与 `diff/summary.md` 一致（§3.1）。
- 派生产物：`core.csv` 列 `module,diff_type,kind,qualname,reference_declaration,target_declaration,standard_ref,class,reason,action,evidence,group,ref_source,tgt_source`，可直接按 `class`/`group` 过滤驱动 1.0.4（A-实现）/1.0.5（B）/负向用例（C/D）工作项。

## 12. 行数闭合自检（A+B+C+D == 分配差异行）

| 检查项 | 结果 |
|---|---|
| differences.csv 本范围（9 模块）行数 | **1725** |
| core.csv 数据行数 | **1725** |
| A+B+C+D | 696 + 852 + 98 + 79 = **1725** |
| 差值 | **0**（闭合） |

按模块闭合：

| 模块 | differences 行 | A+B+C+D | 差值 |
|---|---:|---:|---:|
| algorithm | 132 | 132 | 0 |
| container | 977 | 977 | 0 |
| iterator | 89 | 89 | 0 |
| memory | 128 | 128 | 0 |
| tuple | 253 | 253 | 0 |
| utility | 46 | 46 | 0 |
| cstddef | 6 | 6 | 0 |
| cstdint | 85 | 85 | 0 |
| typeindex | 9 | 9 | 0 |
| **合计** | **1725** | **1725** | **0** |

按差异类型闭合：

| diff_type | differences 行 | A+B+C+D | 差值 |
|---|---:|---:|---:|
| reference_only | 468 | 468 | 0 |
| target_only | 701 | 701 | 0 |
| signature_mismatch | 528 | 528 | 0 |
| kind_mismatch | 26 | 26 | 0 |
| module_mismatch | 2 | 2 | 0 |

> 结论：**A+B+C+D = 1725 = 分配差异行 1725（严格相等）**；1725 行逐行保留，无合并/丢弃；重载组仅在 reason 上共用，CSV 行数不缩水。

## 13. 移交与下一步

- **1.0.4（A 实现）**：G1 allocator-extended 构造（19 行）+ G2 uses_allocator 特化（3 行）+ 适配器 alloc 构造 kind 行（1 行）→ 同步 container/cxx14 契约与正向/负向测试（均为 C++11 标准设施，C++98 可等价实现）。
- **1.0.5（B 边界）**：逐组复核 852 行 B 的边界写法与测试锚点，重点是 tag 载体互操作、0~8 元上限、透明查找、右值 get、minmax 按值 pair、shuffle 引擎。
- **1.0.3 剔除（D，79 行）**：① 内部名泄漏 4 行（§8.1，迁移/降可见性）；② C++17/超标准扩展 26 行（不纳入 std 兼容公开面，保留源码须单独扩展登记）；③ 内部符号/实现细节 17 行（reference 侧不要求提供）；④ 废弃/移除 18 行与 SD-6 宏 10 行（维持不提供）。
- **契约口径复核**：§9.1b R1–R9（lead 裁决后修订 contracts/extra-audit 的 A/B 判定）。
- **task-1（工具口径）**：§9.3 T1–T5；修完后 differences.csv 中预期 263 行 false mismatch + 33 行配对错位消失/降级，本分类 CSV 可重算对齐。

