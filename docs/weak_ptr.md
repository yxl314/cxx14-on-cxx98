# weak_ptr 接口与实现规格

> **文档状态**：本文是移植早期（自研玩具版）的接口设计稿，部分实现细节
> （如 `rv<T>` 载体、`nullptr_t` 重载、控制块命名）已在最终实现中调整为
> **GCC 6.4 源码改造版**：命名空间 `cxx14`、移动用 `cxx14::tag<T>/rvalue<T>`、
> 空指针用 `cxx14::nullptr`、控制块保留 GCC 原名 `_Sp_counted_base` 等。
> 权威说明见 [`src/README.md`](../src/README.md)、[`docs/移植说明.md`](移植说明.md)；
> 行为以 `src/include/cxx14/` 与 `ctest`/GCC 测试集结果为准。

`weak_ptr` 是对 `shared_ptr` 所管对象的**非拥有观察者**：它共享控制块，但不
增加强引用计数，因此不阻止对象销毁；需要访问对象时必须先 `lock()` 提升成
`shared_ptr`。本库在 **C++98** 编译器上提供 **C++14 语义** 的 `cxx14::weak_ptr`，
并在此基础上实现 `enable_shared_from_this`。

> 目标语义：C++14 `std::weak_ptr`
> 实现基线：`-std=c++98`，GCC >= 4.1
> 命名空间：`cxx14`；头文件：包含模块聚合头 `cxx14/smart_ptr/smart_ptr.hpp`（weak_ptr 实现于该模块的 shared_ptr.hpp）

`weak_ptr` 本身只有两个指针那么宽，难点全在**与控制块的交互**：`lock()` 必须
原子地"检查 + 加一"，`expired()` 必须只看强计数，而控制块的存活期由弱计数决定。

配套文档：[shared_ptr.md](shared_ptr.md)（控制块设计见其 §3）、
[unique_ptr.md](unique_ptr.md)。

---

## 1. 定位与范围

### 1.1 它负责什么

- 观察 `shared_ptr` 管理的对象，不延长其生命周期；
- 安全地检测对象是否已销毁（`expired()`）并原子地取得所有权（`lock()`）；
- 作为 `enable_shared_from_this` 的内部存储，让对象能从自身取回 `shared_ptr`；
- 打破 `shared_ptr` 的循环引用。

### 1.2 与标准的关系

语义对齐 C++14。C++98 降级规则同 [unique_ptr.md](unique_ptr.md) §7：
无 `constexpr`/`noexcept`、无右值引用（用 `rv<T>`）；空指针用 `cxx14::nullptr`。

### 1.3 不在范围内

- `weak_from_this` 与 `shared_ptr::weak_type`（C++17）；
- `std::atomic<weak_ptr<T> >`（C++20）；本库只提供 C++11 风格的原子自由函数
  （见 [shared_ptr.md](shared_ptr.md) §9.4）。

---

## 2. 声明与成员类型

```cpp
namespace cxx14 {

template<class T> class weak_ptr;

}
```

| 成员类型 | 定义 | 说明 |
|---|---|---|
| `element_type` | `remove_extent<T>::type` | 与 `shared_ptr` 一致 |

| 内部成员 | 含义 |
|---|---|
| `ptr_` | 对象指针（可为 `0`；对象销毁后不保证仍有效，**不得**直接解引用） |
| `ctrl_` | 控制块指针（弱引用持有者） |

`sizeof(weak_ptr<T>) == 2 * sizeof(void*)`。

> 为什么不直接复用 `shared_ptr` 的成员？因为 `weak_ptr` 必须能在对象销毁后
> 继续持有控制块，`ptr_` 只是缓存，**只有 `lock()` 成功后才有意义**。

---

## 3. 构造与赋值

| 签名 | 前置条件 | 后置条件 | 异常 |
|---|---|---|---|
| `weak_ptr()` | — | 空，`use_count() == 0` | 不抛 |
| `weak_ptr(const weak_ptr& r)` | — | 共享控制块，弱计数 +1 | 不抛 |
| `weak_ptr(weak_ptr&& r)` | — | 接管，`r` 为空 | 不抛 |
| `template<class Y> weak_ptr(const shared_ptr<Y>& r)` | `Y*` 可转 `T*` | 共享控制块，弱计数 +1，**强计数不变** | 不抛 |
| `template<class Y> weak_ptr(const weak_ptr<Y>& r)` | 同上 | 同上 | 不抛 |
| `template<class Y> weak_ptr(weak_ptr<Y>&& r)` | 同上 | 接管 | 不抛 |
| `weak_ptr& operator=(const weak_ptr& r)` | — | 旧的弱 -1，新的弱 +1 | 不抛 |
| `weak_ptr& operator=(weak_ptr&& r)` | — | 同上（移动） | 不抛 |
| `template<class Y> weak_ptr& operator=(const shared_ptr<Y>& r)` | `Y*` 可转 `T*` | 同上 | 不抛 |
| `template<class Y> weak_ptr& operator=(const weak_ptr<Y>& r)` | 同上 | 同上 | 不抛 |
| `template<class Y> weak_ptr& operator=(weak_ptr<Y>&& r)` | 同上 | 同上 | 不抛 |

赋值实现 [MUST]：先在临时 `weak_ptr` 上完成"取引用"，再 `swap`，否则
`w = w` 或 `w = w.lock()` 这类写法会提前释放控制块。

---

## 4. 观察与修改

| 签名 | 契约 |
|---|---|
| `shared_ptr<T> lock() const` | 原子地"检查强计数非 0 + 加一"：成功返回持有该对象的 `shared_ptr`，失败返回空；**不抛** |
| `long use_count() const` | 强引用数；空或已过期返回 0 |
| `bool expired() const` | 等价 `use_count() == 0` |
| `bool owner_before(const shared_ptr<Y>&) const` | 按控制块地址定序 |
| `bool owner_before(const weak_ptr<Y>&) const` | 同上 |
| `void reset()` | 放弃观察：弱计数 -1，置空 |
| `void swap(weak_ptr&) const` | 交换两个成员，不抛 |

`expired()` 与 `lock()` 的区别 [MUST]：

```cpp
if (!w.expired()) {          // 错误：检查完可能立刻销毁
  shared_ptr<T> sp = w.lock();
}
shared_ptr<T> sp = w.lock(); // 正确：一次原子操作
if (sp) { /* 使用 */ }
```

`expired()` 只适合"提示"或日志；任何需要访问对象的场景都必须用 `lock()`。

---

## 5. `enable_shared_from_this` 的实现

### 5.1 类定义

```cpp
template<class T>
class enable_shared_from_this {
protected:
  enable_shared_from_this() {}
  enable_shared_from_this(const enable_shared_from_this&) {}
  enable_shared_from_this& operator=(const enable_shared_from_this&) { return *this; }
  ~enable_shared_from_this() {}

public:
  shared_ptr<T> shared_from_this() { return shared_ptr<T>(weak_this_); }
  shared_ptr<const T> shared_from_this() const { return shared_ptr<const T>(weak_this_); }

private:
  template<class U>
  void weak_assign(U* p, sp_counted_base* c) {
    if (weak_this_.expired()) {        // 只登记第一次
      weak_this_.ptr_  = p;
      weak_this_.ctrl_ = c;
      c->weak_add_ref();
    }
  }

  template<class U> friend class shared_ptr;
  mutable weak_ptr<T> weak_this_;
};
```

`shared_from_this()` 走的是 `shared_ptr(const weak_ptr<Y>&)` 构造，因此
对象未接管时 `weak_this_` 为空 → 抛 `bad_weak_ptr`。

### 5.2 接管时机

`shared_ptr` 在**成功接管对象之后**调用登记逻辑：

```cpp
template<class Y>
shared_ptr(Y* p) {
  ctrl_ = new sp_counted_ptr<Y>(p);
  ptr_  = p;
  enable_shared_from_this_if_any(p, ctrl_);   // SFINAE 探测基类
}
```

C++98 探测手段：`__is_base_of<enable_shared_from_this<U>, U>`（GCC 内建）或
重载决议；探测失败则什么也不做。

### 5.3 关键规则

| 场景 | 结果 |
|---|---|
| 对象已由 `shared_ptr` 接管 | `shared_from_this()` 返回有效 `shared_ptr` |
| 对象在栈上 / 未接管 | 抛 `bad_weak_ptr` |
| 在构造函数中调用 | 抛 `bad_weak_ptr`（此时尚未登记） |
| 在析构函数中调用 | 抛或返回过期对象，**禁止** |
| 多次 `shared_ptr` 接管同一对象 | 只有第一次登记生效 |
| 多重继承 | `enable_shared_from_this` 必须唯一、可访问 |

`weak_from_this()`（C++17）本库不提供；需要弱引用时用
`weak_ptr<T> w(p->shared_from_this())` 或让对象自己存一个 `weak_ptr`。

---

## 6. 与控制块的交互

### 6.1 `lock()` 的原子路径

```cpp
shared_ptr<T> lock() const {
  sp_counted_base* c = ctrl_;
  if (!c) return shared_ptr<T>();
  if (!c->add_ref_lock()) return shared_ptr<T>();  // 原子：0 则失败，否则 +1
  shared_ptr<T> r;                                  // 空构造后直接接管
  r.ptr_  = ptr_;
  r.ctrl_ = c;
  return r;
}
```

`add_ref_lock()` 必须用 CAS 循环实现：

```cpp
bool add_ref_lock() {
  long old = load(use_);
  for (;;) {
    if (old == 0) return false;
    if (cas(&use_, old, old + 1)) return true;
    old = load(use_);
  }
}
```

禁止写成"先 `use_count()` 判断再 `add_ref()`"：两步之间对象可能被销毁。

### 6.2 隐式弱引用

控制块构造时 `weak_ = 1`，这个"1"代表"只要有强引用就可能还有 `weak_ptr` 在
观察"这件事本身。因此：

- 强计数归零 → 析构对象（`dispose()`），但控制块不释放；
- 弱计数归零 → 释放控制块（`destroy()`）。

`weak_ptr` 的构造使 `weak_++`，`reset`/析构使 `weak_--`。详见
[shared_ptr.md](shared_ptr.md) §3.2。

---

## 7. C++14 到 C++98 的差异

| 标准接口 | 本库 | 原因 |
|---|---|---|
| `weak_ptr()` 的 `constexpr` | 无 | C++98 无 `constexpr` |
| `weak_ptr(shared_ptr&&)` | `weak_ptr(rv<shared_ptr<Y> >)` | 无右值引用 |
| `nullptr_t` | `cxx14::nullptr_t` + `cxx14::nullptr` | 与 `unique_ptr` 共用同一个模拟类型 |
| `weak_from_this` | 不提供 | C++17 |
| `weak_type` | 不提供 | C++17 |

---

## 8. 实现要点

### 8.1 过期后的 `ptr_`

对象销毁后 `ptr_` 不清零（清零需要原子写，且无观察者能安全读它）。因此：

- `ptr_` 只允许在 `lock()` 成功后使用；
- `weak_ptr` 的所有公开接口都不解引用 `ptr_`。

### 8.2 与 `shared_ptr` 的构造对称性

`shared_ptr` 需要能访问 `weak_ptr` 的成员（`ptr_`、`ctrl_`）来完成"从弱到强"
的构造；`weak_ptr` 也需要访问 `shared_ptr` 的成员。两者互相 `friend`，
并把"直接接管"的私有构造函数开放给彼此。

### 8.3 C++98 下的线程安全

`weak_ptr` 自身不是线程安全的：同一个 `weak_ptr` 实例被多线程并发读写仍是数据
竞争（与 `shared_ptr` 相同）。原子性只保证"不同实例指向同一控制块"时的计数正确。

---

## 9. 边界与失败约束

| 场景 | 行为 |
|---|---|
| 对空 `weak_ptr` 调 `lock()` | 返回空，不抛 |
| 对过期 `weak_ptr` 调 `lock()` | 返回空，不抛 |
| 用过期 `weak_ptr` 构造 `shared_ptr` | 抛 `bad_weak_ptr` |
| `lock()` 后不判空直接解引用 | 未定义（空指针解引用） |
| 从临时 `shared_ptr` 构造 `weak_ptr` | 临时销毁后立即过期 |
| 让 `weak_ptr` 比被观察对象活得久 | 合法，但 `lock()` 永远失败 |
| 循环引用 | `weak_ptr` 本身不制造循环，但两方都用 `shared_ptr` 才会 |
| 在析构函数里 `shared_from_this()` | 未定义/抛异常 |

---

## 10. 测试矩阵

| 类别 | 用例 | 期望 |
|---|---|---|
| 构造 | 默认 / 从 `shared_ptr` / 拷贝 / 移动 / 转换 | 计数与状态正确 |
| 计数 | 构造与析构 `weak_ptr` 后 `use_count` 不变 | 强计数不受影响 |
| 过期 | 最后一个 `shared_ptr` 销毁后 | `expired() == true`，`lock()` 返回空 |
| lock | 有效期内 `lock()` | 返回非空，且计数 +1 |
| 并发 | 多线程 `lock()` vs 最后一个 `release()` | 要么拿到非空，要么 `bad_weak_ptr`/空，不崩溃、不泄漏 |
| 定序 | `owner_before` 与 `shared_ptr` 版本一致 | 严格弱序一致 |
| ESFT | 接管后 `shared_from_this()` | 返回有效指针，计数正确 |
| ESFT 负例 | 栈对象 / 构造中调用 | 抛 `bad_weak_ptr` |
| 临时对象 | `weak_ptr<T> w(shared_ptr<T>(new T))` | `w.expired() == true` |
| 泄漏 | 对象析构后仍有 `weak_ptr`，再全部释放 | 控制块最终释放 |

并发用例重点：`add_ref_lock` 的 CAS 循环在"计数恰好归零"的竞争窗口下必须
稳定返回失败，不能出现"加一成功但对象已析构"。

---

## 11. 常见坑

1. **`expired()` 之后再 `lock()`**：中间可能被销毁，必须直接用 `lock()` 的返回值。
2. **`lock()` 结果不判空**：空 `shared_ptr` 解引用是未定义行为。
3. **临时 `shared_ptr` 构造 `weak_ptr`**：`weak_ptr<T> w(shared_ptr<T>(new T));`
   临时销毁后立刻过期。
4. **循环引用**：两个对象都用 `shared_ptr` 互持时永不释放；把"反向"那一侧改成
   `weak_ptr`。
5. **在构造函数里 `shared_from_this()`**：此时尚未登记，必抛。
6. **把 `weak_ptr` 当缓存**：它不延长生命周期，"缓存"要用 `shared_ptr`。
7. **同一个 `weak_ptr` 跨线程裸读写**：仍需要外部同步。
