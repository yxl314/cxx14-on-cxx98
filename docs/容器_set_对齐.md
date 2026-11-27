# 容器 set / multiset / unordered_set 对齐说明（GCC 6.4 → C++98）

本文件记录容器阶段任务 ④（task-27）的移植口径、公开面覆盖、已知差异、
测试覆盖与 el6 双编译器验证数据。三个头文件把 GCC 6.4 libstdc++ 的
`bits/stl_set.h`、`bits/stl_multiset.h`、`bits/unordered_set.h` 逐段改造成
C++98 可编译的同名设施，底层复用本库已完成的红黑树 / 哈希表。

对应产物：

| 本库文件 | GCC 6.4 来源（third_party 只读参考） | 说明 |
| --- | --- | --- |
| `src/include/cxx14/container/set.hpp` | `bits/stl_set.h`（898 行） | `cxx14::set` |
| `src/include/cxx14/container/multiset.hpp` | `bits/stl_multiset.h`（883 行） | `cxx14::multiset` |
| `src/include/cxx14/container/unordered_set.hpp` | `bits/unordered_set.h`（1436 行，取其中 `unordered_set` 部分） | `cxx14::unordered_set` |
| `src/tests/container_set_test.cpp` | — | set 自测（46235 checks） |
| `src/tests/container_multiset_test.cpp` | — | multiset 自测（13362 checks） |
| `src/tests/container_unordered_set_test.cpp` | — | unordered_set 自测（5575 checks） |
| `src/tests/negative/neg_container_set_*.cpp`、`neg_container_unordered_set_const_erase.cpp` | — | 5 条负向用例 |

GCC 的 `unordered_multiset` 与 `unordered_map`/`unordered_multimap` 属其它
任务族，本文件不提供；`multiset` 与 `set` 分别对应 GCC 的两个独立头文件。

## 1. 行数与保留口径

| 文件 | GCC 源行数 | 本库行数 | 公开成员数（含重载） | 备注 |
| --- | --- | --- | --- | --- |
| `set.hpp` | 898 | 900 | 约 60 | GCC 的 `#if __cplusplus >= 201103L` 分支按 C++14 面改造 |
| `multiset.hpp` | 883 | 896 | 约 60 | 与 set 同构，`*_equal` 语义 |
| `unordered_set.hpp` | 1436（`unordered_set` 部分约 700 行；其余为 unordered_multiset） | 1003 | 约 70 | 本库不含 unordered_multiset |

保留：类名 / 全部公开 typedef / 成员函数名与重载形状 / 成员声明顺序 /
Doxygen 注释（GCC 英文注释逐段保留，改造点以中文 `cxx14 补丁` 注释标出）。
改写：C++11 及以后语法（见 §2）。删除：GCC 概念检查宏、`_GLIBCXX_*`
宏、C++17/20 分支、`initializer_list` 形制、`unordered_multiset`。

## 2. 适配规则

1. `namespace std` → `namespace cxx14`；文件头保留 GCC GPL 头并追加
   cxx14 适配说明块。
2. 底层复用（只读，本任务未修改）：
   - `set/multiset` → `detail/container/tree.hpp` 的 `_Rb_tree`
     （`_M_insert_unique/_M_insert_equal/_M_insert_unique_/_M_insert_equal_`、
     范围插入、定长 `_M_emplace_*`、erase/find/count/equal_range/swap 等）；
   - `unordered_set` → `detail/container/hashtable.hpp` 的 `_Hashtable`
     （8 参数版：`_Key,_Value,_Alloc,_ExtractKey,_Equal,_Hash,_RehashPolicy,_Traits`）。
3. 支撑层（`detail/container/*`）名称映射：
   - `std::allocator<T>` → `detail::container::allocator<T>`；
   - `std::less<T>` / `std::equal_to<T>` → `detail::container::less/equal_to`
     （顶层 `cxx14::less` 由 smart_ptr 兼容层提供，容器聚合头在其之前包含，
     默认模板实参必须用 detail 层同名设施；语义一致）；
   - `hash<T>` 用顶层 `cxx14::hash`（`functional_hash.hpp`）；
   - `__gnu_cxx::__alloc_traits` → `__alloc_traits`；
     `rebind<U>::other` → `__alloc_rebind<A,U>::type`；
   - GCC 的 `_Identity` 复用 `detail/container/hashtable_policy.hpp` 的同名设施。
4. 右值引用：`set&&`/`value_type&&` → `cxx14::tag<T>` + `cxx14::move`：
   - 容器 tag 移动构造 / 赋值 O(1)（移动构造以源容器的比较器/哈希器/分配器
     构造后 swap；赋值 `clear()+swap`），不拷贝元素，元素类型不必可拷贝；
   - 元素 tag 插入（`insert(tag<value_type>)`）是**拷贝载体**：C++98 的
     `_Rb_tree`/`_Hashtable` 节点构造只接受 `const value_type&`，无法就地
     搬移；与 deque 等容器任务的既有约定一致。
5. 变参模板 `emplace`/`emplace_hint` → 0~8 元定长重载：set/multiset 转发
   `_M_emplace_unique/equal` 与 `_M_emplace_hint_*`；unordered_set 转发
   `_M_h.emplace`，emplace_hint 先构造 value_type 再 `_M_h.insert(hint,v)`。
   0 实参路径按 GCC `allocator::construct` 的 `T()` 语义**值初始化**
   （底层 tree/hashtable 的 0 元 emplace 用未初始化 `value_type __v;`，
   见 §7，本层已绕开）。
6. `constexpr`/`noexcept`/`=delete`/`using` 别名/`auto`/`decltype`/range-for：
   按 C++98 改写或去掉（C++98 分支原本不含这些）。
7. `initializer_list` 构造/赋值/插入不实现（C++98 无法模拟）。
8. C++17 的 node handle/extract/merge/insert_return_type 与 C++20 的
   `contains` 不实现。
9. **C++14 透明查找**（`set::find(const _Kt&)`、`unordered_set::find(const _Kt&)`
   等 `__cplusplus > 201103L` 分支）不实现：它依赖 C++14 透明比较器
   （`less<>`）与 tree/hashtable 的 `_M_*_tr` 内部，本库 functional 层明确
   不提供透明仿函数（见 `docs/容器基础设施.md`）；C++14 常规公开面不受影响。
   注意：`std::set` 的透明查找属 C++14（N3657），因此这里是**有意的
   子集边界**，文档化记录。
10. 分配器扩展构造（C++14）：默认/范围/拷贝版本按“指定分配器逐元素复制”
    实现（底层树/哈希表无该形参的拷贝构造，语义等价，复杂度 O(n)）；
    tag 移动+分配器在分配器相等时 O(1) 接管，否则逐元素复制。

## 3. 公开接口覆盖矩阵

### 3.1 `cxx14::set` / `cxx14::multiset`

| 成员 | 状态 | 说明 |
| --- | --- | --- |
| `key_type/value_type/key_compare/value_compare/allocator_type` | ✅ | |
| `pointer/const_pointer/reference/const_reference/iterator/const_iterator/reverse_iterator/const_reverse_iterator/size_type/difference_type` | ✅ | set/multiset 的 iterator 即 const_iterator（键只读） |
| `set()` / `set(comp,alloc)` / 范围 / 范围+comp+alloc / 拷贝 | ✅ | |
| `set(set&&)`（tag 载体） | ✅ | O(1) |
| `set(const allocator_type&)` / 拷贝+alloc / tag+alloc / 范围+alloc | ✅ | 逐元素复制（tag+alloc 分配器相等时 O(1)） |
| `operator=`（拷贝 / tag 移动） | ✅ | |
| `key_comp/value_comp/get_allocator` | ✅ | |
| `begin/end/rbegin/rend/cbegin/cend/crbegin/crend` | ✅ | |
| `empty/size/max_size` | ✅ | |
| `swap` + 非成员 `swap` | ✅ | O(1) |
| `insert(value)`（set 返回 pair，multiset 返回 iterator） | ✅ | |
| `insert(tag<value>)` | ✅ | 拷贝载体 |
| `insert(hint,value)` / `insert(hint,tag)` | ✅ | |
| `insert(first,last)` | ✅ | |
| `emplace()` / `emplace(a1..a8)` | ✅ | set 返回 pair，multiset 返回 iterator |
| `emplace_hint(pos)` / `emplace_hint(pos,a1..a8)` | ✅ | |
| `erase(pos)` / `erase(first,last)`（返回 iterator） | ✅ | C++11 后签名；底层 erase 返回 void，本层先取后继 |
| `erase(key)`（返回个数） | ✅ | |
| `clear` | ✅ | |
| `count/find/lower_bound/upper_bound/equal_range`（含 const） | ✅ | |
| `operator==/!=/</>/<=/>=` | ✅ | set 与 multiset 各自独立模板 |
| `initializer_list` 形制 | ❌ | 文档化边界 |
| C++14 透明查找 `_Kt` | ❌ | 文档化边界（§2.9） |
| C++17 extract/merge / C++20 contains | ❌ | 边界 |

### 3.2 `cxx14::unordered_set`

| 成员 | 状态 | 说明 |
| --- | --- | --- |
| `key_type/value_type/hasher/key_equal/allocator_type` | ✅ | 默认 `cxx14::hash<Key>` / `detail::container::equal_to<Key>` |
| 迭代器 typedef（iterator/const_iterator/local_*/const_local_*） | ✅ | |
| `unordered_set()` / `(n,hf,eql,a)` / 范围 / 拷贝 | ✅ | |
| `unordered_set(unordered_set&&)`（tag 载体） | ✅ | O(1) 交换桶/链 |
| `(const allocator_type&)` / 拷贝+alloc / tag+alloc / 范围+alloc | ✅ | 逐元素复制；tag+alloc 分配器相等时 O(1) |
| `operator=`（拷贝 / tag 移动） | ✅ | |
| `get_allocator/hash_function/key_eq` | ✅ | |
| `empty/size/max_size` | ✅ | max_size 用值类型分配器上界近似（底层未暴露节点分配器 max_size） |
| `begin/end/cbegin/cend` | ✅ | |
| `insert(value)`（pair）/ `insert(tag)` | ✅ | tag 为拷贝载体 |
| `insert(hint,value)` / `insert(hint,tag)` / `insert(first,last)` | ✅ | hint 被忽略（底层无 hint 语义） |
| `emplace()` / `emplace(a1..a8)`（pair） | ✅ | 0 元值初始化（底层绕开，见 §7） |
| `emplace_hint(pos[,…])` | ✅ | 先构造再插入（hint 忽略） |
| `erase(pos)` / `erase(iterator)` / `erase(first,last)`（返回 iterator） | ✅ | |
| `erase(key)`（返回个数） | ✅ | |
| `clear` / `swap` + 非成员 `swap` | ✅ | |
| `find/count/equal_range`（含 const） | ✅ | |
| 桶接口：`bucket_count/max_bucket_count/bucket_size/bucket/begin(n)/end(n)/cbegin(n)/cend(n)` | ✅ | begin/end(n) 映射 `local_begin/local_end` |
| 哈希策略：`load_factor/max_load_factor`（get/set）/`rehash/reserve` | ✅ | 本层有 load-factor 兜底（§7） |
| `operator==/!=` | ✅ | 按公开语义实现（大小相等且 x 每个元素在 y 中） |
| `initializer_list` / C++14 透明查找 / C++17 / C++20 | ❌ | 同 set |

## 4. 复杂度（与 GCC 6.4 一致）

- set/multiset：插入/删除/查找 O(log n)；范围构造 O(n log n)（有序输入 O(n)）；
  迭代中序遍历 O(n)；tag 移动构造/赋值 O(1)；swap O(1)。
- unordered_set：单元素插入/删除/查找平均 O(1)、最坏 O(n)（桶内链）；
  rehash O(n)；tag 移动 O(1)（移动构造会分配一个初始 bucket 数组，
  与源容器交换，节点零拷贝）；元素插入可能触发 rehash 使迭代器失效、
  元素引用/指针保持有效（与标准一致）。
- set/multiset 插入不使迭代器失效；删除只失效被删元素（与标准一致，
  测试覆盖）。

## 5. 测试覆盖

`src/tests/container_set_test.cpp`（46235 checks）：
类型别名静态检查、构造族全量（含分配器扩展）、赋值、观察器、迭代器
（含 reverse/cbegin 族/erase 返回后继）、容量、插入全形式、emplace 0~8、
emplace_hint 0~8、erase 三形式、clear/swap、查找全形式、比较运算符、
分配计数配平（构造/拷贝/tag 移动/交换/析构，0 泄漏）、异常安全
（分配失败 / 元素拷贝抛出 → 容器不变且无泄漏）、有状态比较器与
不可默认构造比较器（拷贝/tag 移动/swap 保留状态）、键不可拷贝时容器
tag 移动、随机 2000 步操作序列与有序 vector 模型逐步对照。

`src/tests/container_multiset_test.cpp`（13362 checks）：同上，重复键语义
（insert 返回 iterator、count/equal_range/erase(key) 计数、
相等元素连续、随机模型含重复键、erase(begin)/erase(--end)）。

`src/tests/container_unordered_set_test.cpp`（5575 checks）：完整公开面 +
桶接口遍历（`sum(bucket_size)==size`、local_iterator 与 bucket 一致性）、
load_factor/max_load_factor（0.5/2.0）不变量、rehash/reserve、引用稳定性、
有状态/不可默认构造哈希器/判等器、分配计数、分配失败/哈希抛出异常安全、
tag 移动、键不可拷贝 tag 移动、随机 1500 步操作序列对照 vector 模型
（含 erase 后继续插入的序列）。

负向测试（`src/tests/negative/`，`NEG-EXPECT`+`NEG-LINE`，el6 双编译器 PASS）：

| 用例 | 期望拒绝的行为 |
| --- | --- |
| `neg_container_set_write_key.cpp` | 通过 set iterator 改写键（键只读） |
| `neg_container_set_insert_iterator.cpp` | `s.insert(s.begin())`（迭代器不是 value_type） |
| `neg_container_set_assign_value.cpp` | `s = 42`（无单值赋值重载） |
| `neg_container_unordered_set_const_erase.cpp` | const 容器 erase |
| `neg_container_set_extract.cpp` | C++17 extract（未实现，无此成员） |

## 6. 已知边界 / 与 GCC 源的可观察差异

1. 无 `noexcept`/`constexpr` 标注（C++98）。
2. 无 `initializer_list` 形制（`set<int> s = {1,2}` 不可用）。
3. tag 元素插入是拷贝语义；容器 tag 移动不拷贝元素（见 §2.4）。
4. 无 C++14 透明查找（§2.9）、无 C++17/20 接口。
5. `unordered_set::max_size()` 为值类型分配器上界近似（GCC 用节点分配器）。
6. unordered 容器固定缓存 hash code（`_Hashtable_traits<true,true,true>`），
   语义不变，节点多存一份 hash code。
7. 分配器扩展拷贝构造 O(n)（底层无该构造，见 §2.10）。
8. 有状态 hasher/key_equal 的 `swap`/拷贝赋值：底层 hashtable 的
   `_Hashtable::swap` 尚未交换 `_Hash_code_base`（hasher/equal），因此
   **状态化哈希器下 swap 后容器内部哈希器与元素不匹配**；本任务未改底层，
   测试只断言元素被交换与 functor 未被交换（已知边界），待 task-30
   按 GCC 6.4 C++14 分支重做 hashtable 后复验/去绕开。

## 7. 底层 hashtable 缺陷观察（task-27 上报，待 task-30 重做后复验）

以下问题均在 `src/include/cxx14/detail/container/hashtable.hpp` /
`hashtable_policy.hpp`（task-23 已合入 main 的只读层）。按 lead 指示本任务
不修改底层，只在 `unordered_set` 适配层做临时绕开，均标注 `cxx14 补丁` /
“临时防御”字样：

| # | 现象 | 根因 | 本层临时绕开 |
| --- | --- | --- | --- |
| 1 | 删除某 bucket 末节点后再向该 bucket 插入 → SIGSEGV（随机 insert/erase 序列必现，gdb 栈 `_M_insert_bucket_begin`） | `_M_remove_bucket_node` 无条件 `_M_buckets[bkt]=__n->_M_nxt`；若后继属于别的 bucket，`buckets[bkt]` 指向别的 bucket 节点，该节点再删后悬垂；`_M_insert_bucket_begin` 扫描全局链解引用 0 | `erase` 后 `_M_rebuild_buckets_after_erase()` 强制重建桶链（O(n)/次 erase，临时，待任务修复） |
| 2 | const 容器 `find`/`equal_range` 无法编译 | hashtable 的 const `find/equal_range` 用 `const _Node*` 构造只收非 const 指针的 `_Node_const_iterator` | `_M_h` 声明为 `mutable`，const 查询走非 const 重载再转 const_iterator（临时，待修） |
| 3 | `max_load_factor(0.5)` 后插入 100 个得到 bucket_count=127、load_factor≈0.787 > 0.5 | `_Prime_rehash_policy::_M_need_rehash` 把 `_M_next_resize` 夹取到至少 `bucket_count`（GCC 语义是 `floor(bucket_count*max_load_factor)`），实际按 load<1.0 才 rehash | `_M_fix_load_factor()` 在插入/构造/赋值后若 `load_factor()>max_load_factor()` 则倍增 rehash（临时，待修） |
| 4 | 有状态 hasher/equal 在 `swap`/拷贝赋值后丢失（内部哈希器与元素不匹配） | `_Hashtable::swap` 只交换桶/链/分配器/rehash policy，不交换 `_Hash_code_base`；`operator=` 走“拷贝+swap”同样丢状态 | 无（本任务不改底层、不实现容器 swap 语义）；测试记录为已知边界（§6.8） |
| 5 | 0 实参 `emplace()` 对 `int` 等类型插入不确定值 | hashtable `emplace()` 内部 `value_type __v;` 是默认初始化（GCC 走 allocator `construct` 的 `T()` 值初始化） | `unordered_set::emplace()` 值初始化后走 `insert`（set/multiset 侧因 `_Rb_tree` 同样问题也在适配层绕开） |
| 6 | valgrind 报 4 处未初始化值读取（构造路径，功能暂未观察到错误） | `_Hashtable` ctor 成员初始化顺序：`_M_bucket_count` 的初始化器调用 `_M_rehash_policy._M_next_bkt()`，而 `_M_rehash_policy` 尚未构造（声明在其后） | 无（底层，不改）；已记入 §8，待 task-30 复验 |

## 8. el6 双编译器验证数据

命令（el6，`/tmp/container-set` 与提交内容按 sha256 校验一致）：

```
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
python3.11 src/tools/run_negative_tests.py --repo src --cxx <cxx> --jobs 2
```

| 门禁项 | g++ 4.4.7 | g++-9.1.1 |
| --- | --- | --- |
| 自测 TU | 45/45 PASS | 45/45 PASS |
| 编译警告 | 0（硬门禁） | 0（硬门禁） |
| 负向测试 | 67/67 PASS | 67/67 PASS |
| layout guard / port audit | 全部通过 | 全部通过 |
| 结论 | PASS | PASS |

（el6 同时被多个任务复用，并行压测时 `atomic_cxx14_compat_test` 偶发
RUN-FAIL；空载重跑 g++ 全量 45/45 PASS。本任务容器相关 TU 在两次运行
中均 PASS。）

另：三个容器自测在 el6 g++ 4.4.7 下单独运行结果：
`container_set_test` 46235 checks / 0 failures、`container_multiset_test`
13362 checks / 0 failures、`container_unordered_set_test` 5575 checks /
0 failures；`container_hashtable_test`（task-23 既有）保持 PASS（底层未改）。

valgrind-3.8.1（`-O1 -g`，`--leak-check=full -q`）对 `container_unordered_set_test`
（含 erase 后继续插入的随机序列）结果：无非法读写、无 definite/indirect 泄漏
（本任务适配层无分配泄漏）；仅 4 处 "Conditional jump or move depends on
uninitialised value(s)"，全部落在 hashtable 构造的**成员初始化顺序**：
`_Hashtable` ctor 在 `_M_bucket_count(...)` 初始化器里调用
`_M_rehash_policy._M_next_bkt()`，但 `_M_rehash_policy` 声明在
`_M_bucket_count` 之后、此时尚未构造（hashtable.hpp:494/529 →
hashtable_policy.hpp:327）。属底层缺陷（观察清单 §7 #6），本任务不改底层，
待 task-30 重做后复验。

## 9. 复现

```
# 在 el6 上（本机不编译/运行）
rsync -az --exclude .git <工作副本>/ el6:/tmp/container-set/
ssh el6 'cd /tmp/container-set && python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2'
ssh el6 'cd /tmp/container-set && python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2'
```
