// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Library Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。
//
// typeindex 单元测试 · explicit / safe-bool / 隐式转换 / move-only（1.1.4 轮次）。
//
// 契约行：A1（`type_index(const type_info&)` 非 explicit 隐式构造）、
// A4–A9（六个比较：右操作数 type_info 经隐式转换参与比较）、A10/A11
// （hash_code/name 结果转换）、A12（hash<type_index> 可调用）、A13/A14
// （作为 map/set/unordered_map 键，typeid 隐式入口）、A2/A3（拷贝/移动载体）。
//
// 覆盖维度（对齐 docs/验证/1.1.4/typeindex.md）：
//   1. **explicit**：`type_index(const type_info&)` 非 explicit（C++14 [type.index]
//      与 GCC 6.4 同形）→ copy-init `type_index ti = typeid(T)`、按值传参、
//      按值返回、条件运算符、六个比较运算符的 type_info 右操作数、赋值
//      `ti = typeid(T)` 全部可用；其余来源（int/const char*/type_info*）
//      不可构造/不可转换；
//   2. **safe-bool**：`type_index` 与 `hash<type_index>` 均无 bool 转换
//      （`if (ti)`/`bool b = ti`/`!ti`/`ti ? :` 不可用，与 std 一致）；
//      `name()` 返回 `const char*`、`hash_code()` 返回 `size_t`、`hash::operator()`
//      返回 `size_t`，其到 bool/int 的转换按标量标准转换可用（非 safe-bool）；
//   3. **隐式转换**：`const type_info&` / `type_info&` → `type_index`（非 explicit
//      构造 + 隐式拷贝赋值）；`type_index` → `const type_info&`/`int`/`bool`
//      均不可；`hash<type_index>` 无到 `type_index` 的转换；
//      map/set/unordered_map 以 `typeid(T)` 隐式作键（含 `find`/`count`/`insert`）；
//   4. **move-only**：`type_index` 非 move-only（平凡可拷贝；隐式移动 = 拷贝，
//      C++98 档移动即拷贝，A2/A3）；`hash<type_index>` 空类、可拷贝/移动。
//      C++14 模式的 `static_cast<type_index&&>` 隐式移动与 `cxx14::move`
//      对普通可平凡拷贝类的 tag 载体边界（B）由报告探针承担（§5）。
//
// 纯 C++98：不拼写 `T&&`/`noexcept`/`= delete`；C++14 语言模式下的
// `std::move`/`static_cast<T&&>` 行为由 docs/验证/1.1.4/typeindex.md 的
// 58 项探针矩阵承担。1.1.5 已将 10 处无条件 noexcept 映射为 C++98 `throw()`
// （契约 A1–A12/A16）；C++14 对拍见 tests/cxx14/typeindex/typeindex_cxx14_spec_test.cpp，
// C++98 档 nothrow trait 在旧编译器上仍为近似（B 边界），故本测试不断言其值。

#include <gtest/gtest.h>

#include <cxx14/container/container.hpp>
#include <cxx14/cstddef.hpp>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/type_traits/type_traits.hpp>

#include <cstddef>
#include <typeinfo>

namespace
{

typedef cxx14::type_index ti_type;
typedef cxx14::hash<cxx14::type_index> ti_hash;

// 隐式转换上下文：按值传参、按值返回、const 引用传参。
void take_by_value(ti_type)
{
}

const ti_type &take_by_cref(const ti_type &value)
{
	return value;
}

ti_type return_from_type_info()
{
	return typeid(int); // type_info -> type_index 隐式转换后按值返回
}

} // namespace

// ---------------------------------------------------------------------------
// 1. type_info -> type_index 的非 explicit 隐式转换上下文
// ---------------------------------------------------------------------------
TEST(TypeIndexExplicitImplicit, ImplicitTypeInfoConversionContexts)
{
	// copy-init（非 explicit 构造）。
	ti_type from_copyinit = typeid(int);
	EXPECT_TRUE(from_copyinit == typeid(int));
	EXPECT_EQ(from_copyinit.name(), typeid(int).name());

	// 直接初始化。
	ti_type from_direct(typeid(int));
	EXPECT_TRUE(from_direct == from_copyinit);

	// 按值传参 / 按值返回 / const 引用传参（隐式转换）。
	take_by_value(typeid(int));
	EXPECT_TRUE(take_by_cref(typeid(int)) == typeid(int));
	ti_type from_return = return_from_type_info();
	EXPECT_TRUE(from_return == typeid(int));

	// 条件运算符：type_index 与 type_info 混合（type_info -> type_index）。
	ti_type int_ti(typeid(int));
	ti_type chosen_true = true ? int_ti : typeid(double);
	ti_type chosen_false = false ? int_ti : typeid(double);
	EXPECT_TRUE(chosen_true == typeid(int));
	EXPECT_TRUE(chosen_false == typeid(double));

	// 赋值：type_info -> type_index 隐式转换后走拷贝赋值。
	ti_type target(typeid(int));
	target = typeid(double);
	EXPECT_TRUE(target == typeid(double));
	target = typeid(int); // 再次隐式转换赋值
	EXPECT_TRUE(target == typeid(int));
}

// ---------------------------------------------------------------------------
// 2. 六个比较运算符：type_info 右操作数经隐式转换参与比较
// ---------------------------------------------------------------------------
TEST(TypeIndexExplicitImplicit, ComparisonsAcceptTypeInfoRightOperand)
{
	const ti_type int_ti(typeid(int));
	const ti_type double_ti(typeid(double));

	// 自比较（同为 type_info 隐式转换成临时 type_index）。
	EXPECT_TRUE(int_ti == typeid(int));
	EXPECT_FALSE(int_ti != typeid(int));
	EXPECT_FALSE(int_ti < typeid(int));
	EXPECT_TRUE(int_ti <= typeid(int));
	EXPECT_FALSE(int_ti > typeid(int));
	EXPECT_TRUE(int_ti >= typeid(int));

	// 异类型。
	EXPECT_TRUE(int_ti != typeid(double));
	EXPECT_FALSE(int_ti == typeid(double));
	EXPECT_TRUE(int_ti < typeid(double) || (double_ti < typeid(int))); // 严格弱序三分性
	EXPECT_FALSE(int_ti == typeid(int) && int_ti != typeid(int));

	// 与 type_index 操作数混用结果一致。
	EXPECT_EQ(int_ti == double_ti, int_ti == typeid(double));
	EXPECT_EQ(int_ti != double_ti, int_ti != typeid(double));
	EXPECT_EQ(int_ti < double_ti, int_ti < typeid(double));
	EXPECT_EQ(int_ti <= double_ti, int_ti <= typeid(double));
	EXPECT_EQ(int_ti > double_ti, int_ti > typeid(double));
	EXPECT_EQ(int_ti >= double_ti, int_ti >= typeid(double));
}

// ---------------------------------------------------------------------------
// 3. 不可隐式转换来源 / 不可反向转换（编译期 trait 锁定）
// ---------------------------------------------------------------------------
TEST(TypeIndexExplicitImplicit, NonConvertibleSourcesAndReverseConversions)
{
	// 仅 const type_info&（及可绑定到它的 type_info&）可构造/转换。
	EXPECT_TRUE((cxx14::is_constructible<ti_type, const std::type_info &>::value));
	EXPECT_TRUE((cxx14::is_convertible<const std::type_info &, ti_type>::value));
	EXPECT_TRUE((cxx14::is_convertible<std::type_info &, ti_type>::value));

	// int / const char* / type_info* 均不可构造、不可转换。
	EXPECT_FALSE((cxx14::is_constructible<ti_type, int>::value));
	EXPECT_FALSE((cxx14::is_constructible<ti_type, const char *>::value));
	EXPECT_FALSE((cxx14::is_constructible<ti_type, const std::type_info *>::value));
	EXPECT_FALSE((cxx14::is_convertible<int, ti_type>::value));
	EXPECT_FALSE((cxx14::is_convertible<const char *, ti_type>::value));
	EXPECT_FALSE((cxx14::is_convertible<const std::type_info *, ti_type>::value));

	// 反向：type_index 不可隐式转为 type_info& / int / bool。
	EXPECT_FALSE((cxx14::is_convertible<ti_type, const std::type_info &>::value));
	EXPECT_FALSE((cxx14::is_convertible<ti_type, int>::value));
	EXPECT_FALSE((cxx14::is_convertible<ti_type, bool>::value));

	// 赋值：const type_info& 可（隐式转换 + 拷贝赋值）；int / const char* 不可。
	EXPECT_TRUE((cxx14::is_assignable<ti_type &, const std::type_info &>::value));
	EXPECT_FALSE((cxx14::is_assignable<ti_type &, int>::value));
	EXPECT_FALSE((cxx14::is_assignable<ti_type &, const char *>::value));
}

// ---------------------------------------------------------------------------
// 4. safe-bool：type_index / hash 无 bool 转换；观察者结果按标量转换
// ---------------------------------------------------------------------------
TEST(TypeIndexExplicitImplicit, NoBoolConversionButScalarObserversConvert)
{
	// 无 bool 转换（无 operator bool / 转换运算符；非 safe-bool 载体）。
	EXPECT_FALSE((cxx14::is_convertible<ti_type, bool>::value));
	EXPECT_FALSE((cxx14::is_constructible<bool, ti_type>::value));
	EXPECT_FALSE((cxx14::is_convertible<ti_hash, bool>::value));

	// 观察者结果为标量：name() -> const char*（可布尔上下文），
	// hash_code() / hash::operator() -> size_t（可 bool/int 标准转换）。
	const ti_type ti(typeid(int));
	const char *name = ti.name();
	EXPECT_TRUE(name != 0);
	bool name_bool = name;
	EXPECT_TRUE(name_bool);

	const cxx14::size_t hash_value = ti.hash_code();
	bool hash_bool = hash_value;
	(void)hash_bool;
	EXPECT_TRUE((cxx14::is_convertible<cxx14::size_t, int>::value));
	int hash_int = static_cast<int>(ti.hash_code());
	(void)hash_int;

	const ti_hash hasher = ti_hash();
	bool call_bool = hasher(ti);
	(void)call_bool;
	EXPECT_TRUE(call_bool || !call_bool);
}

// ---------------------------------------------------------------------------
// 5. hash 函子与容器键的隐式入口
// ---------------------------------------------------------------------------
TEST(TypeIndexExplicitImplicit, HashFunctorAndContainerImplicitEntry)
{
	// hash<type_index>：type_index 实参与 type_info 隐式转换实参结果一致。
	const ti_hash hasher = ti_hash();
	const cxx14::size_t from_index = hasher(ti_type(typeid(int)));
	const cxx14::size_t from_type_info = hasher(typeid(int)); // type_info -> type_index
	EXPECT_EQ(from_index, from_type_info);

	// 其他转换方向不可用。
	EXPECT_FALSE((cxx14::is_convertible<ti_type, ti_hash>::value));
	EXPECT_TRUE((cxx14::is_same<ti_hash::result_type, std::size_t>::value));
	EXPECT_TRUE((cxx14::is_same<ti_hash::argument_type, ti_type>::value));

	// 有序容器：typeid(T) 经隐式转换作键（operator[] / find / insert）。
	cxx14::map<ti_type, int> ordered;
	ordered[typeid(int)] = 1;
	ordered[typeid(double)] = 2;
	EXPECT_EQ(2u, ordered.size());
	EXPECT_EQ(1, ordered[typeid(int)]);
	EXPECT_EQ(2, ordered[typeid(double)]);
	EXPECT_EQ(1, ordered.find(typeid(int))->second);

	cxx14::set<ti_type> keys;
	keys.insert(typeid(int));
	EXPECT_EQ(1u, keys.size());
	EXPECT_TRUE(keys.find(typeid(int)) != keys.end());

	// 无序容器：经 cxx14::hash<type_index> 特化与 type_info 隐式转换。
	cxx14::unordered_map<ti_type, int> unordered;
	unordered[typeid(int)] = 3;
	EXPECT_EQ(3, unordered[typeid(int)]);
	EXPECT_EQ(1u, unordered.count(typeid(int)));
	EXPECT_EQ(3, unordered.find(typeid(int))->second);
	EXPECT_EQ(typeid(int).name(), unordered.find(typeid(int))->first.name());
}

// ---------------------------------------------------------------------------
// 6. 拷贝/移动语义载体（type_index 非 move-only；C++98 档移动即拷贝）
// ---------------------------------------------------------------------------
TEST(TypeIndexExplicitImplicit, CopyAndMoveCarrierSemantics)
{
	// 平凡可拷贝；移动语义可用（C++98 档移动即拷贝，契约 A2/A3 的 B 边界）。
	EXPECT_TRUE((cxx14::is_copy_constructible<ti_type>::value));
	EXPECT_TRUE((cxx14::is_copy_assignable<ti_type>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<ti_type>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<ti_type>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<ti_type>::value));
	EXPECT_FALSE((cxx14::is_default_constructible<ti_type>::value)); // 无默认构造

	// hash<type_index>：空类、可拷贝/移动。
	EXPECT_TRUE((cxx14::is_empty<ti_hash>::value));
	EXPECT_TRUE((cxx14::is_trivially_copyable<ti_hash>::value));
	EXPECT_TRUE((cxx14::is_copy_constructible<ti_hash>::value));
	EXPECT_TRUE((cxx14::is_move_constructible<ti_hash>::value));
	EXPECT_TRUE((cxx14::is_move_assignable<ti_hash>::value));

	// 运行期：拷贝构造 / 拷贝赋值保留身份与哈希。
	const ti_type original(typeid(int));
	ti_type copy_constructed(original);
	EXPECT_TRUE(copy_constructed == original);
	EXPECT_EQ(copy_constructed.hash_code(), original.hash_code());

	ti_type copy_assigned(typeid(double));
	copy_assigned = original;
	EXPECT_TRUE(copy_assigned == typeid(int));
	EXPECT_EQ(copy_assigned.hash_code(), original.hash_code());

	// 拷贝自临时 type_index（非 explicit）。
	ti_type from_temp = ti_type(typeid(double));
	EXPECT_TRUE(from_temp == typeid(double));

	// hash 函子拷贝后行为一致。
	const ti_hash h1 = ti_hash();
	ti_hash h2(h1);
	ti_hash h3;
	h3 = h1;
	EXPECT_EQ(h1(original), h2(original));
	EXPECT_EQ(h1(original), h3(original));
}
