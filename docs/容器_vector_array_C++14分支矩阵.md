# vector / array C++14 分支矩阵（GCC 6.4 → cxx14）

> 排版范围：手写代码；移植头保持 GCC 原文镜像（行号可按锚点 grep 复核）。
> 口径：按 `__cplusplus == 201402L` 求值每个 `#if/#elif` 选中分支；C++11 主分支 / C++14 子分支
> 保留并以 cxx14 设施落地；C++98-only 回退与 C++17+ 跳过；现版等价项标注“等价/保留”。
> 生成日期：2026-11-27（Asia/Shanghai）。
> 依据源（`src/third_party/gcc-6.4/include/c++/6/`）：`bits/stl_vector.h`（1564 行）、
> `bits/vector.tcc`（887 行）、`bits/stl_bvector.h`（1283 行）、`array`（352 行，GCC 6.4 参考树
> 把 `array` 放在顶层头，无 `bits/stl_array.h`）。
> 现版头（本分支）：`src/include/cxx14/container/vector.hpp`（3639 行）、
> `src/include/cxx14/container/array.hpp`（400 行）。
> 回归基线 commit：`52e9f44`（本轮起点）；本任务落地提交：`4c2837d`、`12c4668`、`09448d3`、`fe69a3f`
> 及其后的矩阵/文档提交（`git log --oneline feat/cxx14-vector`）。

## 0. 总览

统计命令（在 `src/third_party/gcc-6.4/include/c++/6/` 下）：

```bash
grep -c '__cplusplus' bits/stl_vector.h bits/vector.tcc bits/stl_bvector.h array
#   30 / 12 / 24 / 1
grep -cE '^\s*#\s*(if|elif)' bits/stl_vector.h bits/vector.tcc bits/stl_bvector.h array
#   31 / 13 / 25 / 4（各文件另有 1 处 include guard #ifndef，array 另有 2 处 _GLIBCXX_DEBUG/PROFILE）
```

四个源文件共 **67 处**含 `__cplusplus` 的 `#if/#elif`（30+12+24+1），全部为顶层（无相互嵌套），
条件只有两种形态：`__cplusplus >= 201103L`（58 处，201402L 下为真 → 选中 C++11 主分支）与
`__cplusplus < 201103L`（9 处，201402L 下为假 → 选中其 `#else`/被跳过）。C++17+ 条件 0 处。

| 源文件 | 总行数 | #if/#elif 总数 | 含 __cplusplus 处数 | 保留 | 改写 | 跳过 | 等价(未改码) |
|---|---:|---:|---:|---:|---:|---:|---:|
| `bits/stl_vector.h` | 1564 | 31 | 30 | 10 | 9 | 5 | 6 |
| `bits/vector.tcc` | 887 | 13 | 12 | 3 | 7 | 1 | 1 |
| `bits/stl_bvector.h` | 1283 | 25 | 24 | 10 | 7 | 5 | 2 |
| `array`（顶层头） | 352 | 4 | 1 | 0 | 1 | 0 | 0 |
| **合计** | **4086** | **73** | **67** | **23** | **24** | **11** | **9** |

计数口径：同一 `#if` 链只按“含 `__cplusplus` 的指令处数”计；`#endif`/`#else` 不算。
处置列含义：**保留**＝C++14 选中分支的功能保留（仅做 noexcept/constexpr/命名空间等轻量去 C++11 化）；
**改写**＝保留语义但用 cxx14 设施换了形态（tag move、0~8 元定长、const_iterator、位清零、hash …）；
**跳过**＝该分支无法/无需落地（C++98 无对应设施或属于 C++98-only 回退），写明理由与等价落点；
**等价(未改码)**＝现版实现已与 C++14 选中分支语义一致，不制造形式重写。

## 1. 逐条矩阵

### 1.1 `bits/stl_vector.h`（30 处）

| # | 源文件 | 行区间(1-based) | 条件原文 | C++14(201402L) 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| 1 | stl_vector.h | 62–64 | `#if __cplusplus >= 201103L` | TRUE | `#include <initializer_list>` | 跳过 | — | C++98 无 `initializer_list` 类型；全部 initializer_list 构造/assign/insert 均不实现，边界由负例 `neg_container_vector_initlist.cpp` 固化。 |
| 2 | stl_vector.h | 94–99 | `#if __cplusplus >= 201103L` | TRUE | `_Vector_impl(_Tp_alloc_type&&) noexcept` | 等价(未改码) | vector.hpp:478 | 支撑层 C++98 分配器无移动语义（拷贝=移动），C++14 移动分配器构造无可观察差异；现版 `_Vector_impl(const _Tp_alloc_type&)` 等价。 |
| 3 | stl_vector.h | 138–157 | `#if __cplusplus >= 201103L` | TRUE | `_Vector_base(_Tp_alloc_type&&)` / `_Vector_base(_Vector_base&&)` / `(_Vector_base&&, const allocator_type&)` | 改写 | vector.hpp:645, 657 | 基底移动设施由 vector 层 tag 移动构造直接 `_M_swap_data(_M_impl)` 落地；分配器扩展版在简化契约下等价（分配器恒相等）。 |
| 4 | stl_vector.h | 218–220 | `#if __cplusplus < 201103L` | FALSE | `__glibcxx_class_requires(_Tp, _SGIAssignableConcept)` | 跳过 | — | C++14 不选中该 C++98 concept 检查。 |
| 5 | stl_vector.h | 256–258 | `#if __cplusplus >= 201103L` | TRUE | `noexcept(is_nothrow_default_constructible<_Alloc>::value)`（默认构造成员声明） | 保留 | vector.hpp:612 | 保留默认构造；C++98 无 noexcept，去掉后语义不变。 |
| 6 | stl_vector.h | 269–309 | `#if __cplusplus >= 201103L` | TRUE | `explicit vector(size_type, const allocator_type& = allocator_type())`（值初始化 n 个元素） | 改写 | vector.hpp:626, 630, 1534 | 落成 `(n)` / `(n, alloc)` + `_M_default_initialize`（`__uninitialized_default_n_a` 值初始化）；C++98 的 `(n, value = value_type(), alloc)` 回退分支不选。 |
| 7 | stl_vector.h | 329–382 | `#if __cplusplus >= 201103L` | TRUE | `vector(vector&&)` / `(const vector&, const allocator_type&)` / `(vector&&, const allocator_type&)` / `(initializer_list, alloc)` | 改写 | vector.hpp:645, 657, 635 | 前三个落成 tag 移动 / 拷贝+分配器 / 分配器扩展 tag 移动；initializer_list 构造跳过（C++98 无该类型，负例固化）。 |
| 8 | stl_vector.h | 400–417 | `#if __cplusplus >= 201103L` | TRUE | 区间构造带 `_RequireInputIter` SFINAE 约束 | 跳过 | vector.hpp:911 | C++98 不允许函数模板默认模板实参，无法表达该 SFINAE 约束；取 `#else` 分支的 `__is_integer` 整型分派：合法实参行为等价，非法实参由“无候选”退化为硬错误（已知边界）。 |
| 9 | stl_vector.h | 440–476 | `#if __cplusplus >= 201103L` | TRUE | `operator=(vector&&)` / `(initializer_list)` 赋值 | 改写 | vector.hpp:665 | 移动赋值落成 `operator=(const cxx14::tag<vector>&)`（清空+窃取存储，源变空）；initializer_list 赋值跳过。 |
| 10 | stl_vector.h | 504–519 | `#if __cplusplus >= 201103L` | TRUE | `assign(first, last)` 带 `_RequireInputIter` SFINAE | 跳过 | vector.hpp:969 | 同 #8：约束无法在 C++98 表达，取 `#else` 的整型分派，合法实参等价。 |
| 11 | stl_vector.h | 521–536 | `#if __cplusplus >= 201103L` | TRUE | `assign(initializer_list<value_type>)` | 跳过 | — | C++98 无 initializer_list；边界负例固化。 |
| 12 | stl_vector.h | 614–650 | `#if __cplusplus >= 201103L` | TRUE | `cbegin/cend/crbegin/crend`（const 迭代器） | 保留 | vector.hpp:1058, 1067, 1076, 1085 | 保留 C++11 接口，去 noexcept。 |
| 13 | stl_vector.h | 663–721 | `#if __cplusplus >= 201103L` | TRUE | `resize(size_type)`（值初始化新增元素） | 保留 | vector.hpp:794 | 保留 `resize(size_type)`（`_M_default_append`）；C++98 的 `resize(size_type, const value_type&)` 并行保留兼容旧调用。 |
| 14 | stl_vector.h | 723–728 | `#if __cplusplus >= 201103L` | TRUE | `shrink_to_fit()` | 保留 | vector.hpp:1121 | 保留；内部 `_M_shrink_to_fit`（`__vector_shrink_to_fit`）。 |
| 15 | stl_vector.h | 886–890 | `#if __cplusplus >= 201103L` | TRUE | `data()` 返回 `_Tp*`（C++11 分支） | 等价(未改码) | vector.hpp:1278 | 支撑层分配器契约限定裸指针，`pointer` 即 `_Tp*`；现版 `data()` 返回 `_M_data_ptr(...)` 结果，同型同义。 |
| 16 | stl_vector.h | 894–898 | `#if __cplusplus >= 201103L` | TRUE | `data() const` 返回 `const _Tp*` | 等价(未改码) | vector.hpp:1282 | 同 #15。 |
| 17 | stl_vector.h | 923–927 | `#if __cplusplus >= 201103L` | TRUE | `push_back` 内扩容走 `_M_emplace_back_aux(__x)`（C++98 回退为 `_M_insert_aux(end(), __x)`） | 改写 | vector.hpp:1631, 3498 | 落成 0~8 元定长 `_M_emplace_back_aux_arg`（先构造临时对象再 move_if_noexcept 迁入）。 |
| 18 | stl_vector.h | 930–938 | `#if __cplusplus >= 201103L` | TRUE | `push_back(value_type&&)` / `emplace_back(_Args&&...)` / `push_back(const value_type&)` | 改写 | vector.hpp:683, 697 | 右值 push_back → `push_back(const tag<value_type>&)`；变参 emplace_back → 0~8 元定长（上限见文档）；拷贝 push_back 保留。 |
| 19 | stl_vector.h | 956–1000 | `#if __cplusplus >= 201103L` | TRUE | `emplace(const_iterator, _Args&&...)` / `insert(const_iterator, const value_type&)` | 改写 | vector.hpp:744, 805 | emplace → 0~8 元定长、形参 `const_iterator`（内部 `_M_const_cast`）；`insert(const_iterator, const value_type&)` 保留。 |
| 20 | stl_vector.h | 1002–1034 | `#if __cplusplus >= 201103L` | TRUE | `insert(const_iterator, value_type&&)` | 改写 | vector.hpp:809, 3474 | 落成 `insert(const_iterator, const tag<value_type>&)`（源变空语义由 tag 提供）。 |
| 21 | stl_vector.h | 1036–1075 | `#if __cplusplus >= 201103L` | TRUE | `insert(const_iterator, size_type, const value_type&)` | 保留 | vector.hpp:812 | 保留 const_iterator 形态（C++14 签名），另有 iterator 形态兼容旧调用。 |
| 22 | stl_vector.h | 1077–1128 | `#if __cplusplus >= 201103L` | TRUE | `insert(const_iterator, first, last)` | 保留 | vector.hpp:817 | 保留 const_iterator 形态；C++98 的 iterator 形态并行保留。 |
| 23 | stl_vector.h | 1146–1152 | `#if __cplusplus >= 201103L` | TRUE | `erase(const_iterator)` | 保留 | vector.hpp:822 | 保留；C++98 的 iterator 形态并行保留。 |
| 24 | stl_vector.h | 1173–1183 | `#if __cplusplus >= 201103L` | TRUE | `erase(const_iterator, const_iterator)` | 保留 | vector.hpp:826 | 保留；C++98 的 iterator 形态并行保留。 |
| 25 | stl_vector.h | 1271–1275 | `#if __cplusplus >= 201103L` | TRUE | `_M_assign_aux` 输入迭代器循环内 `emplace_back(*__first)` | 等价(未改码) | vector.hpp:1580 | 现版用 `push_back(*__first)`：对可拷贝元素两者语义相同（emplace_back 内部即构造后迁入），无行为差异。 |
| 26 | stl_vector.h | 1303–1312 | `#if __cplusplus >= 201103L` | TRUE | `_M_default_initialize(size_type)` | 保留 | vector.hpp:1534 | 保留（`__uninitialized_default_n_a`）。 |
| 27 | stl_vector.h | 1395–1402 | `#if __cplusplus >= 201103L` | TRUE | `_M_default_append(size_type)` / `_M_shrink_to_fit()` 声明 | 保留 | vector.hpp:1623, 1626 | 保留；定义见 vector.tcc #10、#11 → vector.hpp:3165, 3214。 |
| 28 | stl_vector.h | 1405–1416 | `#if __cplusplus < 201103L` | FALSE | 变参 `_M_insert_aux(iterator, _Args&&...)`（C++14 选中其 `#else`） | 改写 | vector.hpp:1628, 3467 | C++14 选中的是变参形态：落成 0~8 元定长 `_M_insert_aux_arg`（C++98 的 `_M_insert_aux(pos, const T&)` 另行保留）。 |
| 29 | stl_vector.h | 1446–1476 | `#if __cplusplus >= 201103L` | TRUE | `_M_move_assign(vector&&, true_type/false_type)` 两态 + `_M_move_assign(vector&&)` | 等价(未改码) | vector.hpp:665 | 简化分配器契约下 `propagate_on_container_move_assign` 恒 false 且分配器恒相等，C++14 实现恒走 true 分支（清空+窃取存储）；现版 tag 移动赋值即该分支语义，false 分支无需存在。 |
| 30 | stl_vector.h | 1478–1493 | `#if __cplusplus >= 201103L` | TRUE | `pointer_traits` 版 `_M_data_ptr` | 等价(未改码) | vector.hpp:1668 | 分配器契约限定裸指针（无 fancy pointer），取 `#else` 的 `_Ptr` 直传版本与 C++14 分支同义。 |

### 1.2 `bits/vector.tcc`（12 处）

| # | 源文件 | 行区间(1-based) | 条件原文 | C++14(201402L) 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| 31 | vector.tcc | 87–103 | `#if __cplusplus >= 201103L` | TRUE | 变参 `emplace_back(_Args&&...)` 的类外定义 | 改写 | vector.hpp:3498, 3560 | 0~8 元定长 `_M_emplace_back_aux_arg` + `_M_append_tmp`。 |
| 32 | vector.tcc | 108–112 | `#if __cplusplus >= 201103L` | TRUE | `insert(const_iterator, const value_type&)`（C++98 回退为 iterator 形参） | 保留 | vector.hpp:805, 1345 | 保留 const_iterator 形参实现；iterator 形参重载保留兼容。 |
| 33 | vector.tcc | 123–134 | `#if __cplusplus >= 201103L` | TRUE | `insert` 内 `auto __pos` / 拷贝 / `_M_insert_aux(__pos, move(__x_copy))` | 改写 | vector.hpp:805, 809 | 内部改用 `_M_insert_aux_arg` 的 0~8 元路径；`auto` 改写为显式类型。 |
| 34 | vector.tcc | 172–190 | `#if __cplusplus >= 201103L` | TRUE | 拷贝赋值中的 `_S_propagate_on_copy_assign()` / `_S_always_equal()` 分支 | 等价(未改码) | vector.hpp:871 | 简化分配器契约：`propagate_on_container_copy_assign` 恒 false → 恒走“不传播、逐元素赋值/重建”路径，与现版实现一致；C++14 分支在此契约下同义。 |
| 35 | vector.tcc | 297–328 | `#if __cplusplus >= 201103L` | TRUE | 变参 `emplace(const_iterator, _Args&&...)` 的类外定义 | 改写 | vector.hpp:744, 3412 | 0~8 元定长 `emplace`（const_iterator 形参）+ `_M_insert_aux_arg`。 |
| 36 | vector.tcc | 336–338 | `#if __cplusplus < 201103L` | FALSE | C++98 专用 `_Tp __x_copy = __x;` | 跳过 | — | C++14 不选中（选中的是 `std::forward` 分支）。 |
| 37 | vector.tcc | 342–346 | `#if __cplusplus < 201103L` | FALSE | 赋值用 `*__position = _Tp(std::forward<_Args>(__args)...)` | 改写 | vector.hpp:3505 | 落成 `detail::container::__assign_arg(*__position, __arg)`（tag/常量统一赋值路径）。 |
| 38 | vector.tcc | 363–367 | `#if __cplusplus >= 201103L` | TRUE | 构造用 `std::forward<_Args>(__args)...`（C++98 回退为 `__x`） | 改写 | vector.hpp:3500 | 落成 `_Alloc_traits::construct(_M_impl, ptr, __arg)`（tag/常量转发由 `variadic::construct` 分派）。 |
| 39 | vector.tcc | 403–445 | `#if __cplusplus >= 201103L` | TRUE | 变参 `_M_emplace_back_aux(_Args&&...)` 的类外定义 | 改写 | vector.hpp:3498 | 0~8 元定长 `_M_emplace_back_aux_arg`。 |
| 40 | vector.tcc | 537–597 | `#if __cplusplus >= 201103L` | TRUE | `_M_default_append(size_type)` 定义 | 保留 | vector.hpp:3165 | 保留（供 `resize(size_type)`；异常安全分支逐段保留）。 |
| 41 | vector.tcc | 822–838 | `#if __cplusplus >= 201103L` | TRUE | `vector<bool>::_M_shrink_to_fit()` 定义 | 保留 | vector.hpp:3214, 3446 | 保留。 |
| 42 | vector.tcc | 843–885 | `#if __cplusplus >= 201103L` | TRUE | `hash<vector<bool>>::operator()` 定义（DR 1182） | 改写 | vector.hpp:3607 | 用 cxx14 `_Hash_impl`（FNV-1a）落地：完整 `_Bit_type` 字按字节哈希、尾部不完整字屏蔽高位后哈希；数值跨实现不承诺（GCC murmur2），同进程稳定/相等内容等值。 |

### 1.3 `bits/stl_bvector.h`（24 处）

| # | 源文件 | 行区间(1-based) | 条件原文 | C++14(201402L) 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| 43 | stl_bvector.h | 59–61 | `#if __cplusplus >= 201103L` | TRUE | `#include <initializer_list>` | 跳过 | — | C++98 无该类型；vector<bool> 的 initializer_list 构造/assign/insert 不实现（负例固化）。 |
| 44 | stl_bvector.h | 110–134 | `#if __cplusplus >= 201103L` | TRUE | `swap(_Bit_reference, _Bit_reference) noexcept` | 保留 | vector.hpp:2519 | 保留（字面交换，无 C++11 语义依赖）。 |
| 45 | stl_bvector.h | 434–439 | `#if __cplusplus >= 201103L` | TRUE | `_Bvector_impl(_Bit_alloc_type&&)` | 等价(未改码) | vector.hpp:2096 | 分配器拷贝=移动（简化契约），现版拷贝构造等价。 |
| 46 | stl_bvector.h | 471–482 | `#if __cplusplus >= 201103L` | TRUE | `_Bvector_base(_Bvector_base&&)` | 改写 | vector.hpp:2252 | 由 vector<bool> tag 移动构造直接搬 `_M_start/_M_finish/_M_end_of_storage` 并把源置空（等价于 GCC 基底移动）。 |
| 47 | stl_bvector.h | 547–549 | `#if __cplusplus >= 201103L` | TRUE | `template<typename> friend struct hash;` | 改写 | vector.hpp:2179 | 保留 friend 声明，使 `hash<vector<bool>>` 能访问 `_M_impl` 做整字哈希（GCC 同位置）。 |
| 48 | stl_bvector.h | 576–578 | `#if __cplusplus >= 201103L` | TRUE | `noexcept(is_nothrow_default_constructible<...>)`（默认构造） | 保留 | vector.hpp:2205 | 保留默认构造，去 noexcept。 |
| 49 | stl_bvector.h | 585–609 | `#if __cplusplus >= 201103L` | TRUE | `explicit vector(size_type, const allocator_type& = )`（委托到 `(n,false,alloc)`）/ `(size_type, const bool&, const allocator_type& = )` | 改写 | vector.hpp:2220, 2228, 2304, 2647 | C++98 无委托构造：`(n)`/`(n,alloc)` 各自 `_M_initialize` 后补 `fill(_M_p, _M_end_addr(), 0)`——**修复未初始化位 UB**（详见 §2.1）；`(n,false,alloc)`/`(n,value,alloc)` 保留。 |
| 50 | stl_bvector.h | 618–657 | `#if __cplusplus >= 201103L` | TRUE | `vector(vector&&)` / `(vector&&, const allocator_type&)` / `(const vector&, const allocator_type&)` / `(initializer_list, alloc)` | 改写 | vector.hpp:2252, 2267, 2295 | 落成 tag 移动 / 分配器扩展 tag 移动 / 拷贝+分配器；initializer_list 跳过。分配器扩展版在简化契约下恒走“窃取存储”分支。 |
| 51 | stl_bvector.h | 659–675 | `#if __cplusplus >= 201103L` | TRUE | 区间构造带 `_RequireInputIter` SFINAE | 跳过 | vector.hpp:2321 | 同 #8：C++98 无法表达该约束，取 `#else` 整型分派，合法实参等价。 |
| 52 | stl_bvector.h | 684–698 | `#if __cplusplus >= 201103L` | TRUE | 拷贝赋值 `_S_propagate_on_copy_assign()` 分支 | 等价(未改码) | vector.hpp:2313 | 简化契约恒 false → 现版按 `(this != &x)` + 拷贝对齐路径，与 C++14 在该契约下一致。 |
| 53 | stl_bvector.h | 709–746 | `#if __cplusplus >= 201103L` | TRUE | `operator=(vector&&)` + `_S_propagate_on_move_assign()`/`_S_nothrow_move()` | 改写 | vector.hpp:2279 | 落成 `operator=(const tag<vector>&)`（释放+窃取+源置空；恒走 C++14 的“传播/相等”分支语义）。 |
| 54 | stl_bvector.h | 756–770 | `#if __cplusplus >= 201103L` | TRUE | `assign(first, last)` 带 `_RequireInputIter` SFINAE | 跳过 | vector.hpp:2356 | 同 #51：约束无法表达，整型分派等价。 |
| 55 | stl_bvector.h | 772–776 | `#if __cplusplus >= 201103L` | TRUE | `assign(initializer_list<bool>)` | 跳过 | — | C++98 无 initializer_list。 |
| 56 | stl_bvector.h | 810–826 | `#if __cplusplus >= 201103L` | TRUE | `cbegin/cend/crbegin/crend` | 保留 | vector.hpp:2395, 2399, 2403, 2407 | 保留，去 noexcept。 |
| 57 | stl_bvector.h | 950–954 | `#if __cplusplus >= 201103L` | TRUE | `insert(const_iterator, const bool& = bool())`（C++98 回退为 iterator） | 保留 | vector.hpp:2527, 2543 | 两版均保留并返回 iterator；const_iterator 形态为 C++14 签名。 |
| 58 | stl_bvector.h | 965–986 | `#if __cplusplus >= 201103L` | TRUE | `insert(const_iterator, first, last)` 返回 iterator（C++98 回退返回 void） | 保留 | vector.hpp:2548, 2559 | const_iterator/iterator 两形态均保留且返回 iterator（C++14 返回类型）。 |
| 59 | stl_bvector.h | 988–1000 | `#if __cplusplus >= 201103L` | TRUE | `insert(const_iterator, size_type, const bool&)` 返回 iterator | 保留 | vector.hpp:2568, 2576 | 两形态均返回 iterator。 |
| 60 | stl_bvector.h | 1002–1006 | `#if __cplusplus >= 201103L` | TRUE | `insert(const_iterator, initializer_list<bool>)` | 跳过 | — | C++98 无 initializer_list。 |
| 61 | stl_bvector.h | 1013–1017 | `#if __cplusplus >= 201103L` | TRUE | `erase(const_iterator)`（C++98 回退为 iterator） | 保留 | vector.hpp:2595, 2603 | 两形态均保留。 |
| 62 | stl_bvector.h | 1021–1025 | `#if __cplusplus >= 201103L` | TRUE | `erase(const_iterator, const_iterator)` | 保留 | vector.hpp:2599, 2607 | 两形态均保留。 |
| 63 | stl_bvector.h | 1037–1041 | `#if __cplusplus >= 201103L` | TRUE | `shrink_to_fit()` | 保留 | vector.hpp:2620 | 保留。 |
| 64 | stl_bvector.h | 1055–1065 | `#if __cplusplus >= 201103L` | TRUE | 变参 `emplace_back(_Args&&...)` / `emplace(const_iterator, _Args&&...)` | 改写 | vector.hpp:2237, 2240, 2582, 2587 | GCC 原文函数体为 `push_back(bool(__args...))` / `insert(pos, bool(__args...))`，实际只对 0/1 元成形：落成 0/1 元定长 emplace_back/emplace（返回 iterator）。 |
| 65 | stl_bvector.h | 1090–1093 | `#if __cplusplus >= 201103L` | TRUE | `bool _M_shrink_to_fit();` 声明 | 保留 | vector.hpp:2659 | 保留；定义见 vector.tcc #11 → vector.hpp:3446。 |
| 66 | stl_bvector.h | 1260–1281 | `#if __cplusplus >= 201103L` | TRUE | `std::hash<vector<bool>>` 偏特化声明（DR 1182） | 改写 | vector.hpp:3598 | 落成 `cxx14::hash< vector<bool, _Alloc> >`（继承 `__hash_base`）；定义为 #42。 |

### 1.4 `array`（顶层头，1 处）

| # | 源文件 | 行区间(1-based) | 条件原文 | C++14(201402L) 求值 | 选中分支 | 处置 | 落地位置(cxx14 头:行) | 说明 |
|---|---|---|---|---|---|---|---|---|
| 67 | array | 34–350 | `#if __cplusplus < 201103L` | FALSE | 其 `#else` 分支：整个 `array` 实现（`__array_traits`、`array`、比较运算、`swap`、`get`、`tuple_size/tuple_element`） | 改写 | array.hpp:74, 116, 138, 144, 312, 358, 367, 373, 384, 392 | C++98 分支只 `#include <bits/c++0x_warning.h>`（201402L 下不选）；C++14 选中 else 的全部实现，按 C++98 逐段改写：`constexpr/noexcept/static_assert` 去 C++11 化、`std::__throw_out_of_range_fmt` → `detail::container::__throw_out_of_range`、保持聚合语义（无用户构造函数）。**边界**：`get(array&&)` 右值重载（源 289–295）需右值引用，C++98 无法表达 → 不提供，等价的“移动取元素”写法是 `cxx14::move(cxx14::get<I>(a))`（文档 §2.4）。 |

## 2. 未决 / 风险与已修复缺陷

### 2.1 已修复：`vector<bool>(n)` 构造未初始化位（UB，g++ -O2 偶发 FAIL 的根因）

- **现象**：`src/tests/container_vector_test.cpp` 的
  `BV h(8); CXX14_CHECK(h.size() == 8 && !h[0]);` 在
  `g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic` 下**偶发 FAIL**（实测 30 次 14 次失败，
  约 20%~50%），`-O0` 与 `-O3 -DNDEBUG` 未暴露；本机门禁因此变红。
- **根因**：GCC 6.4 的 C++11 构造
  `explicit vector(size_type, const allocator_type& = allocator_type()) : vector(__n, false, __a) { }`
  委托到 `(n, false, a)`，后者执行 `_M_initialize(n)`（**只分配、不初始化**，GCC 原文如此）后
  `std::fill(_M_start._M_p, _M_end_addr(), 0)` 清零整字。C++98 无委托构造，移植时 `(n)` 与
  `(n, allocator)` 只调 `_M_initialize` 而漏掉清零 → `h[0]` 读到 malloc 复用下来的未初始化位
  （UB；标准要求值插入 n 个 `false`）。
- **证据**：最小复现（先释放同尺寸 `vector<bool>` 脏块再构造）稳定输出随机 0/1；
  `valgrind --track-origins=yes` 报 `Conditional jump or move depends on uninitialised value(s)`，
  栈顶为测试 main 中对 `h[0]` 的读取。
- **修复**：两处构造体内各补
  `cxx14::fill(_M_start._M_p, _M_addr(), _Bit_type(0))`（commit `4c2837d`）。
- **回归（确定性，不依赖 malloc 复用偶然性）**：测试新增 `dirty_allocator`（`allocate` 后把内存
  填 `0xFF`），覆盖 `n ∈ {0,1,7,8,31,63,64,65,127,128,129,1000}` 的 `(n)`/`(n,alloc)`/`(n,false)`
  以及脏分配器 `vector<bool>` 两路；**修复前该用例 45 项失败，修复后 0 失败**。
- **稳定性证据**：`-O0/-O1/-O2/-O3/-Os × ±DNDEBUG` 各连跑 20 次 0 失败；`-O2` 单跑 50 次 0 失败；
  全量自测 valgrind 0 error；ASan/UBSan 各 304 checks 0 报告（§3）。

### 2.2 已修复：C++14 口径缺口（本轮代码增量）

| 缺口 | 依据源 | 修复 |
|---|---|---|
| `vector(vector&&, const allocator_type&)` / `vector<bool>` 同型 | stl_vector.h #7、stl_bvector.h #8 | 新增分配器扩展 tag 移动构造（commit `12c4668`） |
| `hash<vector<bool>>`（DR 1182） | stl_bvector.h #24 + vector.tcc #12 | 新增 `cxx14::hash` 偏特化 + friend（commit `12c4668`） |
| `emplace` / tag-insert 的 const_iterator 形参 | stl_vector.h #19/#20 | 形参改 `const_iterator`、内部 `_M_const_cast`（commit `09448d3`） |
| `vector<bool>` 的 insert/erase const_iterator 形态与返回类型、emplace | stl_bvector.h #57–#64 | 补齐并统一返回 iterator（commit `09448d3`） |

### 2.3 probe 家族收口（lead 探测任务，本任务文件相关项已清零）

- `probe_include_order`：**3919 项 FAIL 52 → 0**。根因不是缺 `<stdexcept>`（`vector.hpp`/`array.hpp`
  本就自足包含）：`ext_shim.hpp` 在 `namespace cxx14` 内定义了子命名空间 `std` 做 GCC 原文
  `std::` 限定的兼容层，当先 include `ext_shim.hpp`/smart_ptr 头时，容器头里的
  `std::length_error` 会解析到 `cxx14::std`（无 `length_error`）而报
  `'length_error' is not a member of 'cxx14::std'`。修复：两个头的异常助手改用
  `::std::length_error` / `::std::out_of_range` / `::std::logic_error`（与 deque/map 等容器头
  既有写法一致），`std::numeric_limits` 同样加 `::` 限定。
- `probe_headers`：`vector.hpp` / `array.hpp` 双编译器（g++/clang++）均 **PASS**；剩余 5 项 FAIL
  全是 `deque.hpp:2338` 的 `-Wdeprecated-builtins`（deque 任务负责）。
- `probe_modes`（clang++）：本任务文件相关项 0 告警。修复三处：
  `_Bit_reference` 补显式拷贝构造（有用户拷贝赋值后 C++11+ 隐式拷贝构造被弃用，
  `-Wdeprecated-copy-with-user-provided-copy`）；`_Bit_iterator_base` 不再继承 C++17 弃用的
  `std::iterator`，显式给五件套；测试中有意自赋值局部 `#pragma clang diagnostic ignored
  "-Wself-assign-overloaded"` 并注明理由。日志中其余告警均来自 `deque.hpp:2338`、`list.hpp:1084`
  （非本任务文件）。

### 2.4 已知边界（不实现 / 降级，均有负例或文档记录）

1. **initializer_list**：C++98 无该类型，vector/vector<bool> 的 initializer_list 构造、assign、
   insert 全部不实现（负例 `neg_container_vector_initlist.cpp` 固化）。
2. **`_RequireInputIter` 的 SFINAE 形参约束**：C++98 不允许函数模板默认模板实参，取 GCC `#else`
   的 `__is_integer` 整型分派；合法实参行为等价，非法实参由“无候选”退化为硬错误。
3. **分配器简化契约**：`propagate_on_container_copy/move/swap` 恒 false、`is_always_equal` 近似恒真、
   分配器无移动语义 → C++14 中依赖“分配器不等/传播”的分支（#29、#34、#52、#53 的 false 路径）
   被等价折叠为单一分支。fancy pointer 不支持（`_M_data_ptr` 取直传，#30）。
4. **变参上限**：`emplace/emplace_back` 0~8 元定长；`vector<bool>::emplace(_back)` 仅 0/1 元
   （GCC 原文 `bool(__args...)` 亦然）。超限由负例 `neg_container_vector_emplace_arity.cpp` 固化。
5. **`get(array&&)`**：C++98 无右值引用，不提供；等价写法 `cxx14::move(cxx14::get<I>(a))`。
6. **hash 数值**：`_Hash_impl` 为 FNV-1a（GCC 用 murmur2），`hash<vector<bool>>` 数值跨实现不承诺
   一致（标准不要求），只保证同进程内稳定、相等内容等值（测试固化）。
7. **`vector<bool>::data()`** 按 GCC 6.4 原文返回 `void`（C++17 起该重载删除，本移植不实现 C++17
   废弃接口）。
8. **audit 全量基线（如实记录，非本任务文件回归）**：rebase 到 4f2afb7（新增顶层
   `CMakeLists.txt` + audit target 改可执行 smoke）后 cxx-audit all 结果：
   - `asan` / `ubsan` / `debug` 三类：**BUILT**（构建成功，产物 `build/audit-*/src/smoke`）；
   - `asan-test` / `ubsan-test`：FAIL —— “ctest 没有找到任何测试（0 个用例）”；sanitizer
     构建未打开 `CXX14_BUILD_TESTS=ON`（顶层 CMake 选项），属 audit.toml `[test_project]`
     构建参数配置（lead/toolsmith 范围），非代码失败；本任务用**手工 ASan/UBSan 全量跑
     vector 自测**补足证据：304 checks、0 报告、0 泄漏（§3.1）；
   - `compat` FAIL 246 命中（全项目基线；本文件 3 条均为 `nested_class`：
     `_Vector_impl` / `_Bvector_impl` / `__array_traits::_Type` 嵌类定义，属 GCC 移植结构，
     外移/改名会破坏逐行对照，保持现状并如实上报）；
   - `tidy` FAIL：55 个文件 / 7912 条风格类告警（全项目基线，clang-tidy 全组规则；
     非编译错误，`exit=0`）；`cpd` FAIL：144 重复组 / 涉及 50 个文件（全项目容器头共性）。
   以上均非本任务文件的编译/运行失败；本任务门禁以 el6 双编译器 + 本机 gate +
   cxx-ci（57/57）为准。

## 3. 复核命令与结果

### 3.1 本机（Ubuntu，g++ 15.2 / clang++ 21-22）

```bash
# 自测（-O2，0 警告口径）
cd <worktree>/src
g++ -std=c++98 -O2 -pthread -Wall -Wextra -pedantic -I include \
    tests/container_vector_test.cpp src/libs.cpp -o /tmp/vbt && /tmp/vbt
# => == 304 checks, 0 failures ==（g++/clang++ 同）

# 门禁（自测/负向/差分/布局）
cd /home/yxl/桌面/cxx14-work
bash scripts/gate-linux.sh --repo wt/vector --cxx g++ \
     --out logs/vector-dev/gate-local --jobs 4 --mode all --layout
# => 自测 54/54 编译+运行通过（本文件相关 0 警告）；负向（当时快照）84/84；
#    布局通过；差分 2/4（container_vector_array_diff / container_deque_cxx14_diff
#    的失败均为 list.hpp/deque.hpp 的 C++14 分支未定义符号，属 list/deque 任务，
#    非本文件改动引入——日志见 logs/vector-dev/gate-local/diff/）；
#    GATE_RESULT: FAIL 仅由上述非本任务项与 move_* 的 platform 基线告警构成。

# -O2 多轮稳定性 + sanitizer
for i in $(seq 50); do /tmp/vbt >/dev/null || echo FAIL; done   # => 0 FAIL
g++ -std=c++98 -O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer \
    -I include tests/container_vector_test.cpp src/libs.cpp -o /tmp/vbt-san && /tmp/vbt-san
# => ASan 304/0、UBSan 304/0；valgrind --error-exitcode=9 /tmp/vbt => 0 errors
```

### 3.2 el6（CentOS 6.10，g++ 4.4.7 + g++ 9.1.1；权威老编译器门禁）

```bash
rsync -az --delete -e "ssh -F $HOME/.ssh/config" wt/vector/src/ el6:/tmp/cxx14-work-vector/src/
ssh -F $HOME/.ssh/config el6 'cd /tmp/cxx14-work-vector && \
  /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx g++ --jobs 4'
ssh -F $HOME/.ssh/config el6 'cd /tmp/cxx14-work-vector && \
  /usr/local/bin/python3.11 src/tools/el6_ci.py --repo . --cxx /usr/local/bin/g++-9 --jobs 4'
# => 自测 54/54、负向（当时快照）84/84、GCC 原生测试全过、0 警告（两个编译器各自汇总 PASS）
```

### 3.3 Windows（g++ 16.2，MSYS2 UCRT64）

```bash
bash scripts/win-sync.sh wt/vector vector
ssh -F ~/.ssh/config windows 'C:\msys64\usr\bin\bash.exe -lc \
  "bash /c/Users/yxl/cxx14-win/bin/win-build.sh /c/Users/yxl/cxx14-win/vector"'
```

实测（最终提交复验）：`CMAKE_RC=0`、`BUILD_RC=1`、errors=1、warnings=17。
两项均为 **platform 任务已知基线**，与 vector/array 文件无关：
- 致命错误：`src/tests/diamond_resource_test.cpp:23: sys/socket.h: No such file or directory`
  （POSIX fd 资源测试的 Windows 适配，platform 负责）；
- 17 条告警：`src/include/cxx14/detail/container/functional_hash.hpp:60 -Wlong-long`
  （LLP64 下 64 位常量，platform 负责）。
本任务文件（vector.hpp / array.hpp / container_vector_test.cpp）在 Windows 构建日志中
无 error / 无 warning。

### 3.4 cxx_tools（lead 指定，配置 `config/`）

```bash
CXXTOOLS=/home/yxl/桌面/cxx14-work/tools/cxx_tools
PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.ci -c config/ci.toml
# => clean/configure/build/test 全 ok，ctest（当时快照）57/57 passed（0 failed）

PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.audit -c config/audit.toml all
# => asan/ubsan/debug 构建 BUILT；asan-test/ubsan-test 因 ctest 0 用例失败（构建未开
#    CXX14_BUILD_TESTS，配置问题）；compat 246 / tidy 7912 / cpd 144 为全项目基线
#    （见 §2.4-8，本文件非回归源）。

PYTHONPATH=$CXXTOOLS/src python3.11 -m cxx_tools.standardize \
  -c config/standardize.toml --check \
  src/include/cxx14/container/vector.hpp src/include/cxx14/container/array.hpp \
  src/tests/container_vector_test.cpp
# => processed 3, changed 3, failed 0（只 --check，不 --apply；全局排版由 lead 合并后统一 apply）
```
