# shared_ptr 接口与实现规格

> **文档状态**：本文是移植早期（自研玩具版）的接口设计稿，部分实现细节
> （如 `rv<T>` 载体、`nullptr_t` 重载、控制块命名）已在最终实现中调整为
> **GCC 6.4 源码改造版**：命名空间 `cxx14`、移动用 `cxx14::tag<T>/rvalue<T>`、
> 空指针用 `cxx14::nullptr`、控制块保留 GCC 原名 `_Sp_counted_base` 等。
> 权威说明见 [`src/README.md`](../src/README.md)、[`docs/移植说明.md`](移植说明.md)；
> 行为以 `src/include/cxx14/` 与 `ctest`/GCC 测试集结果为准。

`shared_ptr` 是共享所有权的智能指针：多个 `shared_ptr` 通过一个**控制块**共同
持有一个对象，最后一个持有者销毁时释放对象。本库在 **C++98** 编译器上提供
**C++14 语义** 的 `cxx14::shared_ptr`，并附带 `make_shared` / `allocate_shared`。

> 目标语义：C++14 `std::shared_ptr`
> 实现基线：`-std=c++98`，GCC >= 4.1（`__sync_*`）或 >= 4.7（`__atomic_*`）
> 命名空间：`cxx14`；头文件：包含模块聚合头 `cxx14/smart_ptr/smart_ptr.hpp`（实现细头 `cxx14/smart_ptr/shared_ptr.hpp`）

与 `unique_ptr` 不同，`shared_ptr` 的难点不在接口而在**控制块**：引用计数的
原子性、两阶段销毁、删除器类型擦除、`make_shared` 的单次分配布局。§3 是本文
的核心，接口表（§4–§9）只是它的外壳。

配套文档：[unique_ptr.md](unique_ptr.md)、[weak_ptr.md](weak_ptr.md)（含
`enable_shared_from_this`）。

---

## 1. 定位与范围

### 1.1 它负责什么

- 共享所有权，强引用计数归零时销毁对象；
- 支持自定义删除器、分配器、别名指针（指向子对象但共享所有权）；
- 与 `weak_ptr` 配合打破循环引用（[weak_ptr.md](weak_ptr.md)）；
- 提供原子自由函数（`atomic_load` 等），让"读-改-写整个 `shared_ptr`"可用。

### 1.2 与标准的关系

语义对齐 C++14 的 `std::shared_ptr`，语言设施按 [unique_ptr.md](unique_ptr.md)
§7 降级（`rv<T>` 移动模拟、safe-bool、无 `constexpr`/`noexcept`、无变参模板）。
不追求与 `std::shared_ptr` 的 ABI 兼容。

### 1.3 不在范围内

- `weak_from_this`（C++17）、`weak_type`（C++17）；
- `reinterpret_pointer_cast`（C++17）；
- `shared_ptr<T[]>` 的数组形式与 `make_shared<T[]>`（C++17/20，可作扩展另立文档）；
- `std::atomic<shared_ptr<T> >`（C++20）：本库只提供 C++11 风格的原子自由函数。

---

## 2. 声明与成员类型

```cpp
namespace cxx14 {

template<class T> class shared_ptr;

}
```

| 成员类型 | 定义 | 说明 |
|---|---|---|
| `element_type` | `remove_extent<T>::type`（即 `T`） | 数组特化时取元素类型 |
| `weak_type` | — | C++17 才有，本库不提供 |

内部布局 [MUST]：

```cpp
template<class T>
class shared_ptr {
  T*            ptr_;      // 存储指针（别名构造时可指向子对象）
  sp_counted_base* ctrl_;  // 控制块
};
```

`sizeof(shared_ptr<T>) == 2 * sizeof(void*)`，用静态断言锁死。

---

## 3. 控制块设计

### 3.1 结构

```cpp
class sp_counted_base {            // 抽象基类，无模板参数
public:
  void add_ref();                  // 强引用 +1
  void release();                  // 强引用 -1；归零则 dispose()
  void weak_add_ref();             // 弱引用 +1
  void weak_release();             // 弱引用 -1；归零则 destroy()
  bool add_ref_lock();             // 强引用为 0 则返回 false，否则 +1（供 weak_ptr::lock）
  long use_count() const;

  virtual void dispose() = 0;      // 析构对象（或调用删除器）
  virtual void destroy() = 0;      // 释放控制块自身内存
  virtual void* get_deleter(type_info const&) = 0;

protected:
  sp_counted_base() : use_(1), weak_(1) {}   // 注意 weak_ 初值为 1
  virtual ~sp_counted_base() {}

private:
  long use_;     // 强引用计数
  long weak_;    // 弱引用计数，含 1 个"隐式弱引用"
};
```

### 3.2 计数不变量与状态机

不变量 [MUST]：

1. `weak_ >= 1` 恒成立（构造时预置 1，即隐式弱引用）；
2. `use_ == 0` 时对象已析构，但控制块仍存活到 `weak_ == 0`；
3. `use_count()` 返回 0 表示"对象已销毁"，不表示控制块已释放。

| `use_` | `weak_` | 状态 | 允许的操作 |
|---|---|---|---|
| 1 | 1 | 独占 | 可 `add_ref`、`weak_add_ref` |
| >1 | >=1 | 共享 | 可 `add_ref`、`weak_add_ref`、`release` |
| 0 | >=1 | 对象已销毁，控制块存活 | `add_ref_lock` 返回 false；`weak_release` |
| 0 | 0 | 控制块已销毁 | 无（指针已失效） |

`release()` 的实现顺序 [MUST]：

```cpp
void release() {
  if (sub_and_test(&use_)) {   // 原子减法，返回是否为 0
    dispose();                 // 1. 先析构对象
    weak_release();            // 2. 再释放隐式弱引用
  }
}
```

顺序不能反：`dispose()` 里要调用删除器，删除器可能访问仍需有效的控制块字段。

### 3.3 内存序

| 操作 | C++ 语义要求 | 推荐实现（GCC >= 4.7） | 降级实现（`__sync`） |
|---|---|---|---|
| `add_ref` | `relaxed` 递增 | `__atomic_add_fetch(&use_, 1, __ATOMIC_RELAXED)` | `__sync_add_and_fetch`（全屏障，正确但偏慢） |
| `release` | `acq_rel` 递减 | `__atomic_sub_fetch(&use_, 1, __ATOMIC_ACQ_REL)` | `__sync_sub_and_fetch` + `__sync_synchronize()` |
| `add_ref_lock` | CAS：`acq_rel` 成功 / `acquire` 失败 | `__atomic_compare_exchange_n` | `__sync_val_compare_and_swap` + 自旋 |
| `weak_add_ref` / `weak_release` | `relaxed` | `__atomic_*_RELAXED` | `__sync_*` |

没有 `__atomic_*` 时用 `__sync_*` 是**保守但正确**的选择：多一层全屏障，
性能略差，语义不缺。禁止在无屏障的普通加减上"假装原子"。

### 3.4 三种计数策略

| 策略 | 选择方式 | 适用 |
|---|---|---|
| `atomic` | 默认 | 多线程 |
| `single` | `CXX14_SP_COUNT_POLICY_SINGLE` | 单线程程序，`++`/`--` 即可 |
| `mutex` | `CXX14_SP_COUNT_POLICY_MUTEX` | 无 `__sync`/`__atomic` 的旧编译器；用 `pthread_mutex_t` 包一层 |

策略通过编译宏选择，控制块基类按策略 typedef 出 `sp_counted_base` 的实现。

### 3.5 控制块种类

| 种类 | 生成时机 | `dispose()` | `destroy()` |
|---|---|---|---|
| `sp_counted_ptr<T>` | `shared_ptr(Y*)` | `delete p` | `delete this` |
| `sp_counted_deleter<T, D>` | 带删除器的构造 | `d(p)` | `delete this` |
| `sp_counted_deleter_alloc<T, D, A>` | 带删除器 + 分配器 | `d(p)` | 用 `A` 释放控制块内存 |
| `sp_counted_inplace<T, A>` | `make_shared` / `allocate_shared` | `p->~T()` | 用 `A` 释放整块内存 |

删除器与分配器用压缩对存放（见 [unique_ptr.md](unique_ptr.md) §8.1），
空删除器不占额外空间。

---

## 4. 构造

| 签名 | 前置条件 | 后置条件 | 异常 |
|---|---|---|---|
| `shared_ptr()` | — | 空，`use_count() == 0` | 不抛 |
| `shared_ptr(const shared_ptr& r)` | — | 与 `r` 共享，强引用 +1 | 不抛 |
| `shared_ptr(shared_ptr&& r)` | — | 接管，`r` 为空 | 不抛 |
| `template<class Y> explicit shared_ptr(Y* p)` | `Y*` 可转 `T*`，`Y` 完整 | 持有 `p`，控制块用 `delete` 释放 | 控制块分配失败时 `delete p` 并抛 `bad_alloc` |
| `template<class Y, class D> shared_ptr(Y* p, D d)` | 同上；`D` 可拷贝 | 用 `d(p)` 释放 | 同上仍保证不泄漏 |
| `template<class Y, class D, class A> shared_ptr(Y* p, D d, A a)` | 同上 | 控制块用 `a` 分配 | 同上 |
| `shared_ptr(nullptr_t, D d)` / `shared_ptr(nullptr_t, D d, A a)` | — | 空指针但**持有删除器**，`use_count() == 1` | 可能抛 |
| `template<class Y> shared_ptr(const shared_ptr<Y>& r, element_type* p)` | `p` 指向 `r` 所管对象的子对象 | **别名**：`get() == p`，与 `r` 共享所有权 | 不抛 |
| `template<class Y> shared_ptr(const shared_ptr<Y>& r)` | `Y*` 可转 `T*` | 共享，计数 +1 | 不抛 |
| `template<class Y> shared_ptr(shared_ptr<Y>&& r)` | 同上 | 接管 | 不抛 |
| `template<class Y> explicit shared_ptr(const weak_ptr<Y>& r)` | — | 与 `r` 共享 | `r` 已过期时抛 `bad_weak_ptr` |
| `template<class Y, class D> shared_ptr(rv<unique_ptr<Y, D> > r)` | `Y*` 可转 `T*` | 接管，沿用 `unique_ptr` 的删除器 | 可能抛（控制块分配） |
| 拷贝赋值 / 移动赋值 | 见 §5 | | |

> C++98 下的空指针写作 `cxx14::nullptr`（模拟方式见
> [unique_ptr.md](unique_ptr.md) §7.1），`shared_ptr(nullptr_t)` 系列重载按标准
> 原样保留。注意 `shared_ptr<int> sp(0)` 会因 `0` 推导不出 `Y` 而失败，请改用
> `cxx14::nullptr` 或 `shared_ptr<int>((int*)0)`。

### 4.1 别名构造

```cpp
shared_ptr<pair<int,int> > pii(new pair<int,int>());
shared_ptr<int> first(pii, &pii->first);   // get() 指向 first，所有权仍归 pii 的控制块
```

约束 [MUST]：`p` 必须指向 `r` 所管理对象的**子对象**（成员、数组元素），
否则 `get()` 得到的指针可能在对象销毁后失效语义（不崩溃，但违反契约）。

### 4.2 从 `weak_ptr` 构造与 `lock()` 的区别

| 路径 | 过期时行为 |
|---|---|
| `shared_ptr<T>(weak)` | 抛 `bad_weak_ptr` |
| `weak.lock()` | 返回空 `shared_ptr`，**不抛** |

---

## 5. 赋值

| 签名 | 契约 |
|---|---|
| `operator=(const shared_ptr&)` | 强引用 +1，旧的 -1；不抛 |
| `operator=(shared_ptr&&)` | 接管，源置空；不抛 |
| `template<class Y> operator=(const shared_ptr<Y>&)` | 同上（转换） |
| `template<class Y> operator=(shared_ptr<Y>&&)` | 同上（转换移动） |
| `template<class Y, class D> operator=(rv<unique_ptr<Y,D> >)` | 接管 `unique_ptr`；可能抛 |

没有 `operator=(nullptr_t)`：置空用 `reset()`。

---

## 6. 观察器与修改器

| 签名 | 契约 |
|---|---|
| `element_type* get() const` | 返回存储指针（别名构造时可能不是被管对象） |
| `T& operator*() const` | `*get()`；空指针未定义 |
| `T* operator->() const` | `get()`；`T = void` 时仅保留本接口 |
| `explicit operator bool() const` | `get() != 0` |
| `long use_count() const` | 强引用数；空返回 0；**多线程下只是快照** |
| `bool unique() const` | `use_count() == 1`；同样只是快照 |
| `bool owner_before(const shared_ptr<Y>&) const` | 按控制块地址定序 |
| `bool owner_before(const weak_ptr<Y>&) const` | 同上 |
| `void reset()` | 置空，强引用 -1 |
| `template<class Y> void reset(Y* p)` | 等价 `shared_ptr(p).swap(*this)`，失败时**保持原值** |
| `template<class Y, class D> void reset(Y* p, D d)` | 同上，指定删除器 |
| `template<class Y, class D, class A> void reset(Y* p, D d, A a)` | 同上，指定分配器 |
| `void swap(shared_ptr&) const` | 交换指针与控制块，不抛 |

`owner_before` 必须与 `weak_ptr` 版本给出**一致**的严格弱序，否则
`std::map<shared_ptr<T>, ...>` 与 `std::map<weak_ptr<T>, ...>` 会不一致。
实现统一比较 `ctrl_` 地址即可。

---

## 7. 删除器类型擦除与 `get_deleter`

删除器类型不能进入控制块的静态类型（否则每种删除器一套控制块类型），因此：

```cpp
template<class D>
void* get_deleter(type_info const& ti) {
  return ti == typeid(D) ? &del_ : 0;   // 只按精确类型匹配
}
```

契约：

- `get_deleter<D>(sp)` 在 `D` 与构造时的删除器类型**完全一致**时返回其地址，
  否则返回 `0`；
- 需要 RTTI；`-fno-rtti` 下本接口编译失败（文档标注，不做运行期降级）；
- 返回的指针生命周期与控制块相同，不得保存超过 `sp` 及其副本的生命周期。

---

## 8. 工厂：`make_shared` 与 `allocate_shared`

### 8.1 布局

`make_shared` 把对象与控制块放进**同一块内存**：

```text
+---------------------------+
| sp_counted_base 头（vptr）|
| use_ / weak_              |
| allocator（压缩后可能为 0）|
+---------------------------+
| T 对象（就地构造）        |
+---------------------------+
```

好处：一次分配、缓存局部性好。代价：**只要还有 `weak_ptr`，整块内存都不还**，
即使对象已析构。

### 8.2 契约

| 接口 | 契约 |
|---|---|
| `make_shared<T>(args...)` | 返回 `shared_ptr<T>`；`T` 构造抛出时整块内存被释放，不泄漏 |
| `allocate_shared<T>(a, args...)` | 用 `a` 的**重绑定副本**分配整块；`a` 的副本存入控制块 |
| 分配器要求 | 满足 C++98 `Allocator` 概念，且 `rebind` 后能分配 `sp_counted_inplace` |

C++98 无变参模板，`args` 按 §7 生成 0..8 个重载。

---

## 9. 非成员接口

### 9.1 比较与交换

| 接口 | 语义 |
|---|---|
| `==` / `!=` / `<` / `<=` / `>` / `>=` | 只比较 `get()`，与所有权无关；支持与空指针常量混合 |
| `swap(shared_ptr<T>&, shared_ptr<T>&)` | 转发成员 `swap` |

### 9.2 转型

| 接口 | 语义 | 失败行为 |
|---|---|---|
| `static_pointer_cast<T>(sp)` | 别名构造 + `static_cast` | 不检查 |
| `dynamic_pointer_cast<T>(sp)` | `dynamic_cast` | 失败返回空 `shared_ptr` |
| `const_pointer_cast<T>(sp)` | `const_cast` | 不检查 |

C++14 无 `reinterpret_pointer_cast`（C++17）。

### 9.3 其它

| 接口 | 语义 |
|---|---|
| `get_deleter<D>(sp)` | 见 §7 |
| `operator<<(ostream&, const shared_ptr<T>&)` | 输出 `get()` |
| `cxx14::hash<shared_ptr<T> >` | 对 `get()` 取哈希 |
| `cxx14::owner_less<shared_ptr<T> >` / `<weak_ptr<T> >` / `<void>` | 按控制块定序的比较器 |
| `bad_weak_ptr` | `std::exception` 派生，`what()` 返回 `"bad_weak_ptr"` |

### 9.4 原子自由函数

C++11 的 `atomic_load` / `atomic_store` / `atomic_exchange` /
`atomic_compare_exchange_strong|weak`（各带 `_explicit`）共 11 个名字、
`shared_ptr` 与 `weak_ptr` 各一套。C++98 下用一把自旋锁保护整个 `shared_ptr`
对象的读写：

| 接口 | 语义 |
|---|---|
| `atomic_load(p)` | 返回 `*p` 的副本（加锁读） |
| `atomic_store(p, v)` | `*p = v`（加锁写） |
| `atomic_exchange(p, v)` | 交换并返回旧值 |
| `atomic_compare_exchange_strong(p, &expected, desired)` | 相等则写入，否则把当前值写回 `expected` |
| `atomic_is_lock_free(p)` | 本库恒为 `false`（锁实现） |

锁实现要点：锁对象必须**与 `shared_ptr` 实例关联**而不是全局一把锁，否则多线程
不同实例会互相阻塞；推荐用 `p` 的地址散列到固定槽位的锁表。

---

## 10. 实现要点

### 10.1 强异常安全的三处

1. `shared_ptr(Y* p)`：控制块分配失败必须 `delete p` 后再抛；
2. `reset(Y* p)`：用"构造临时 + `swap`"实现，失败时原对象不受影响；
3. `make_shared`：对象构造抛异常时释放整块内存，先 `destroy()` 控制块再释放。

### 10.2 构造顺序与 `enable_shared_from_this`

`shared_ptr` 接管对象后，必须检查 `T` 是否派生自 `enable_shared_from_this`，
若是则把控制块登记进去（只登记一次）。这段逻辑与 `weak_ptr` 强相关，见
[weak_ptr.md](weak_ptr.md) §5。

### 10.3 数组与 `void`

- `shared_ptr<void>` 合法：`get()` 返回 `void*`，`operator*` 不可用；
- `shared_ptr<T[]>` 属于 C++17 扩展，本库默认不启用（如需启用，`operator[]`
  与数组删除器要一并实现）。

### 10.4 计数溢出

`long` 溢出是未定义行为。`use_count` 达到 `LONG_MAX` 时不做保护（与
libstdc++ 一致），在文档中标注为"实际不可能触发"。

---

## 11. 边界与失败约束

| 场景 | 行为 |
|---|---|
| 同一裸指针构造两个 `shared_ptr` | 双重释放，未定义 |
| `shared_ptr<T>(new T)` | 合法但两次分配；优先 `make_shared` |
| 别名构造的 `p` 不是子对象 | 违反契约，`get()` 可能悬空 |
| `use_count()` 用于同步判断 | 不可靠：只是快照，且判断后可被其它线程改变 |
| `get()` 的指针被 `delete` | 双重释放 |
| 循环引用 | 永不释放，需一侧改 `weak_ptr` |
| `make_shared` + 长寿命 `weak_ptr` | 对象已析构但内存不还 |
| 并发读写同一个 `shared_ptr` 实例 | **数据竞争**：计数是原子的，实例本身不是 |
| 析构中抛异常 | `terminate` |

---

## 12. 测试矩阵

| 类别 | 用例 | 期望 |
|---|---|---|
| 构造 | 16 种构造逐一覆盖 | 状态与计数正确 |
| 空指针 | `shared_ptr<int> sp(cxx14::nullptr)` / `(int*)0` | 空，`use_count() == 0` |
| 别名 | 子对象指针 + 生命周期 | 父对象存活期间子指针有效 |
| 计数 | 拷贝/移动/`reset`/`swap` 后 `use_count` | 与预期一致 |
| 控制块 | 对象析构后仍有 `weak_ptr` | 对象已析构、内存未还、`lock()` 失败 |
| 删除器 | 有状态删除器 + `get_deleter` | 地址与调用次数正确 |
| 异常 | 控制块分配失败（注入 `bad_alloc`） | `p` 被删除、原值不变 |
| 并发 | 多线程并发拷贝/析构 | TSAN/helgrind 无竞争；计数最终为 0 |
| 原子函数 | `atomic_load/store/exchange/CAS` 压测 | 无丢失更新 |
| 负向编译 | `shared_ptr<T[]>`（未启用时）、错误的 `dynamic_pointer_cast` | 编译失败 |
| 泄漏 | 计数分配/释放 | 全部归还 |

并发用例至少覆盖：多线程同时 `shared_ptr` 拷贝构造、同时 `reset`、`weak_ptr::lock`
与 `release` 竞争。

---

## 13. 常见坑

1. **两次构造**：`shared_ptr<T> a(p); shared_ptr<T> b(p);` 两个控制块，两次释放。
2. **`use_count()` 当锁用**：它只是快照，判断完就可能失效。
3. **`make_shared` + `weak_ptr`**：内存回收被 `weak_ptr` 拖住，长生命周期缓存场景要留意。
4. **别名构造传错指针**：传了非子对象地址，`get()` 在父对象销毁后悬空。
5. **同一个 `shared_ptr` 跨线程裸读写**：需要外部锁或 §9.4 的原子函数。
6. **循环引用**：父子互持时把一方改成 `weak_ptr`。
7. **`reset` 的自赋值**：`sp.reset(sp.get())` 会先构造新 `shared_ptr` 再 `swap`，
   旧控制块释放后 `get()` 悬空；Debug 断言拦截。
