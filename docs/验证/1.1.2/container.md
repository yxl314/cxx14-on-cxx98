# 1.1.2 container：ref 限定（&/&&）属性审计与修复

| 项 | 内容 |
|---|---|
| 版本 / 轮次 | 1.1.2 第一轮（ref 限定 `&`/`&&`） |
| 模块 | container（公开头 17 个：聚合头 `container.hpp` + 14 容器 + 3 适配器） |
| worktree / 分支 | `/home/wpx/桌面/tmp/cxx14-112-worktrees/container` / `ver112/container`（基于 1.1.1 集成分支 `b232d8dd`，含 1.1.1 各模块结果） |
| 对照参考 | vendored GCC 6.4 libstdc++（`third_party/gcc-6.4/include/c++/6`，`-nostdinc++` 双编译）、C++14 标准 [array.tuple]/[container.requirements]/[list.ops]/[forwardlist.ops] |
| 审计维度 | ref-qualified 成员（`&`/`&&`/`const&`/`const&&`）、左/右值对象调用、左/右值实参绑定、const 左/右值退化、rvalue 返回的 C++98 载体（tag） |
| 结论 | **P0 = 1 类（已修复）**：C++14 `get<I>(array&&)`（右值数组 get）在 cxx14 **完全无载体**（C 类不提供）→ 1.1.2 新增 `get<I>(const tag<array<T,N>>&) -> tag<T>` 近似载体（升级为 B，文档化）；其余 ref 边界均与 GCC 6.4 一致或属既有 B 载体边界（§4/§5） |
| 源码改动 | `include/cxx14/container/array.hpp`：新增右值 get 的 tag 载体（+1 行 include `move/move.hpp`）；无其它头改动 |
| 测试 | 新增 `tests/unit/container/ref_qualifier_test.cpp`（13 TEST）；新增负向用例 2 个 |
| 结果 | container 单元 **33/33 PASS**（新增 TU 13/13）；全量 ctest **268/268 PASS**；container 负向 **27/27 PASS**（新增 2/2）；purity/contract/include/license/layer/layout 全绿 |

## 1. 审计口径

- **P 级定义（本轮）**
  - **P0**：C++14 合法调用形态在 cxx14 不可用/不可表达（含右值形态无任何 C++98 载体），且本可用既有 tag 载体近似 → 必须修。
  - **P1/B**：C++98 语言不可精确表达（无右值引用/引用折叠/完美转发），已有文档化 tag 载体且语义近似 → 登记 B，不伪造 `T&&`。
  - **P2**：文档化边界、诊断/表示差异、测试/契约缺口、仅影响元数据。
  - **A / N/A**：与 C++14 一致 / C++14 公开面无此属性。
- **对照方式（三轨 + 运行期）**
  1. **GCC 6.4 C++14 真参考**：std 侧用 vendored 头 `-nostdinc++ -I third_party/gcc-6.4/include/c++/6 -I .../aarch64-linux-gnu/c++/6 -std=c++14`（列 `std64`），避免宿主 GCC 15 标准库已加入的 C++17/后续重载干扰；
  2. **目标档压测**：cxx14 侧 `-std=c++98`（g++-4.8 / g++-15）与 `-std=c++14` 各跑一遍；
  3. **运行期语义**：拷贝/tag 移动计数器断言「左值→拷贝、右值→移动、const 右值→拷贝、容器移动构造不搬元素」。
- **探针位置**（桌面 tmp，只读审计资产，不入库）：
  - `/home/wpx/桌面/tmp/cxx14-probe-reports/probes/container112/run_ref_matrix.py`（140 case；compile 矩阵 + 5 个运行期语义 case）
  - 同目录 `cases/`、`results_ref.json`（逐 case TU + 各编译器/std64 结果）。

## 2. ref-qualified 成员清单（C++14 参考事实）

对 vendored GCC 6.4 的 14 个容器公开头做 ref-qualifier 扫描（`)\s*(const)?\s*&&?\s*(noexcept|;|{|$)`
形态，排除逻辑与 `&&`）：

| 头 | ref-qualified 成员 |
|---|---|
| `bits/stl_vector.h`、`bits/stl_deque.h`、`bits/forward_list.h`、`bits/stl_map.h`、`bits/stl_set.h`、`bits/stl_multimap.h`、`bits/stl_multiset.h`、`bits/unordered_map.h`、`bits/unordered_set.h`、`bits/stl_stack.h`、`bits/stl_queue.h`、`array` | 0 |
| `bits/stl_bvector.h` / `bits/stl_list.h` | 唯一命中是逻辑与表达式（`!bool(*this) && bool(__x)` 等），非 ref-qualifier |

> **结论：C++14 容器公开面无 ref-qualified 成员函数**（ref 限定在 C++11/14 标准库主要体现在
> `basic_string`、`filesystem` TS 等非容器面）。因此容器模块本轮的实际差异集中在
> **右值形态（`T&&` 参数 / `T&&` 返回值）的 C++98 载体**与**左/右值实参绑定边界**；
> 「右值对象上的成员调用」因无 ref 限定成员而语义等价（§3.6，B 仅表示语法不可移植）。

## 3. 审计矩阵

> 等级：A = 与 GCC 6.4 一致；P0 = 本轮修复；B = 文档化 C++98 载体边界；N/A = C++14 面无此属性。

### 3.1 array 右值 get（**P0，本轮修复**）

| # | 场景 | C++14（GCC 6.4） | cxx14 修复前 | cxx14 修复后 | 等级 | 证据 |
|---|---|---|---|---|---|---|
| 1 | `std::get<0>(std::move(a))` 读取/转发右值数组元素 | `T&& get(array&&)` → xvalue 元素，可用于移动 | **无任何重载**（`move(a)` 得到的 tag 无 get 入口） | `get<I>(const tag<array>&) -> tag<T>`：元素仍绑定原数组，可 `.get()` 取值/写穿或直接送入移动入口 | **P0→A/B** | 修复前 `ref_array_get_rvalue_feeds_move` REJECT，修复后 ACCEPT；`ContainerRef.ArrayRvalueGetTagCarrier` |
| 2 | 右值 get 结果送入移动入口：`v.push_back(std::get<0>(std::move(a)))` | 移动元素 | REJECT（无载体） | ACCEPT：`v.push_back(cxx14::get<0>(cxx14::move(a)))` 经 tag 移动构造转移所有权 | P0 修复 | `ref_array_get_rvalue_feeds_move`；`ArrayRvalueGetFeedsMoveOnlyElement`（move-only 元素 p 转移、源置空） |
| 3 | 右值 get 直接取值：`int x = std::get<0>(std::move(a));` | 合法（xvalue → 拷贝初始化） | REJECT | 仍 REJECT（tag 不隐式转元素）；移植形态 `...get()` 合法 | **B**（tag 载体无隐式值转换） | `ref_array_get_rvalue` / `ref_array_get_rvalue_portform`；负向 `neg_container_array_get_rvalue_value.cpp` |
| 4 | 右值 get 写穿：`std::get<0>(std::move(a)) = x;` | **非法**（xvalue 不是可修改左值） | — | 迁移形态 `cxx14::get<0>(cxx14::move(a)).get() = x` 可写 | B（tag 载体可写，属 tag 语义） | `ref_array_get_rvalue_write`（std64 与 cxx14 均 REJECT）/`..._write_portform` |
| 5 | `get<0>(std::move(const_array))`（const 右值） | GCC 6.4 无 `const&&` 重载 → 绑定 `const array&` 重载，返回 `const T&`（可取其地址） | 一致（`move(const&)` 返回 `const&`） | 一致 | A | `ref_array_get_const_rvalue` / `..._pointer`（std64=ACCEPT=cxx14；宿主 GCC15 的 `const&&` 重载属后续标准扩展，不作参考） |
| 6 | 元素为 const 的数组：`get<0>(move(array<const T,N>))` | 返回 `const T&&`/绑定 const& | 一致 | `tag<const T>` 只读载体，地址同一 | A/B | `ContainerRef.ArrayRvalueGetConstBoundaries` |
| 7 | 左值 / const 左值 get | 1.1.0 已提供 | 一致 | 不受影响 | A | `ref_array_get_lvalue*`；`ArrayLvalueGetUnchanged` |

**修复内容**（`include/cxx14/container/array.hpp`）：

```cpp
// C++14 get(array&&) 的 C++98 载体：xvalue 元素以 tag<T> 交付（与 utility 的
// get<I>(const tag<pair>&) 同一载体约定），元素仍绑定原数组，不复制。
template < ::std::size_t _Int, typename _Tp, ::std::size_t _Nm>
inline tag<_Tp>
get(const tag<array<_Tp, _Nm> > &__arr)
{
    CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, get_index_out_of_bounds);
    return tag<_Tp>(__arr.get()[_Int]);
}
```

> 该重载不引入用户构造函数，**不破坏 array 的聚合性**（`array<int,3> a = {{1,2,3}}` 仍可用）；
> 仅新增自由函数重载。`get<I>(array&&)` 的精确 `T&&` 返回类型仍不可表达（B），但
> **移动转发主用法**（送入移动入口）已可用。
> 1.0.3 差量文档中原口径为「C1 不提供」，本轮升级为 **B（tag 载体近似）**；
> `docs/API分析/api-comparison/container.md` 的对应行不在本轮写范围，留待差量文档轮次同步。

### 3.2 元素右值入口（`push_back/push_front/insert/emplace`）

| # | 场景 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 8 | 左值 / const 左值实参 | 绑定 `const T&` 拷贝 | 一致 | A | `ElementRvaluePushBoundaries`（copies=3, tag_moves=0） |
| 9 | 右值实参（显式 `move`） | 绑定 `T&&` 移动 | `cxx14::move(lvalue)` → tag 重载移动 | A/B（载体） | 同上（tag_moves=1） |
| 10 | const 右值实参（`move(const T&)`） | 不能绑 `T&&` → 退回 `const T&` **拷贝**（不得窃取 const 对象） | 一致（`move(const&)` 返回 `const&` → 拷贝） | A | 同上；`ref_rt_push_const_rvalue_copies` |
| 11 | **裸临时量**：`c.push_back(T(1))` | 绑定 `T&&` **移动** | 绑定 `const T&` **拷贝**（tag 构造 explicit，临时量无法打 tag） | **B**（move.hpp 已登记「裸临时量不能作 move 实参」） | `ListAndForwardListElementRvalue`（2 临时量 → copies=2, tag_moves=0） |
| 12 | `emplace*` 变参右值入口 | `Args&&...` 完美转发 | 0~8 元定长 `const&` 档（既有 B） | B | 同上/既有 `seq_emplace_nonconst_test` |
| 13 | 关联/无序容器 `insert(value_type&&)` / `emplace(Args&&...)` | 移动 | tag 载体 | A/B | `ref_elem_insert_rvalue_{map,set,umap,uset}` 0 差异 |
| 14 | `vector<bool>` 元素右值入口 | `push_back(bool)` | 一致 | A | `ref_rvalue_elem_vectorbool` |

### 3.3 容器移动构造/赋值、allocator 扩展移动

| # | 场景 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 15 | `C b(std::move(a))`（vector/deque/list/forward_list/map/set/unordered/vector<bool>/适配器） | `C(C&&) noexcept`（窃取存储/节点） | `C(const tag<C>&)` 窃取，源变空 | A/B | `ContainerTagMoveCtor`（源 `empty()`、目标大小保留）；`ref_ctor_move_*` 0 差异 |
| 16 | `b = std::move(a)` | 移动赋值（窃取） | `operator=(const tag<C>&)` 窃取，源清空 | A/B | `ContainerTagMoveAssign`；`ref_assign_move_*` 0 差异 |
| 17 | 左值拷贝构造/赋值 | `C(const C&)` | 一致 | A | `ContainerCopyFromConstLvalueAndConstRvalue` |
| 18 | const 左值/const 右值拷贝构造 | 拷贝（const 源不得被清空） | `move(const&)` 退回 `const&` → 拷贝 | A | 同上（copies 计数；`a.size()` 不变） |
| 19 | 容器移动构造不逐元素搬移 | 窃取存储 | 一致（tag 移动构造不搬元素） | A | 同上（copies/tag_moves 均 0） |
| 20 | `C(std::move(a), alloc)`（含适配器 allocator 扩展移动构造） | 有 | tag+alloc 形态 | A/B | `ref_ctor_movealloc_*` 0 差异；适配器 alloc-extended move 实测一致 |
| 21 | **array** `array b(std::move(a))`（隐式逐元素移动构造） | aggregate → memberwise move（move-only 元素可移动） | REJECT：array 保持聚合（无用户构造），无 tag 移动构造载体 | **B**：聚合性与移动构造不可兼得；右值场景退化为拷贝（可拷贝元素），move-only 元素不可用 | `ref_ctor_move_array`/`ref_assign_move_array`（std64 ACCEPT / cxx14 REJECT）；负向 `neg_container_array_rvalue_ctor.cpp` |

### 3.4 list / forward_list 的 merge / splice（C++14 同时有 `&` 与 `&&` 重载）

| # | 场景 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 22 | `merge(list&)` / `merge(forward_list&)`（左值） | `list&` 重载（委托 move） | `list&` 重载 | A | `ListSpliceMergeTagForms`；`ref_list_merge_lvalue` 0 差异 |
| 23 | `merge(std::move(x))` / `splice(pos, std::move(x))` / `splice_after` | `list&&`/`forward_list&&` 重载 | `tag<list>`/`tag<forward_list>` 重载 | A/B | 同上；`ref_list_merge_rvalue`/`ref_fwd_merge_rvalue`/`ref_list_splice_rvalue` 0 差异 |
| 24 | `merge(comp)` 右值形态 | `merge(list&&, Compare)` | `merge(const tag<list>&, Comp)` | A/B | `ref_list_merge_comp_rvalue`/`ref_fwd_merge_comp_rvalue` 0 差异（严格弱序用 ProbeLess） |
| 25 | const 左值 / const 右值传入 merge/splice | REJECT（不能绑定 `list&`/`list&&`） | REJECT | A | `ref_list_merge_const_lvalue`/`ref_list_merge_const_rvalue`/`ref_list_splice_const_lvalue`/`ref_fwd_splice_after_const_lvalue` 0 差异 |

### 3.5 适配器

| # | 场景 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 26 | `stack/queue/priority_queue` tag 移动构造 | 移动构造 | `C(const tag<C>&)` | A/B | `AdapterTagMoveAndTagPush` |
| 27 | `push(value_type&&)` / `push(const T&)` / `emplace` | `T&&` 移动 + const& 拷贝 | `push(const tag<T>&)` + `push(const T&)` | A/B | `ref_adapter_push_{rvalue,lvalue,const_rvalue}` 0 差异 |
| 28 | allocator-extended move ctor（`stack(stack&&, const Alloc&)` 等） | 有 | tag+alloc 形态 | A/B | 探针 `/tmp/ref2.cpp`（std64 与 cxx14 均可编译） |

### 3.6 右值对象上的成员调用（B，语法不可移植）

| # | 场景 | C++14（GCC 6.4） | cxx14 | 等级 | 证据 |
|---|---|---|---|---|---|
| 29 | `std::move(v).size()/front()/begin()/data()/operator[]` | 合法（无 ref-qualified 成员 → 与左值调用语义相同） | `cxx14::move(v)` 返回 `tag<C>`（参数标记，非对象转发），`.size()` 等无对应 | **B**：C++98 无右值对象转发载体；语义等价写法是继续用左值调用 `v.size()`（容器无 ref 限定成员，值类别不改变语义） | `ref_rvalue_obj_*`（std64 ACCEPT / cxx14 REJECT）；`TagCarrierObjectBoundary`（`&move(v).get()==&v`） |
| 30 | `std::move(v).push_back(x)`（右值对象调用非 const 成员） | 合法 | 无对应（tag 不转发成员；用 `v.push_back(x)` 等价） | B | `ref_rvalue_obj_nonconst_member` |
| 31 | `std::move(const v).size()`（const 右值对象） | 合法 | `move(const&)` 返回 `const C&` → 可用 | A/B | `ref_const_rvalue_obj_const_member`（std64=cxx14=ACCEPT） |

### 3.7 const& / const&& 边界汇总

| # | 场景 | 结论 | 证据 |
|---|---|---|---|
| 32 | const 左值/const 右值作为移动入口实参 | 全部退回拷贝，不窃取 const 对象（C++14 同） | `ref_rt_push_const_rvalue_copies`（copies=2/moves=0，std 与 cxx14 一致）、`ContainerCopyFromConstLvalueAndConstRvalue` |
| 33 | const 右值容器移动构造 | 拷贝构造（std 同） | 同上 |
| 34 | `volatile` 左值经 move() | 本库降级为 `volatile T&`（不可被正常消费，负向既有 `neg_move_volatile_store`）；C++14 `std::move(volatile T&)` 返回 `volatile T&&` 同样不能被普通入口消费 | move 契约；容器侧无 volatile 成员（1.1.1 已验证） |
| 35 | 无 ref-qualified 成员 | C++14 容器公开面 0 命中；cxx14 亦无（§2） | vendored 头扫描 + `grep -E "\)\s*(const)?\s*&&"` 容器头 0 真命中 |

## 4. P0 判定与修复

- **唯一 P0**：`get<I>(array&&)`（C++14 [array.tuple] 右值 get）在 1.1.1 及以前**完全未提供**
  （差量文档登记为 C1）。它属于本轮 ref 维度：C++14 合法右值调用在 cxx14 无任何载体，
  且本库已有成熟的 `tag<T>` 移动载体约定（utility 的 `get<I>(const tag<pair>&)` 先例），
  可近似 → **修复**。
- **修复方式**：新增自由函数重载 `get<I>(const tag<array<T,N>>&) -> tag<T>`，元素绑定原数组、
  不复制、可写穿、可直接送入移动入口；保持 array 聚合性。精确 `T&&` 返回类型与
  const&& 重载属 C++98 不可表达，登记 B（§5）。
- **不做伪修复**：不给 array 加用户移动构造（破坏聚合性，会让所有 `array = {{...}}`
  初始化失效，属更大 P0）；不为 tag 增加隐式 `operator T&`（会让 `int x = get(move(a))`
  静默退化为拷贝/与库载体约定冲突）。
- **其余 ref 边界**：GCC 6.4 参考下 0 差异（140 case 中除上述 P0 与已登记 B 外全部一致）。

## 5. P1/B 登记（本轮不修，已文档化）

| # | 边界 | C++14（GCC 6.4） | cxx14 载体 | 说明/证据 |
|---|---|---|---|---|
| B1 | `get<I>(array&&)` 精确 `T&&` 语义 | 返回 xvalue 元素 | `tag<T>` 载体（`.get()` 取元素） | 直接取值/隐式转元素值需移植形态；负向 `neg_container_array_get_rvalue_value.cpp` |
| B2 | array 的隐式逐元素移动构造/赋值 | aggregate memberwise move（move-only 元素可移动） | 无（保持聚合性，不能加用户构造） | 右值形态退化为拷贝或不可用；负向 `neg_container_array_rvalue_ctor.cpp`；左值拷贝对可拷贝元素仍可用 |
| B3 | 右值对象成员调用（`std::move(v).size()`） | 合法（无 ref 限定成员，语义同左值） | 无对象转发载体（tag 是参数标记） | 语义等价写法：左值调用；`TagCarrierObjectBoundary` |
| B4 | 裸临时量作为移动实参（`push_back(T(1))`） | 移动 | 拷贝（tag 构造 explicit，临时量不可打 tag） | `ListAndForwardListElementRvalue`；move.hpp 既有登记 |
| B5 | 标准库族右值参数/返回值的一般载体（`T&&` 形参、`Args&&...` 完美转发、tag 移动构造） | 引用折叠/完美转发 | tag 载体 + 0~8 元定长展开 | 既有 `container-tag-rvalue`/`container-emplace` B 组；本轮 0 新增冲突 |

> **没有 P1 级「属性缺失但可静默忽略」项**：ref 维度中不存在「声明有 `&&` 但实现退化为
> 非 `&&` 且语义变化」的成员（C++14 容器面本就无 ref-qualified 成员）。

## 6. P2（本轮处置）

| # | 项 | 处置 |
|---|---|---|
| P2-1 | 既有测试无 ref 限定/右值对象调用/const 右值退化的专项锁定；array 右值 get 无任何测试 | **本轮修复**：新增 `tests/unit/container/ref_qualifier_test.cpp`（13 TEST） |
| P2-2 | B 边界（array 无 tag 移动构造、array 右值 get 无隐式值转换）无负向用例锁定 | **本轮修复**：新增 2 个负向用例 |
| P2-3 | `docs/API分析/api-comparison/container.md` 的 `container-array-rvalue-c`（C1 不提供）已过时，应为 B（tag 载体） | 写范围外（差量文档），记录于 §3.1 供后续同步 |

## 7. 变更文件

| 文件 | 类型 | 说明 |
|---|---|---|
| `include/cxx14/container/array.hpp` | 修改 | 新增 `get<I>(const tag<array<T,N>>&) -> tag<T>`（C++14 右值 get 的 C++98 载体）；include `move/move.hpp`；文件头/注释同步 |
| `tests/unit/container/ref_qualifier_test.cpp` | 新增 | ref 限定专项测试（13 TEST）：array 右值 get 载体（含 move-only 元素/const 元素/const 右值）、元素左右值入口、容器 tag 移动构造/赋值、list/forward_list tag merge/splice、适配器、tag 载体边界、拷贝/移动计数 |
| `tests/negative/container/neg_container_array_rvalue_ctor.cpp` | 新增 | array 无 tag 移动构造（保聚合性）负向锁定 |
| `tests/negative/container/neg_container_array_get_rvalue_value.cpp` | 新增 | array 右值 get 的 tag 载体不隐式转元素值（B）负向锁定 |
| `docs/验证/1.1.2/container.md` | 新增 | 本报告 |

## 8. 测试与门禁结果

构建目录：`/home/wpx/桌面/tmp/cxx14-112-container-build`（`cmake -G Ninja -DCMAKE_BUILD_TYPE=Release`，`cmake --build . -j4`，测试串行）。

| 项 | 命令 | 结果 |
|---|---|---|
| container 单元 | `ctest -R unit_container --output-on-failure` | **33/33 PASS**（新增 TU 13/13） |
| 全量单元+集成+回归+std14 | `ctest` | **268/268 PASS** |
| container 负向 | `python3 tools/run_negative_tests.py --repo . --cxx g++ --module container --jobs 4` | **27/27 PASS**（新增 2/2） |
| 测试纯净度 | `python3 tools/test_purity.py --repo . --module container --gate` | 8 项，FAIL 0 |
| 契约对账 | `python3 tools/check_contract_refs.py --repo . --module container` | 6 项，FAIL 0 |
| 测试 include 粒度 | `python3 tools/check_test_includes.py --repo .` | PASS（892 条 cxx14 include，0 细粒度/detail） |
| license | `python3 tools/check_license_headers.py --repo .` | total=783 bad=0 |
| include 层叠 | `python3 tools/layer_guard.py --repo . --gate` | PASS（158 头，违规 0，悬空 0） |
| 布局 | `python3 tools/check_layout.py --repo .` | PASS |

## 9. 复现（关键探针）

```sh
P=/home/wpx/桌面/tmp/cxx14-probe-reports/probes/container112
REPO=/home/wpx/桌面/tmp/cxx14-112-worktrees/container

# 1) ref 矩阵（std / std64=vendored GCC6.4 / cxx14 C++98 g++4.8 / cxx14 C++98 g++15 / cxx14 C++14）
python3 $P/run_ref_matrix.py            # 140 case + 5 运行期语义 case

# 2) 修复前证据：array 右值 get 无载体（std64 ACCEPT / cxx14 REJECT）
g++-15 -std=c++14 -w -fsyntax-only -I $REPO/include \
  -DCXX14_SIDE $P/cases/ref_array_get_rvalue_feeds_move.cpp   # 修复前 REJECT

# 3) vendored GCC 6.4 参考侧对照
g++-15 -std=c++14 -w -fsyntax-only -nostdinc++ \
  -I $REPO/third_party/gcc-6.4/include/c++/6 \
  -I $REPO/third_party/gcc-6.4/include/aarch64-linux-gnu/c++/6 \
  $P/cases/ref_array_get_rvalue.cpp                            # std64 ACCEPT
```
