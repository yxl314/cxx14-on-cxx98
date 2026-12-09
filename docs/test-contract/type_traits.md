# 契约文件 · type_traits（测试重写 task-46）

## 0. 模块概览

| 项 | 内容 |
|---|---|
| 模块 | `type_traits`（聚合头 `#include <cxx14/type_traits/type_traits.hpp>`） |
| 公开头文件 | `include/cxx14/type_traits/type_traits.hpp`（1 个；`type_traits/detail/**`、`detail/platform/**` 为私有实现，不计入公开面） |
| 标准依据 | C++14 `[meta]` 族：[meta.help]/[meta.unary.cat]/[meta.unary.comp]/[meta.unary.prop]/[meta.rel]/[meta.trans.cv/ref/sign/arr/ptr/other]/[meta.enable]；cppreference `<type_traits>` C++14 页面 |
| 兼容性分类来源 | `docs/cxx14差分-01-类型萃取.md`（120 项矩阵）、`docs/cxx14模拟-01-类型萃取.md`（A88/B22/C4/D6）、`docs/cxx14兼容说明.md` §5 |
| 测试目录 | `tests/unit/type_traits/`（**6 个 gtest TU**：原 5 个 + `api_conformance_test.cpp` 89 条签名级探针 + `oracle/` 双标准差分资产）、`tests/negative/type_traits/`（**44** 条负向用例） |
| 负责任务 | task-46 / 分支 `feat/test-type-traits`（库基线 `01cf718`，已同步 `feat/test-rewrite` 合并 `6105c43`：N1/N2 构建修复 + 工具 v1.2/v1.3） |
| 完成状态 | 已完成（2026-12-03）；契约 123 行（A 53 / B 36 / C 28 / D 6）；gtest 6 TU（含 89 条签名级接口探针）/ **396** 项 oracle 等值 + **4** 项已知差异 / **44** 负向；覆盖率门禁 PASS（§4）；mutation KILLED ×3（§5）；六机八配置全部编译+运行通过（g++15.2 / clang++22 / g++4.4.7 / g++9.1 / g++5.4 / Apple clang17 / MSVC19.51 / MinGW g++16.2），见 §9 |

**模块性质说明（覆盖率口径关键）**：type_traits 是**纯编译期模板头**——公开接口只产出类型与
编译期常量，不生成运行时代码。gcov 只统计「真实编译出的可执行行」，因此本模块的公开头
分母只有 `integral_constant` 的两个运行期成员函数（`operator value_type()`、`operator()()`）
共 2 行；其余公开接口的验证由「编译期断言 + oracle 双标准差分 + 负向用例」承担（见
`docs/test-spec.md` §5 口径说明）。

## 1. 接口契约表

> 判定：**A** 语义等价；**B** 有边界近似（边界已写明并测试）；**C** C++98 不可诚实模拟
> （显式不提供，负向用例证明真的没有）；**D** C++11/14 后废弃/移除（不提供）。
> 所有 trait 的异常保证均为「无（编译期，不抛）」、复杂度均为 O(1) 编译期（表内不再重复展开）。

### 1.1 接口契约全表（A 53 / B 36 / C 28 / D 6，共 123 行）

> 行号前缀 `A01..A53` / `B01..B36` / `C01..C28` / `D01..D06` 与类判定一一对应；
> 每行「测试用例」列均可解析到现存测试（等值/oracle/负向），校验工具见
> `tools/check_contract_refs.py`。type_traits 为纯编译期模块：
> 异常保证=无、复杂度=O(1)（表内统一口径）。
>
> **¹ 语言范围（第三轮审计 F1 + task-76 v8.3.1 收口）**：A/B 行语义等价/近似的
> 前提是「类型可由 C++98 语法拼写」。C++11 独有类型/语法（`char16_t`/`char32_t`/
> `nullptr_t`、右值引用 `T&&`、变参模板相关类型等）不在 C++98 语言模型内。
> **task-76 起区分两种口径**：
> ① C++98 交付基线：这些类型在 C++98 中不可拼写，本库 trait 不纳入，行为逐字
>    不变（行内 ¹ 即此口径）；
> ② C++11+ 消费方言（消费者以 `-std=c++11/14` 编译本库头，
>    `CXX14_LANG_VERSION >= 201103L`）：整型判定表已在头文件内按语言模式守卫
>    补齐 `char16_t`/`char32_t`，`is_integral`/`is_unsigned`/`is_arithmetic`/
>    `is_signed` 对二者与 `std::` **一致（A）**；其余 C++11 独有语法差异（右值
>    引用、变参、`nullptr_t` 等）仍属语言范围（C 类，见
>    `docs/cxx14兼容说明.md` §5）。受影响 A 行（行内标 ¹）：
>    A02/A07/A12/A17/A18/A20；其中 A02（is_integral）、A17（is_arithmetic）、
>    A18（is_scalar）、A25（is_unsigned）的 `char16_t/char32_t` 部分在 C++11+
>    消费方言下已补齐。差分证据：第三轮 C 组
>    `probe/round3/type_traits/diff_fuzz.cpp`（char16_t/char32_t/`int&&` 族）；
>    task-76 守卫：`tests/unit/cxx14/consumer_dialect_test.cpp:Char16Char32Traits`
>    （C++11 模式，static_assert 对拍 std 语义）与
>    `tests/unit/cxx14/consumer_dialect_test.cpp:UmbrellaUsable`。

| # | 接口 | 类 | 标准条款 | 语义要求 | 边界 / 近似说明 | 异常保证 | 复杂度 | 测试用例 | 已覆盖 |
|---|---|---|---|---|---|---|---|---|---|
| A01 | `is_void<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isvoid | `[x]` |
| A02 | `is_integral<T>::value`¹ | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isintegral | `[x]` |
| A03 | `is_floating_point<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isfloatingpoint | `[x]` |
| A04 | `is_array<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isarray | `[x]` |
| A05 | `is_pointer<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Ispointer | `[x]` |
| A06 | `is_lvalue_reference<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Islvaluereference | `[x]` |
| A07 | `is_rvalue_reference<T>::value`¹ | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量（C++98 恒 false；C++11+ 编译时对 `T&&` 为 true） | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isrvaluereference | `[x]` |
| A08 | `is_reference<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isreference | `[x]` |
| A09 | `is_enum<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isenum | `[x]` |
| A10 | `is_union<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isunion | `[x]` |
| A11 | `is_class<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isclass | `[x]` |
| A12 | `is_function<T>::value`¹ | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isfunction | `[x]` |
| A13 | `is_member_pointer<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Ismemberpointer | `[x]` |
| A14 | `is_member_object_pointer<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Ismemberobjectpointer | `[x]` |
| A15 | `is_member_function_pointer<T>::value` | A | [meta.unary.cat] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Ismemberfunctionpointer | `[x]` |
| A16 | `is_fundamental<T>::value` | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isfundamental | `[x]` |
| A17 | `is_arithmetic<T>::value`¹ | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isarithmetic | `[x]` |
| A18 | `is_scalar<T>::value`¹ | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isscalar | `[x]` |
| A19 | `is_object<T>::value` | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isobject | `[x]` |
| A20 | `is_compound<T>::value`¹ | A | [meta.unary.comp] | 类型类别判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Iscompound | `[x]` |
| A21 | `is_const<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isconst | `[x]` |
| A22 | `is_volatile<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isvolatile | `[x]` |
| A23 | `is_empty<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isempty | `[x]` |
| A24 | `is_signed<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Issigned | `[x]` |
| A25 | `is_unsigned<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isunsigned | `[x]` |
| A26 | `has_virtual_destructor<T>::value` | A | [meta.unary.prop] | 类型属性判定；`value` 为 `bool` 常量 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:hasvirtualdestructor | `[x]` |
| A27 | `is_same<T,U>::value` | A | [meta.rel] | 同型判定 | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Issame | `[x]` |
| A28 | `is_base_of<Base,Derived>::value` | A | [meta.rel] | 基类关系（含私有/歧义基类语义按标准） | — | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isbaseof | `[x]` |
| A29 | `integral_constant<T,v>`（`value_type`/`type`/`value`/转换/`operator()`） | A | [meta.help] | 编译期常量载体；`true_type`/`false_type` 为其别名 | — | 无（编译期） | O(1) 编译期 | core_test.cpp:IntegralConstantValueAndTypes | `[x]` |
| A30 | `true_type` / `false_type` | A | [meta.help] | `integral_constant<bool,true/false>` 别名 | — | 无（编译期） | O(1) 编译期 | core_test.cpp:IntegralConstantValueAndTypes | `[x]` |
| A31 | `integral_constant::value` 类外定义（ODR） | A | [meta.help] | 取址/多 TU 链接必须唯一（历史回归面） | — | 无（编译期） | O(1) 编译期 | core_test.cpp:IntegralConstantValueHasOutOfClassDefinition | `[x]` |
| A32 | `remove_const<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:RemoveCv | `[x]` |
| A33 | `remove_volatile<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:RemoveCv | `[x]` |
| A34 | `remove_cv<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:RemoveCv | `[x]` |
| A35 | `add_const<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:AddCv | `[x]` |
| A36 | `add_volatile<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:AddCv | `[x]` |
| A37 | `add_cv<T>::type` | A | [meta.trans.cv] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:AddCv | `[x]` |
| A38 | `remove_reference<T>::type` | A | [meta.trans.ref] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:References | `[x]` |
| A39 | `add_lvalue_reference<T>::type` | A | [meta.trans.ref] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:References | `[x]` |
| A40 | `remove_pointer<T>::type` | A | [meta.trans.ptr] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:Pointers | `[x]` |
| A41 | `add_pointer<T>::type` | A | [meta.trans.ptr] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:Pointers | `[x]` |
| A42 | `make_signed<T>::type` | A | [meta.trans.sign] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:MakeSignedUnsignedIntegerTypes | `[x]` |
| A43 | `make_unsigned<T>::type` | A | [meta.trans.sign] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:MakeSignedUnsignedIntegerTypes | `[x]` |
| A44 | `remove_extent<T>::type` | A | [meta.trans.arr] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:RemoveExtent | `[x]` |
| A45 | `remove_all_extents<T>::type` | A | [meta.trans.arr] | 类型变换；`type` 为变换结果 | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:RemoveExtent | `[x]` |
| A46 | `decay` 变换族 | A | [meta.trans.other] | 类型变换/选择；`type` 为结果（`enable_if` 失败无 `type`） | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:Decay | `[x]` |
| A47 | `conditional` 变换族 | A | [meta.trans.other] | 类型变换/选择；`type` 为结果（`enable_if` 失败无 `type`） | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:ConditionalAndEnableIf | `[x]` |
| A48 | `enable_if` 变换族 | A | [meta.trans.other] | 类型变换/选择；`type` 为结果（`enable_if` 失败无 `type`） | — | 无（编译期） | O(1) 编译期 | transform_test.cpp:ConditionalAndEnableIf | `[x]` |
| A49 | `common_type<T1,T2>::type`（2 元） | A | [meta.trans.other] | 2 元公共类型（`decay` 后按条件运算符规则） | C++98 无变参模板：3~8 元为另一行（B） | 无（编译期） | O(1) 编译期 | transform_test.cpp:CommonType | `[x]` |
| A50 | `rank<T>::value` | A | [meta.unary.prop] | 数组维度秩 | — | 无（编译期） | O(1) 编译期 | core_test.cpp:RankAndExtent | `[x]` |
| A51 | `extent<T,I>::value` | A | [meta.array] | 数组第 I 维长度 | — | 无（编译期） | O(1) 编译期 | core_test.cpp:RankAndExtent | `[x]` |
| A52 | `declval<T>()` | A | [declval] | 未求值上下文中的 `T&&` 替身（C++98 以 tag 实现） | 仅声明、不产生运行期代码 | 无（编译期） | O(1) 编译期 | core_test.cpp:DeclvalUsableInUnevaluatedContext | `[x]` |
| A53 | 数组版 `swap(T(&)[N], T(&)[N])` | A | [utility.swap] | 逐元素交换；`N` 由推导得出 | C++98 载体：模板重载而非 `enable_if` 约束 | 无（编译期） | O(1) 编译期 | move/swap_test.cpp:PredefinedArrayOverloadSwapsElementwise | `[x]` |
| B01 | `is_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；签名级探针不锁定「多实参类构造」的档位相关取值（无内建档保守假阴性）；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:IsConstructible | `[x]` |
| B02 | `is_trivially_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:TriviallyConstructibleAssignableDestructible | `[x]` |
| B03 | `is_nothrow_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:NothrowFamily | `[x]` |
| B04 | `is_default_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:IsDefaultConstructible | `[x]` |
| B05 | `is_trivially_default_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:TriviallyConstructibleAssignableDestructible | `[x]` |
| B06 | `is_nothrow_default_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:NothrowFamily | `[x]` |
| B07 | `is_copy_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:IsCopyMoveConstructible | `[x]` |
| B08 | `is_trivially_copy_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:TriviallyConstructibleAssignableDestructible | `[x]` |
| B09 | `is_nothrow_copy_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:NothrowFamily | `[x]` |
| B10 | `is_move_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:IsCopyMoveConstructible | `[x]` |
| B11 | `is_trivially_move_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:TriviallyConstructibleAssignableDestructible | `[x]` |
| B12 | `is_nothrow_move_constructible<T, Args...>::value` | B | [meta.unary.prop] | 可构造性判定（0~8 元实参） | C++98 表达式 SFINAE 按实参个数生成重载；私有/删除形态存在假阳性（N1/N2 已知代价，契约 §2.2） | 无（编译期） | O(1) 编译期 | construct_test.cpp:NothrowFamily | `[x]` |
| B13 | `is_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:IsAssignable | `[x]` |
| B14 | `is_trivially_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:TriviallyConstructibleAssignableDestructible | `[x]` |
| B15 | `is_nothrow_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:NothrowFamily | `[x]` |
| B16 | `is_copy_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:IsAssignable | `[x]` |
| B17 | `is_trivially_copy_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:TriviallyConstructibleAssignableDestructible | `[x]` |
| B18 | `is_nothrow_copy_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:NothrowFamily | `[x]` |
| B19 | `is_move_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:IsAssignable | `[x]` |
| B20 | `is_trivially_move_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:TriviallyConstructibleAssignableDestructible | `[x]` |
| B21 | `is_nothrow_move_assignable<T, U>::value` | B | [meta.unary.prop] | 可赋值性判定 | C++98 表达式 SFINAE/内建混合探测；`const` 成员/引用成员隐式删除为已知差异（oracle §2.1 #2~#4） | 无（编译期） | O(1) 编译期 | construct_test.cpp:NothrowFamily | `[x]` |
| B22 | `is_destructible<T>::value` | B | [meta.unary.prop] | 可析构性判定 | 私有/删除析构形态按编译器内建能力近似；无界数组（`int[]`/`int[][4]`）为不完整类型，trait 使用属标准 UB 域（本库判 `true`、std 判 `false`，不保证一致，登记见 §2.3） | 无（编译期） | O(1) 编译期 | construct_test.cpp:IsDestructible | `[x]` |
| B23 | `is_trivially_destructible<T>::value` | B | [meta.unary.prop] | 可析构性判定 | 私有/删除析构形态按编译器内建能力近似 | 无（编译期） | O(1) 编译期 | construct_test.cpp:TriviallyConstructibleAssignableDestructible | `[x]` |
| B24 | `is_nothrow_destructible<T>::value` | B | [meta.unary.prop] | 可析构性判定 | 私有/删除析构形态按编译器内建能力近似 | 无（编译期） | O(1) 编译期 | construct_test.cpp:NothrowFamily | `[x]` |
| B25 | `is_trivial<T>::value` | B | [meta.unary.prop] | 平凡/标准布局判定 | 依赖编译器内建；无内建时模板近似 | 无（编译期） | O(1) 编译期 | construct_test.cpp:TrivialAndStandardLayout | `[x]` |
| B26 | `is_trivially_copyable<T>::value` | B | [meta.unary.prop] | 平凡/标准布局判定 | 依赖编译器内建；无内建时模板近似 | 无（编译期） | O(1) 编译期 | construct_test.cpp:TrivialAndStandardLayout | `[x]` |
| B27 | `is_standard_layout<T>::value` | B | [meta.unary.prop] | 平凡/标准布局判定 | 依赖编译器内建；无内建时模板近似 | 无（编译期） | O(1) 编译期 | construct_test.cpp:TrivialAndStandardLayout | `[x]` |
| B28 | `is_polymorphic<T>::value` | B | [meta.unary.prop] | 多态类判定 | 依赖 `__is_polymorphic` 内建；无内建时近似 | 无（编译期） | O(1) 编译期 | unary_test.cpp:Ispolymorphic | `[x]` |
| B29 | `is_abstract<T>::value` | B | [meta.unary.prop] | 抽象类判定 | 基于 `__is_abstract` 内建或 `is_polymorphic` 派生 | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isabstract | `[x]` |
| B30 | `is_convertible<From,To>::value` | B | [meta.rel] | 可转换性判定 | 有 `__is_convertible`（GCC 13+/Clang）/`__is_convertible_to`（MSVC）内建时**所有目标形态**（类值、类引用、类指针、cv 限定）走内建、与 std 逐值一致；无内建时表达式 SFINAE 假阳性优先且**绝不硬错误**（私有/保护/歧义基类 → 基类引用/指针/类值判真，契约 §2.2 #3/#4） | 无（编译期） | O(1) 编译期 | unary_test.cpp:Isconvertible、is_convertible_access_test.cpp:ReferenceTargetsWithInaccessibleBase | `[x]` |
| B31 | `aligned_storage<Len,Align>::type` | B | [meta.trans.other] | 对齐存储块 | `__alignof__` + `aligned` 属性；跨编译器对齐属性口径不一致；超桶负向拒绝 | 无（编译期） | O(1) 编译期 | core_test.cpp:AlignedStorageSatisfiesSizeAndAlignmentContract | `[x]` |
| B32 | `aligned_union<Len,Types...>::type` | B | [meta.trans.other] | 对齐联合块 | C++98 无变参模板：0~8 元固定重载；超 8 元负向拒绝 | 无（编译期） | O(1) 编译期 | core_test.cpp:AlignedUnionSizeAndAlignmentContract | `[x]` |
| B33 | `alignment_of<T>::value` | B | [meta.unary.prop] | 类型对齐要求 | `__alignof__`；`void` 等非法类型负向拒绝 | 无（编译期） | O(1) 编译期 | core_test.cpp:AlignmentOf | `[x]` |
| B34 | `add_rvalue_reference<T>::type` | B | [meta.trans.ref] | 右值引用变换 | C++98 无右值引用语法，与 `add_lvalue_reference` 同值；C++11+ 编译时为 `T&&`（oracle 已知差异 §2.1 #1 仅 C++98 口径） | 无（编译期） | O(1) 编译期 | transform_test.cpp:References | `[x]` |
| B35 | `underlying_type<T>::type` | B | [meta.trans.other] | 枚举底层类型 | 依赖 `__underlying_type` 内建；无内建时不提供 `::type`（探针只锁类模板可实例化）；非枚举负向拒绝 | 无（编译期） | O(1) 编译期 | transform_test.cpp:UnderlyingType | `[x]` |
| B36 | `common_type<T1..T8>::type`（3~8 元） | B | [meta.trans.other] | 多参数公共类型 | C++98 无变参模板：3~8 元固定特化；超 8 元负向拒绝 | 无（编译期） | O(1) 编译期 | transform_test.cpp:CommonType | `[x]` |
| C01 | `add_const_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_const_not_provided.cpp | `[x]` |
| C02 | `add_cv_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_cv_not_provided.cpp | `[x]` |
| C03 | `add_lvalue_reference_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_lvalue_reference_not_provided.cpp | `[x]` |
| C04 | `add_pointer_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_pointer_not_provided.cpp | `[x]` |
| C05 | `add_rvalue_reference_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_rvalue_reference_not_provided.cpp | `[x]` |
| C06 | `add_volatile_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_add_volatile_not_provided.cpp | `[x]` |
| C07 | `aligned_storage_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_aligned_storage_not_provided.cpp | `[x]` |
| C08 | `aligned_union_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_aligned_union_not_provided.cpp | `[x]` |
| C09 | `common_type_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_common_type_not_provided.cpp | `[x]` |
| C10 | `conditional_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_conditional_not_provided.cpp | `[x]` |
| C11 | `decay_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_decay_not_provided.cpp | `[x]` |
| C12 | `enable_if_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_enable_if_not_provided.cpp | `[x]` |
| C13 | `make_signed_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_make_signed_not_provided.cpp | `[x]` |
| C14 | `make_unsigned_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_make_unsigned_not_provided.cpp | `[x]` |
| C15 | `remove_all_extents_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_all_extents_not_provided.cpp | `[x]` |
| C16 | `remove_const_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_const_not_provided.cpp | `[x]` |
| C17 | `remove_cv_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_cv_not_provided.cpp | `[x]` |
| C18 | `remove_extent_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_extent_not_provided.cpp | `[x]` |
| C19 | `remove_pointer_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_pointer_not_provided.cpp | `[x]` |
| C20 | `remove_reference_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_reference_not_provided.cpp | `[x]` |
| C21 | `remove_volatile_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_remove_volatile_not_provided.cpp | `[x]` |
| C22 | `result_of_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_result_of_not_provided.cpp | `[x]` |
| C23 | `underlying_type_t<...>`（C++14 `_t` 别名模板） | C | [meta.trans]/[meta.type.synop] | C++14 别名模板（`typename X<...>::type` 的简写） | C++98 无 alias template —— 显式不提供（负向用例证明缺失） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_alias_underlying_type_not_provided.cpp | `[x]` |
| C24 | `is_null_pointer<T>::value` | C | [meta.unary.cat] | 判定 `nullptr_t` | C++98 无 `nullptr_t`；恒 false 属误导 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_null_pointer_not_provided.cpp | `[x]` |
| C25 | `is_final<T>::value` | C | [meta.unary.prop] | 判定 `final` 类 | C++98 无 `final` 语义，无法判定 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_final_not_provided.cpp | `[x]` |
| C26 | `bool_constant<B>`（C++17） | C | [meta.help] | `integral_constant<bool,B>` 别名 | C++17 设施，C++14 契约范围外 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_bool_constant_not_provided.cpp | `[x]` |
| C27 | `_v` 变量模板族（`is_same_v` 等）（C++17） | C | [meta] C++17 | C++17 `_v` 变量模板 | C++17 设施 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_same_v_not_provided.cpp | `[x]` |
| C28 | `void_t<...>`（C++17） | C | [meta.trans.other] | `void` 探测辅助 | C++17 设施 —— 不提供（C++98 用重载探测代替） | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_void_t_not_provided.cpp | `[x]` |
| D01 | `is_pod<T>::value` | D | [depr.meta.types] | POD 判定 | C++20 废弃/移除 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_pod_not_provided.cpp | `[x]` |
| D02 | `is_literal_type<T>::value` | D | [depr.meta.types] | 字面类型判定 | C++17 废弃/C++20 移除 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_is_literal_type_not_provided.cpp | `[x]` |
| D03 | `result_of<F(Args...)>::type` | D | [depr.meta.types] | 调用结果类型（C++11 形式） | C++17 废弃/C++20 移除（由 `invoke_result` 取代）—— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_result_of_not_provided.cpp | `[x]` |
| D04 | `has_trivial_default_constructor<T>::value` | D | [depr.meta.types] | 平凡构造/赋值判定（C++11 废弃形式） | C++17 废弃 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_has_trivial_default_constructor_not_provided.cpp | `[x]` |
| D05 | `has_trivial_copy_constructor<T>::value` | D | [depr.meta.types] | 平凡构造/赋值判定（C++11 废弃形式） | C++17 废弃 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_has_trivial_copy_constructor_not_provided.cpp | `[x]` |
| D06 | `has_trivial_copy_assign<T>::value` | D | [depr.meta.types] | 平凡构造/赋值判定（C++11 废弃形式） | C++17 废弃 —— 不提供 | 无（编译期） | O(1) 编译期 | negative/type_traits/neg_has_trivial_copy_assign_not_provided.cpp | `[x]` |

## 2. oracle 双标准差分清单

| 组 | 被测契约 | 用例表 | 参考侧 | 被测侧 TU | 已知差异清单 |
|---|---|---|---|---|---|
| 1 | A 类判定/关系/变换/辅助的 `::value`/`::type` 等价性（400 项） | `oracle/oracle_contract_cases.hpp`（`TT_ORACLE_EQUAL_CASES`） | `oracle/oracle_contract_stdref.cpp`（`-std=c++14`，只 include `<type_traits>` + oracle 资产） | `oracle_contract_test.cpp`（`-std=c++98` + cxx14 公开头） | 无（全部 A 类）。两侧逐项 `name`/`value` 比对，表规模哨兵 `>300` 防截断 |
| 2 | B 类已知方言差异（4 项，双向写死） | 同上（`TT_ORACLE_KNOWN_DIFF_CASES`） | 同上 | 同上 | 见 §2.1；每项都断言 `std_value != cxx98_value`（差异必须真实存在）、C++98 侧实际值 == 登记的 C++98 期望、std 侧实际值 == 登记的 std 期望（双向核对，差异消失/扩散均 FAIL） |

### 2.1 已知跨方言差异（oracle 双向登记）

| # | 契约点 | C++14 std 期望 | C++98 cxx14 期望 | 原因 / 语言边界 |
|---|---|---|---|---|
| 1 | `is_same<add_rvalue_reference<int>::type, int&>`（C++98 口径） | `0`（std 为 `int&&`） | `1`（与 `add_lvalue_reference` 同值）；C++11+ 编译时为 `int&&` | C++98 无右值引用语法；C++11+ 守卫下已精确（A8，2026-12-09） |
| 2 | `is_copy_assignable<含 const 成员类>` | `0`（C++14 隐式赋值 deleted） | `1`（C++98 语义合法） | C++98 无 deleted/表达式 SFINAE，无法检测「隐式赋值 deleted」；BUG-TT-003 文档化语言范围差异 |
| 3 | `is_copy_assignable<含引用成员类>` | `0` | `1` | 同上 |
| 4 | `is_assignable<含 const 成员类&, 含 const 成员类>` | `0` | `1` | 同上 |

> **MSVC 19.51 例外（六机实测）**：MSVC 编译器始终启用 C++11 语义，可用内建精确判定
> deleted 隐式赋值 → #2–#4 的 cxx14 侧与 std 同值（0，非差异）。测试按
> `CXX14_COMPILER_MSVC` 平台宏锁定该合法方言差异（oracle known-diff 双向核对允许
> 「C++98 期望」或「std 期望」两种登记结果）。

### 2.2 N1/N2 修复（`6105c43`）引入/暴露的 B 类近似（登记，不判缺陷）

`is_convertible`/`is_constructible` 在无内建或语义无法精确判定的形态上改为「假阳性
优先」（绝对不硬错误），C++98 语言边界导致下列形态与 C++14 std 不同：

| # | 契约点 | C++14 std 期望 | C++98 cxx14 期望 | 原因 | 验证方式 |
|---|---|---|---|---|---|
| 1 | `is_convertible<NoCopy&, NoCopy>`（私有拷贝构造类） | `0` | 有内建（GCC 13+/Clang/MSVC）`0`（与 std 同值）；无内建（GCC 4.4–12）`1`（假阳性优先） | C++98 表达式 SFINAE 无法同时精确判定「私有拷贝构造 = 不可转换」；N1 修复前该形态在 GCC15 上**硬错误**，修复后为可判定的 B 类近似 | g++4.4.7/5.4 实测 =1；g++15.2/clang++22 内建档 =0；契约 §7 #10；不放入跨平台 oracle 等值表（不同编译器精度不同） |
| 2 | `is_copy_constructible<Der>`（Der 继承私有拷贝基类） | `0` | 有 `__is_constructible` 内建（GCC 13+/Clang/MSVC）`0`；无内建（GCC 4.4–12）`1`（假阳性优先） | 同上：C++98 无法检测隐式拷贝构造因基类私有而 deleted；修复前 GCC15 硬错误 | g++4.4.7/5.4 实测 =1；g++15.2/clang++22 内建档 =0；契约 §7 #10 |
| 3 | `is_convertible<Priv, const Base&>` / `<Priv&, Base&>` / `<Priv*, const Base*>`（**私有基类 → 基类引用/指针**，A-R4-TRAITS-001） | `0` | 有内建 `0`（与 std 逐值一致）；无内建 `1`（假阳性优先，**绝不硬错误**；第四轮修复前为**硬编译错误**） | C++98 访问/歧义检查不参与 SFINAE，无内建探针无法区分「可访问性」；改用访问无关的 `__is_base_of` 做风险预分类后宽判真 | 15 项探针矩阵：g++15.2/clang++22 内建档与 std 全等；g++4.4.7/5.4/9.5 无内建档 58 个假阳性、0 假阴性、0 硬错误；`is_convertible_access_test.cpp:ReferenceTargetsWithInaccessibleBase` |
| 4 | 同矩阵的**保护基/歧义基**形态（`Prot`/`Amb`；目标含 `T&`、`const T&`、`volatile T&`、`const volatile T&`、`T*`、`const T*`、`volatile T*`、`T* const&`） | `0` | 有内建 `0`；无内建 `1`（假阳性优先） | 同上（歧义基类的多路径转换同样硬错误） | `is_convertible_access_test.cpp:PointerTargetsWithInaccessibleBase`、`fallback_contract_matrix.hpp` 的 `tt_fb_conv_access_*` 编译期断言 |

> 这 4 条是 N1/N2 修复与第四轮 A-R4-TRAITS-001 修复的**已知代价**（修复前是硬编译
> 错误，更糟）；有内建时（GCC 13+/Clang/MSVC）走 `__is_convertible`/
> `__is_constructible` 内建精确路径、与 std 同值，老编译器（GCC 4.4–12）维持假阳性
> 优先的保守近似。测试侧不把它们当缺陷，也不在 oracle 等值表里断言跨编译器一致性
> （老编译器/新编译器的近似精度不同），按 `CXX14_TT_IS_CONVERTIBLE`/
> `CXX14_TT_CONSTRUCTIBLE` 能力宏分档断言。

### 2.3 非 oracle 登记的标准 UB 域边界（第三轮审计 F2）

| # | 契约点 | C++14 std 行为 | C++98 cxx14 行为 | 原因 |
|---|---|---|---|---|
| 5 | `is_trivially_destructible<int[]>` / `<int[][4]>` | `0`（但标准要求 trait 实参 T 为完整类型，此处用法本身是 UB） | `1` | 无界数组是不完整类型；`[meta.unary.prop]` 要求 T 为完整类型 → 属标准 UB 域，无双方保证值，**不纳入 oracle 自动对拍**；B23 边界说明 + 本登记。完整数组 `int[3]`/`int[3][4]` 两侧一致（=1）。差分证据：第三轮 C 组 `probe/round3/type_traits/diff_fuzz.cpp`（A3/AU/AU4 对照） |

### 2.4 B 类假阴性/近似边界登记（oracle 双向差异的可解释项）

> 来源：task-40 双标准差分（`_hunt/tt/probe_traits.cpp`，44 类型 × 判定/变换矩阵，
> gcc 15.2 C++98 vs std C++17）中 15 个「std=1 / cxx14=0」类差异全部落在此表；
> 均为 C++98 模式能力近似，**非缺陷**（负向/分档断言锁定合法结果，不伪装等价）。

| # | trait | std（C++14/17） | cxx14（C++98 模式） | 原因与锁定方式 |
|---|---|---|---|---|
| 1 | `is_destructible` / `is_nothrow_destructible` 对非平凡/虚析构类 | `1` | `0`（**假阴性**） | GCC 无 `__is_destructible`/`__is_nothrow_destructible` 内建时按可析构表达式保守近似；`construct_test.cpp:IsDestructible` 用 `CXX14_TT_DESTRUCTIBLE/NOTHROW_DESTRUCTIBLE` 分档断言两种合法结果 |
| 2 | `is_nothrow_constructible` / `is_nothrow_{default,copy,move}_constructible` 对**多态类**（用户提供析构函数） | `1` | `0`（**假阴性**） | 老编译器内建在 `-std=c++98` 模式下按 C++98 异常规格（`throw()`）判定，不跟踪 C++11 的隐式 `noexcept`；`construct_test.cpp:NothrowFamily` 分档断言 |
| 3 | `add_rvalue_reference<T>::type` | `T&&` | `T&`（与 `add_lvalue_reference` 同值） | C++98 无右值引用语法（§2.1 #1 / §7 #2；负向 `neg_alias_add_rvalue_reference_not_provided.cpp` 锁 `_t` 不提供） |
| 4 | `underlying_type<T>::type`（老编译器 gcc 4.4.7 / clang 3.4，无 `__underlying_type`） | 有 `type` | **无 `type`（诚实失败）** | `transform_test.cpp:UnderlyingType` 用 `CXX14_TT_UNDERLYING_TYPE` 分档：有内建做正向等值，无内建只断言枚举判定 + 负向 `neg_underlying_type_non_enum_rejected.cpp`；`make_signed/unsigned<枚举>` 相应不可用（§7 #7 / §8 #2） |

**0 告警门禁（FIND-TT-001 收口）**：所有 `unit/type_traits/` 测试 TU 在
`-Wall -Wextra -pedantic -Werror` 下编译（CMake 逐 TU 追加 `-Werror`，仅 POSIX
编译器；不全局关告警），即包含本模块公开头的 TU 必须 0 告警。GCC 5.4 的
11 条 `-Wlong-long` 已由「long long 拼写下沉平台别名」修复（§10 #3）；
矩阵每个平台（gcc 4.4.7/5.4/11/15、clang 3.4/3.8/18/22）构建时自动复核。

## 3. 负向测试清单（44 条；C/D 类与 B 类禁止用法）

> 运行：`python3 tools/run_negative_tests.py --repo . --module type_traits`
> 结果：**43/43 PASS**（全部编译失败且 error 诊断命中 NEG-EXPECT 措辞无关正则）。
> 每类证据路径：`tests/negative/type_traits/neg_*.cpp`；NEG-EXPECT 只描述语言语义，
> 不含编译器标识/诊断排版 token（test_purity 检查）。

| # | 契约点 | 用例文件（`tests/negative/type_traits/`） | NEG-EXPECT（措辞无关正则摘要） | 期望 |
|---|---|---|---|---|
| 1–23 | 23 个 `_t` 别名不提供（C） | `neg_alias_*_not_provided.cpp`（23 个） | `does not name a template type\|is not a member\|no member named` | 编译失败 |
| 24 | `is_null_pointer` 不提供（C） | `neg_is_null_pointer_not_provided.cpp` | `is not a member\|no member named\|does not name a template type` | 编译失败 |
| 25 | `is_final` 不提供（C） | `neg_is_final_not_provided.cpp` | `is not a member\|no member named` | 编译失败 |
| 26 | `bool_constant` 不提供（C++17） | `neg_bool_constant_not_provided.cpp` | `does not name a template type\|is not a member` | 编译失败 |
| 27 | `_v` 变量模板不提供（C++17） | `neg_is_same_v_not_provided.cpp` | `is not a member\|no member named` | 编译失败 |
| 28–30 | `is_pod`/`is_literal_type`/`result_of` 不提供（D） | `neg_is_pod_not_provided.cpp` 等 | `is not a member\|does not name a template type` | 编译失败 |
| 31–33 | `has_trivial_*` 族不提供（D） | `neg_has_trivial_*_not_provided.cpp`（3 个） | 同上 | 编译失败 |
| 34 | `enable_if<false>` 无 `::type`（B 边界） | `neg_enable_if_false_has_no_type.cpp` | `does not name a type\|no type named .type.` | 编译失败 |
| 35 | `common_type` 无公共类型硬错误（B 边界） | `neg_common_type_no_common_type.cpp` | `have different types\|incompatible operand types` | 编译失败 |
| 36 | `common_type` 9 元超上限（B 边界） | `neg_common_type_nine_arguments.cpp` | `wrong number of template arguments\|too many` | 编译失败 |
| 37 | `aligned_union` 9 元超上限（B 边界） | `neg_aligned_union_nine_arguments.cpp` | 同上 | 编译失败 |
| 38 | `make_signed<bool>` 拒绝（B 边界） | `neg_make_signed_bool_rejected.cpp` | `does not name a type\|no type named .type.` | 编译失败 |
| 39 | `make_unsigned<bool>` 拒绝（B 边界） | `neg_make_unsigned_bool_rejected.cpp` | 同上 | 编译失败 |
| 40 | `underlying_type<非枚举>` 拒绝（B 边界） | `neg_underlying_type_non_enum_rejected.cpp` | `not an enumeration type\|does not name a type` | 编译失败 |
| 41 | `alignment_of<void>` 拒绝（B 边界，BUG-TT-009） | `neg_alignment_of_void_rejected.cpp` | `is not a member\|invalid\|incomplete` | 编译失败 |
| 42 | `aligned_storage` 非法对齐 3 拒绝（B 边界） | `neg_aligned_storage_bad_alignment.cpp` | `incomplete type\|does not name a type` | 编译失败 |
| 43 | `aligned_storage` 超 256 对齐桶拒绝（B 边界） | `neg_aligned_storage_over_bucket.cpp` | 同上 | 编译失败 |

## 4. 覆盖率记录（公开接口口径）

**采集方式**（task-66 签名级探针落地后复测，2026-12-08）：
`cmake -S . -B _cov -DCMAKE_BUILD_TYPE=Debug -DCXX14_ENABLE_COVERAGE=ON -DCXX14_ENABLE_INFRA_TESTS=OFF`；
`cmake --build _cov -j4 --target <type_traits 全部 12 个测试目标>`；
`ctest --test-dir _cov -L cxx14_module_type_traits`（**12/12 PASS**，含新增
`api_conformance_test` 89 探针）；`python3 tools/coverage_report.py --build-dir _cov --module type_traits --gate`。

| 头文件 | line 覆盖 | branch 覆盖 | 未覆盖行/分支说明 |
|---|---|---|---|
| `cxx14/type_traits/type_traits.hpp` | **4/4 = 100%** | **0/0（无分支记录）** | 无未覆盖行。模块为纯模板头：gcov 分母只有 `integral_constant` 的 `operator value_type()` 与 `operator()()` 两条运行期语句，均被 `core_test.cpp`（及新探针 A29 的真实调用）覆盖；其余全部接口为类型/常量计算，不生成运行时代码。**新增 89 条 A/B 契约的签名级探针大幅扩大模板实例化面，但仍不新增运行期分母、未暴露未覆盖行**。 |

**两套数字（剔除前 / 剔除后）**：

| 口径 | line | branch | 说明 |
|---|---|---|---|
| 剔除前（lcov 原始采集） | 4/4 = 100% | 0/0 | 4 条可执行行均命中；无分支记录 |
| 剔除后（`--filter exception` + BRDA `e*` 过滤，工具 v1.2/v1.3） | 4/4 = 100% | 0/0 | 异常边过滤对本模块无影响（没有可执行分支） |

**结构性不可达登记**：`docs/test-contract/type_traits.coverage-exceptions` **不存在**
（登记 0 条；task-66 复核 `_review/type_traits-coverage-gaps.md` 同样 0 条）。理由：本模块公开头没有可执行分支/异常边/cleanup landing-pad —— 仅有的
可执行代码是 `integral_constant` 两个成员函数，均为无条件直线代码（branch 记录为 0/0），
由 `core_test.cpp` 直接调用覆盖，不构成「结构性不可达」。健康检查：若未来出现
未覆盖行，本文件必须登记或补测试（不允许豁免）。

## 5. 先红后绿（mutation）证据

工具：`tools/test_mutation_smoke.py`（基线必须全绿 → 注入 → 必须测试 FAIL → 自动还原）。
命令模板（`build` = `-DCMAKE_BUILD_TYPE=Debug` 构建目录）：

| # | 契约点 | 注入位置（`include/cxx14/type_traits/type_traits.hpp:行`） | 注入内容 | 结果（KILLED） |
|---|---|---|---|---|
| 1 | `make_signed/make_unsigned<wchar_t>` 16/32 位宽度（BUG-TT-007 边界） | `:1550` | `flip-comparison`：`sizeof(wchar_t) >= sizeof(int)` → `<` | **KILLED**：`TypeTraitsTransform.MakeSignedUnsignedWchar` + `TypeTraitsOracle.AClassValuesMatchStd`（oracle `make_signed_wchar_width`）FAIL |
| 2 | `is_signed` 语义（A 类判定） | `:1130` | `replace`：`struct is_signed_impl<int> : true_type` → `false_type` | **KILLED**：`unary_test`（IsSigned 矩阵）+ `transform_test` + orche FAIL（3 TU） |
| 3 | `integral_constant` C++14 可调用语义（`operator()` 返回 value） | `:149`（operator 体 `return value;`） | `replace`：`return value;` → `return T();` | **KILLED**：`core_test`（operator() 断言）+ `oracle_contract_test` FAIL |

三次运行均输出 `restore: OK`，`git status` 确认头文件无残留改动；还原后 5/5 测试恢复全绿。

### 5.1 签名级接口探针红绿证据（task-66）

| # | 注入位置 | 注入内容 | 结果 |
|---|---|---|---|
| 4 | `:810` `add_lvalue_reference_impl::type` | `typedef T &type;` → `typedef T type;` | **红**：`api_conformance_test.cpp` 编译失败（A39 锁定 `add_lvalue_reference<int>::type` 必须为 `int&`，`static_require<false>` 报错；日志 `_review/type_traits-probes-red.log`）；还原后**绿**（语法检查 0 错误、89/89 PASS），`git status` 头文件无残留 |

探针落地后六机/八编译器验证记录见 `_review/type_traits-probes.md`（g++15/11、clang22、
centos6 g++4.4.7/clang3.4.2、ubuntu16 g++5.4/clang3.8、MSVC 19.51 均 **89/89 PASS**）。

## 6. 完成核对清单

- [x] 公开头文件逐个列尽：1 个公开头（`type_traits/type_traits.hpp`）的全部公开名字在 §1 有行（123 行；120 项文档矩阵中「数组版 swap」由 move 模块提供、已单列说明，其余逐项对应）
- [x] A 类全部等价验证（396 项 oracle 双标准差分 + 单元矩阵）；B 类边界与已知差异已登记并测试（§1/§2.1/§4）
- [x] 每契约簇有 gtest 断言（无恒真、无运行时跳过、无 detail include、无自带 main；`test_purity.py --module type_traits --gate` PASS）
- [x] **每个 A/B 契约行有签名级编译期探针**（89/89；`conformance_guard --module type_traits --gate` PASS；探针文件禁条件编译）
- [x] C/D 行负向用例 44 条（含 C28 `void_t`）；负向 runner 44/44 PASS
- [x] oracle 双标准差分 2 组（396 等值 + 4 已知差异双向核对）；`oracle/*_stdref.cpp` 不 include `<cxx14/...>`
- [x] `tests/negative/type_traits/` 43 条负向用例覆盖 C/D 类与禁止用法；`run_negative_tests.py --module type_traits` 43/43 PASS
- [x] 「头文件 0 告警」硬门禁：`unit/type_traits/` 全部测试 TU 在 `-Wall -Wextra -pedantic -Werror` 下编译（CMake 逐 TU `-Werror`，不全局关告警）；gcc 4.4.7/5.4/11/15、clang 3.4/3.8/18/22 矩阵复核 0 告警
- [x] `coverage_report.py --module type_traits --gate` PASS（line 4/4=100%，branch 0/0；见 §4）
- [x] 3 条 mutation KILLED 证据（§5）
- [x] `ctest -L cxx14_module_type_traits` 全绿（本机 g++15.2 + clang++22 两套构建均 5/5）；六机八配置全部通过（§9）；`test_scope_matrix.py --gate` PASS
- [x] 报告：`test-rewrite-type_traits.md`（git 历史归档；契约条目/测试数/覆盖率/新发现缺陷/未覆盖项）

## 7. C++98 语言/实现边界（B 类近似与边界汇总）

| # | 边界 | 影响接口 | 测试处理 | 依据 |
|---|---|---|---|---|
| 1 | C++98 无 alias template / 变量模板 → `_t`/`_v`/`bool_constant` 不提供 | C 类行 | 负向用例（§3 #1–27） | C++98 语法 |
| 2 | C++98 无右值引用 → `add_rvalue_reference` 与 `add_lvalue_reference` 同值；`is_rvalue_reference` 对可拼写类型恒 false（C++11+ 守卫下精确） | `add_rvalue_reference`、`is_rvalue_reference` | 单元断言 + oracle 已知差异 #1（C++98 口径）+ C++11+ 回归断言 | 契约 §2.1 |
| 3 | C++98 无 deleted 函数/表达式 SFINAE → 含 const/引用成员类的 `is_copy_assignable`/`is_assignable` 在 GCC/Clang 上判真（C++14 std 判假） | `is_copy_assignable`、`is_assignable`、`*_move_assignable` | 单元断言（按 `CXX14_COMPILER_MSVC` 分档）+ oracle 已知差异 #2–#4 双向登记 | BUG-TT-003 文档化 |
| 4 | C++98 访问检查不参与 SFINAE → 私有拷贝构造/私有基类探测曾为硬错误；N1/N2 修复后改为**假阳性优先**的可判定近似（不再硬错误）；第四轮 A-R4-TRAITS-001 把 `is_convertible` 的**所有目标形态**（值/引用/指针）纳入同一策略：有内建（GCC 13+/Clang/MSVC）精确，无内建（GCC 4.4–12）风险形态宽判真、**绝不硬错误** | `is_constructible` 族、`is_copy_constructible`、`is_convertible` | §2.2 #1–#4 登记；测试不硬编码老编译器的近似值（能力宏分档）；六机实测均不再硬错误 | N1/N2 预验证（`6105c43`）+ 第四轮 A-R4-TRAITS-001 |
| 5 | GCC 无 `__is_destructible`/`__is_nothrow_destructible` 内建 → 析构族保守近似（非平凡公共析构类假阴性）；Clang 精确 | `is_destructible`、`is_nothrow_destructible` | `#if defined(CXX14_TT_DESTRUCTIBLE/NOTHROW_DESTRUCTIBLE)` 分档断言两种合法结果 | 头注释「析构族近似」 |
| 6 | C++98 隐式成员无 `throw()` 规格 → nothrow 族在 `-std=c++98` 模式可能假阴性（现代内建按 C++98 异常规格判定） | nothrow 族 | 仅断言稳定值（int/noncopy），边界值按能力宏分档 | 头注释「nothrow 族语义边界」 |
| 7 | 无 `__underlying_type` 的老编译器（GCC 4.4）→ `underlying_type` 诚实不提供 `type`；`make_signed/unsigned<枚举>` 相应不可用 | `underlying_type`、`make_signed`、`make_unsigned` | `#if defined(CXX14_TT_UNDERLYING_TYPE)` 分档；无内建分支只断言枚举判定（§8 #2） | 头注释「诚实失败」 |
| 8 | `common_type` 无公共类型/超 8 元、`aligned_storage` 非法对齐/超桶、`alignment_of<void>`、`make_*<bool>` 为编译期硬错误（std 部分场景 SFINAE 友好） | 对应 B 类行 | 负向用例（§3 #34–43） | 契约 §1 边界列 |
| 9 | 数组版 `swap` 不在本模块公开头（由 move 模块提供） | 非本模块接口 | 单列说明，不计入本模块契约行 | `cxx14兼容说明.md` §5 |
| 10 | 「假阳性优先」近似：`is_convertible<私有拷贝类&, 类>`、`is_copy_constructible<继承私有拷贝基类>`、`is_convertible<私有/保护/歧义基类, 基类引用/指针>` 在**无内建老编译器**（GCC 4.4–12）返回 1（std=0）；有 `__is_convertible`/`__is_constructible` 内建（GCC 13+/Clang/MSVC）时与 std 同值 0 | `is_convertible`、`is_constructible` 族 | 登记为 B 类近似（§2.2 #1–#4），**不判缺陷**、不放入 oracle 等值表；六机实测老编译器亦不再硬错误（第四轮 A-R4-TRAITS-001 修复后） | 六机预验证 N1/N2 + 本机 g++15.2/clang++22/g++4.4.7/5.4/9.5 实测 |
| 11 | MSVC 19.51 的 `std::aligned_storage<L, A>` 对扩展对齐（`A > alignof(max_align_t)`，如 16/32）触发标准库自身 static_assert | `aligned_storage`（oracle 参考侧） | oracle 等值差分只覆盖基础对齐桶 1/4/8；cxx14 的 16/32/64/128/256 桶由 `core_test` 独立验证（平台边界，非本库缺陷） | MSVC 19.51 实测 |
| 12 | MSVC 允许「函数指针→`void*`」隐式转换扩展：MSVC 的 `__is_convertible` 判真，而 `std::is_convertible` 按标准规则判假；GCC/Clang 判假 | `is_convertible`（函数指针→void* 形态） | 该形态**不放入**跨平台等值差分/单元矩阵（主机语言扩展语义不一致）；A 类标准语义在 GCC/Clang 上由其他转换矩阵覆盖 | MSVC 19.51 实测 |
| 13 | MSVC 始终启用 C++11 语义（无真正 C++98 语言模式）：`deleted` 隐式赋值可被内建精确判定 → §2.1 #2–#4 在 MSVC 上与 std 同值 | `is_assignable`/`is_copy_assignable` 等 | 测试按归一化平台宏 `CXX14_COMPILER_MSVC` 分档锁定两种登记结果（§2.1 说明）；不判缺陷 | MSVC 19.51 实测 |

## 8. 未覆盖项与理由（不允许静默跳过）

| # | 项 | 原因 | 跟进 |
|---|---|---|---|
| 1 | 老编译器（GCC 4.4/5.4，无 `__is_constructible` 内建）上 `is_constructible<私有拷贝构造类>` 的精确值 | N1/N2 修复后该形态不再硬错误，但为「假阳性优先」B 类近似（返回 1，§2.2 登记）；测试不硬编码老编译器的近似值（能力宏分档） | 若后续改用内建提升精度（baseline-matrix 进行中），按 §2.2 更新登记 |
| 2 | 老编译器上 `underlying_type` 的 `type` 缺失分支 | 该分支定义为「诚实不提供 type」，C++98 无法在不触发硬错误的前提下做正向断言；以 `#if defined(CXX14_TT_UNDERLYING_TYPE)` 分档 + 文档登记 | 同 #1 |
| 3 | abominable function（cv/ref 限定函数类型）的 `is_function` 判定 | C++98 语法无法拼写 `void() const` 直接类型实参（ref 限定是 C++11 语法）；实现用成员函数指针 pointee 形态兜底，公开面测试只能覆盖可拼写形态 | 由 0~16 元签名匹配实现的编译期探测保证；契约已说明 |
| 4 | `is_convertible<From, 按值抽象类>`（BUG-TT-008）的精确值 | N1/N2 修复后按「假阳性优先」近似（§2.2 同类登记）；oracle 等值表仅保留跨编译器稳定的抽象类转换形态 | 精度提升（内建）后按 §2.1/§2.2 更新 |
| 5 | `is_convertible<函数指针, void*>`（MSVC 主机扩展语义不一致，§7 #12） | 该形态无跨平台一致语义（MSVC 扩展 vs 标准规则）；不放入等值差分，避免把平台差异误判为库缺陷 | 平台语义已在契约登记 |
| 6 | gcov branch 记录为 0/0 | 纯编译期模板头没有可执行分支（§4），非「未覆盖分支」；`type_traits.coverage-exceptions` 登记 0 条 | 若未来出现可执行分支需补测试 |

## 9. 六机验证记录（`6105c43` 库基线 + 本任务测试；task-66 签名探针复验见 `_review/type_traits-probes.md`）

> 验证方式：把 `include` + 本任务 5 个测试 TU + gtest 源码拷贝到目标机，按各平台工具链
> 编译并**运行**（oracle 参考侧 `-std=c++14` 独立编译链接）；MSVC 用 `/std:c++14 /W4`。
> 全部编译 0 error；5/5 TU 全部 RUN_PASS。

| # | 机器 / 工具链 | 语言模式 | 结果 |
|---|---|---|---|
| 1 | 本机 Linux g++ 15.2 | 测试 TU `-std=c++98`；参考侧 `-std=c++14` | 5/5 RUN_PASS |
| 2 | 本机 Linux clang++ 22.1 | 同上 | 5/5 RUN_PASS |
| 3 | centos6 g++ 4.4.7（参考侧借用 g++ 9.1 编 C++14） | C++98 / C++14 | 5/5 RUN_PASS（0 warning） |
| 4 | centos6 g++ 9.1.1 | C++98 / C++14 | 5/5 RUN_PASS（0 warning） |
| 5 | ubuntu16 g++ 5.4 | C++98 / C++14 | 5/5 RUN_PASS（0 warning） |
| 6 | macOS Apple clang 17.0 | C++98 / C++14 | 5/5 RUN_PASS（0 warning） |
| 7 | win11 MSVC 19.51（x64，`/std:c++14 /W4`） | C++14（MSVC 无真正 C++98 模式，§7 #13） | 5/5 RUN_PASS |
| 8 | win11 MinGW g++ 16.2（**16 位 wchar_t**） | C++98 / C++14 | 5/5 RUN_PASS（0 项目告警） |

**平台差异下的测试分档**：`is_copy_assignable`/`is_assignable` 的 const/ref 成员方言差异
（§2.1 #2–#4）在 MSVC 上与 std 同值，测试按归一化平台宏 `CXX14_COMPILER_MSVC` 分档锁定；
`char`/`wchar_t` 符号性由语言事实 `((T)-1 < (T)0)` 推导（MinGW/MSVC 的 16 位 wchar_t 下
自动判无符号），不硬编码平台结果。

## 10. 新发现缺陷与登记

- **task-66 签名级探针**：89 条 A/B 接口全部存在且签名/`::type`/`::value` 与契约一致，**未发现新增接口级缺陷**。
  探针暴露的 `is_constructible` 多实参类形态在无内建老编译器档保守假阴性、`underlying_type`
  无内建档不提供 `::type`，均属契约已登记的 B 类近似档（B01/B35 边界列），不计新缺陷。

| # | 缺陷 | 状态 | 登记位置 |
|---|---|---|---|
| 1 | BUG-TT-015（MSVC）`is_function<函数类型>` 在 MSVC 19.51 硬错误 C2668（`pointer_converts_to_voidp<T*>::test` 四重载歧义） | **已由 `feat/test-rewrite` N2 修复**（`6105c43`），MSVC 19.51 真机复验 5/5 通过 | `test-found-bugs.md`（git 历史归档）BUG-TT-015 |
| 2 | 无新增库缺陷（Linux/GCC 侧 3 个边角专项 `make_signed<char>`、`make_unsigned<signed char>`、非 int 底层枚举 `underlying_type` 全部按 C++14 通过） | — | — |
| 3 | FIND-TT-001（task-40 狩猎 P1）：GCC 5.4 上 `type_traits.hpp` 的 11 处 `long long` 拼写产生 `-Wlong-long`（`#pragma GCC diagnostic ignored` 对 `__extension__ template<>` 形态静默无效、`__extension__` 不覆盖模板实参/typedef） | **已修复（task-41）**：11 处拼写下沉 `platform::compiler::long_long/unsigned_long_long` 别名（平台层已归一的 64 位整型，自身在 pragma 抑制区段），删除本头 4 处 `CXX14_DETAIL_LONG_LONG_PUSH/POP`；类型同一性/特化语义不变；gcc 5.4 11→**0**、gcc 4.4.7 22→**0**、gcc11/15/clang18/22 保持 0；新增逐 TU `-Werror` 门禁 | 本契约 §2.4 + `_hunt/type_traits-findings.md` P1 |

### 测试侧平台归一化说明

- 测试**不按编译器名分支**判语义；仅使用项目公开的归一化平台/能力宏（`CXX14_COMPILER_MSVC`、
  `CXX14_TT_*`）处理已登记的 C++ 语言/平台边界（§2.2、§7）。
- GCC 4.4.7 无 C++14 支持时 oracle 参考侧需借用支持 C++14 的编译器（cing 标签；CMake 在
  老 CMake/编译器上会打印 `SKIP oracle 参考侧`）——本任务把该差异记录在报告（框架层限制），
  不视为模块缺陷。
