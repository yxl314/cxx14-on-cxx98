# deque 对齐报告（GCC 6.4 源码 → cxx14 C++98 改造）

> 任务：task-26（容器任务③ deque）。分支 `feat/container-deque`，基于 pad `main 5030247`。
> 交付：`src/include/cxx14/container/deque.hpp`（3286 行）+ 聚合头追加 + 自测/负向/差分测试
> + 本文件。
>
> 流程（历史：task-26 时点）：当时所有编译/运行/测试只在 **el6**（CentOS 6.10，无 CMake）
> 执行，用 `src/tools/el6_ci.py` 代替 ctest；pad 只做 git。**现为三端验证**（本机 g++15.2 /
> Windows g++16.2 / el6 双编译器），以 README 与 `docs/el6_gcc44验证.md` 为准。当时 el6 双编译器：
> g++ 4.4.7（`g++`）与 GCC 9.1.1（`/usr/local/bin/g++-9`）；无 sanitizer 运行库，
> 用 valgrind-3.8.1。
>
> **后续（task-3，2026-11-27）**：按 C++14 口径（`__cplusplus == 201402L` 下选中的
> `#if/#elif` 分支）逐条复核并改造，43 处条件全部列入分支矩阵
> [`容器_deque_C++14分支矩阵.md`](容器_deque_C++14分支矩阵.md)（stl_deque.h 30 + deque.tcc 13；
> 保留 18 / 改写 10 / 跳过 6 / 等价 9）。本轮增量与验证见本文件 §9。

> **状态更新（最终 main `d273387`）**：本文是分支时点记录。文中列出的「他人基线/已知问题」
> （5 个 move 测试 TU 的 23 条 `-Wmismatched-new-delete`、Windows `sys/socket.h` 缺失与
> `functional_hash.hpp` 的 17 条 `-Wlong-long`、list.hpp C++14 分支差分阻塞、`container_set_test`
> 空引用 UB 等）均已由 platform / vector / set 任务修复并合入 main；最终三端 0 警告、ctest（当时快照）57/57、
> asan-test/ubsan-test 全过，以 `README.md` 与 `docs/el6_gcc44验证.md` 为准。

## 1. 交付清单

| 文件 | 行数 | 说明 |
|---|---|---|
| `src/include/cxx14/container/deque.hpp` | 3286 → 3480 | GCC `stl_deque.h`（2283 行）+ `deque.tcc`（1096 行）合并改造为单头；3480 为 task-3 C++14 口径改造后行数 |
| `src/include/cxx14/container/container.hpp` | +3 | 追加 `#include <cxx14/container/deque.hpp>`（六任务共用，只追加本文件一行） |
| `src/tests/container_deque_test.cpp` | 1024 → 1129 | 自测（每公开接口 + 迭代器算术矩阵 + 随机序列模型 + 异常安全/分配计数）；task-3 新增 §14 C++14 口径回归 |
| `src/tests/negative/neg_container_deque_*.cpp` | 5 个 | 负向用例（NEG-EXPECT + NEG-LINE） |
| `src/tests/diff/container_deque_cxx14_diff.cpp` | 180 | C++14 下 `std::deque` 差分（手动运行，不参与 C++98 门禁） |
| `docs/容器_deque_C++14分支矩阵.md` | — | task-3 分支矩阵：两个 GCC 源共 43 处 `__cplusplus` 条件逐条求值/处置/落地位置 |
| `docs/容器_deque_对齐.md` | 本文件 | 对齐说明 |

## 2. GCC 源 → 保留 / 改写 / 跳过

参考源：`src/third_party/gcc-6.4/include/c++/6/bits/stl_deque.h`（2283 行）与
`deque.tcc`（1096 行），合计 **3379 行**。改造方式：两文件按 GCC 原始顺序合并到同一
header（先 `stl_deque.h`，再 `deque.tcc` 的类外定义），`namespace std` → `namespace cxx14`，
类名/成员名/注释/控制流逐段保留。

| GCC 源区域 | 处理 |
|---|---|
| 版权/许可头（HP/SGI/GPL 双许可）、`@file` 注释 | **保留**（随源拷贝） |
| `__deque_buf_size` + `_GLIBCXX_DEQUE_BUF_SIZE=512` | 保留函数；宏换成常量 `512`（注释说明） |
| `_Deque_iterator` C++98 分支（typedef、算术、比较、`_M_set_node`） | **逐字保留**（仅去 `noexcept`、`std::` 前缀改 `cxx14::`） |
| `_Deque_iterator` C++11/14 分支（`pointer_traits`/`using __iter`） | 跳过（C++98 走 `< 201103L` 分支） |
| deque 迭代器专用的 `fill/copy/copy_backward` 重载 | 保留（声明在类前，定义在 tcc 部分） |
| `move/move_backward` 迭代器重载（C++11 才需要 move_iterator） | 跳过 |
| `_Deque_base`：map/node 分配、`_M_initialize_map`、`_M_create_nodes/_M_destroy_nodes`、`_M_allocate/deallocate_node/map`、`_M_swap_data`、`_S_initial_map_size=8` | **逐字保留**（`__gnu_cxx::__alloc_traits` → `detail/container` 的 traits；`_M_swap_data` 内 4 个 `swap` 显式 `std::swap`） |
| `_Deque_base` 的 C++11 移动构造族（`_Deque_base(_Deque_base&&, false_type/true_type)`、`is_always_equal` 分派） | 跳过；tag 移动由 `deque(tag)` 用「空 map + 交换 impl」等价实现 |
| `_Deque_impl`：C++98 两个构造 + `_M_swap_data` | 保留；C++11 的 `= default`/`_Tp_alloc_type&&` 构造跳过 |
| `deque` 类：C++98 构造族（默认/alloc/count/count+value/range/copy）、析构、`operator=`、`assign`、`at/[]/front/back`、`begin/end/rbegin/rend`、`empty/size/max_size`、`clear`、`push/pop`、`insert/erase`、`swap`、比较 | **逐字保留**（只做 C++11 设施替换） |
| C++11/14 新增成员：`deque(deque&&)`、`operator=(deque&&)`、`initializer_list` 构造/赋值/插入、`cbegin/cend/crbegin/crend`、`shrink_to_fit`、`resize(n)`、`emplace*`、rvalue `push/insert` | **C++98 改写**：tag 载体、0~8 元定长 emplace、补齐 `cbegin` 族/`shrink_to_fit`/`resize(n)`/`const_iterator insert/erase`；**task-3 增补**：按 C++14 分支把 `deque(n)`/`deque(n,alloc)` 拆为默认初始化构造、`resize(n)`→`_M_default_append`、`shrink_to_fit()`→`_M_shrink_to_fit`、`insert(pos,n,v)`/`insert(pos,first,last)` 返回 iterator 并接受 `const_iterator`、新增 copy+allocator 构造 |
| `deque` 私有 helpers：`_M_erase*`、`_M_destroy_data_aux`、`_M_reserve_elements_at_*`、`_M_new_elements_at_*`、`_M_reallocate_map`、`_M_fill_insert`、`_M_range_insert_aux`、`_M_insert_aux`、`_M_fill_initialize`、`_M_range_initialize`、`_M_assign_*`、`_M_initialize_dispatch` | **逐字保留**（tcc 中定义原样搬入）；task-3 新增 `_M_default_initialize`、`_M_default_append`、`_M_shrink_to_fit` 三个 C++14 helper（GCC tcc 原逻辑） |
| `_M_move_assign1/2`、`_M_replace_map` | 跳过（C++11 移动赋值/分配器传播专用；简化分配器契约下由 tag 移动的 `clear()+swap` 等价覆盖） |
| `_M_default_append`、`_M_default_initialize`、`_M_shrink_to_fit` | task-26 曾跳过；**task-3 已按 GCC C++14 分支落地**（见 §9） |
| 六个比较运算符 + 成员 `swap` + 全局 `swap(deque&,deque&)` | **逐字保留** |

### 2.1 GCC 源行保留统计

统计方法与 `port_audit.py` 一致：去注释后按空白归一，取「实质行」（长度 ≥ 12 字符）。
参考源两文件合计：**1510** 条实质行。

| 指标 | 数值 |
|---|---|
| 逐字保留 | **1016 / 1510 = 67.3%** |
| C++11/14 专属、C++98 无法逐字保留（constexpr/noexcept/变参/右值引用/initializer_list/`__cplusplus` 条件分支等） | 259 |
| 其余未逐字（可保留却改写） | 235 |
| **只看 C++98 有效分支**（按 `__cplusplus < 201103L` 过滤后的参考行） | **1112 条，逐字保留 864 = 77.7%**；可保留却改写 127 = 11.4% |
| 结构覆盖（类名/成员/函数名检查表 79 项） | **79/79 全绿** |

「可保留却改写」主要是机械替换：`std::` → `cxx14::` / `detail::container::` 前缀、
`__gnu_cxx::__alloc_traits` 换成本库 traits、`__throw_exception_again`/`__N`/`__glibcxx_*`
宏展开、`std::allocator<_Tp>` 默认模板实参换名、以及保留行内部的缩进/对齐变化。
无结构性重写（类布局、成员函数集合、控制流与 GCC 一致）。

## 3. C++98 适配要点

| C++11/14 设施 | 本库 C++98 做法 |
|---|---|
| `deque(deque&&)` / `operator=(deque&&)` | `deque(const cxx14::tag<deque>&)` / `operator=(const cxx14::tag<deque>&)`：构造空 map（`_Base(alloc,0)`）后与源交换 `_Deque_impl`，**O(1) 接管 map/node**，源变空且可继续使用；不用 `noexcept` |
| 元素移动（`std::__uninitialized_move_*_a`、`_GLIBCXX_MOVE/MOVE3`、元素的 move） | C++98 没有元素移动构造 → 全部退化为**拷贝**（`__deque_detail::__uninitialized_move_a` 等按 GCC 同名语义用 copy 实现；异常时销毁已构造区间并重抛） |
| 变参 `emplace_back/emplace_front/emplace` | 0~8 元定长重载：**快路径** `allocator_traits::construct(alloc, ptr, args...)` 就地构造（不产生临时）；**慢路径**（节点满/中间插入）先按元数构造临时元素再走 `push_*/insert` 拷贝（文档化代价） |
| `std::forward`（emplace 转发） | 按 C++98 语义退化为 `const&` 形参（`std::forward<Args>(args)...` → 逐个 `__aN`） |
| `push_back(value_type&&)` / `push_front(value_type&&)` / `insert(pos, value_type&&)` | `tag<value_type>` 载体重载（元素仍按拷贝消费，C++98 无移动构造） |
| `std::allocator_traits<A>::construct/destroy/max_size/select_on_container_copy_construction` | 复用 `detail/container/allocator.hpp` 的 C++98 简化 traits；`reference`/`const_reference` 在本头补一个轻量派生 traits（C++11 allocator_traits 的两个别名，支撑层未提供） |
| `__gnu_cxx::__alloc_traits<A>` | `detail::container::__alloc_traits`；`rebind` → `__alloc_rebind` |
| `_Alloc_traits::_S_on_swap` / `_S_select_on_copy` | 简化契约：`__deque_detail::__alloc_on_swap` 空操作；copy 构造用 `select_on_container_copy_construction`；不传播分配器（支撑层文档约定） |
| `std::distance/advance` 与迭代器 tag | `__deque_detail::__distance/__advance` + `__tag_map`：把 std 的 4 种 `iterator_tag` 归一成 cxx14 版，使 `istream_iterator` 等标准迭代器可用 |
| `std::_Destroy(first,last,alloc)`（3 参） | `__deque_detail::_Destroy(first,last,alloc)` |
| `__throw_out_of_range_fmt(fmt,n,size)` | `__deque_detail::__out_of_range_check`（只保留标准 `std::out_of_range` 类型契约，消息文本不参与契约） |
| `constexpr/noexcept/=delete/=default/using 别名/auto/decltype` | 去掉或按 C++98 写法（`using _Base::_M_*` 是 C++98 合法 using-声明，保留） |
| `initializer_list` 构造/赋值/插入 | **不实现**（C++98 无法模拟；用迭代器区间 + 定长构造替代） |
| C++17 废弃接口 | 不实现 |
| `resize(size_type, value_type __x = value_type())`（GCC C++98 单函数） | 拆成 `resize(n)` 与 `resize(n, const value_type&)` 两个 C++14 重载（避免与新增重载二义）；task-3 起 `resize(n)` 走 `_M_default_append`（就地默认构造，零临时/零拷贝） |
| `_Deque_iterator` 隐式拷贝赋值 | C++14 下 GCC 原写法会触发 `-Wdeprecated-copy`（用户提供 copy ctor）；显式补等价 `operator=`，C++98/11/14 行为一致 |

## 4. 公开接口覆盖矩阵

| C++14 deque 接口 | 状态 | 备注 |
|---|---|---|
| 类型别名 `value_type/allocator_type/size_type/difference_type/reference/const_reference/pointer/const_pointer/iterator/const_iterator/reverse_iterator/const_reverse_iterator` | ✅ | 自测 §12 逐一实例化 |
| 构造：默认 / `(alloc)` / `(n)` / `(n,alloc)` / `(n,v)` / `(n,v,alloc)` / range / range+alloc / copy / copy+alloc | ✅ | 自测 §1；`(n,alloc)` 与 copy+alloc 为 task-3 新增（C++14 分支），自测 §14 |
| `deque(deque&&)` / `(deque&&, alloc)` / `operator=(deque&&)` | ✅/⚠️ | tag 载体；allocator 扩展移动构造未实现（C++98 无右值引用 + 简化分配器契约，且与 vector 现状一致；文档化见 §8） |
| `(initializer_list)` / `operator=(initializer_list)` | ❌ | 按约定不实现 |
| 析构 / `operator=`(copy) / `assign(n,v)` / `assign(first,last)` / `assign(initializer_list)` | ✅/✅/✅/❌ | 自测 §1；整型-迭代器分派与输入迭代器都覆盖 |
| `at` / `operator[]` / `front` / `back`（含 const） | ✅ | 自测 §2（含 `out_of_range`） |
| `begin/end/rbegin/rend/cbegin/cend/crbegin/crend` | ✅ | cbegin 族为 C++14 补齐（自测 §3） |
| `empty/size/max_size/shrink_to_fit` | ✅ | shrink 走 `_M_shrink_to_fit`（GCC C++14 结构：前/后容量判断 + 拷贝到恰好 size + swap，O(n)，非绑定请求） |
| `clear/insert(pos,v)/insert(pos,n,v)/insert(pos,first,last)/emplace(pos,...)/emplace_front/emplace_back/erase(pos)/erase(first,last)/push_back/push_front/pop_back/pop_front/resize(n)/resize(n,v)` | ✅ | 自测 §4/§5/§6/§14；emplace 0~8 元；**task-3 起 insert(pos,n,v)/insert(pos,first,last) 返回 iterator，位置类型接受 `const_iterator`** |
| `swap`（成员 + 全局）、六个比较运算符 | ✅ | 自测 §6 |
| 迭代器完整算术（`++/--/+=/-=/+/-/difference/下标/比较/` `operator->`/跨 chunk/reverse_iterator 互操作） | ✅ | 自测 §3 矩阵 + 随机序列 |
| 元素 tag 移动（`deque(tag)`、`push_*(tag)`、`insert(tag)`） | ✅ | 自测 §7 |

## 5. 复杂度与失效语义（与 GCC 6.4 一致）

| 操作 | 复杂度 |
|---|---|
| `begin/end/size/empty/[]/at/front/back` | O(1) |
| `push_back/push_front/pop_back/pop_front` | 均摊 O(1) |
| `insert/erase` 中间位置 | O(min(前段距离, 后段距离) + n) |
| `swap` | O(1)（交换 map 指针与迭代器） |
| `shrink_to_fit` | O(n)（拷贝 + 交换） |
| 单次 map 扩容 | O(节点数)，均摊 O(1) |

失效语义：两端插入/删除使**迭代器失效、引用/指针保持有效**（除非 map 重分配，此时
全部失效）；中间插入/删除使全部迭代器、引用失效；`swap` 使两端迭代器失效但引用
保持有效（引用随元素所属容器交换）。自测 §9 显式验证「两端插入后引用仍指向原值」，
§8 验证 20k 元素下 map 多次增长/收缩。

## 6. 测试覆盖

### 6.1 自测 `src/tests/container_deque_test.cpp`（1024 行，el6_ci 自动发现）

1. 构造族/赋值/assign（整型-迭代器分派、输入迭代器、空区间、自赋值、自区间 assign）
2. 元素访问（at 越界 const/非 const、operator[]、front/back、单元素 deque）
3. 迭代器：完整算术矩阵（iterator/const_iterator/reverse_iterator 三形态模板复用）、
   写迭代器、跨 chunk 抽查（int 缓冲区 128 元素）、`operator->`、`distance/advance/next/prev`、
   reverse 互操作、空 deque 边界
4. push/pop（节点边界反复 128 次）、emplace 0~8 元（前后端/中间/类类型）
5. insert（单元素/计数/区间/输入迭代器区间）/erase（单/区间/两端/全删/100 元素各位置）
6. resize/shrink_to_fit/swap（含自 swap）/六个比较/不同长度/空比较/clear 复用
7. tag 移动构造/赋值（O(1) 接管、源空且可复用、自 tag 赋值）、tag 元素插入
8. 大对象（`sizeof > 512`，每节点 1 元素）300 元素 + 20k 元素 map 增长/收缩逐元素校验
9. 引用稳定性（两端 500 次插入后引用仍有效）
10. 异常安全：拷贝构造/区间构造/insert/计数 insert/assign 抛出时源容器尺寸与元素计数不变、
    无泄漏；分配失败注入（push_back 与 shrink_to_fit 的每一次后续分配失败 → 强保证回滚）
11. 自定义 allocator 分配/释放计数配平（元素节点 + map 节点）
12. 随机操作序列 20000 步（push/pop/insert/erase）与简单数组模型逐步对照
13. 类型别名、`get_allocator`、`max_size`、无默认构造元素、`deque<bool>`
14. （task-3）C++14 口径回归 §14 `test_cxx14_alignment`：`deque(n)`/`resize(n)` 默认构造
    计数（n 次默认构造、0 次拷贝）、`deque(n,alloc)`、copy+allocator 构造、`insert` 返回
    iterator（含 `const_iterator` 位置的计数/区间重载）、`shrink_to_fit` 走新 helper

### 6.2 负向 `src/tests/negative/neg_container_deque_*.cpp`（5 个）

| 用例 | 验证点 |
|---|---|
| `neg_container_deque_emplace_nine_args.cpp` | emplace 只有 0~8 元，9 元实参必须拒绝 |
| `neg_container_deque_const_iterator_write.cpp` | const deque 的 const_iterator 不可写 |
| `neg_container_deque_wrong_value_type.cpp` | 元素类型不匹配的 push_back 必须拒绝（不做指针→整数转换） |
| `neg_container_deque_no_reserve.cpp` | 不误加 vector 风格 `reserve`（deque 无此接口） |
| `neg_container_deque_alloc_no_rebind.cpp` | 分配器缺少 `rebind` 时实例化失败（容器契约） |

### 6.3 C++14 差分 `src/tests/diff/container_deque_cxx14_diff.cpp`

同一组操作分别在 `std::deque` 与 `cxx14::deque` 执行（构造/assign/resize/push/pop/
emplace 0~3 元/insert/erase/迭代器算术/正反向遍历/swap/比较/tag 移动），收集 58 项
可观察量逐项比较 → **identical（0 diffs，58 observations）**（el6 g++-9 `-std=c++14
-Werror`）。

## 7. el6 验证数据（双编译器）

```
el6: python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 2
  → 自测 40/40 PASS，警告 0，门禁 全部通过（negative 62/62、layout_guard、port_audit、
    gcc_tests 74 项）→ PASS

el6: python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 2
  → 自测 40/40 PASS，警告 0，门禁 全部通过 → PASS

valgrind-3.8.1（g++4.4.7 -g -O0 构建自测）：0 errors / 0 leaks
C++14 差分（g++-9 -std=c++14 -Werror）：identical (0 diffs, 58 observations)
```

说明：基线 main 为 39 个自测 TU，本任务新增 `container_deque_test.cpp` 后 40 个；
负向基线 57 项，新增 5 个后 62 项；均未回归。

## 8. 已知差异 / 边界

1. **元素搬运是拷贝**：C++98 无元素移动构造，`insert/erase/resize/重分配`中的
   `__uninitialized_move_*`、`_GLIBCXX_MOVE3` 全部按拷贝实现。可观察元素语义与
   C++14 一致（C++14 差分 0 差异），但拷贝计数不同、无 `noexcept`。
2. **无 `noexcept`**：C++14 中标注 `noexcept` 的接口（swap、移动、cbegin 等）在
   C++98 版不标注；异常规格由实现自然决定。
3. **`initializer_list` 不实现**（构造/赋值/插入），与「C++98 无法模拟」的全库约定一致。
4. **分配器简化契约**（支撑层约定）：不传播/不交换分配器；`select_on_container_copy_
   construction` 恒返回同值；不探测 allocator 的 `construct/destroy` 钩子。
   因此带状态且不相等分配器的 `swap`/tag 移动/拷贝赋值属未定义行为（与 C++98 标准
   对容器 swap 的要求一致，C++14 的传播语义未模拟）。
5. **allocator 扩展构造**：`deque(const deque&, const allocator_type&)` 已于 task-3 按 C++14
   分支实现；`deque(deque&&, const allocator_type&)`（allocator 扩展移动构造）仍未实现
   （C++98 无右值引用 + 简化分配器契约不模拟分配器传播，且与 vector 现状一致）。
6. **emplace 慢路径多一次构造/拷贝（仅节点边界）**：快路径（节点有空位）真正就地构造；
   `emplace_back/front` 的慢路径（节点满/空）先按元数构造临时元素再走
   `_M_push_*_aux(const value_type&)`，比 C++14 的 `_M_push_*_aux(_Args...)` 多一次拷贝。
   中间位置 `emplace` 不受影响——GCC C++14 的 `_M_insert_aux` 本身也先构造 `__x_copy`。
   两者都是强保证、可观察元素值一致。
7. **`resize(n)` 已对齐 C++14（task-3）**：改为 `_M_default_append` 就地默认构造新元素
   （不再「1 个 `value_type()` 临时 + n 次拷贝」），异常时销毁已构造区间；
   `deque(n)` 同理走 `_M_default_initialize`。对可拷贝类型可观察值与 C++14 一致，拷贝计数
   也与 C++14 一致（0 拷贝）。
8. **C++98 要求元素可拷贝构造**（重分配必须复制元素）；C++14 deque 也要求
   MoveInsertable/CopyInsertable，move-only 元素在 C++98 改造版下不可用（编译期拒绝）。
9. **`_Deque_iterator` 多一个显式 `operator=`**（C++14 编译时消除 `-Wdeprecated-copy`），
   不影响 C++98 行为。
10. **异常消息文本**：`at()` 越界改编为标准 `std::out_of_range` 固定消息（GCC 6.4 用
    `__throw_out_of_range_fmt` 带下标格式化串）；异常类型契约不变。
11. **`__has_trivial_destructor` 的 clang 兼容（task-3）**：GCC 源 `_M_destroy_data` 用该
    builtin 做平凡析构优化；clang++ 21 报 `-Wdeprecated-builtins`（probe_headers 92 条告警）。
    现按编译器分档宏 `CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR`（`__clang__` → `__is_trivially
    _destructible`，GCC → `__has_trivial_destructor`，GCC 4.4.7 可编译），行为不变。
12. **`insert` 签名已对齐 C++14（task-3）**：`insert(pos,n,v)` / `insert(pos,first,last)`
    返回 `iterator`（此前为 C++98 的 void），位置类型接受 `const_iterator`；C++98 兼容的
    `iterator` 位置重载保留（内部调用用）。仓库内无调用方依赖旧 void 返回值。

## 9. C++14 口径统一（task-3，2026-11-27）

本轮把解码口径从“C++98 编译器会编译的分支”统一为“**C++14 编译器（`__cplusplus == 201402L`）
会选中的分支**”：对 `stl_deque.h`（2283 行，30 处 `__cplusplus` 条件）与 `deque.tcc`（1096 行，
13 处）逐条求值/处置，产出分支矩阵
[`容器_deque_C++14分支矩阵.md`](容器_deque_C++14分支矩阵.md)（合计 **43 处**，无 `#elif`；
处置：**保留 18 / 改写 10 / 跳过 6 / 等价(未改码) 9**）。行区间、条件原文、选中分支、
落地位置（cxx14 头行号）与跳过理由均在矩阵中逐条给出。

### 9.1 本轮代码增量（10 条“改写”）

| 源分支 | C++14 选中语义 | 本轮落地（deque.hpp） |
|---|---|---|
| stl_deque.h 894–934 | `deque(size_type, const allocator_type& = …)` 默认初始化 + `deque(size_type, const value_type&, const allocator_type& = …)` 填充 | 拆成两个构造（1109–1129）；新增 `_M_default_initialize()` 声明 2297 / 定义 2790（`__uninitialized_default_a` 196–213）；`deque(n,alloc)` 为新增接口 |
| stl_deque.h 950–999 | move ctor / copy+alloc ctor / move+alloc ctor / initializer_list ctor | tag 移动既有（1491）；**新增** `deque(const deque&, const allocator_type&)`（1146）；move+alloc 与 init-list 仍跳过（见 §2 第 4 条） |
| stl_deque.h 1272–1336 | `resize(n)` → `_M_default_append` | `resize(n)` 改为 `_M_default_append`（1332–1341）；新增 `_M_default_append` 声明 2541 / 定义 2816（尾部就地默认构造，零临时/零拷贝，异常销毁新节点） |
| stl_deque.h 1338–1343 | `shrink_to_fit()` → `_M_shrink_to_fit()` | 新增 `_M_shrink_to_fit` 声明 2544 / 定义 2842（前/后容量判断 + `__shrink_to_fit_aux`（219）拷贝-交换）；`shrink_to_fit()` 1529 改走 helper |
| stl_deque.h 1651–1682 | `iterator insert(const_iterator, size_type, const value_type&)`（C++98 回退为 void） | 新增 const_iterator 计数重载并返回 iterator（1543–1550）；iterator 位置版同步返回 iterator（2138–2144） |
| stl_deque.h 1684–1727 | `iterator insert(const_iterator, first, last)`（返回 iterator） | 新增 const_iterator 区间重载并返回 iterator（1553–1565）；iterator 位置版同步（2157–2166） |
| stl_deque.h 1864–1868 / deque.tcc 63–88 | `_M_default_initialize()` | 见上（2790 定义） |
| stl_deque.h 2064–2071 / deque.tcc 328–370 | `_M_default_append` / `_M_shrink_to_fit` | 见上（2816 / 2842） |

另：`_M_destroy_data` 的 `__has_trivial_destructor` 按编译器分档（宏 `CXX14_DEQUE_HAS_TRIVIAL_DESTRUCTOR`，
103–112；clang 用 `__is_trivially_destructible`、GCC 4.4.7 用 `__has_trivial_destructor`），修掉
clang++ `-Wdeprecated-builtins`（probe_headers 92 条告警清零）。其余 33 处条件按矩阵标注为
保留/等价/跳过（含 `_RequireInputIter` 约束用 C++98 整型分派等价、move/move_backward 迭代器重载跳过、
initializer_list 跳过、`_M_move_assign*` 由 tag 移动 `clear()+swap` 覆盖等）。

### 9.2 harness 与 probe 修复

- `src/tests/container_deque_test.cpp` 新增 §14 `test_cxx14_alignment()`（105 行）：`deque(n)`/`resize(n)`
  默认构造计数（n 次默认构造、0 次拷贝）、`deque(n,alloc)`、copy+allocator 构造、`insert` 返回
  iterator（含 const_iterator 位置的计数/区间重载）、`shrink_to_fit` 内容不变。
- 测试内有意自赋值 `y = y;` 对 clang 的 `-Wself-assign-overloaded` 局部 `#pragma` 抑制（保留语义）。

### 9.3 验证证据（最终树 = rebase 到 pad/main `4f2afb7`）

| 检查 | 结果 |
|---|---|
| `container_deque_test`（g++ 15.2 / clang++ 21，0 警告口径） | **PASS（fails=0）**，0 警告 |
| 本机 gate `--mode all --layout` | 自测 54：编译 0 失败/运行 0 失败；负向 **84/84**；布局 **PASS**；**FAIL 仅 2 项他人基线**（5 个 move 测试 TU 的 23 条 `-Wmismatched-new-delete` = platform；`container_deque_cxx14_diff`/`container_vector_array_diff` 因 list.hpp 的 C++14 分支编译失败 = list） |
| C++14 差分（deque-only harness） | **identical（0 diffs, 58 observations）** |
| `cxx-ci -c config/ci.toml` | **PASS**：clean/configure/build/test 全 ok，**57/57 测试通过**，build 0 警告 |
| `cxx-standardize --check`（本文件与矩阵两个文件） | `failed: 0`、`report_only: []`；`changed: 2` 为整文件 clang-format 重排（按 lead 口径由 lead 合并后全局 apply）；`deque.hpp` 单独 clang-tidy（`config/clang-tidy`）0 命中 |
| `cxx-audit all`（`config/audit.toml`） | asan/ubsan/debug **构建成功**；tidy 0 错误（全仓 7891 警告为既有 GCC 风格/测试源码基线，`deque.hpp` 命中 0）；compat 245 / cpd 138 组均为全仓基线（我的文件 3 条 compat 为 `nested_class` 合法结构）；**asan-test/ubsan-test 因顶层 `CMakeLists.txt` 缺 `enable_testing()` 而 ctest 0 用例（main 侧缺口，见 §2/矩阵 §2 第 5 条）** |
| el6 g++ 4.4.7 + g++ 9.1.1（`el6_ci.py`） | **双 PASS**：各 54/54 自测、0 警告、negative/layout/port_audit/gcc_tests 全过 |
| windows g++ 16.2 | 全量构建 errors 1（`diamond_resource_test.cpp: sys/socket.h`）/17 warnings（`functional_hash.hpp -Wlong-long`）= 已知 platform 基线；deque 测试直跑 **PASS、0 error**，deque.hpp 0 告警 |
| probe_headers / probe_modes（clang++） | 88 项 **FAIL 0**；我的文件 0 告警 |

### 9.4 遗留（非本容器代码）

1. list.hpp 的 `#if __cplusplus >= 201103L` 分支在 C++14 下编译失败（diff/probe_modes 的阻塞项，list 任务）。
2. 5 个 move 测试 TU 的 23 条 `-Wmismatched-new-delete`（platform 任务）。
3. 顶层 `CMakeLists.txt` 缺 `enable_testing()` → cxx-audit 的 asan-test/ubsan-test 报 ctest 0 用例（main 侧）。
4. windows `diamond_resource_test.cpp` 的 sys/socket.h 与 `functional_hash.hpp` 的 `-Wlong-long`（platform 任务）。
