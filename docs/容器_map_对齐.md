# map / multimap / unordered_map 对齐说明（task-28）

> 任务：在纯 C++98 环境（`-std=c++98`，GCC 4.4.7 与 g++-9.1.1）提供 C++14 公开面的
> `cxx14::map` / `cxx14::multimap` / `cxx14::unordered_map`。
> 实现方式：**直接拷贝 GCC 6.4 libstdc++ 源码改造**（`bits/stl_map.h`、
> `bits/stl_multimap.h`、`bits/unordered_map.h`，namespace `std` → `cxx14`），
> 底层复用 task-23 的 `detail/container/tree.hpp`（`_Rb_tree`）与
> `detail/container/hashtable.hpp`（`_Hashtable`），支撑层复用 task-22 的
> `detail/container/*`。GCC 参考源只读：`src/third_party/gcc-6.4/include/c++/6/bits/`。
>
> 流程约定：honor / 开发机不编译不运行；全部编译、测试、valgrind 在 **el6** 完成。

## 0. 交付清单

| 文件 | 行数 | 说明 |
|---|---|---|
| `src/include/cxx14/container/map.hpp` | 895 | `cxx14::map`（GCC `stl_map.h` 改造） |
| `src/include/cxx14/container/multimap.hpp` | 677 | `cxx14::multimap`（GCC `stl_multimap.h` 改造） |
| `src/include/cxx14/container/unordered_map.hpp` | 895 | `cxx14::unordered_map`（GCC `unordered_map.h` 改造，包 `_Hashtable`） |
| `src/include/cxx14/container/container.hpp` | +6 | 追加三个公共细头 include（与其他容器任务共用，lead 整合） |
| `src/tests/container_map_test.cpp` | 599 | map 自测（14 组） |
| `src/tests/container_multimap_test.cpp` | 466 | multimap 自测（13 组） |
| `src/tests/container_unordered_map_test.cpp` | 576 | unordered_map 自测（15 组） |
| `src/tests/negative/neg_container_*.cpp` | 6 个文件 | 负向用例（NEG-EXPECT + NEG-LINE） |
| `docs/容器_map_对齐.md` | 本文件 | 对齐说明与验证数据 |

GCC 源行保留统计（非空行、规范化空白后逐行精确匹配本库文件）：

| GCC 6.4 源 | 非空行 | 本库行数 | 逐字（规范化）保留行 | 保留率 |
|---|---:|---:|---:|---:|
| `bits/stl_map.h`（1371 行） | 1255 | 895 | 658 | 52.4% |
| `bits/stl_multimap.h`（1036 行） | 939 | 677 | 466 | 49.6% |
| `bits/unordered_map.h`（1793 行，仅 unordered_map 部分） | 1607 | 895 | 792 | 49.3% |

保留率未满 100% 的原因（均为任务要求的 C++98 改写，逐条列在 §2）：
右值引用/完美转发 → tag/rvalue；变参模板 emplace → 0~8 元定长；`constexpr`/
`noexcept`/`using` 别名/`= delete`/`auto`/`decltype`/initializer_list 去掉；
C++17 透明查找/node handle 接口整体不实现；`std::` 名字换成本库支撑层限定名。

## 1. 设计约定

- **命名空间**：公共类放 `cxx14`；底层结构 `_Rb_tree`/`_Hashtable`/`_Select1st`/
  `_Prime_rehash_policy` 在 `cxx14::detail::container`，容器头内以限定名使用，
  不提升到 `cxx14` 顶层（避免与 smart_ptr 兼容层的 `cxx14::less` 等冲突）。
- **value_type = `pair<const _Key, _Tp>`**：与 GCC 一致；`key` 只读、`operator[]`
  返回 `mapped_type&`。pair 类型用支撑层 `cxx14::pair`（namespace `cxx14`）。
- **默认模板参数**：
  - map/multimap：`_Compare = detail::container::less<_Key>`（顶层 `cxx14::less`
    由 smart_ptr 兼容层占用，容器单独包含时不可用，故公开默认参数用 detail 名）；
  - unordered_map：`_Hash = cxx14::hash<_Key>`、`_Pred = cxx14::equal_to<_Key>`
    （二者为支撑层顶层公共名），`_Alloc = detail::container::allocator<...>`。
- **移动语义**：C++98 无右值引用，按全库约定用 `cxx14::tag<T>`：
  - `map`/`multimap` 的 tag 移动构造/赋值 O(1) 交换整棵树（比较器/分配器状态
    随 `_Rb_tree::swap` 一起转移，源容器变空）；
  - `unordered_map` 的 tag 移动构造 O(1)：按源容器的 hasher/key_equal/allocator
    初始化后交换存储（支撑层 `_Hashtable::swap` 不交换 hasher/eq，见 §4.3）；
  - 元素级 `insert(tag<value_type>)` 按 C++98 拷贝语义实现（树/哈希节点本就用
    拷贝构造）；`emplace` 是真正就地构造 `pair<const Key,T>` 的路径。
- **emplace 定长 0~8 元**：
  - 0/1/2 元直接交给 `_Rb_tree::_M_emplace_unique/equal` / `_Hashtable::emplace`，
    由 `value_type(args...)` 构造（`pair` 0/1/2 参构造）；
  - 3~8 元表示 `(key, mapped 构造实参...)`：先 `mapped_type(__a2, ...)` 构造
    mapped，再 `pair(key, mapped)`；**与 GCC piecewise emplace 的可观察结果一致**，
    但 C++98 下多一次 mapped 拷贝（见 §4.1）。

## 2. GCC 6.4 源 → 保留 / 改写 / 跳过矩阵

### 2.1 `bits/stl_map.h` → `map.hpp`

| GCC 部分 | 处理 |
|---|---|
| 类名 `map`、成员 `_M_t`、`value_compare`、公开 typedef 顺序、全部文档注释结构 | **保留** |
| `_Rb_tree` 类型选择：`_Rb_tree<key_type, value_type, _Select1st<value_type>, key_compare, _Pair_alloc_type>` | **保留**（`_Select1st` 来自支撑层 `hashtable_policy.hpp`；map 头显式 include 该策略头取得该设施） |
| 构造族（默认、`(comp, alloc)`、copy、range、`(comp,alloc)` range） | **保留**；`_Pair_alloc_type(__a)` 用 `__alloc_rebind` 改写 |
| `map(map&&)` / `operator=(map&&)` / `insert(value_type&&)` / `operator[](key&&)` | **改写**为 `tag<map>` / `tag<value_type>` / `tag<key_type>` 载体（§1） |
| `initializer_list` 构造/赋值/插入 | **跳过**（C++98 无法模拟；多元素初始化用 range + 定长构造替代） |
| `emplace`/`emplace_hint`（C++11 variadic + piecewise） | **改写**为 0~8 元定长重载（§1，3~8 元由 mapped 构造，§4.1） |
| `at` / `operator[]` 的默认构造插入语义 | **保留**（C++98 分支原实现 `insert(__i, value_type(__k, mapped_type()))`） |
| `erase` 返回迭代器（GCC C++11 分支 / DR130） | **改写**：底层 `_Rb_tree::erase` 是 C++98 `void`，map 顶层先取 `next` 再删，恢复 C++14 返回值 |
| `key_comp/value_comp`、`find/count/lower_bound/upper_bound/equal_range`（含 const） | **保留** |
| C++14 透明查找（`_Kt`/`is_transparent` 重载） | **跳过**（C++98 无 SFINAE 探测；任务未要求） |
| `constexpr`/`noexcept`/`= delete`/`using`/`nullptr`/`std::move`/`std::forward` | C++98 化：去掉或换 tag/`cxx14::move` |
| C++17 `insert_or_assign`/`try_emplace`/`merge`/`extract`/node handle | **跳过**（公开面按 GCC 6.4 C++14 实际接口，不补） |
| 非成员比较六件套 + `swap` | **保留**（`equal`/`lexicographical_compare` 用支撑层算法） |

### 2.2 `bits/stl_multimap.h` → `multimap.hpp`

与 map 同构，差异：

| GCC 部分 | 处理 |
|---|---|
| 全部 `*_unique` → `*_equal`（`_M_insert_equal`/`_M_emplace_equal`/`_M_emplace_hint_equal`） | **保留**（重复键语义、`count/equal_range` 返回完整等值区间） |
| `insert` 返回 `iterator`（不是 `pair<iterator,bool>`） | **保留** |
| `emplace`/`emplace_hint` 返回 `iterator` | **保留**；0~2 元走 `_Rb_tree`，3~8 元 mapped 构造后 `_M_insert_equal` |
| `operator[]` / `at` | **不存在**（标准规定；负向用例 `neg_container_multimap_subscript.cpp` 验证） |
| 其余构造/迭代器/erase/swap/比较 | 同 map |

### 2.3 `bits/unordered_map.h` → `unordered_map.hpp`

GCC 6.4 的 `unordered_map` 以 `_Hashtable` 为基类，operator[]/at 等由
`_Map_base` 等 mixin 提供；本库 task-23 的 C++98 `_Hashtable` 不含 mixin。
因此本实现保持 GCC 的**类名/成员 `_M_h`/公开接口顺序/文档注释结构**，改为
「持有 `_Hashtable _M_h` 成员 + 包装方法」的等价结构：

| GCC 部分 | 处理 |
|---|---|
| `__umap_hashtable` 别名 | 改写为类内嵌套 typedef：`_Hashtable<_Key, value_type, _Alloc, _Select1st<value_type>, _Pred, _Hash, _Prime_rehash_policy, _Hashtable_traits<false,false,true>>` |
| 全部公开 typedef（key/mapped/value/hasher/key_equal/allocator/pointer…/local_iterator） | **保留**；`mapped_type` 直接 `_Tp`（支撑层 `_Hashtable` 无该 typedef） |
| 构造族（默认、`(n,hf,eq,a)`、range、copy、allocator、copy+alloc、range+alloc） | **保留**；移动构造/赋值改 tag（§1） |
| `insert`（value/hint/range）、`emplace` 0~8、`emplace_hint` | **保留语义**；emplace_hint 因支撑层无 hint 接口，退化为「emplace 后取 first」（hint 可忽略是标准允许的） |
| `operator[]` / `at` | **保留语义**，在包装层实现（find + insert default / find + throw `std::out_of_range`） |
| bucket API：`bucket_count/max_bucket_count/bucket_size/bucket/begin(n)/end(n)/cbegin(n)/cend(n)` | **保留**（映射到 `_Hashtable` 的 local iterator） |
| `load_factor/max_load_factor/rehash/reserve` | **保留**；每次插入后额外维护负载因子不变量（§4.3） |
| `hash_function/key_eq`、`find/count/equal_range`（含 const）、`erase`（pos/range/key）、`clear`、`swap` | **保留**；const 查找与 erase 有支撑层绕开（§4.3） |
| `==`/`!=` | **保留**（GCC 用 `_M_h._M_equal` 私有 helper；本库在包装层按「size + 逐元素 find/值比较」实现，语义相同 O(n)） |
| C++17 `try_emplace`/`insert_or_assign`/`merge`/`extract`/node handle、C++20 `contains`/`erase_if`、C++14 透明查找 | **跳过**（文档固化） |

### 2.4 底层复用（只读，不改）

| 依赖 | 用途 |
|---|---|
| `detail/container/tree.hpp` `_Rb_tree` | map/multimap 的节点、迭代器、insert/emplace/erase/find/bounds/swap/copy |
| `detail/container/tree.hpp` `_Select1st` 所在策略头 | map/multimap 的 key 提取器 |
| `detail/container/hashtable.hpp` `_Hashtable` | unordered_map 的桶/节点/迭代器/local iterator/rehash/insert/erase/find |
| `detail/container/{allocator,memory,iterator,algorithm,pair,functional,functional_hash}.hpp` | 分配器/traits/工具算法/pair/hash |

## 3. C++14 公开接口覆盖矩阵

图例：✓ 实现；— 标准无此接口；skip = 明确不实现（C++17/20 或 initializer_list 等）。

### 3.1 map

| 接口 | 状态 | 接口 | 状态 |
|---|---|---|---|
| 成员类型（key/mapped/value/key_compare/allocator/…） | ✓ | `begin/end/rbegin/rend` 及 const 形态 | ✓ |
| 默认 / `(comp, alloc)` / copy / tag move / range / range+comp+alloc | ✓ | `cbegin/cend/crbegin/crend` | ✓ |
| `operator=`（copy/tag，含自赋值） | ✓ | `empty/size/max_size` | ✓ |
| `get_allocator` | ✓ | `at` / `operator[]`（含 tag key） | ✓ |
| `insert(value)` / `insert(hint,value)` / `insert(range)` / tag value | ✓ | `emplace` 0~8 / `emplace_hint` 0~8 | ✓ |
| `erase(pos)` 返回 iterator / `erase(range)` / `erase(key)` | ✓ | `clear` / `swap` / 非成员 `swap` | ✓ |
| `count/find/equal_range/lower_bound/upper_bound`（含 const） | ✓ | `key_comp/value_comp` | ✓ |
| 非成员 `== != < > <= >=` | ✓ | `insert_or_assign/try_emplace/extract/merge/node handle` | skip |
| `initializer_list` 构造/赋值/insert | skip | 透明查找（`is_transparent`） | skip |

### 3.2 multimap

| 接口 | 状态 | 接口 | 状态 |
|---|---|---|---|
| 同 map 的类型/构造/赋值/迭代器/容量 | ✓ | `insert` 各形态（返回 iterator） | ✓ |
| `emplace` 0~8 / `emplace_hint` 0~8（重复键允许） | ✓ | `erase(pos/range/key)`、`clear/swap` | ✓ |
| `count/find/equal_range/lower_bound/upper_bound`（等值区间完整） | ✓ | `key_comp/value_comp`、六个比较运算、非成员 swap | ✓ |
| `operator[]` / `at` | —（标准不提供） | C++17/20 接口、initializer_list、透明查找 | skip |

### 3.3 unordered_map

| 接口 | 状态 | 接口 | 状态 |
|---|---|---|---|
| 类型别名（含 local_iterator/const_local_iterator） | ✓ | 默认/`(n,hf,eq,a)`/range/copy/tag move/allocator 构造族 | ✓ |
| `operator=`（copy/tag） | ✓ | `get_allocator`、`hash_function`、`key_eq` | ✓ |
| `begin/end/cbegin/cend` | ✓ | `empty/size/max_size` | ✓ |
| `insert(value/hint/range/tag)`、`emplace` 0~8、`emplace_hint` 0~8 | ✓ | `erase(pos/range/key)`、`clear/swap`、非成员 swap | ✓ |
| `at` / `operator[]`（含 tag key） | ✓ | `find/count/equal_range`（含 const） | ✓ |
| `bucket_count/max_bucket_count/bucket_size/bucket` | ✓ | `begin(n)/end(n)/cbegin(n)/cend(n)` local iterator | ✓ |
| `load_factor/max_load_factor`（get/set） | ✓ | `rehash/reserve` | ✓ |
| 非成员 `==/!=` | ✓ | C++17/20 接口、initializer_list、透明查找 | skip |

## 4. 与 GCC 6.4 的可观察差异与限制

### 4.1 emplace 3~8 元的 mapped 构造

GCC 用 `piecewise_construct` + tuple 把 key 与 mapped 构造实参分别就地转发进
`pair<const Key,T>`；C++98 的支撑层 `pair` 无 piecewise 构造，故本实现先构造
`mapped_type(__a2,...)` 再 `pair(key, mapped)`。**最终元素值与 GCC 相同**，但
mapped 多一次拷贝（因此 mapped_type 必须可拷贝，不能借助 emplace 插入纯
move-only mapped；这是 task-22/23 支撑层的固有限制，文档固化）。
`map<int, MoveOnly>` 这类纯 move-only mapped 仍可通过容器级 tag 移动整体搬迁，
但不能单元素插入；与 deque/list 等 C++98 改造容器的限制一致。

### 4.2 tag 移动语义（C++98 载体）

- `map`/`multimap`：tag 构造 O(1) 接管树；tag 赋值 O(1)（clear+swap）。源容器变空，
  比较器/分配器状态随 swap 转移。
- `unordered_map`：tag 构造 O(1) 接管桶/节点，保留 hasher/key_equal/allocator 状态；
  **tag 赋值是 O(n) 拷贝**（支撑层 `_Hashtable` 的 swap 不交换 hasher/eq，无法在
  不丢失状态的前提下 O(1) 交换；见 §4.3）。
- 元素级 `insert(tag<value_type>)` 是拷贝语义（C++98 无移动构造）；测试按拷贝计数
  验证，不承诺零拷贝。

### 4.3 支撑层 `_Hashtable` 缺陷与包装层绕开（task-23 只读层）

开发中用 unordered_map 全套自测/随机序列 + valgrind 暴露了 5 个 `detail/container/hashtable.hpp`
缺陷（已上报 lead，并作为回归素材放在 `/home/wpx/桌面/shared-artifacts/`；
lead 已转 task-23 负责人统一修复，本任务**不修改**该只读头）：

1. **erase 破坏 bucket 头（内存安全）**：`_M_remove_bucket_node` 删除 bucket 头后
   直接令 `_M_buckets[bkt] = _n->_M_nxt`，即使下一节点属于别的 bucket；后续
   insert/local 迭代可能把外部节点当 bucket 头并解引用已释放节点（实测段错误）。
   包装层绕开：`erase` 后 `_M_h.rehash(0)` 重建桶链（节点不迁移，其它元素引用/
   指针仍有效，仅一次 O(n) 重排）。
2. **const `find/equal_range` 编译失败**：`_Hashtable::find() const` 把 `const _Node*`
   传给只接受非 const 的 `_Node_const_iterator`（GCC 4.4 报 no matching ctor）。
   包装层绕开：const 查找经 `const_cast` 走非 const 查找再转 const_iterator。
3. **load_factor 不变量失效**：`max_load_factor(0.5)` 后插 100 个实测
   bucket_count=127、load_factor≈0.787；`_Prime_rehash_policy` 的 `_M_next_resize`
   维护有误。包装层绕开：每次插入后若超限主动 rehash。
4. **`_Hashtable::swap` 不交换 hasher/key_equal**：导致有状态哈希器在 tag 移动/
   赋值/swap 后丢失。包装层绕开：tag 构造按源 hasher/eq 初始化再换存储；copy/tag
   赋值用「析构 + placement-new 拷贝」保留状态；**public `swap` 仍不交换
   hasher/key_equal**（支撑层限制，与 GCC 6.4 可观察差异：GCC 的
   `unordered_map::swap` 会交换 hasher/eq；本文档固化该差异，待支撑层修复后复验）。
5. **`_Hashtable(n, hf, eq, a)` 构造读未初始化值（UB）**：构造函数初始化列表里
   `_M_bucket_count(__n < 1 ? 1 : _M_rehash_policy._M_next_bkt(__n))` 在
   `_M_rehash_policy` 成员尚未构造时读取它（成员声明顺序 policy 在 count 之后）；
   valgrind 报 "Conditional jump depends on uninitialised value"。包装层绕开：
   构造一律先 `_M_h(0, hf, eq, a)` 再显式 `rehash(n)`；range 构造同理。

修复落地后建议动作：task-30（feat/container-hashtable-cxx14）按 GCC 6.4 C++14
分支重做 hashtable 并合入 main 后，rebase main → 删除 `_M_rehash_if_needed`
防御、erase 后 `_M_repair_buckets`、const_cast 查找、构造 rehash 绕开与
swap/赋值状态修正 → el6 双编译器重新全量复验（见 §9 待办）。

### 4.4 其它差异

- `unordered_map::max_size()` 返回分配器 `max_size()`（值类型分配器），未扣除
  节点开销，比 GCC 的节点分配器 `max_size` 略大；标准只要求上界，不影响使用。
- `unordered_map::emplace_hint` 忽略 hint（支撑层无 hint 插入；标准允许忽略提示）。
- `map/multimap` 的 `insert(hint,...)` 保留 hint 优化路径（`_Rb_tree::_M_insert_unique_/
  _M_insert_equal_`）。
- 分配器传播（POCCA/POCMA/POCS）按 task-22 的 C++98 简化契约恒不传播；
  `copy` 保留源分配器值，`swap` 要求两容器分配器相等（与 C++98 标准一致）。
- 迭代器/引用失效语义与 GCC 6.4 一致：map/multimap 插入不失效迭代器、erase 只失效
  被删元素；unordered_map 插入可能 rehash 使迭代器失效、但引用/指针保持有效
  （自测 §13 验证 rehash 后引用仍有效）。
- 比较器/哈希器有状态：map/multimap/unordered_map 的 `key_comp/value_comp/
  hash_function/key_eq` 均保留构造时的状态；copy/tag 移动后状态保留（unordered
  的 public swap 除外，见 §4.3-4）。

## 5. 复杂度（与 GCC 6.4/标准一致）

| 操作 | map/multimap | unordered_map |
|---|---|---|
| 查找/插入/删除单个元素 | O(log n) | 平均 O(1)，最坏 O(n)（哈希冲突） |
| `operator[]`/`at` | O(log n) | 平均 O(1) |
| 范围遍历 | O(n) | O(n)（每个 bucket 内局部遍历 O(bucket_size)） |
| `rehash(n)` | — | O(n) |
| `reserve(n)` | — | O(n) |
| `swap` | O(1)（交换树根/计数） | 包装层 O(1)（`_Hashtable::swap`），但 hasher/eq 不交换（§4.3） |
| 拷贝构造/赋值 | O(n) | O(n) |
| tag 移动构造 | O(1) | O(1) |
| tag 移动赋值 | O(1) | O(n)（§4.2） |

## 6. 测试覆盖

### 6.1 正向自测（`src/tests/`，el6_ci 自动发现）

- `container_map_test.cpp`（14 组）：类型/构造族/赋值/tag 移动、insert 全形态（含重复键）、
  emplace 0~8/emplace_hint、at/operator[]（插入语义/越界异常/tag key）、迭代器全矩阵、
  find/count/bounds/equal_range（含 const）、erase（返回值/范围/键）、clear/swap/六个比较、
  有状态比较器、分配计数配平（100 元素 + copy/assign/swap/clear）、异常安全（元素拷贝抛出）、
  迭代器稳定性、2000 步随机操作与 `std::map` 模型逐步对照、Counted 生命周期。
- `container_multimap_test.cpp`（13 组）：重复键语义、等值区间完整性（`equal_range` 逐元素、
  `count`）、insert 返回 iterator、emplace 0~8、erase(key) 返回删除数、有状态比较器、
  分配计数、异常安全、迭代器稳定性、2000 步随机与 `std::multimap` 模型对照、生命周期。
- `container_unordered_map_test.cpp`（15 组）：构造族/tag（含有状态 hasher/eq 保留）、
  insert/emplace/emplace_hint、at/operator[]、全元素遍历、find/count/equal_range、
  bucket API 与 local iterator 完整性（200 元素逐桶校验）、load_factor/max_load_factor/
  rehash/reserve 不变量、erase/clear/swap/==、分配计数、异常安全、rehash 后引用/指针有效、
  3000 步随机与 `std::map` 模型对照、生命周期。

### 6.2 负向用例（`src/tests/negative/`，必须编译失败）

| 用例 | 拒绝点 |
|---|---|
| `neg_container_map_at_bad_key.cpp` | `map::at` 键类型不匹配（无隐式转换） |
| `neg_container_multimap_subscript.cpp` | multimap 无 `operator[]` |
| `neg_container_map_insert_or_assign.cpp` | C++17 `insert_or_assign` 不在 C++14 公开面 |
| `neg_container_unordered_map_bucket_bad_key.cpp` | `bucket()` 键类型不匹配 |
| `neg_container_map_const_key_modify.cpp` | `pair<const Key,T>` 的 key 只读，迭代器不能改 key |
| `neg_container_map_emplace_too_many.cpp` | emplace 定长 0~8：9 元无重载 |

## 7. el6 双编译器验证数据

验证树：从 honor 分支导出干净树同步到 el6 `/tmp/container-map`；工具
`src/tools/el6_ci.py`（等价 ctest 全门禁）。命令见 §8。

| 项 | GCC 4.4.7（el6 默认） | g++-9.1.1（el6 /usr/local/bin/g++-9） |
|---|---|---|
| 自测 TU（src/tests/*.cpp） | **51/51 PASS** | **51/51 PASS** |
| 编译警告（-Wall -Wextra -pedantic） | **0** | **0** |
| negative_tests | **79/79 PASS** | **79/79 PASS** |
| layout_guard | PASS | PASS |
| port_audit | PASS | PASS |
| GCC 原生套件 gate | PASS | PASS |
| el6_ci 总结论 | **PASS** | **PASS** |
| valgrind-3.8.1（3 个新自测，g++4.4.7 构建） | 0 error / 0 leak | —（el6 无 sanitizer 运行库；valgrind 用 4.4.7 构建） |

说明：验证树已 rebase 到 main `68871fc`（stack/queue 等容器已合入）。
自测 51 = main 既有 48 + 本任务新增 3；负向 79 = main 既有 73 + 本任务 6。两个编译器的运行时不使用 sanitizer（el6 无
ASAN/UBSAN 运行库）；内存安全另以 valgrind-3.8.1 对 3 个新自测做全量检查，
结果 0 error / 0 leak（g++4.4.7 `-g -O0` 构建）。

## 8. 复现命令（el6）

```bash
# 同步仓库到 el6 /tmp/container-map（tar/rsync 任选）
cd /tmp/container-map
python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2

# 单项门禁
python3.11 src/tools/run_negative_tests.py --repo src --cxx g++ --jobs 2
python3.11 src/tools/check_layout.py --repo src
python3.11 src/tools/port_audit.py

# valgrind（g++4.4.7，-g -O0）
g++ -std=c++98 -g -O0 -pthread -I src/include src/tests/container_map_test.cpp \
    src/src/libs.cpp -o /tmp/map_test && \
    valgrind --error-exitcode=99 --leak-check=full /tmp/map_test
# 同理 container_multimap_test.cpp / container_unordered_map_test.cpp
```

## 9. 待办 / 风险

1. **支撑层 5 条缺陷（§4.3）由 task-30 重做 hashtable 解决后复验**：等
   `feat/container-hashtable-cxx14` 合入 main 后 rebase，删除/简化 unordered_map
   包装层绕开（erase 后 repair、load_factor 防御、const_cast 查找、构造 rehash、
   swap/赋值状态修正），重新跑 el6 双编译器全量门禁（negative/layout/audit 一并）。
2. **public `swap` 的 hasher/eq 语义**：支撑层修复前与 GCC 6.4 有差异（§4.3-4），
   已在文档固化；若任务验收要求严格对齐，需支撑层 `_Hashtable::swap` 同步交换
   `_Hash_code_base` 状态。
3. `initializer_list`、C++17 node handle/try_emplace/insert_or_assign/merge、
   C++20 contains/erase_if、透明查找均不实现（按任务约束与 C++98 环境限制）。
4. 与其它容器任务共用 `container/container.hpp`：本任务只追加自己的 3 个
   include，最终 include 顺序由 lead 整合时统一（当前 append 在 deque 之后）。
