# tuple + utility 模块对齐（W1，GCC 6.4 C++14 源改造）

本文件记录 `tuple` / `utility`（含 `index_sequence`）模块从 GCC 6.4 libstdc++
C++14 分支改造为纯 C++98 的"保留 / 改写 / 跳过"矩阵、`tuple_size`/`pair` 两个
需要协调的公开面方案、同源度数据与 el6 验证结果。

- 源码基线：honor `feat/stl-concurrency`（缺口盘点 §0 硬性口径）。
- GCC 参考源（只读）：`src/third_party/gcc-6.4/include/c++/6/tuple`（1600 行）、
  `utility`（338 行）、`bits/stl_pair.h`；对每个 `#if __cplusplus` 统一按
  `__cplusplus == 201402L` 取 C++14 分支。
- 交付：`src/include/cxx14/tuple/tuple.hpp`、`src/include/cxx14/utility/utility.hpp`、
  `src/include/cxx14/utility/index_sequence.hpp`；测试 `src/tests/tuple_utility_test.cpp`
  + `src/tests/negative/neg_tuple_*.cpp`；本文件。

## 1. GCC 源 → 保留 / 改写 / 跳过矩阵

| GCC 6.4 源区段（行号为参考锚点） | 状态 | 本库落点与说明 |
| --- | --- | --- |
| `<tuple>` L45-150 `_Head_base<true/false>`（EBO） | **结构保留**，词汇替换 | `_Head_base<_Idx,_Head,_IsEmptyNotFinal>` 两种特化保留：true 继承 `_Head`（EBO），false 成员 `_M_head_impl`；`constexpr/noexcept` 去掉；`=default` 保留隐式拷贝；`_UHead&&` 转发 ctor → `tag<_UHead>` 载体；allocator-extended ctor（`allocator_arg_t/__uses_alloc*`）跳过（见 §1.1） |
| `<tuple>` L159-460 `_Tuple_impl` 递归继承 | **结构保留**（头+递归尾），变参→typelist 定长 | `_Tuple_impl<_Idx, typelist<_Head,_Tail>>` 保留递归继承、`_M_head/_M_tail/_M_swap`、拷贝/移动/转换赋值；`_Head,_Tail...` 包 → 1~8 元显式特化（GCC 的 basis case 对应 arity=1）；转发 ctor 用 `detail::tuple_forward`（tag 载体保留移动入口）；allocator ctor 跳过 |
| `<tuple>` L552-860 `tuple` 主模板 | 结构保留，C++14 SFINAE 约束简化 | 8 个默认模板形参 `T0..T7=null_type` → 裁剪尾部 null_type 得 GCC `_Elements...` 类型表；继承 `_Tuple_impl<0, 类型表>`；默认/`const&` 全元/copy/move(tag)/转换 ctor 与赋值逐段落地；`_TC/_TC2/_TMC/__and_` 等 C++11 约束简化为"元数 enable_if"（**改写**，语义边界见 §1.1）；allocator ctor 与 initializer_list 不实现 |
| `<tuple>` L857-1220 `tuple<>` / `tuple<_T1,_T2>` 偏特化 | `tuple<>` 保留；2 元偏特化**并入主模板** | 见 §2.2：C++98 定长形式下 `tuple<T>` 会匹配 `tuple<_T1,_T2,null...>` 偏特化，无法与主模板共存；pair 构造/赋值以"元数 == 2"的 enable_if 并入主模板 |
| `<tuple>` L1220-1390 `tuple_element`/`tuple_size`/`get`/`__get_helper`/`__tuple_compare` | 结构保留，递归方式替换 | `tuple_element` 的变参递归 → typelist 递归（复用 `cxx14::tuple_element` 主模板，越界触发静态断言）；`tuple_size` 继承 `integral_constant<size_t, 元数>`；`__get_helper`/`get`/`__tuple_compare`/六比较运算符保留；右值 `get(tuple&&)` → `get(const tag<tuple>&)`（tag 载体，返回元素左值，调用点再 `move`） |
| `<tuple>` L1380-1600 `make_tuple`/`tie`/`forward_as_tuple`/`tuple_cat`/`ignore` | 变参→0~8 定长 | `make_tuple` 结果元素类型用 `__decay_and_strip`（tag<X> → X）；`tie` 返回引用 tuple；`forward_as_tuple` C++98 与 tie 同形（右值引用不可表达）；`tuple_cat` 按"源元数 a+b≤8"枚举重载（GCC `__make_tuple_impl/__tuple_cat_result` 包展开的定长等价），每重载用元数 enable_if 约束；`_Swallow_assign/ignore` 保留 |
| `bits/stl_pair.h` L75-80 `piecewise_construct_t`/`piecewise_construct` | 保留 | 定义在 `tuple.hpp`（`_CXX14_PIECEWISE_CONSTRUCT_DEFINED` 宏守卫，`utility.hpp` 不重复定义；GCC 把两者定义在 stl_pair.h，<utility> 引入） |
| `<utility>` L84-230 pair 的 tuple 接口 | 保留 | `tuple_size<pair>`、`tuple_element<0/1,pair>`、`__pair_get<0/1>`、`get<0/1>(pair&/const pair&)`、`get(tag<pair>)`、`swap(pair&,pair&)`；`pair` 本体不重复定义（见 §2.1） |
| `<utility>` L240-330 `_Index_tuple`/`_Itup_cat`/`_Build_index_tuple`/`integer_sequence`/`_Make_integer_sequence`/`make_*` | **结构保留** | `_Build_index_tuple` 折半递归保留；`_Itup_cat` 保留"第二段加 `sizeof...(_Ind1)` 偏移"；`integer_sequence<_Tp, 类型表>`（变参非类型包 → typelist 编码）；`make_integer_sequence/make_index_sequence/index_sequence_for` 的 alias template → C++98 struct+`__type`；`size()` → `static const size_t size` |

### 1.1 明确跳过项（C++11/C++14 语言设施或依赖）

- allocator-extended 构造（`allocator_arg_t`/`__uses_alloc0/1/2`/`uses_allocator`）：
  需要 `<bits/uses_allocator.h>` 与变参转发，本轮整体跳过（不实现、不伪造）。
- tuple 的 `initializer_list` 构造：C++98 不可模拟，不实现。
- `pair` 的 piecewise 构造（`pair(piecewise_construct_t, tuple<...>, tuple<...>)`）：
  本库 `pair` 位于容器支撑层（`detail/container/pair.hpp`，不属于本任务写范围），
  本轮只提供 `piecewise_construct_t/piecewise_construct` 类型，不扩展 pair ctor。
- `make_tuple` 的"tag 载体 + 普通值混合实参"（如 `make_tuple(move(x), 1)`）：
  C++98 无变参转发，只支持"全值"或"全 tag"两种定长形态；混合场景可先
  `make_tuple` 值再对 tuple 使用 `move`，或分步构造。文档化边界。
- 转换构造/赋值只支持**同元数**（GCC 也是同元数约束）；异元数不实现。
- `tuple_cat` 只支持 1 个或 2 个 tuple 源、总和 ≤ 8（GCC 支持任意个）。
- 元数上限 8（0~8）；>8 编译失败，负向用例 `neg_tuple_arity_over_eight.cpp` 钉死。
- `get<T>` 的 const/非 const、`get(const tag<tuple>&)` 已提供；`get<T>(tag<tuple>)`
  未提供（用 `get<I>` + `move` 表达）。
- EBO 判定：C++98 无 `final`/`__is_final`，用 `is_class && !cv && is_empty` 且排除
  tuple 自身近似 GCC `__empty_not_final`；对"不可继承的 cv/引用/内建"已排除。

## 2. 两个需要协调的公开面方案

### 2.1 `tuple_size` / `tuple_element`：扩展现有主模板，不新建模板

- 现状：`cxx14::tuple_size<TL>` / `cxx14::tuple_element<I,TL>` 主模板在
  `variadic/typelist.hpp`，`array.hpp` 已用偏特化扩展（`tuple_size<array>` 等）。
- 方案：**继续扩展同一个主模板**——在 `tuple/tuple.hpp` 增加
  `tuple_size<tuple<...>>`、`tuple_element<I, tuple<...>>` 偏特化；
  cv 限定由 typelist 已有的 `tuple_size<const TL> : tuple_size<TL>` /
  `tuple_element<I, const TL>` 泛型特化自动转发，**不新增第二个模板，不引入
  `using` 覆盖**。因此 `tuple_size` 对 typelist/array/tuple 三类实参是同一主模板，
  现有 variadic/array 用法零改动。
- `pair` 的 `tuple_size`/`tuple_element` 在 `utility.hpp` 以同样方式扩展主模板
  （GCC <utility> 行为）。

### 2.2 `pair`：已经在顶层 `cxx14::pair`，utility 负责公开聚合

- 实际现状与任务描述略有差异：`pair` 定义在 `src/include/cxx14/detail/container/pair.hpp`，
  但**命名空间是顶层 `cxx14`**（`cxx14::pair`），容器/智能指针/test 均按顶层名使用。
- 方案：**不新建第二个 pair 模板，也不加 `using` 别名**；`utility/utility.hpp`
  直接 include 该支撑头，把 `pair`/`make_pair`/比较运算作为 <utility> 公开面暴露；
  再补 GCC <utility> 的 pair tuple 接口（`get<0/1>`、`tuple_size`、`tuple_element`、
  `swap(pair&,pair&)`）。这样容器/智能指针零改动、零回归。
- tuple 的 pair 构造/赋值：GCC 的 `tuple<_T1,_T2>` 偏特化在 C++98 定长形式下会
  误匹配 arity≤2（尾部 null_type 参与匹配），故并入主模板，用"元数 == 2"的
  `enable_if` 限定；`tuple` ↔ `pair` 的构造/赋值行为保留（含 `pair` → `tuple`
  两元素构造、`tuple` → `pair` 赋值）。
- 附带集成点（必须由 lead 合并时处理，已在验证副本临时改）：
  1. `src/include/cxx14/detail/tuple.hpp` 原内联 2 元 `cxx14::tuple` 与新模块重名，
     已改为**兼容垫片**（include 新 `tuple.hpp`）；unique_ptr 的
     `tuple<typename _Pointer::type, _Dp>` 用法是新实现的子集，语义不变。
  2. `src/tests/variadic_bug_tuple_ref_test.cpp` 的引用元素 swap 断言按旧 2 元实现
     （先缓存再赋值）编写；新 tuple 按 GCC/std 逐元素 swap 语义（顺序交换引用对象
     的值），期望改为 `x==1 && y==2`（GCC 语义，已实测）。

## 3. `index_sequence` 的实现结构（照 GCC C++14）

- `_Index_tuple<typelist<integral_constant<size_t,i>...>>`：序列的 C++98 类型编码。
- `_Itup_cat`：拼接两段并给第二段加 `sizeof...(_Ind1)` 偏移（与 GCC
  `_Index_tuple<_Ind1..., (_Ind2 + sizeof...(_Ind1))...>` 等价）。
- `_Build_index_tuple<_Num>`：**折半递归**（`_Num/2` 与 `_Num - _Num/2`）保留；
  `_Build_index_tuple<1>` / `<0>` 基例保留。
- `_Make_integer_sequence<_Tp,_Num,_ISeq>`：对 `_Index_tuple<类型表>` 特化，
  把 `integral_constant<size_t,i>` 逐项 `static_cast<_Tp>` 成 `integral_constant<_Tp,i>`
  （对应 GCC 包展开 `static_cast<_Tp>(_Idx)...`）。
- 公开：`integer_sequence<_Tp, 类型表>`、`index_sequence<类型表>`、
  `make_integer_sequence<_Tp,_Num>::__type`、`make_index_sequence<_Num>::__type`、
  `index_sequence_for<类型表>::__type`、`seq_at<类型表,I>`。
- alias template → struct+`__type`；`static constexpr size_t size()` →
  `static const size_t size`；变参类型包 → 类型表形参（C++98 无变参模板）。

## 4. 同源度（`src/tools/port_audit_container.py`，去注释/空行后）

已按 §0 要求把模块加入 `MODULES`（tuple / utility / index_sequence）：

| 模块 | 有效代码行 | 严格命中 | 严格率 | 松命中 | 松命中率 |
| --- | ---: | ---: | ---: | ---: | ---: |
| tuple | 1176 | 131 | 11.1% | 894 | 76.0% |
| utility | 46 | 26 | 56.5% | 46 | 100.0% |
| index_sequence | 58 | 10 | 17.2% | 40 | 69.0% |

说明：

- tuple 严格率低是"变参+移动"集中改造的必然结果：GCC 的变参类/完美转发/
  allocator 构造/SFINAE 约束段在 C++98 必须按 0~8 元定长重写（`_Tuple_impl`
  1~8 元特化、tuple 8 组 ctor 等），这些新增行不可能逐字等于原文；而松命中
  76.0% 表明 GCC 的类名/成员名/控制流骨架仍在。
- 与 §0 的"不得大面积重写换绿灯"对照：本模块的改写点集中在"变参包展开、
  右值转发、C++11 SFINAE"三类硬约束（矩阵逐段列出），没有为了审计数字
  改结构；建议门禁取 tuple 严格率 11.1%（阈值 9.1，基线-2pp）、
  utility 56.5%（54.5）、index_sequence 17.2%（15.2）。
- utility/index_sequence 的严格率同样受"alias→struct、非类型包→类型表"影响；
  100% 松命中说明 pair tuple 接口与 utility 薄聚合几乎逐字对应原文。

## 5. el6 验证（经 win11 跳板；验证副本临时集成）

集成前提（仅 el6 验证副本临时改，**未提交**）：`cxx14.hpp` 增加
`<cxx14/tuple/tuple.hpp>`、`<cxx14/utility/utility.hpp>`；`check_layout.py`
的 `MODULES` 增加 `tuple`/`utility`。lead 合并时需正式落地这两处。

| 项目 | 结果 |
| --- | --- |
| `el6_ci.py --cxx g++ --jobs 2`（GCC 4.4.7） | 自测 **55/55**，警告 **0**，门禁（negative/layout/port_audit/gcc_tests）**全部通过** |
| `el6_ci.py --cxx /usr/local/bin/g++-9 --skip-gcc-tests` | 自测 **55/55**，警告 **0**，门禁全部通过 |
| 负向测试 | 87/87 PASS（含新增 3 个 tuple 负向） |
| valgrind（tuple_utility_test） | 0 error / 0 leak，测试 75 checks / 0 failures |
| 新测试 | `tuple_utility_test`：75 checks，0 failures；GCC 4.4.7 / g++-9 均通过 |
| 审计工具 | 27 模块，总览 有效行 12265 / 严格 7401（60.3%）/ 松 10315（84.1%） |

## 6. 已知边界与后续

1. 元数 0~8；>8 编译失败（负向用例）。
2. allocator-extended 构造、pair piecewise 构造、initializer_list、混合 tag/值
   make_tuple、异元数转换、>2 源 tuple_cat：跳过/限界（§1.1）。
3. `forward_as_tuple` 与 tie 同形（C++98 无右值引用）；"右值取元素"用
   `get<I>(const tag<tuple>&)` 返回元素左值 + `cxx14::move` 消费。
4. 集成：`detail/tuple.hpp` 垫片 + `variadic_bug_tuple_ref_test` 期望更新已随
   分支提交；`cxx14.hpp`/`check_layout.py` 由 lead 合并时改。
