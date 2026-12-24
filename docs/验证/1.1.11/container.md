# 1.1.11 负向测试修订 · container 模块报告

| 项 | 内容 |
|---|---|
| 版本 / 属性族 | 1.1.11 负向测试修订（N1/N2/N3 重分类；删除实现假设负向） |
| 模块 | `container`（序列 + 关联 + 适配器半区） |
| 任务 | task-259（worker w118b-1） |
| 分支 / 基线 | `ver1111/integration`，基线 `40de7fe5`（1.1.10 发布 `7660218f` 之后）；分支中央区工作树 `/home/wpx/桌面/tmp/cxx14-111-base` |
| 参考 | C++14 N4140（[sequence.reqmts]、[associative.reqmts]、[unord.req]、[queue.defn]、[stack.defn]、[priority.queue]、[array.tuple]、[forwardlist]、[class.derived] 等）；GCC 6.4 `third_party/gcc-6.4/include/c++/6/bits/` 与 `include/cxx14/container/**`；宿主 g++ 15.2.0 / clang++ 22.1.2 `-std=c++14` 仅作标准强制可观察语义补充 |
| 结论 | 负向 **55 条 → 53 条**；分类 **N1 41 / N2 12 / N3 2（删除）**；**N3 清零**；未发现“本应支持的 C++14 合法接口被负向误锁”；库源码 `include/**` 与正测/CMake **零改动** |
| 改动 | 删除 `tests/negative/container/` 2 条；`docs/test-contract/container-sequences.md`（+ §1.10 #140-#142、#11/#1.6 注记、计数/§3/§7/§15）；`docs/test-contract/container-associative.md`（§1.4 注记、计数/§3/§15）；本报告 |
| 状态 | **完成**（本机两编译器负向/ctest/契约/纯度已实测并回填；三机 8 配置未执行，见 §9） |

## 0. 结论摘要

- 对 `tests/negative/container/` 全量 **55 条**逐条作 N1/N2/N3 判定（规则见 `docs/1.1.11计划书.md` §3、`接口属性审查范围.md` §7.6，与 `docs/验证/1.1.11/README.md` 口径一致）：**N1 = 41、N2 = 12、N3 = 2**。
- **N3 清零（删 2 条）**：
  - `neg_container_adaptor_detail_not_exported.cpp`：锁定 1.0.3 公开面收缩后的旧内部命名空间名 `cxx14::container_adaptor_detail`——内部名，非 C++14 属性；公开面收缩事实保留在契约 §7。
  - `neg_container_protected_impl_access.cpp`：锁定内部成员名 `_M_impl` 的访问控制——实现细节，非标准名；契约无对应行。
  - 二者与 1.1.11 其它模块删除的“内部名/实现细节”负向同类；非公开接口回退，无需 R 类行。
- **N1 补依据（41 条）**：4 组——① 标准强制无成员/非法用法（`set::operator[]`、const 写穿、显式构造 copy-init、`forward_list` 无 `size/rbegin/push_back`、`deque` 无 `reserve`、`list` 无 `operator[]`、`priority_queue` 无比较运算、`value_compare` 保护构造/无默认构造、分配器扩展构造 `_Uses` 约束、`const_iterator→iterator`、容器无 `operator bool`、move-only 拷贝入口/拷贝构造）；② C++17/20 新增设施（`insert_or_assign`/`try_emplace`/`merge`/`extract`/`contains`/非成员 `size`/无序异构查找）；③ final 分配器 EBO 基线继承；④ `array` 隐式拷贝构造 deleted。逐条见 §2，对拍见 §4/§7。
- **N2 保留（12 条）**：emplace 9 元 3 条（0~8 定长 B 边界）、`initializer_list` 2 条（C++98 无语法）、>256 over-aligned 4 条（`aligned_storage` 1..256 桶）、`array` 右值 `get` 直接取值 1 条、`array` 右值构造 1 条、move-only 裸临时量 1 条；逐条写替代写法（§5 与两份契约）。
- **未发现接口误锁**：`array` 右值 `get` 锁的是 `tag<T>` 无隐式值转换（1.1.2 B 载体边界，非 C1）；`move-only` 负向锁的是左值拷贝入口（C++14 同样要求 CopyInsertable）或裸临时量（C++98 载体边界）；库源码 `include/**` 零改动。
- 计数：负向 55 → **53**（18 条 `// NEG-STD: c++14`、35 条无 `NEG-STD` 行即默认 c++98 档，全部文件头零改动）；契约行数：seq 139 → **142**（A 108 / B 24→27 / C 7 / D 0；新增 §1.10 #140-#142 为 B 载体边界行），assoc **50 行不变**（A 36 / B 6 / C 4 / D 4）；关联半区 16 条负向（21 个用例文件）全部保留。
- 验证（§7）：负向 runner（默认参数，`NEG-STD: c++14` 文件按 C++14 档，`NEG-STD` 缺省按 C++98 档）g++ **53 项 FAIL 0**、clang++ **53 项 FAIL 0**；`ctest -R container` **59/59 PASS**（real 0.58s，Release 构建）；`check_contract_refs --module container` **6 项 PASS**（A/B 159 行、B 边界 18 行、标记 328 个/36 文件）；`test_purity --module container --gate` **16 项 PASS（R1–R16 全 0）**；本任务文件 scoped `git diff --check` rc=0。
- 库源码（`include/cxx14/container/**`、`include/cxx14/detail/container/**`）0 改动；正测 0 改动；CMake 0 改动。

## 1. 判定规则（口径）

| 类 | 含义 | 处理 |
|---|---|---|
| N1 | C++14 明确禁止（ill-formed/deleted/无匹配/明确不提供）；C++17/20 新增而 C++14 无的设施（std C++14 同、本库显式不提供）；GCC 6.4 与宿主 std（`-std=c++14`）同样拒绝 | 保留；补 C++14 条款 + GCC 6.4 源码/探针对拍 + 真实诊断 |
| N2 | C++14 合法但 C++98 不可表达（无右值引用/无 `initializer_list`/无变参模板），或已登记 B 行的实现边界（0~8 定长、对齐桶 1..256、`tag<T>` 载体），且有替代写法 | 保留；登记 B/C 行并写清替代写法（§5/§1.10/§1.4 注记） |
| N3 | 旧契约/旧分类/实现细节推导，非标准要求；锁定内部名/实现细节或本应支持的 C++14 合法接口 | 删除（确有接口缺口转 R 类并另报 lead）；公开面收缩事实保留于 §7 |

- `NEG-STD` 规则：53 条中 18 条显式 `// NEG-STD: c++14`、35 条无 `NEG-STD` 行（默认 c++98 档）；全部保留原文件头，本轮未改任何负向文件内容。
- 依据顺序：C++14 条款 → GCC 6.4 基线（`third_party/gcc-6.4/include/c++/6/bits/` 源码锚点）→ 宿主 std / 本库探针实测。

## 2. 55 条分类总表

> “旧 #”= 1.1.10 基线编号（55 条）；“新 #”= 删除 2 条后的当前编号（53 条）：旧 #1–#14 → 新 #1–#14，旧 #15 删除，旧 #16–#22 → 新 #15–#21，旧 #23 删除，旧 #24–#55 → 新 #22–#53。完整“旧↔新↔类↔依据/替代”同步在两份契约 §15。

| 旧 # | 新 # | 用例（`tests/negative/container/`） | 判定 | 依据 / 替代写法 |
|---|---|---|---|---|
| 1 | 1 | `neg_adapter_allocator_ctor_requires_uses_allocator.cpp` | **N1** | C++14 [queue.defn]/[stack.defn]/[priority.queue] 分配器扩展构造的 `uses_allocator<Sequence/Container, Alloc>` 约束；`std::queue<int> q(a)`（`std::allocator<int>`，`uses_allocator` 为假）宿主同样拒绝；GCC 6.4 同 |
| 2 | 2 | `neg_adapter_priority_queue_compare.cpp` | **N1** | C++14 [priority.queue] 无 `==`/`!=`；宿主/GCC 6.4 无匹配（`g7` 探针拒绝） |
| 3 | 3 | `neg_assoc_map_emplace_9_args.cpp` | **N2** | C++98 无变长模板 → 0~8 元定长（B 登记：seq #121 + assoc §6 `container-emplace`（323））；替代：拆成 ≤8 元 + 修改，或先构造值再 `insert(value_type)`/`emplace(value)`（`alt_emplace9` 探针通过） |
| 4 | 4 | `neg_assoc_no_initializer_list.cpp` | **N2** | C++98 无 `initializer_list` 语法；替代：数组 + 迭代器范围插入/逐元素 `insert`（`alt_initlist` 通过） |
| 5 | 5 | `neg_assoc_no_insert_or_assign.cpp` | **N1** | C++17 新增；C++14 [associative.reqmts] 无此成员；宿主 C++14 无（`std_21` 拒绝） |
| 6 | 6 | `neg_assoc_no_node_merge.cpp` | **N1** | C++17 node handle；C++14 无 `extract`/`merge`/`node_type`；宿主 C++14 无（`std_23`/`std_24` 拒绝） |
| 7 | 7 | `neg_assoc_no_try_emplace.cpp` | **N1** | C++17 新增；C++14 无；宿主 C++14 无（`std_22` 拒绝） |
| 8 | 8 | `neg_assoc_set_no_subscript.cpp` | **N1** | C++14 [set] 无 `operator[]`；宿主/GCC 6.4 无匹配（`std_10` 拒绝） |
| 9 | 9 | `neg_assoc_tree_final_allocator.cpp` | **N1** | C++14 [class.derived]/1 禁止从 `final` 派生；本库节点/树以分配器为 EBO 基类（与 GCC 6.4 `stl_tree.h:594` 同构）；自 rebind 的 `final` 分配器词形在 GCC 6.4 与宿主均 `cannot derive from 'final' base`（`g15` 探针：GCC 6.4 `stl_vector.h:79`、宿主 `stl_vector.h:139`） |
| 10 | 10 | `neg_assoc_unordered_set_over_256_align.cpp` | **N2** | C++14 合法 over-aligned；库 `aligned_storage` 1..256 桶（B #130 族/assoc #40）；替代：≤256 对齐、有序容器（节点内嵌）或 `vector<T*>` 手管存储 |
| 11 | 11 | `neg_const_associative_object_subscript.cpp` | **N1** | C++14 [map.access] `operator[]` 非 const；const map 无匹配（宿主 `std_27` 拒绝） |
| 12 | 12 | `neg_const_object_write_through_reference.cpp` | **N1** | C++14 [sequence.reqmts]/[container.requirements]：const 重载返回 `const_reference`，写穿非法（宿主同） |
| 13 | 13 | `neg_const_sequence_object_mutator.cpp` | **N1** | C++14 const 对象只读；`push_back` 非 const 成员（宿主同） |
| 14 | 14 | `neg_container_adapter_protected_c.cpp` | **N1** | C++14 [stack.defn]/[queue.defn] `protected: Container c;`；外部访问 `s.c` 非法（宿主同） |
| 15 | — | `neg_container_adaptor_detail_not_exported.cpp` | **N3（删）** | 锁旧内部命名空间名（1.0.3 已收缩），非 C++14 属性；删除；公开面收缩事实留契约 §7（§3 详述） |
| 16 | 15 | `neg_container_array_get_rvalue_value.cpp` | **N2** | C++14 [array.tuple] `get<I>(array&&) -> T&&`；C++98 无右值引用 → 本库以 `tag<T>` 载体交付 xvalue 语义、不做隐式值转换（1.1.2 B 边界；`a1` 探针：`int v = get<0>(move(a))` 报 `cannot convert 'cxx14::tag<int>' to 'int'`）；替代：`cxx14::get<0>(cxx14::move(a)).get()`（`a3` 通过）或直接送入移动入口 `v.push_back(cxx14::get<0>(cxx14::move(a)))`（`a3` 通过）。注：`get<0>(static_cast<array&&>(a))` 会退化绑定 `get(const array&)` 拷贝（`a2` 可通过但非 xvalue 语义，不作替代） |
| 17 | 16 | `neg_container_array_move_only_copy.cpp` | **N1** | C++14 聚合隐式拷贝构造在元素不可拷贝时 deleted；宿主/GCC 6.4 同样拒绝（错误形态差异属诊断 B） |
| 18 | 17 | `neg_container_array_rvalue_ctor.cpp` | **N2** | C++14 `array b(std::move(a))` 合法；C++98 保聚合性（无用户构造函数）无法加 tag 构造（1.1.2 B 边界）；`a4` 探针确认本库 `b(cxx14::move(a))` 无匹配；替代：可拷贝元素用 `array<int,3> b(a)` 拷贝（`a5` 通过）/逐元素赋值；move-only 元素无替代（B 边界） |
| 19 | 18 | `neg_container_map_comp_copyinit.cpp` | **N1** | C++14 [map.cons] `explicit map(const Compare&, ...)`；copy-init 非法（宿主同，`std_03` 拒绝） |
| 20 | 19 | `neg_container_move_only_element_copy.cpp` | **N1** | C++14 [container.reqmts] 拷贝构造要求 CopyInsertable；私有/删除拷贝 → 实例化失败（宿主同） |
| 21 | 20 | `neg_container_move_only_temporary.cpp` | **N2** | C++98 无右值引用 → 裸临时量不能打 tag（`move.hpp` 文件头 B 边界）；替代：元素类型提供 `T(const cxx14::tag<T>&)` 构造后 `v.emplace_back(args)` 或先具名 `v.push_back(cxx14::move(x))`（`alt_mv_tag`/`mv_tag_alt` 实测通过）；无 tag 构造的 move-only 元素本库无插入入口（`alt_mv_emplace`/`alt_mv_nothrow` 实测失败，见 §5/§1.10 #142） |
| 22 | 21 | `neg_container_no_bool_conversion.cpp` | **N1** | C++14 容器无 `operator bool`/safe-bool；`if (v)` 非法（宿主同） |
| 23 | — | `neg_container_protected_impl_access.cpp` | **N3（删）** | 锁内部成员名 `_M_impl`（实现细节，非标准名）；删除（§3） |
| 24 | 22 | `neg_container_stack_seq_copyinit.cpp` | **N1** | C++14 [stack.defn] `explicit stack(const Container&)`；copy-init 非法（宿主同） |
| 25 | 23 | `neg_container_vector_alloc_copyinit.cpp` | **N1** | C++14 [vector.cons] `explicit vector(const Allocator&)`；copy-init 非法（宿主同） |
| 26 | 24 | `neg_container_vector_size_copyinit.cpp` | **N1** | C++14 [vector.cons] `explicit vector(size_type)`；copy-init 非法（宿主同） |
| 27 | 25 | `neg_cxx14_adapter_priority_queue_allocator_pass_argument.cpp` | **N1** | C++14 分配器扩展构造 `_Uses` 约束：`(alloc, 0)` 无匹配（1.1.9 P0 修复面；宿主同） |
| 28 | 26 | `neg_cxx14_adapter_priority_queue_empty_brace_pass_argument.cpp` | **N1** | C++14 `{}` 空花括号不得满足分配器扩展构造（1.1.10 P0-4 修复面；宿主同） |
| 29 | 27 | `neg_cxx14_adapter_queue_allocator_pass_argument.cpp` | **N1** | 同 #25（queue） |
| 30 | 28 | `neg_cxx14_adapter_queue_empty_brace_pass_argument.cpp` | **N1** | 同 #26（queue） |
| 31 | 29 | `neg_cxx14_adapter_queue_sequence_allocator_pass_argument.cpp` | **N1** | 同 #25（`(seq, alloc, 0)`） |
| 32 | 30 | `neg_cxx14_adapter_stack_allocator_pass_argument.cpp` | **N1** | 同 #25（stack） |
| 33 | 31 | `neg_cxx14_adapter_stack_empty_brace_pass_argument.cpp` | **N1** | 同 #26（stack） |
| 34 | 32 | `neg_cxx14_map_value_compare_ctor_protected.cpp` | **N1** | C++14 [associative.map] `value_compare` 构造受保护（GCC 6.4 `stl_map.h:108-140` 同；宿主 `std_13` 拒绝）；公开构造非法 |
| 35 | 33 | `neg_cxx14_map_value_compare_default_ctor.cpp` | **N1** | C++14 `value_compare` 无默认构造（GCC 6.4/宿主同；`std_12` 拒绝）→ 不可默认构造 |
| 36 | 34 | `neg_sequence_cbegin_const_iterator.cpp` | **N1** | `const_iterator` 不提供到 `iterator` 的反向转换（const 正确性；宿主/GCC 6.4 同拒；`g10` 探针拒绝） |
| 37 | 35 | `neg_sequence_deque_emplace_9_args.cpp` | **N2** | 0~8 定长（#121）；替代同 #3 |
| 38 | 36 | `neg_sequence_deque_final_allocator.cpp` | **N1** | [class.derived]/1 + GCC 6.4 `stl_deque.h:548`/宿主 EBO 基类 → 同拒绝（`g15` 探针证实自 rebind final 分配器词形） |
| 39 | 37 | `neg_sequence_deque_reserve.cpp` | **N1** | C++14 [deque] 无 `reserve()`；宿主/GCC 6.4 无匹配（`g5` 探针拒绝） |
| 40 | 38 | `neg_sequence_forward_list_final_allocator.cpp` | **N1** | 同 #36（GCC 6.4 `forward_list.h:282`） |
| 41 | 39 | `neg_sequence_forward_list_over_256_align.cpp` | **N2** | 节点 `aligned_storage` 1..256 桶（B #130）；替代同 #10 |
| 42 | 40 | `neg_sequence_forward_list_push_back.cpp` | **N1** | C++14 [forwardlist] 无 `push_back`；宿主/GCC 6.4 无匹配（`g4` 探针拒绝） |
| 43 | 41 | `neg_sequence_forward_list_rbegin.cpp` | **N1** | C++14 [forwardlist] 无 `rbegin`；宿主/GCC 6.4 无匹配（`g3` 探针拒绝） |
| 44 | 42 | `neg_sequence_forward_list_size.cpp` | **N1** | C++14 [forwardlist] 无 `size()`；宿主 c++14/c++17 与 GCC 6.4 c++1z 均无（`g2` 探针拒绝） |
| 45 | 43 | `neg_sequence_list_final_allocator.cpp` | **N1** | 同 #36（GCC 6.4 `stl_list.h:324`） |
| 46 | 44 | `neg_sequence_list_over_256_align.cpp` | **N2** | 节点 `aligned_storage` 1..256 桶（B #130）；替代同 #10 |
| 47 | 45 | `neg_sequence_list_subscript.cpp` | **N1** | C++14 [list] 无 `operator[]`；宿主/GCC 6.4 无匹配（`g6` 探针拒绝） |
| 48 | 46 | `neg_sequence_move_only_element.cpp` | **N1** | C++14 [container.reqmts] 拷贝入口要求 CopyInsertable；左值 move-only 无匹配（宿主 `std` 同）；替代：元素类型提供 `T(const cxx14::tag<T>&)` 构造后用 `cxx14::move(x)` tag 入口（`mv_tag_alt` 通过）；注意 `emplace_back` 对无 tag 构造的 move-only 类型亦不可用（B 边界，见 §5 第 6 行 / seq §1.10 #142） |
| 49 | 47 | `neg_sequence_nonmember_size.cpp` | **N1** | C++17 `[container.access]` 非成员 `size`；C++14 std 无此名，`cxx14::size` 亦不提供（`g12` 拒绝） |
| 50 | 48 | `neg_sequence_vector_emplace_back_9_args.cpp` | **N2** | 0~8 定长（#121）；替代同 #3 |
| 51 | 49 | `neg_sequence_vector_final_allocator.cpp` | **N1** | 同 #36（GCC 6.4 `stl_vector.h:79-80`；`g15` 探针：自 rebind `FinalAlloc<int>` 在 GCC 6.4/宿主 `stl_vector.h` 均 `cannot derive from 'final' base`） |
| 52 | 50 | `neg_sequence_vector_initializer_list.cpp` | **N2** | C++98 无 `initializer_list` 语法；替代：数组 + 迭代器范围插入/逐元素 `insert`（`alt_initlist` 通过） |
| 53 | 51 | `neg_sequence_vector_move_insert_over_256_align.cpp` | **N2** | 容量富余时临时槽 `aligned_buffer` 1..256 桶（B #131）；替代：无富余容量路径/`push_back` 重分配路径/≤256 对齐（`alt_align512` 通过） |
| 54 | 52 | `neg_unordered_no_contains.cpp` | **N1** | C++20 `contains`；C++14 std 无此成员（`g13` 拒绝） |
| 55 | 53 | `neg_unordered_no_hetero_lookup.cpp` | **N1** | C++14 无序容器无异构查找（C++20 才加透明 hash/eq）；宿主 C++14 同拒（`std_20`/`std_32` 拒绝） |

小计：**N1 = 41**、**N2 = 12**、**N3 = 2（删除）**；旧 #15/#23 删除后保留 53 条（合计 55 → 53）。

> 精确计数：N1 = 旧 #1,2,5,6,7,8,9,11,12,13,14,17,19,20,22,24,25,26,27,28,29,30,31,32,33,34,35,36,38,39,40,42,43,44,45,47,48,49,51,54,55 = **41**；N2 = 旧 #3,4,10,16,18,21,37,41,46,50,52,53 = **12**；N3 = 旧 #15,23 = **2**。

## 3. N3 删除清单（2 条，全部删除；无改写）

| 用例 | 处置 | 理由 | 契约/测试同步 |
|---|---|---|---|
| `neg_container_adaptor_detail_not_exported.cpp` | 删除 | 锁定旧内部命名空间名 `cxx14::container_adaptor_detail`（1.0.3 公开面收缩历史），非 C++14 可观察属性 | seq §7 去掉“负向锁定”句，改记 1.1.11 N3 删除及公开面收缩事实去向 |
| `neg_container_protected_impl_access.cpp` | 删除 | 锁定内部成员名 `_M_impl` 的访问控制（实现细节），非标准成员名 | 契约无对应行；`tests/unit/container/special_members_test.cpp:27` 注释提及（只读写域，报告 §8 记录） |

- 两条均为“旧实现假设”负向；删除后 `tests/negative/container/` 53 条均能归入 N1 或 N2。
- 关联半区 16 条（21 文件）零删除、零改写；`NEG-STD` 文件头零改动。

## 4. 保留的 N1 清单与 C++14 依据（对拍摘要）

- **组 ① 标准强制无成员/非法用法**：`set::operator[]`（[set]；`std_10`）、`priority_queue` 比较（[priority.queue]；`g7`）、const 写穿/const 对象修改/`map::operator[]` const（[sequence.reqmts]/[map.access]；`std_27`）、显式构造 copy-init（[vector.cons]/[stack.defn]/[map.cons]；`std_03`）、`forward_list` 无 `size/rbegin/push_back`（[forwardlist]；`g2/g3/g4`）、`deque::reserve`（[deque]；`g5`）、`list::operator[]`（[list]；`g6`）、`const_iterator→iterator`（`g10`）、`value_compare` 保护构造/无默认构造（`stl_map.h:108-140`；`std_12`/`std_13`）、适配器分配器扩展构造 `_Uses` 约束（1.1.9 P0 修复面；`std_14` 正例说明 `uses_allocator` 才是合法面）、容器无 `operator bool`、move-only 拷贝入口/拷贝构造（[container.reqmts]）。
- **组 ② C++17/20 新增设施**：`insert_or_assign`/`try_emplace`/`merge`/`extract`/`contains`/非成员 `size`/无序异构查找；宿主 C++14 全部拒绝（`std_21`/`std_22`/`std_23`/`std_24`/`std_20`/`std_32`），GCC 6.4 同（`g12`/`g13`）。
- **组 ③ final 分配器 EBO**：本库与 GCC 6.4 同以分配器为 EBO 基类；自 rebind 的 `final` 分配器词形下 GCC 6.4 `stl_vector.h:79` 与宿主 `stl_vector.h:139` 均 `cannot derive from 'final' base`（`g15` 探针），[class.derived]/1 决定。**判别注记**：继承 `std::allocator<int>` 且经其 `rebind` 落到非 final 类型的 `final` 类（`g11` 探针）GCC 6.4 会接受（rebind 结果非 final），宿主 libstdc++ 15 则因 `rebind_alloc` 静态断言拒绝；该形态不是本库负向的词形（负向分配器自 rebind 到自身），故不以 `g11` 作证据。
- **组 ④⑤**：`array` 隐式拷贝构造 deleted（[array.cons]；`a4`/`a5` 对照：tag 构造无匹配、拷贝构造可用）；`forward_list` 无 `size/rbegin/push_back` 已于组 ① 列。

> 对拍探针位置：`/home/wpx/桌面/tmp/cxx14-1111-w118b-1/probe/`（`std_01..32`、`g64/g1..g15`、`p1..p3`、`a1..a5`、`alt_*`、`mv_*`）；每项的编译结论见 §7.4。

## 5. N2 登记与替代写法

| # | 用例 | 类别 | B/C 登记 | 替代写法（均已实测） |
|---|---|---|---|---|
| 1 | emplace 9 元（`neg_assoc_map_emplace_9_args`、`neg_sequence_vector_emplace_back_9_args`、`neg_sequence_deque_emplace_9_args`） | 0~8 定长 | seq #121（B）；assoc §6 `container-emplace`（323） | 拆成 ≤8 元 + 修改，或先构造值再 `insert(value_type)`/`emplace(value)`/`push_back(value)`（`alt_emplace9` 通过） |
| 2 | `initializer_list`（`neg_assoc_no_initializer_list`、`neg_sequence_vector_initializer_list`） | C++98 无语法 | seq #115（C）；assoc #31（C） | 数组/`vector` 初值 + 迭代器范围插入，或逐元素 `insert`（`alt_initlist` 通过） |
| 3 | over-aligned >256（4 条：`neg_assoc_unordered_set_over_256_align`、`neg_sequence_forward_list_over_256_align`、`neg_sequence_list_over_256_align`、`neg_sequence_vector_move_insert_over_256_align`） | `aligned_storage` 1..256 桶 | seq #130/#131、assoc #40（B） | 用 ≤256 对齐；有序容器（节点内嵌）；`vector<T*>` 手管存储；避开富余容量临时槽（`alt_align512` 通过） |
| 4 | `neg_container_array_get_rvalue_value` | `tag<T>` 载体不做隐式值转换（1.1.2 B 边界） | 新增 seq §1.10 #140（B） | `cxx14::get<0>(cxx14::move(a)).get()`；或直接送入移动入口 `v.push_back(cxx14::get<0>(cxx14::move(a)))`（`a3` 通过）。注意 `get<0>(static_cast<array&&>(a))` 会退化到 `get(const array&)` 拷贝（`a2` 可通过但非 xvalue 语义，不推荐） |
| 5 | `neg_container_array_rvalue_ctor` | 保聚合性（无用户构造函数） | 新增 seq §1.10 #141（B） | 可拷贝元素：`array<int,3> b(a)` 拷贝（`a5` 通过）或逐元素赋值；move-only 元素无替代（B 边界） |
| 6 | `neg_container_move_only_temporary` | C++98 无右值引用 / tag 构造 | 新增 seq §1.10 #142（B） | ① 元素类型提供 `T(const cxx14::tag<T>&)` 构造：`v.emplace_back(args)` 或先具名 `v.push_back(cxx14::move(x))` 均可用（`alt_mv_tag`/`mv_tag_alt` 实测通过）；② 无 tag 构造的 move-only 类型本库无插入入口（`alt_mv_emplace`/`alt_mv_nothrow`/`mv_alt` 实测失败，`emplace`/`insert`/`list`/`deque` 的 `emplace_back` 同因 `__uninitialized_move_if_noexcept_a` 实例化而失败）；③ 裸临时量先落具名变量再按 ①/② 处理 |

- 另有 N1 行 `neg_sequence_move_only_element`（左值拷贝入口）：替代为 `T(const cxx14::tag<T>&)` + `cxx14::move(x)` tag 入口（`mv_tag_alt` 通过），不属本表 N2 但替代写法同源。
- 12 条 N2 全部保留，未删除；契约 §1.10 #140-#142、§1.6 #122、§1.4 #31/#36 与 §15 已写入上述替代写法与判定。

## 6. 契约与测试同步

- `docs/test-contract/container-sequences.md`（480 行）：§0 测试目录负向 53、完成状态（142 行 A108/B27/C7/D0、负向 53、追加 1.1.11 补记）、判定口径加 N 类定义、计数行；§1.1 #11 边界补右值 `get` 注记；§1.6 #115-#122 N 类注记；新增 §1.10 #140-#142（array 右值 `get` / array 右值构造 / move-only 裸临时量）；§3 标题与运行句（53 条、53/53）；§7 N3 删除说明；§15 1.1.11 负向测试修订。
- `docs/test-contract/container-associative.md`（426 行）：§0 负向 53、完成状态（50 行不变 + 1.1.11 补记）；§1.4 N 类注记（`#31`/`#36` N2，其余 N1）；§3 标题（16 条/21 文件；全模块 53 条）；§3 运行句（53/53）；§15 1.1.11 负向测试修订（N1/N2 清单、N3 删除、验证、B 登记指向 seq #121 + assoc §6 323）。
- 负向目录：删 2 个 N3 文件；其余 53 条文件内容/`NEG-STD`/`NEG-EXPECT` 零改动。
- 库源码 `include/cxx14/container/**`、`include/cxx14/detail/container/**` 零改动；`tests/unit/container/**`、`tests/cxx14/container/**`、CMake 零改动。

## 7. 验证（真实执行与输出摘要）

> 环境：本机 `g++ 15.2.0`、`clang++ 22.1.2`；工作树 `/home/wpx/桌面/tmp/cxx14-111-base`；所有构建在 `flock /home/wpx/桌面/tmp/cxx14-build.lock` 下串行执行；日志与探针在 `/home/wpx/桌面/tmp/cxx14-1111-w118b-1/`。

### 7.1 负向（两编译器；`NEG-STD` 缺省 C++98 档、`c++14` 文件按 C++14 档，默认 fail-closed 运行器）

```
$ python3 tools/run_negative_tests.py --repo . --module container --cxx g++ --jobs 4
# 小结：53 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
$ python3 tools/run_negative_tests.py --repo . --module container --cxx clang++ --jobs 4
# 小结：53 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
```

### 7.2 契约 / 纯度 / 差异洁净

```
$ python3 tools/check_contract_refs.py --repo . --module container
契约文件：2 个；A/B 接口契约行：159 条；B 边界行：18 条；契约标记：328 个（36 个文件）
小结：6 项，FAIL 0 项（A 真实违规 0 项、C 客观未验证 0 项、B 已按 owner 规则收口 0 项）
$ python3 tools/test_purity.py --repo . --module container --gate
# 16 项 PASS，FAIL 0（R1–R16 全 0；负向头 53 条合规、铁面规则无违例）
$ git diff --check -- docs/test-contract/container-sequences.md docs/test-contract/container-associative.md tests/negative/container
# scoped rc=0（本任务改动无空白/冲突标记问题）；全仓 `git diff --check` 当前另报 `docs/test-contract/algorithm.md:580: new blank line at EOF.`（algorithm 模块写域，非本任务改动，已报 lead）
```

### 7.3 构建与 ctest（本机独立 build 目录）

```
$ cmake -S /home/wpx/桌面/tmp/cxx14-111-base -B /home/wpx/桌面/tmp/cxx14-1111-build-w118b-1 \
        -G Ninja -DCMAKE_BUILD_TYPE=Release -DCXX14_ENABLE_API_GUARD=OFF -DCXX14_ENABLE_INFRA_TESTS=OFF
# CFG_RC=0；GNU 15.2.0；cxx14 标准模式测试 159 个 TU；总 509 tests；container 相关 59 个
$ ninja -C /home/wpx/桌面/tmp/cxx14-1111-build-w118b-1 -j2 <41 个首轮目标>
# BUILD_RC=0，89 步
$ ninja -C /home/wpx/桌面/tmp/cxx14-1111-build-w118b-1 -j2 <补建 18 个 unit 容器目标>
# BUILD2_RC=0，36 步；tests/ 下 container 可执行 59 个
$ ctest --test-dir /home/wpx/桌面/tmp/cxx14-1111-build-w118b-1 -R container --output-on-failure
100% tests passed, 0 tests failed out of 59
Total Test time (real) =   0.58 sec
```

- 说明：首轮 `ctest -N -R container` 对缺失可执行文件只打印 “Could not find executable” 且不列 `Test #`，导致按 `grep "Test #"` 取目标只建了 41 个、首跑 18 个 `Not Run`；改从 `tests/CTestTestfile.cmake` 解析全部 59 个 `cxx14_test_*container*` 目标补建后 59/59 全绿（该过程记录在构建日志 `cxx14-1111-build-w118b-1.{build,build2,ctest}.log`）。

### 7.4 探针（std / GCC 6.4 / 本库；`probe/` 目录）

| 组 | 结果 |
|---|---|
| 宿主 std `-std=c++14`（32 例） | 30 例拒绝、2 例通过：`std_14` = `std::queue<int> q(a)`（`allocator<int>` 满足 `uses_allocator` 的**正例**，非 N1 面）；`std_29` = 未用容器的无效探针；其余 30 例（含 `std_10`/`std_12`/`std_13`/`std_20`/`std_21`–`std_24`/`std_27`/`std_32` 等）均拒绝，与 N1 判定一致 |
| GCC 6.4 直测（`-nostdinc++ -isystem third_party/gcc-6.4/include/c++/6 ...`） | `g1`–`g10`、`g12`、`g13` 拒绝；`p1`–`p3` 通过（`array` 右值 `get`、`array` 右值构造、`vector<unique_ptr>` `emplace_back`——C++14 正例）；`g11`/`g14` 通过但为**无效探针**（`g11`：继承 `std::allocator<int>` 的 final 类经 rebind 落到非 final；`g14`：`long`→`int` 隐式转换），不作证据；`g15`（自 rebind `FinalAlloc`，负向词形）拒绝：`stl_vector.h:79: cannot derive from 'final' base`（宿主同 `stl_vector.h:139`） |
| 本库替代形态/边界 | `a1`（`int v = get<0>(move(a))`）拒绝（tag 无隐式转换）；`a3`（`.get()` 与送入 `push_back`）通过 rc=2；`a4`（`array(move(a))`）拒绝；`a5`（拷贝构造）通过 rc=1；`a2`（`static_cast<array&&>`）通过 rc=1 但退化到 `get(const array&)` 拷贝，不作 xvalue 替代；`alt_align512`/`alt_emplace9`/`alt_initlist`/`alt_mv_tag` 通过；`alt_mv_emplace`/`alt_mv_nothrow`/`m1`/`m2`/`mv_a`/`mv_b`/`mv_noexcept` 均因 `use of deleted function 'Mv::Mv(const Mv&)'` 失败（无 tag 构造 move-only 无插入入口）；`mv_tag_alt` 在 `Mv(const tag<Mv>&)` 下 `emplace_back`/`push_back(move)` 均通过 |

### 7.5 改动文件与状态

```
$ git status --short -- tests/negative/container docs/test-contract/container-*.md docs/验证/1.1.11/container.md
 M docs/test-contract/container-associative.md
 M docs/test-contract/container-sequences.md
 D tests/negative/container/neg_container_adaptor_detail_not_exported.cpp
 D tests/negative/container/neg_container_protected_impl_access.cpp
?? docs/验证/1.1.11/container.md
$ git diff --stat -- ...   # 4 files changed, 57 insertions(+), 43 deletions(-)（负向删除 12+19 行 + 契约补记）
$ git diff --stat -- include/   # 空（库源码零改动）
```

## 8. 跨模块登记 / 遗留

- **P0 / P1 / P2**：P0 = 0（未发现库缺陷；1.1.11 不改库源码）；P1 = 0；P2 = 2（两份容器契约同步、本报告）。
- 删除 `neg_container_protected_impl_access.cpp` 后，`tests/unit/container/special_members_test.cpp:27` 注释仍提及该用例名（不在本任务写域，未改；建议后续清理或 lead 统一处理）。`docs/API分析/api-surface/prune-report.md:85` 亦引用 `neg_container_adaptor_detail_not_exported.cpp`（文档/工具产物，非本任务写域，建议 lead 在最终归档时同步）。
- 计划书 §1 的“`array` 右值 `get` 被登记为 C1”：现行 1.1.2 报告与契约已为 B（`tag<T>` 载体 + `.get()` 替代写法），本轮 §1.10 #140 明示为 B/N2，不删除负向（锁定 tag 无隐式值转换）。
- **边界澄清（非 P0）**：move-only 且无 `T(const cxx14::tag<T>&)` 构造的元素类型，本库不仅 `push_back(裸临时量)` 不可用，`emplace_back(args)`/`emplace`/`insert`/各容器 `emplace_back` 因扩容路径实例化 `__uninitialized_move_if_noexcept_a` 而均不可用（`alt_mv_emplace`/`mv_alt` 探针）；此为本库“C++98 移动必须显式 tag 构造”B 边界的直接结果（1.1.4 B1、seq #122、新增 #142），已在契约写清；无负向锁死 C++14 合法 `emplace_back`（1.1.11 未发现误锁，库源码不改）。
- 跨模块：无新增跨模块差异项；关联半区 emplace 9 元 B 登记指向 seq #121 + assoc §6 323（已补契约占位符）。全仓 `git diff --check` 当前因 `docs/test-contract/algorithm.md:580` 末尾空行报错（algorithm 模块改动，非本任务写域，已报 lead 由其负责人清理）；本任务改动 scoped diff-check rc=0。
- 三机严格验证（win11 等）不在本任务范围，由 lead 在打 tag 前统一执行；本报告 §7 为**本机**实测记录。

## 9. 未执行声明

- 未执行：三机 8 配置严格验证（win11/centos6/macos）；全量 `ctest`（509 tests，本任务仅跑 `-R container` 59 个）；`tools/check_test_includes.py`、license/layer/platform 全仓门禁；`tools/coverage_report.py`；`tools/gate/` 一键门禁（R1–R16 由 `test_purity --module container --gate` 覆盖）。
- 未执行：1.1.11 发布与打 tag；`git commit`（按铁律不提交，改动留在工作树由 lead 统一提交）。
- 未改任何库源码、正测、CMake 或共享平台头；上述“未执行”项均不影响本轮负向分类结论与契约/报告一致性。
