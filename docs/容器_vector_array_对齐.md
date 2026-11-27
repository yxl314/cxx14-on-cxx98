# 容器 vector / array（task-24）

> 定位：容器模块的 `vector`（含 `vector<bool>` 位特化）与 `array` 定长容器。
> 按「直接拷贝 GCC 6.4 libstdc++ 源码改造」的要求实现：namespace `std` → `cxx14`，
> 类名/成员名/控制流/注释尽量原样保留；C++11/14/17 设施按本库既有约定改写或
> 明确跳过。本文记录 GCC 源文件 → 保留 / 改写 / 跳过矩阵、接口覆盖、复杂度、
> 测试覆盖与 el6 双编译器验证数据。
>
> **C++14 口径（2026-11-27）**：分支矩阵见
> [`容器_vector_array_C++14分支矩阵.md`](容器_vector_array_C++14分支矩阵.md)
> （GCC 6.4 四个源文件共 67 处含 `__cplusplus` 的 `#if/#elif` 逐条处置 + 三端证据）；
> 本文 §1.1/§3.2/§4/§6/§10 已同步该轮增量（-O2 UB 修复、hash、const_iterator 形态等）。

## 0. 交付清单

| 文件 | 行数 | 内容 |
|---|---|---|
| `src/include/cxx14/container/vector.hpp` | 3639 | `vector<_Tp,_Alloc>` 主模板 + `vector<bool>` 位特化 + 比较运算/自由 swap；合入 `stl_vector.h` + `vector.tcc` + `stl_bvector.h` 三份 GCC 源 |
| `src/include/cxx14/container/array.hpp` | 400 | `array<_Tp,_Nm>`（保持聚合语义）+ 比较/swap + `tuple_size`/`tuple_element`/`get` 偏特化 |
| `src/include/cxx14/container/container.hpp` | 改（+3 行） | 追加 `#include <cxx14/container/vector.hpp>`、`array.hpp` |
| `src/tests/container_vector_test.cpp` | 1209 / 202 处 CHECK（运行时 304 checks） | `vector` + `vector<bool>` 公开面自测（14 组） |
| `src/tests/container_array_test.cpp` | 348 / 59 处 CHECK | `array` 公开面自测（7 组） |
| `src/tests/negative/neg_container_vector_emplace_arity.cpp` | 11 | 9 元 emplace 必须编译失败（定长上限边界） |
| `src/tests/negative/neg_container_vector_initlist.cpp` | 11 | 花括号初始化必须编译失败（不实现 initializer_list） |
| `src/tests/negative/neg_container_array_get_oob.cpp` | 11 | `get<3>(array<T,3>)` 必须编译失败（编译期下标约束） |
| `src/tests/diff/container_vector_array_diff.cpp` | 426 | C++14/C++17 差分（std::vector / vector<bool> / array 逐语义对照） |
| `docs/容器_vector_array_对齐.md` | 本文件 | 对齐说明与验证数据 |
| `docs/容器_vector_array_C++14分支矩阵.md` | 67 条件项 | C++14 口径分支矩阵（本轮新增，§1.1 摘要） |

命名空间：`vector` / `array` / `vector<bool>` 均位于 **`cxx14` 顶层**（标准库同名
词汇的位置）；仅 `_Vector_base`、`_Bvector_base`、`_Bit_reference`、`_Bit_iterator`、
`__normal_iterator` 等实现细节留在 `cxx14`（与 GCC 的 `std` 内同级），支撑层
`allocator/allocator_traits/__alloc_rebind/_Destroy/uninitialized_*` 复用
`cxx14::detail::container::*`。

## 1. GCC 源 → 保留 / 改写 / 跳过 统计

统计口径（与 `src/tools/port_audit.py` 同思路）：

- **源行数**：扣除 GCC 文件头 license/注释后的正文行数（1-based 区间见 §2）；
- **跳过**：落在 `#if __cplusplus >= 201103L` 分支、且无 C++98 等价落点而整段
  删除的行（含其注释）；有 `#else` 的块取 `#else`（C++98 路径）；
- **保留**：进入改造流程的源行；
- **逐字行**：去除缩进后与生成头中某行完全相同的保留行（注释也算，故注释保留
  度高的文件逐字率高）；
- **改写行** = 保留 − 逐字。

| GCC 源文件 | 源行 | 跳过 | 保留 | 逐字 | 改写 | 逐字率 |
|---|---:|---:|---:|---:|---:|---:|
| `bits/stl_vector.h` | 1493 | 441 | 1052 | 822 | 230 | 78.1% |
| `bits/vector.tcc` | 776 | 136 | 640 | 517 | 123 | 80.8% |
| `bits/stl_bvector.h`（位设施：`_Bit_reference`/`_Bit_iterator_base`/`_Bit_iterator`/`_Bit_const_iterator`/`_Bvector_base`/`fill` 重载） | 445 | 43 | 402 | 303 | 99 | 75.4% |
| `bits/stl_bvector.h`（`vector<bool>` 正文） | 737 | 195 | 542 | 382 | 160 | 70.5% |
| `array`（顶层头；GCC 6.4 参考树无 `bits/stl_array.h`） | 296 | 0 | 296 | 62 | 234 | 20.9% |
| **合计** | **3747** | **815** | **2932** | **2086** | **846** | **71.1%** |

说明：

- vector 三份文件经「脚本化机械改造」（抽取正文、按 `__cplusplus` 裁剪、替换
  设施、定点补 tag/定长重载），保留率高、可逐行对照；
- array 的逐字率低是因为 GCC 原文缩进/换行/命名空间写法与 `cxx14` 头不一致，
  但**成员集合、声明顺序、成员函数体、控制流逐一对应用户原文**（手工改写，
  见 §3.3），不构成保真度问题；参考树中 `array` 定义在顶层头而非
  `bits/stl_array.h`，已在本文记录该差异。
- GCC 参考树路径：`src/third_party/gcc-6.4/include/c++/6/{bits/stl_vector.h,
  bits/vector.tcc, bits/stl_bvector.h, array}`（third_party 只读参考，不修改）。

改造后新写入的适配代码（不来自 GCC 原文）集中在 vector.hpp 的：
`_Vector_base` 之后基底的 tag 构造辅助、异常设施、`__normal_iterator`、
`_Destroy(3 参)`、`__uninitialized_move*`、`__is_integer`、`__swap_val`、
`__assign_arg`、`__vector_shrink_to_fit`、vector 类的 tag/定长重载与
`_M_insert_aux_arg`/`_M_emplace_back_aux_arg`，以及 `vector<bool>` 的 tag
构造/赋值与 `resize(size_type)`。合计约 700 行（含注释），其余均来自 GCC 源。

### 1.1 本轮 C++14 口径增量（2026-11-27，基于 52e9f44）

按 `__cplusplus == 201402L` 重新核对四个 GCC 源的 67 处条件分支（矩阵见
`容器_vector_array_C++14分支矩阵.md`），本轮对 vector.hpp 新增/改写约 179 行、测试新增
约 150 行，落地的 C++14 分支增量：

1. **`vector<bool>(n)` 位清零**（UB 修复，提交 `4c2837d`）：GCC C++11 构造委托到
   `(n,false,alloc)` 会 `_M_initialize` 后 `fill` 清零整字；C++98 无委托构造前漏清零，
   `-O2` 下读未初始化位导致 `container_vector_test.cpp` 偶发 FAIL。两处构造补
   `cxx14::fill(_M_start._M_p, _M_end_addr(), _Bit_type(0))`；新增 `dirty_allocator`
   （分配内存填 0xFF）确定性回归（修复前 45 项失败，修复后 0）。
2. **分配器扩展移动构造**（提交 `12c4668`）：`vector(vector&&, const allocator_type&)`
   的 tag 形态（vector 与 vector<bool> 各一份；简化契约下等价于窃取存储）。
3. **`hash<vector<bool>>`**（提交 `12c4668`，DR 1182）：`cxx14::hash` 偏特化
   （`__hash_base` + `_Hash_impl` FNV-1a；完整字按字节、尾部字屏蔽高位）；
   `vector<bool>` 增 friend 声明。数值跨实现不承诺（§10-11）。
4. **const_iterator 形态完善**（提交 `09448d3`）：vector 的 `emplace` 0～8 元与
   `insert(const_iterator, tag<T>)` 形参统一为 `const_iterator`；vector<bool> 补
   insert/erase 的 const_iterator 形态、区间/计数 insert 返回 iterator、0/1 元 `emplace`。
5. **probe 家族收口**：容器头内 `std::` → `::std::` 限定（ext_shim 的 `cxx14::std`
   命名空间遮蔽，`probe_include_order` 52 项 FAIL → 0）；`_Bit_reference` 显式拷贝构造
   （clang `-Wdeprecated-copy-with-user-provided-copy`）；`_Bit_iterator_base` 去掉
   C++17 弃用的 `std::iterator` 基类、显式五件套。

stable 增量后的规模：vector.hpp 3476 → 3639 行；自测 223 → 304 checks（`CHECK` 宏
202 处，含循环内断言）。

## 2. GCC 源表（改造依据行号）

| 改造后区域 | GCC 源 | 源行区间（1-based） |
|---|---|---|
| `_Vector_base` / `vector` 类 / 比较运算 / 自由 swap | `bits/stl_vector.h` | 69–1561 |
| `vector` 类外成员定义（`reserve`/`assign`/`insert`/`_M_fill_insert`/`_M_default_append`/`_M_shrink_to_fit`/`vector<bool>` 类外定义） | `bits/vector.tcc` | 63–838 |
| `vector<bool>` 位设施（`_Bit_type` … `_Bvector_base`） | `bits/stl_bvector.h` | 66–510 |
| `vector<bool>` 类正文 | `bits/stl_bvector.h` | 520–1256 |
| `array` + 比较 + 自由 swap | `array`（顶层头） | 55–350 |

## 3. 改写清单（GCC 原文 → cxx14 约定）

### 3.1 vector 三份源共用

| GCC 原文 | cxx14 改造 | 位置/次数（vector.hpp） |
|---|---|---|
| `namespace std { _GLIBCXX_BEGIN_NAMESPACE_CONTAINER ... }` | `namespace cxx14 { ... }`（去 libstdc++ 命名空间宏） | 全文 |
| `#if __cplusplus >= 201103L` 块 | 有 `#else` 取 C++98 路径；无等价落点的整段跳过（见 §4） | 跳过 815 行 |
| `std::allocator<_Tp>` | `detail::container::allocator<_Tp>` | 默认模板实参 |
| `__gnu_cxx::__alloc_traits<A>::rebind<U>::other` / `_Alloc_traits` | `detail::container::__alloc_rebind<A,U>::type` / `detail::container::allocator_traits<A>` | 7 处 `allocator_traits` |
| `_Alloc_traits::_S_select_on_copy` | `allocator_traits<...>::select_on_container_copy_construction`（支撑层已提供） | 拷贝构造/`vector<bool>` 拷贝构造 |
| `_Alloc_traits::_S_on_swap` | 删除（支撑层 C++98 契约：无状态分配器交换无需通知） | `swap`/`vector<bool>::swap` |
| `_Alloc_traits::_S_propagate_on_*` 分支 | 删除（`propagate_on_container_*` 恒 `false_type`，见 §5） | 2 处 |
| `__gnu_cxx::__normal_iterator<Ptr, vector>` | 本地 `detail::container::__normal_iterator`（含 `iterator→const_iterator` 隐式转换与 `_M_const_cast()`） | 55 处 |
| `_GLIBCXX_MOVE(x)` | C++98 下等价 `x`（拷贝；C++11 的 move 语义由 tag 路径承担） | `_M_insert_aux` 等 |
| `_GLIBCXX_MOVE3` / `_GLIBCXX_MOVE_BACKWARD3` | `cxx14::copy` / `cxx14::copy_backward` | 7 处 `copy_backward` |
| `_GLIBCXX_MAKE_MOVE_IF_NOEXCEPT_ITERATOR(x)` | `x` + 搬迁时用 `cxx14::move_if_noexcept` | `reserve`/扩容路径 |
| `std::__uninitialized_copy_a/fill_n_a/default_n_a/move_a/...` | `detail::container::__uninitialized_*`（支撑层）＋本地 `__uninitialized_move_a`/`__uninitialized_move_if_noexcept_a` | 10 处 move_if_noexcept 版本 |
| `std::_Destroy(first,last,alloc)`（3 参） | 本地 `detail::container::_Destroy(first,last,Alloc&)`（支撑层只有 2 参版） | 19 处 |
| `std::__is_integer<I>::__type` / `std::__true_type` | `detail::container::__is_integer<I>::type` / `cxx14::true_type,false_type` | 6 处 |
| `std::distance/advance/copy/copy_backward/fill/fill_n/equal/lexicographical_compare/max/min/swap_ranges/__addressof/iterator_traits/reverse_iterator/*_iterator_tag` | `cxx14::` 同名（支撑层 iterator/algorithm 层） | 全文 |
| `std::swap(p,q)`（均为指针/迭代器/位迭代器） | `detail::container::__swap_val(p,q)`（逐值临时交换；规避对 `std::swap` 的依赖） | 3 处 |
| `std::__throw_length_error(__N("..."))` | `detail::container::__throw_length_error("...")`（`std::length_error`） | 6 处 |
| `std::__throw_out_of_range_fmt(__N("...%zu..."), ...)` | `detail::container::__throw_out_of_range("...")`（丢弃格式化参数，C++98 无 `__N` 设施） | `_M_range_check`、`array::at` |
| `__glibcxx_class_requires*` 概念检查 | 删除 | 2 处 |
| `noexcept` / `noexcept(...)` / `_GLIBCXX_NOEXCEPT` | `throw()`（动态异常规格的 C++98 拼写）；`noexcept(expr)` 子句删除 | 62 处 `throw()` |
| `constexpr` | 删除（C++98 无 constexpr；`size/max_size/empty` 等语义不变） | `array` 5 处 |
| `nullptr` | `0` | `vector<bool>` 移动基底等 |
| `size_t` / `ptrdiff_t`（裸名） | `std::size_t` / `std::ptrdiff_t` | 全文 |
| `__CHAR_BIT__` | `CHAR_BIT`（`<climits>`） | `_S_word_bit` |
| `__try/__catch(__throw_exception_again)` | `try/catch(...)/throw;` | 异常安全路径 |
| `std::__shrink_to_fit_aux<vector>::_S_do_it` | 本地 `detail::container::__vector_shrink_to_fit`（`reserve(size)` + 逐元素 `move_if_noexcept` 追加到临时容器再 `swap`；异常时原容器不变） | `_M_shrink_to_fit` |
| `std::pointer_traits<...>::pointer_to(_M_data_ptr)` | 删除（`_M_data_ptr` 收敛为 `_Ptr` 直传的 C++98 路径） | `data()` |
| `std::__alloc_on_copy/__alloc_on_move` | 删除（同 propagate 契约） | — |

### 3.2 C++11 接口的 C++98 形态

| C++14 接口（GCC C++11 块实现） | cxx14 形态 | 说明 |
|---|---|---|
| `vector(vector&&)` / `operator=(vector&&)` | `vector(const cxx14::tag<vector>&)` / `operator=(const cxx14::tag<vector>&)` | 窃取存储（`_M_swap_data`）；源变空；`cxx14::move(v)` 产出 `tag` |
| `push_back(value_type&&)` | `push_back(const cxx14::tag<value_type>&)` | 就地 tag 构造；满时走 `_M_emplace_back_aux_arg` |
| `insert(const_iterator, value_type&&)` | `insert(const_iterator, const cxx14::tag<value_type>&)` | 中间插入需可赋值（C++14 `MoveAssignable` 要求同） |
| `vector(vector&&, const allocator_type&)` | `vector(const cxx14::tag<vector>&, const allocator_type&)` | 简化契约下分配器恒相等 → 窃取存储、源变空（GCC 相等分支语义）；vector<bool> 同型 |
| `template<...> emplace(const_iterator, _Args&&...)` | 0～8 元定长 `emplace` 重载（`const_iterator` 形参） | 先构造临时对象，再经 `move_if_noexcept` 迁入（`variadic::construct` 分派到 8 元） |
| `template<...> emplace_back(_Args&&...)` | 0～8 元定长 `emplace_back` 重载 | 同上；上限 8 元 |
| `vector(size_type)`（值初始化） | `explicit vector(size_type)` + `vector(size_type, const allocator_type&)` | GCC C++98 路径只有 `(n, value = value_type(), alloc = ...)`，与其 C++14 公开面补齐 |
| `vector(const vector&, const allocator_type&)` | 同名（`_Base(n, alloc)` + `__uninitialized_copy_a`） | GCC C++11 块内接口 |
| `resize(size_type)`（值初始化） | `resize(size_type)`（`_M_default_append`） | C++14 公开面 |
| `shrink_to_fit()` | 同名（`_M_shrink_to_fit`） | C++11 接口的 C++98 落点 |
| `cbegin/cend/crbegin/crend` | 同名（去 `noexcept`） | 保留 GCC C++11 实现 |
| `erase(const_iterator)` / `erase(const_iterator,const_iterator)` / `insert(const_iterator, ...)` | 同名（内部转 `iterator`，`_M_const_cast()`） | C++14 签名；另有 `iterator` 形参重载兼容旧调用 |
| `vector<bool>` 的移动构造/赋值（含分配器扩展）、`resize(size_type)`、`emplace/emplace_back(0/1 元)`、`(n)`/`(n, alloc)` 构造、`(const vector&, alloc)` 构造 | tag 形态 / 同名定长 | `vector<bool>` 的 `emplace/_Args` 在 GCC 原文即 `bool(__args...)`，实际只对 0/1 元成形；`(n)` 构造必须整字清零（§1.1-1 的 UB 修复） |
| `hash<vector<bool>>`（DR 1182，`stl_bvector.h` + `vector.tcc` 两处） | `cxx14::hash< vector<bool, _Alloc> >` 偏特化 | 数值跨实现不承诺，同进程稳定/相等内容等值（§10-11） |
| `tuple_size/tuple_element/get`（array） | 复用 `variadic::typelist` 的 `cxx14::tuple_size/tuple_element` 主模板并追加 `array` 偏特化；`get` 提供左值/const 左值两版 | 右值重载需右值引用，C++98 不可表达（见 §6） |

### 3.3 array（GCC `array` 顶层头）

- 保留：`array` 的成员集合与顺序（别名、`_M_elems`、`fill`、`swap`、`begin/end/
  rbegin/rend/cbegin/cend/crbegin/crend`、`size/max_size/empty`、`operator[]/at/
  front/back/data` 的 const 两套）、六个比较运算、自由 `swap`；
- **保持聚合语义**：不写任何用户构造函数，`cxx14::array<int,3> a = {{1,2,3}};`
  聚合初始化可用（测试覆盖；C++98 花括号省略写法合法，但 g++ 4.4 `-Wall` 对
  内层数组缺省花括号告警，测试只用显式内层花括号）；
- 改写：`std::__array_traits` → `detail::container::__array_traits`（`N==0`
  特化保留：空结构体 + 不可解引用 `data()` 语义）；`std::fill_n/swap_ranges/
  equal/lexicographical_compare/reverse_iterator` → `cxx14::` 同名；
  `std::__throw_out_of_range_fmt` → `detail::container::__throw_out_of_range`；
  `constexpr/noexcept/static_assert` → C++98 拼写；`size()/max_size()/empty()`
  由 `constexpr` 成员改为普通 `const` 成员（语义不变）；
- `tuple_size/tuple_element`：`CXX14_STATIC_ASSERT_DEPENDENT(_Int < _Nm, ...)`
  做编译期下标约束（负例 `neg_container_array_get_oob.cpp`）；
- `get(array&&)`（C++14 右值重载）不提供：C++98 无右值引用，需要“移动取元素”
  的用户可写 `cxx14::move(cxx14::get<I>(a))`。

## 4. 跳过清单（明确不实现，均属 C++11 专属设施）

| 跳过项 | GCC 位置 | 原因 / 替代 |
|---|---|---|
| `initializer_list` 构造 / 赋值 / `insert` 重载 | `stl_vector.h` 375–398、445–476、1002–1034；`stl_bvector.h` 659–675、772–776 | C++98 无 `initializer_list` 类型；按仓库约定不实现（负例 `neg_container_vector_initlist.cpp` 固化边界）。可用区间构造 / `assign(first,last)` 替代 |
| 基底移动构造（`_Vector_base(_Vector_base&&)` / `_Bvector_base(_Bvector_base&&)`）与分配器移动构造 | `stl_vector.h` 94–99、138–157；`stl_bvector.h` 434–439、471–482 | 内部基底设施，由 vector 层 tag 移动构造直接交换/搬运 `_M_impl` 等价落地（见 §3.2）；不单独暴露 |
| 变参 `emplace/emplace_back/_M_insert_aux/_M_emplace_back_aux` | `stl_vector.h` 935–971、1405–1416；`vector.tcc` 87–103、297–445；`stl_bvector.h` 1055–1065 | C++98 无变参模板；改写为 0～8 元定长（负例 `neg_container_vector_emplace_arity.cpp` 固化上限） |
| `_RequireInputIter` 的 SFINAE 约束 | `stl_vector.h` 386–399、487–498 的 C++11 分支 | 取 `#else` 的 `__is_integer` 分派（C++98 经典做法） |

| `pointer_traits` 版 `_M_data_ptr` | `stl_vector.h` 1478–1493 的 C++11 分支 | 取 `#else` 的 `_Ptr` 直传实现 |
| `propagate_on_container_copy/move/swap` 分支 | `vector.tcc` 172–190；`stl_vector.h` 450–470、521–536、684–698 | 支撑层 C++98 分配器契约：`propagate_on_container_*` 恒 `false_type`、`is_always_equal` 近似恒真；无状态分配器下这些分支无意义，删除并在 §5 记录 |
| `_GLIBCXX_DEBUG` / `_GLIBCXX_PROFILE` 调试/剖析包装 | 各头尾部 include | 参考工程不提供调试/剖析模式 |
| C++17 起废弃接口（如 `allocator::construct/destroy` 成员、`vector<bool>::data()` 的 C++17 删除等） | 顶层 `vector` 头尾部记录 | 按任务约定“不实现 C++17 废弃接口”；`vector<bool>::data()` 按 GCC 6.4 原文保留返回 `void` |

## 5. 支撑层复用与差异处理

复用（不改支撑层）：

- `cxx14::detail::container::allocator/new_allocator/allocator_traits/__alloc_rebind/
  __alloc_rebind_traits`；
- `memory.hpp` 的 `addressof/_Construct/_Destroy(2 参)/destroy/destroy_n/
  __uninitialized_*_a/__allocated_ptr/__allocate_guarded`；
- `iterator.hpp` 的 tags/`iterator_traits`/`reverse_iterator`/`distance/advance`；
- `algorithm.hpp` 的 `copy/copy_backward/fill/fill_n/equal/lexicographical_compare/
  max/min`；`pair.hpp`、`functional.hpp`、`functional_hash.hpp`。

在 vector.hpp 内做的**局部小适配**（均不修改支撑层，已向 lead 报告口子）：

1. `__normal_iterator`（GCC `bits/stl_iterator.h` 的 `__gnu_cxx::__normal_iterator`）
   支撑层未提供，按 GCC 原文移植，含 `iterator → const_iterator` 隐式转换与
   `_M_const_cast()`；
2. 3 参 `_Destroy(first,last,alloc)`（支撑层只有 2 参版）；
3. `__uninitialized_move_a` / `__uninitialized_move_if_noexcept_a`（支撑层未提供
   移动感知版本；用 `cxx14::move_if_noexcept` 实现，异常时销毁已构造部分）；
4. `__throw_length_error` / `__throw_out_of_range` / `__throw_logic_error`
   （GCC `bits/functexcept.h` 的简化落点，`std::length_error/out_of_range/
   logic_error`）；
5. `__is_integer<I>`（C++98 的整型/迭代器分派）、`__swap_val`、`__assign_arg`、
   `__vector_shrink_to_fit`。

支撑层差异已用 `allocator_traits::select_on_container_copy_construction` 等
C++14 语义等价物抹平；未发现必须改支撑层的冲突。

## 6. 接口覆盖矩阵

图例：✅ 实现并测试；◑ 以 C++98 形态实现（接口名/语义有约定差异，已测试）；
✗ 明确不实现（§4）。

### 6.1 `cxx14::vector<T, Alloc>`

| 分类 | 接口 | 状态 |
|---|---|---|
| 类型 | `value_type/allocator_type/size_type/difference_type/reference/const_reference/pointer/const_pointer/iterator/const_iterator/reverse_iterator/const_reverse_iterator` | ✅ |
| 构造 | `vector()`、`(const Alloc&)`、`(size_type)`、`(size_type,const Alloc&)`、`(size_type,const T&)`、`(size_type,const T&,const Alloc&)`、`(first,last[,alloc])`（输入/向前迭代器两路）、`(const vector&)`、`(const vector&,const Alloc&)` | ✅ |
| 构造 | `vector(vector&&)`、`(vector&&,const Alloc&)` | ◑ `tag<vector>` / `(tag<vector>, const Alloc&)`（C++14 口径补齐，提交 `12c4668`） |
| 构造 | `vector(initializer_list<T>[,alloc])` | ✗ |
| 析构/赋值 | `~vector()`、`operator=(const vector&)`、`operator=(initializer_list)`、`operator=(vector&&)` | ✅ / ✗ / ◑ `operator=(tag<vector>)` |
| 赋值 | `assign(n,v)`、`assign(first,last)`、`assign(initializer_list)` | ✅ / ✅ / ✗ |
| 迭代器 | `begin/end/cbegin/cend/rbegin/rend/crbegin/crend` | ✅ |
| 容量 | `size/max_size/empty/capacity/reserve/shrink_to_fit` | ✅ |
| 容量 | `resize(n)`、`resize(n,v)` | ✅ |
| 访问 | `operator[]`、`at`（越界 `out_of_range`）、`front/back/data` 的 const/非 const | ✅ |
| 修改 | `push_back(const T&)`、`push_back(tag<T>)`、`pop_back` | ✅ / ◑ / ✅ |
| 修改 | `insert(const_iterator,const T&)`、`insert(const_iterator,tag<T>)`、`insert(const_iterator,n,v)`、`insert(const_iterator,first,last)`、`insert(iterator, ...)` 兼容重载 | ✅ / ◑ / ✅ / ✅ |
| 修改 | `erase(const_iterator)`、`erase(const_iterator,const_iterator)` | ✅ |
| 修改 | `swap`、自由 `swap`、`clear` | ✅ |
| 构造 | `emplace(const_iterator)`、`emplace(const_iterator,args...)`（0～8 元） | ◑ 定长上限 8 |
| 修改 | `emplace_back()`、`emplace_back(args...)`（0～8 元） | ◑ 定长上限 8 |
| 比较 | `== != < > <= >=` | ✅ |
| 分配器 | `get_allocator`、`select_on_container_copy_construction` 语义、计数分配器配平 | ✅（传播策略见 §5） |

### 6.2 `cxx14::vector<bool, Alloc>`

| 分类 | 接口 | 状态 |
|---|---|---|
| 位代理 | `reference`（`_Bit_reference`：赋值 bool / 赋值 reference / `operator bool` / `flip`）、`const_reference` | ✅ |
| 迭代器 | `iterator`/`const_iterator`（`_Bit_iterator`/`_Bit_const_iterator`，随机访问、`operator[]`、`+/-`）、`begin/end/cbegin/cend/rbegin/rend/crbegin/crend` | ✅ |
| 容量 | `size/max_size/empty/capacity/reserve/shrink_to_fit/resize(n)/resize(n,v)` | ✅（`capacity` 为位容量，按字对齐；`shrink_to_fit` 与 GCC 同语义：余量 < 一个字时不再缩） |
| 访问 | `operator[]`、`at`（越界 `out_of_range`）、`front/back`、`data()`（GCC 6.4 原文返回 `void`） | ✅ / ✅ / ✅ / ✅ |
| 修改 | `push_back(bool)`、`pop_back`、`insert(iterator/const_iterator,const bool& = bool())`、`insert(iterator/const_iterator,n,v)`（返回 iterator）、`insert(iterator/const_iterator,first,last)`（返回 iterator）、`erase(iterator/const_iterator)`、`erase(iterator/const_iterator, iterator/const_iterator)`、`swap`（成员 + 静态 `swap(reference,reference)`）、自由 `swap`、`clear`、`flip()` | ✅ |
| 构造 | 默认 / `(const Alloc&)` / `(n)` / `(n,const Alloc&)` / `(n,bool)` / `(n,bool,const Alloc&)` / `(first,last[,alloc])` / 拷贝 / `(const vector&, alloc)` | ✅ |
| 构造/赋值 | 移动（含分配器扩展） / `initializer_list` / `operator=(initializer_list)` | ◑ tag 形态 / ✗ / ✗ |
| 赋值 | `assign(n,v)`、`assign(first,last)` | ✅ |
| emplace | `emplace_back()`、`emplace_back(bool)`、`emplace(const_iterator)`、`emplace(const_iterator,bool)`（0/1 元，返回 iterator） | ◑ GCC 原文 `bool(__args...)` 实际只对 0/1 元成形；超出即编译失败 |
| 比较 | `== != < > <= >=`（通用 vector 比较模板） | ✅ |
| hash 特化 | `hash<vector<bool>>` | ✅（DR 1182，`cxx14::hash` 偏特化，见 §3.2） |

### 6.3 `cxx14::array<T, N>`

| 分类 | 接口 | 状态 |
|---|---|---|
| 类型 | `value_type/pointer/const_pointer/reference/const_reference/iterator/const_iterator/size_type/difference_type/reverse_iterator/const_reverse_iterator` | ✅ |
| 聚合 | 无用户构造函数；`= {{...}}` 聚合初始化（含元素为类类型） | ✅ |
| 容量 | `size/max_size/empty` | ✅ |
| 访问 | `operator[]`、`at`（越界 `out_of_range`）、`front/back/data` 的 const/非 const | ✅ |
| 迭代器 | `begin/end/cbegin/cend/rbegin/rend/crbegin/crend`（`iterator == T*`） | ✅ |
| 修改 | `fill`、`swap`（成员 + 自由函数） | ✅ |
| 比较 | `== != < > <= >=` | ✅ |
| tuple | `tuple_size<array>`、`tuple_element<I,array>`、`get<I>(array&)`、`get<I>(const array&)` | ✅ |
| tuple | `get<I>(array&&)` | ✗ 需右值引用（C++98 不可表达）；用 `cxx14::move(get<I>(a))` |
| 零长 | `array<T,0>`：`empty()==true`、`data()==0`、`begin()==end()` | ✅ |

## 7. 复杂度

| 操作 | 复杂度 | 备注 |
|---|---|---|
| `vector` 构造/拷贝/赋值（n 个元素） | O(n) / O(n) / O(n) | 拷贝按元素拷贝构造；`operator=` 复用已有容量或重新分配 |
| `push_back` / `emplace_back` 摊还 | O(1) | 扩容 `_M_check_len`：`size + max(size, n)`（与 GCC 6.4 相同增长策略；差分测试 capacity 差异 0 处） |
| `pop_back` | O(1) | 析构尾部元素 |
| `insert` 中间 / `erase` 中间 | O(n) | 元素移动/赋值 |
| `insert`/`erase` 尾部 | O(1) | 仅构造/析构 |
| `emplace` / `emplace_back` | 同对应 insert/push_back | 先构造临时对象再 `move_if_noexcept` 迁入（比 C++14 就地构造多 1 次构造/析构，见 §8 边界） |
| `reserve` / `shrink_to_fit` | O(n) | `shrink_to_fit` 构造临时容器（capacity==size）后 `swap` |
| `operator[]` / `at` / `front` / `back` / `data` | O(1) | `at` 越界抛 `out_of_range` |
| `size/max_size/empty/capacity` | O(1) | |
| `vector<bool>` 位操作 / `flip` | O(1) / O(n) | 单个位 `flip` O(1)；整体 `flip` O(字数) |
| `vector<bool>` `resize`/`insert`/`erase` | 同 vector（位拷贝） | |
| `array` 全部访问/迭代器/`size` 系 | O(1) | |
| `array::fill` / `swap` / 比较 | O(N) | |

## 8. 测试覆盖

### 8.1 正向自测（el6 自动发现，C++98 编译）

- `src/tests/container_vector_test.cpp`（202 处 CHECK / 运行时 304 checks，14 组）：类型别名/迭代器类别、
  全部构造（默认/分配器/n/n+alloc/n+value(+alloc)/输入迭代器与向前迭代器两路区间/
  拷贝/拷贝+alloc/tag 移动/挤占容量核对）、赋值三路 + 自赋值 + tag 移动赋值、
  迭代器（正向/const/反向/随机访问运算/遍历写回）、容量（resize 两版/reserve/
  shrink_to_fit/clear）、访问（`[]`/`at` 两版越界异常/`front/back/data` 的 const
  两套）、修改器（push_back 拷贝与 tag、pop_back、insert 单元素/tag 形参/fill/
  区间、erase 单点与区间、swap、emplace 0～8 元、emplace_back 0～8 元、extreme
  `many_args` 8 元类型）、比较运算全套、**计数分配器**（分配-释放配平、拷贝构造
  `select_on_container_copy_construction`、拷贝+alloc）、**生命周期计数类型**
  （全生命周期析构配平）、**抛异常元素**（扩容搬迁失败强保证 + 插入失败基本保证 +
  存活计数归零）、**仅 tag 可移动类型**（不可拷贝：push_back/emplace_back/多次
  扩容/tag 移动构造）、**过对齐元素**（data() 16 字节对齐）、**vector<bool>**
  （位引用代理赋值/flip/at 越界/迭代器算术/insert/erase/resize/reserve/
  shrink_to_fit/拷贝/assign/tag 移动/构造族/比较/自由 swap/emplace_back/emplace/
  const_iterator 形态 insert/erase/hash 特化/(n) 构造 dirty_allocator 确定性回归）。
- `src/tests/container_array_test.cpp`（59 处 CHECK，7 组）：类型别名、聚合初始化
  （显式内层花括号 + 类类型元素）、容量（含 `N==0`）、访问（`[]`/`at` 越界/
  front/back/data 的 const 两套 + 可写性）、迭代器（正向/反向/const/指针即迭代器）、
  fill/swap（成员与自由）/比较全套、类类型元素的 swap 赋值语义（不重建对象）、
  tuple 接口（`tuple_size/tuple_element/get` 左值与 const）、常量性。

### 8.2 负向测试（必须编译失败且命中 NEG-EXPECT）

| 用例 | 边界 |
|---|---|
| `neg_container_vector_emplace_arity.cpp` | 9 元 `emplace_back` → `no matching function`（定长 8 元上限） |
| `neg_container_vector_initlist.cpp` | `vector<int> v = {1,2,3}` → C++98 下必须编译失败（不实现 `initializer_list`） |
| `neg_container_array_get_oob.cpp` | `get<3>(array<int,3>)` → `static_assertion<false>` 不完整类型（编译期下标约束） |

### 8.3 C++14 / C++17 差分（`src/tests/diff/`，不进 C++98 构建）

`src/tests/diff/container_vector_array_diff.cpp`（el6 g++-9 运行）：

- `vector<int>` × 2 组随机操作（每组 2000 步，14 种操作：push_back/emplace_back/
  pop_back/中间 insert/fill insert/erase 单点/erase 区间/resize 两版/reserve/
  assign 两版/clear/swap），逐步对照 size/元素/front/back/迭代器距离；
- `vector<bool>` 400 步随机操作（位值、位引用、insert/erase/resize 两版/flip）；
- `array` 对照：聚合初始化/访问/迭代器/fill/swap/比较/tuple 接口/越界异常类型。

结果：**59207 处对照，0 失配；capacity 差异 0 处**（与 GCC 6.4 同增长策略）。
同文件在 `-std=c++17` 下同样 0 失配（g++-9，`-Werror` 0 告警）。

## 9. el6 双编译器验证数据（2026-11-27 本轮最终复验）

验证环境：CentOS 6.10（el6），`g++` = GCC 4.4.7、`/usr/local/bin/g++-9` = GCC 9.1.1、
`/usr/local/bin/python3.11` = 3.11.11；本节为 el6 验证记录（历史：当时编译/运行在 el6 完成；
现为三端验证，见 §10 与 README）。

统一入口：`python3.11 src/tools/el6_ci.py --repo . --cxx <cc> --jobs 4`（自测 TU +
GCC 原生测试集 + 负例 + 布局守卫 + port_audit 全套）。

| 门禁 | g++ 4.4.7 | g++-9 |
|---|---|---|
| 自测 TU（src/tests/*.cpp） | **54/54 PASS** | **54/54 PASS** |
| 编译告警 | **0** | **0** |
| 负向用例 | **84/84 PASS** | **84/84 PASS** |
| GCC 原生测试集 | 全过（见 el6_ci 汇总） | 全过 |
| 布局守卫 / port_audit | PASS | PASS |
| 结论 | **PASS** | **PASS** |

本机（Ubuntu，g++ 15.2 / clang++ 21-22）同轮数据：
`container_vector_test` 304 checks 0 failures（g++/clang++ `-O2 -Wall -Wextra -pedantic`
0 告警）；`-O0/-O1/-O2/-O3/-Os × ±DNDEBUG` 各 20 连跑 0 失败；valgrind 0 error；
ASan/UBSan 各 304 checks 0 报告；`probe_headers` vector/array 双编译器 PASS；
`probe_include_order` 3919 项 FAIL 0（修复前 52）；`cxx-ci` 57/57 通过。

## 10. 已知边界

1. **emplace/emplace_back 元数上限 8**：C++98 无变参模板；0～8 元覆盖
   `allocator_traits::construct` 的定长上限（与 `variadic::construct` 一致）。
   9 元调用编译失败（负例固化）。
2. **emplace 的“就地构造”优化缺失**：先构造临时对象，再按 `move_if_noexcept`
   迁入（有 tag 移动构造走移动，否则拷贝）。语义对可拷贝/可 tag 移动类型一致，
   仅比 C++14 多一次构造/析构。
3. **中间 `insert` 的 tag 形态要求元素可赋值**：C++14 `vector::insert` 中间插入
   同样要求 `MoveAssignable`；本实现以 `__assign_arg`（tag 先构造临时再拷贝赋值）
   表达，无移动赋值入口的元素（如仅 tag 构造、拷贝赋值私有的类型）不能在中间
   插入，push_back/emplace_back 不受影响。
4. **initializer_list 不实现**（C++98 无该类型）；支持区间构造 / assign。
5. **`vector<bool>` 的 `emplace_back` 仅 0/1 元**：GCC 原文 `bool(__args...)`
   实际只对 0/1 元成形，9 元/多元在 libstdc++ 同样编译失败。
6. **`vector<bool>::data()` 返回 `void`**：GCC 6.4 原文如此（C++17 起该重载被
   删除）；C++14 标准本无 `vector<bool>::data()`，保留原文行为。
7. **分配器传播策略为简化契约**：复用支撑层 `allocator_traits`
   （`propagate_on_container_*` 恒 `false_type`、`is_always_equal` 近似恒真）；
   有状态分配器在拷贝/移动/swap 时不传播（与 GCC 6.4 在“不传播”配置下的行为
   一致），差分/计数测试覆盖无泄漏。
8. **`get(array&&)` / 右值 `get` 不提供**：C++98 无右值引用；用 `tag` 形式
   （`cxx14::move(get<I>(a))`）表达移动取元素。
9. **`array` 的 `at/size` 等不再是 `constexpr`**：C++98 无 constexpr；运行期语义
   不变。
10. **参考树差异**：GCC 6.4 把 `array` 定义在顶层头 `array`（无
    `bits/stl_array.h`），本文按该文件改造并在 §1 记录。
11. **`hash<vector<bool>>` 数值不承诺跨实现一致**：本库 `_Hash_impl` 为 FNV-1a，
    GCC 用 murmur2；标准不要求 hash 数值稳定，只要求同进程内一致（测试固化
    “相等内容等值”，不固化具体数值）。
12. **`_RequireInputIter` SFINAE 边界**：C++98 不允许函数模板默认模板实参，取
    GCC `#else` 的 `__is_integer` 分派；合法实参行为等价，非法实参由“无候选”
    退化为硬错误（§1 矩阵 #8/#10/#51/#54）。

## 11. 提交记录

分支 `feat/cxx14-vector`（本轮基于 pad main `7276790`，含 cxx_tools `config/`）。
C++14 口径轮提交：`fe69a3f`（-O2 UB 修复 + dirty_allocator 回归）、`12c4668`（口径补齐 +
probe 收口）、`09448d3`（const_iterator 形态），以及矩阵/文档同步提交；
`git log --oneline feat/cxx14-vector` 查看完整记录。本任务只改上述交付清单中的文件，
未修改支撑层、其它容器头、CMakeLists、README；`container/container.hpp` 仅追加
本任务 2 行 include（该文件由 6 个容器任务共享，冲突由 lead 整合）。
