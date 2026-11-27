# unique_ptr 接口与实现规格

> **文档状态**：本文是移植早期（自研玩具版）的接口设计稿，部分实现细节
> （如 `rv<T>` 载体、`nullptr_t` 重载、控制块命名）已在最终实现中调整为
> **GCC 6.4 源码改造版**：命名空间 `cxx14`、移动用 `cxx14::tag<T>/rvalue<T>`、
> 空指针用 `cxx14::nullptr`、控制块保留 GCC 原名 `_Sp_counted_base` 等。
> 权威说明见 [`src/README.md`](../src/README.md)、[`docs/移植说明.md`](移植说明.md)；
> 行为以 `src/include/cxx14/` 与 `ctest`/GCC 测试集结果为准。

`unique_ptr` 是独占所有权的智能指针：同一时刻只有一个 `unique_ptr` 持有对象，
离开作用域时按删除器释放。本库在 **C++98** 编译器上提供 **C++14 语义** 的
`cxx14::unique_ptr`，单对象与数组两种形态都支持。

> 目标语义：C++14 `std::unique_ptr`（含 `unique_ptr<T[]>` 特化与 `make_unique`）
> 实现基线：`-std=c++98`，GCC >= 4.1
> 命名空间：`cxx14`；头文件：包含模块聚合头 `cxx14/smart_ptr/smart_ptr.hpp`（实现细头 `cxx14/smart_ptr/unique_ptr.hpp`）

本文是**实现规格**：既列接口，也写每个接口的前置/后置条件、异常行为和落地时
在 C++98 上的替代做法。配套文档见 [shared_ptr.md](shared_ptr.md) 与
[weak_ptr.md](weak_ptr.md)。

---

## 1. 定位与范围

### 1.1 它负责什么

- 独占一段动态分配的对象或数组，析构（或 `reset`/赋值）时释放；
- 支持自定义删除器（函数对象、函数指针、有状态删除器）；
- 支持花式指针（`pointer` 不必是裸指针，只要能解引用与比较）；
- 零额外开销：默认删除器下 `sizeof(unique_ptr<T>) == sizeof(void*)`。

### 1.2 与标准的关系

语义对齐 C++14，语言设施按 §7 降级。**不追求** ABI 兼容 `std::unique_ptr`，
两者不能互相赋值或混用。

### 1.3 不在范围内

- `std::auto_ptr`（C++11 起弃用，本库不提供，也不提供互转）；
- `make_unique_for_overwrite`（C++20）；
- `operator<<`（C++20）；
- 原子操作（`unique_ptr` 无共享状态，不适用）。

---

## 2. 声明与成员类型

```cpp
namespace cxx14 {

template<class T, class D = default_delete<T> > class unique_ptr;       // 单对象
template<class T, class D>                    class unique_ptr<T[], D>; // 数组

}
```

| 成员类型 | 定义 | 说明 |
|---|---|---|
| `pointer` | `D::pointer`，`D` 无此成员时取 `T*` | 花式指针支持点 |
| `element_type` | `T` | 数组特化中 `T` 仍是元素类型（`T[]` 的 `T`） |
| `deleter_type` | `D` | 删除器类型 |

实现约定：`pointer` 通过 `detail::pointer_of<D, T>::type` 取得，C++98 下用
`sizeof` 探测 `D::pointer` 是否存在，不存在则回退到 `T*`。

---

## 3. 构造、赋值与析构

### 3.1 契约表（单对象）

| 签名 | 前置条件 | 后置条件 | 异常 | 实现顺序 |
|---|---|---|---|---|
| `unique_ptr()` | `D` 可默认构造 | 不拥有对象，`get() == 0` | 不抛 | 删除器就地默认构造 |
| `explicit unique_ptr(pointer p)` | `D` 可默认构造 | 持有 `p` | 不抛 | 先构造删除器，再写指针 |
| `unique_ptr(pointer p, const D& d)` | `D` 可拷贝构造 | 持有 `p`，删除器为 `d` 的副本 | 删除器拷贝抛出时**不删除 `p`**，所有权仍归调用方 | 先拷贝删除器，再写指针 |
| `unique_ptr(pointer p, rv<D> d)` | `D` 可移动构造 | 持有 `p`，删除器被移入 | 同上 | 同上 |
| `unique_ptr(pointer, D&) = 私有声明` | — | 编译期拒绝 | — | 左值引用删除器不允许绑定临时对象 |
| `unique_ptr(unique_ptr&& u)` | — | 接管 `u` 的指针与删除器，`u` 变为空 | 不抛 | 指针搬运后把源置空 |
| `template<class U, class E> unique_ptr(unique_ptr<U, E>&& u)` | 见 §8.4 约束 | 同上 | 不抛 | 同上 |
| `~unique_ptr()` | `D` 可用 `pointer` 调用 | 释放所持对象 | **不抛**：删除器抛出即 `terminate` | `if (p) del(p);` |

### 3.2 赋值

| 签名 | 前置条件 | 后置条件 | 异常 |
|---|---|---|---|
| `unique_ptr& operator=(unique_ptr&& u)` | — | 旧对象被释放，接管 `u`，`u` 为空 | 不抛 |
| `template<class U, class E> unique_ptr& operator=(unique_ptr<U, E>&& u)` | 同转换构造 + `E` 可赋给 `D` | 同上 | 不抛 |
| `unique_ptr& operator=(nullptr_t)` | — | 释放并置空 | 不抛 |
| 拷贝构造 / 拷贝赋值 | — | 编译期拒绝（私有未定义声明） | — |

自移动赋值（`p = move(p)`）的结果是"有效但未指定"。本库实现先取出源指针再
重置自身，**保证不泄漏**，但不保证内容不变。

---

## 4. 观察器与修改器

| 签名 | 前置 | 后置/返回 | 异常 |
|---|---|---|---|
| `T& operator*() const` | `get() != 0` | `*get()` | 与 `T::operator*` 同 |
| `pointer operator->() const` | `get() != 0` | `get()` | 不抛 |
| `pointer get() const` | — | 当前指针 | 不抛 |
| `D& get_deleter()` / `const D& get_deleter() const` | — | 删除器引用 | 不抛 |
| `explicit operator bool() const` | — | `get() != 0` | 不抛（C++98 用 safe-bool，见 §7） |
| `pointer release()` | — | 返回当前指针并置空，**不释放** | 不抛 |
| `void reset(pointer p = 0)` | `D` 可用 `pointer` 调用 | 释放旧对象后持有 `p` | 删除器抛出即 `terminate` |
| `void swap(unique_ptr& u)` | `D` 可交换 | 交换指针与删除器 | 不抛 |

`reset` 的实现顺序 [MUST]：

```cpp
pointer old = ptr_;      // 1. 保存旧值
ptr_ = p;                // 2. 先接管新值（此时若 p == old，下面会删除 p）
if (old) del_(old);      // 3. 删除旧值
```

顺序不能反：先删旧值再接管，会在删除器抛异常时丢失新指针。也正因如此，
`p.reset(p.get())` 会先接管再删除同一个指针，**结果悬空**，属调用方错误；
Debug 构建用 `CXX14_ASSERT(p != ptr_)` 拦截。

---

## 5. 数组特化 `unique_ptr<T[], D>`

与单对象版的差异：

| 接口 | 契约 |
|---|---|
| `unique_ptr()` | 同单对象 |
| `template<class U> explicit unique_ptr(U p)` | `U` 必须可安全转换为 `T*`：`U(*)[]` 可转 `T(*)[]`，或 `U` 就是 `pointer`/空指针常量 |
| `unique_ptr(U p, const D& d)` / `(U p, rv<D> d)` | 同上约束 + 删除器可拷贝/移动 |
| 移动构造 / 转换构造 | 额外要求双方 `pointer` 都是裸 `T*`，且 `T` 的数组可转换 |
| `~unique_ptr()` | 通过删除器执行 `delete[]` |
| `T& operator[](size_t i) const` | 返回 `get()[i]`；空指针或越界未定义 |
| `void reset(U p)` / `void reset(0)` | 约束同构造；`reset()` 与 `reset(0)` 都可置空 |
| `swap` | 同单对象 |
| `operator*` / `operator->` | **不提供**（只有 `operator[]`） |

定长数组 `unique_ptr<T[N]>` 在标准里就是非法的（DR 740），本库用 SFINAE 让
`unique_ptr<int[3]>` 无法实例化，并在错误信息里给出 `T[]` 提示。

---

## 6. 非成员接口与 make_unique

### 6.1 非成员

| 接口 | 语义 |
|---|---|
| `swap(unique_ptr<T,D>&, unique_ptr<T,D>&)` | 转发成员 `swap` |
| `operator==` / `!=` | 比较 `get()`；支持与空指针常量混合 |
| `operator<` / `<=` / `>` / `>=` | 指针全序；C++98 下统一转换为 `void const*` 后用 `std::less` 比较 |
| `cxx14::hash<unique_ptr<T,D> >` | 对 `get()` 取哈希；`pointer` 不可哈希时该特化不可用 |

> C++98 没有 `std::hash`。本库提供 `cxx14::hash<T>`，并对 `unique_ptr`、
> `shared_ptr` 提供特化；不注入 `std`。

### 6.2 `make_unique`

```cpp
// 非数组：直接初始化 new T(args...)
template<class T> unique_ptr<T> make_unique();
template<class T, class A1> unique_ptr<T> make_unique(A1& a1);
// ……按 §7.4 生成到 8 个参数

// 未知边界数组：值初始化 new U[n]()
template<class T> unique_ptr<T> make_unique(size_t n);   // T 必须是 U[]

// 定长数组：编译期拒绝
// make_unique<int[3]>(...) 不参与重载
```

| 契约 | 内容 |
|---|---|
| 前置 | 实参可构造 `T`；数组版 `T` 必须是 `U[]` |
| 后置 | 返回持有新对象的 `unique_ptr`，删除器为 `default_delete<T>` |
| 异常 | `T` 构造抛出时由 `new` 表达式负责释放，不泄漏 |
| 限制 | 不接受自定义删除器；不支持 `{}` 初始化列表（C++98 无） |

C++98 没有完美转发，实参按"非常量左值引用 / 常量左值引用 / 值"三套重载
展开，生成规则见 §7.4。

---

## 7. C++14 → C++98 设施映射

| C++14 设施 | 本库方案 | 影响 |
|---|---|---|
| `T&&` / `std::move` | `detail::rv<T>` + `cxx14::move()` | 接口里写 `rv<T>`；调用方须显式 `move()` |
| `= delete` | 私有声明、不定义 | 误用是链接错误而非编译错误，需在文档与测试里兜 |
| `constexpr` | 不提供 | 无法用于常量表达式；接口语义不变 |
| `noexcept` | 不提供，也不用 `throw()` | 文档标注"不抛"；运行期无强制 |
| `explicit operator bool` | safe-bool（成员指针 typedef） | `if (p)`、`!p` 可用；`int i = p` 编译失败 |
| `nullptr_t` / `nullptr` | `cxx14::nullptr_t` + `cxx14::nullptr`（类类型模拟） | 保留标准形重载；`0` 仍可传给 `pointer` 形参，不产生歧义 |
| 变参模板 | 预处理生成 0..8 个重载 | 超过 8 个参数需扩展宏 |
| `static_assert` | `typedef char check[cond ? 1 : -1]` | 错误信息可读性差，需配注释 |
| `<type_traits>` | `detail/type_traits.hpp` 自实现 | 需要 `is_convertible`、`is_array`、`is_same`、`is_reference`、`remove_extent`、`enable_if` |
| `std::hash` | `cxx14::hash` | 不注入 `std`；与 `std::unordered_map` 无法直接配合 |

### 7.1 空指针：`cxx14::nullptr_t` 模拟

C++98 没有 `nullptr` 关键字，但可以用类类型模拟出等价接口：

```cpp
namespace cxx14 {

struct nullptr_t { void* __p; };

// 命名空间级 const 在 C++98 中具有内部链接，每个 TU 一份，无 ODR 问题
const nullptr_t nullptr = { 0 };

}
```

有了类类型，标准里的 `unique_ptr(nullptr_t)`、`operator=(nullptr_t)`、
`shared_ptr(nullptr_t, D)` 都能**原样保留**，且不会与 `pointer` 重载冲突：
`0` 不能隐式转换成类类型，所以 `unique_ptr<int> p(0)` 仍命中 `pointer` 版本，
`p = cxx14::nullptr` 命中 `nullptr_t` 版本。已用 `-std=c++98 -pedantic` 实测确认
重载决议符合预期（用例见 §10）。

代价只有一个：`nullptr` 在 C++11 中是关键字，GCC 会给出 `-Wc++11-compat` 警告。
两种处理方式任选其一，全库统一：

- 在头文件里用 `#pragma GCC diagnostic ignored "-Wc++11-compat"` 包住该声明；
- 或把常量名改为 `cxx14::null`（类型名仍为 `nullptr_t`）。

### 7.2 返回 `unique_ptr` 的工厂

C++98 不保证 RVO，`unique_ptr` 又不可拷贝，因此工厂必须返回 `rv<unique_ptr<T> >`
或直接返回对象并由调用方 `move` 接收：

```cpp
unique_ptr<Foo> make_foo() {
  unique_ptr<Foo> p(new Foo());
  return detail::rv<unique_ptr<Foo> >(p);   // 显式转移
}
```

---

## 8. 实现要点

### 8.1 存储布局与空基类优化

```cpp
template<class T, class D>
struct uptr_data {          // 概念示意
  T* ptr;
  D  del;
};
```

`D` 为空类时必须不占空间，C++98 用压缩对实现：

```cpp
template<class A, class B, bool AEmpty = detail::is_empty<A>::value>
struct compressed_pair;     // A 空则继承 A，B 空则继承 B
```

验收标准：`sizeof(unique_ptr<int>) == sizeof(int*)`，用静态断言锁死。

### 8.2 删除器调用

- 单对象：`del(ptr)`，`default_delete<T>::operator()(T*)` 执行 `delete`；
- 数组：`del(ptr)`，`default_delete<T[]>::operator()(U*)` 执行 `delete[]`；
- 删除器为引用类型时不拥有删除器本体，只保存引用（生命周期由调用方保证）。

### 8.3 编译期检查

| 检查 | C++98 手段 |
|---|---|
| 删除器可用 `pointer` 调用 | 重载决议探测：`sizeof(detail::invoke_test(del, ptr))` |
| `T` 在析构点必须完整 | `sizeof(T)` 的静态断言，放在析构函数体内 |
| 定长数组拒绝 | `is_array<T>` + `extent` 判断，令特化不匹配 |
| 拷贝禁止 | 私有未定义声明 |

### 8.4 转换构造的约束

```text
!is_array<U>::value
&& is_convertible<U*, pointer>::value
&& ( is_reference<D>::value ? is_same<E, D>::value : is_convertible<E, D>::value )
```

数组版额外要求：

```text
is_array<U>::value
&& is_same<pointer, T*>::value
&& is_same<typename unique_ptr<U,E>::pointer, U*>::value
&& is_convertible<U(*)[], T(*)[]>::value
```

约束写错的后果不是报错，而是**本该拒绝的代码编译通过**，因此必须有负向编译
测试（§10）。

### 8.5 花式指针

`pointer` 若不是裸指针，要求：

- 可默认构造、可拷贝、可与自身比较相等；
- `operator*` 可行（`*get()` 合法）；
- `operator->` 的返回类型可用（花式指针自身必须支持 `->`）；
- `pointer()` 表示空。

`operator bool` 与 `release`/`reset` 的内部判断都基于 `get() != pointer()`，
不假设存在 `0` 字面量比较。

---

## 9. 边界与失败约束

| 场景 | 行为 |
|---|---|
| 解引用空 `unique_ptr` | 未定义（Debug 断言） |
| `reset(get())` | 悬空：先接管后删除，同一指针被 delete |
| `release()` 后不接管 | 内存泄漏，责任转移给调用方 |
| 删除器在析构中抛出 | `terminate` |
| 不完整类型 | 可以声明与传参，但析构/`reset` 处必须完整 |
| `new T[]` 配 `unique_ptr<T>` | 未定义（非数组删除器） |
| `unique_ptr<T[]>` 空指针取下标 | 未定义 |
| 放入 C++98 容器 | **不可行**：`std::vector<unique_ptr<T>>` 要求可拷贝，编译失败 |

最后一条是 C++98 落地的最大限制：容器场景只能用 `shared_ptr`，或改用指针容器
+ 手工管理。

---

## 10. 测试矩阵

| 类别 | 用例 | 期望 |
|---|---|---|
| 构造 | 默认 / 指针 / 带删除器 / 移动 / 跨类型转换 | 状态正确，源为空 |
| 空指针 | `p = nullptr` 与 `unique_ptr<int> q(0)` | 分别命中 `nullptr_t` 与 `pointer` 重载，均为空 |
| 数组 | `unique_ptr<int[]>`、转换构造、`operator[]`、`reset` | 元素可访问，`delete[]` 被调用 |
| 删除器 | 函数指针 / 有状态仿函数 / 引用类型删除器 | 调用次数与参数正确 |
| 布局 | `sizeof(unique_ptr<int>) == sizeof(int*)` | 静态断言 |
| 异常安全 | 删除器构造抛出 | `p` 不被删除，调用方仍持有 |
| 负向编译 | 拷贝、`unique_ptr<int[3]>`、不兼容删除器、跨数组转换 | 必须编译失败 |
| 泄漏 | 计数型删除器统计释放次数 | 全部释放 |
| 自移动 | `p = move(p)` | 不泄漏，状态有效 |

负向用例建议单独成文件，用 `expect-compile-fail` 脚本驱动，避免污染主测试。

---

## 11. 常见坑

1. **`reset(p.get())`**：看着像"重置"，实际先接管再删除同一指针，必然悬空。
2. **用 `new` 直接构造**：`unique_ptr<T>(new T)` 与 `make_unique<T>()` 等价，
   但前者在 `new` 与构造之间若有其它求值可能泄漏；统一用 `make_unique`。
3. **删除器有状态**：删除器类型进入 `unique_ptr` 的类型，接口签名会被绑死；
   需要擦除时用 `shared_ptr` 或 `std::function` 风格删除器。
4. **C++98 容器**：`unique_ptr` 不能放进标准容器（见 §9）。
5. **工厂返回值**：C++98 无 RVO 保证，必须显式 `move`（§7.2）。
6. **数组下标**：`unique_ptr<T[]>` 没有 `operator*`，别写 `*p`。
7. **引用类型删除器**：`unique_ptr<T, D&>` 只存引用，删除器本体必须先于
   `unique_ptr` 销毁。
