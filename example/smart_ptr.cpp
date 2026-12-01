// ===========================================================================
// ② 智能指针（unique_ptr / shared_ptr / weak_ptr / <memory>）示例
//
// 依据：docs/cxx14差分-03-智能指针.md、docs/cxx14模拟-03-智能指针.md 与
//       <cxx14/smart_ptr/smart_ptr.hpp> 头注释。
//
// 本域的教学重点：
//   * unique_ptr：独占所有权、数组特化、自定义删除器、工厂 make_unique；
//   * shared_ptr：共享所有权 + 引用计数、别名构造、同类型/跨类型转型、
//     get_deleter、owner_less、原子自由函数（只有 seq_cst 形态）；
//   * weak_ptr：观察者（不增加计数）、lock/expired、打破循环引用；
//   * enable_shared_from_this：对象内部安全地取得指向自身的 shared_ptr；
//   * <memory> 支撑设施：default_delete / pointer_traits / allocator_traits /
//     uninitialized_copy_n / allocator_arg；
//   * 移动一律 cxx14::move(x) + 消费端 `const cxx14::tag<T>&`（C++98 没有
//     T&&，库不伪造右值引用）；被移动后的源对象"有效但内容未指定"，示例只
//     检查"源指针变为空/仍可安全析构"这类库实现保证的状态。
//
// 诚实边界（C/D 类，代码中不出现，这里只说明）：
//   * D 类不提供：auto_ptr、shared_ptr::unique()、get_temporary_buffer /
//     return_temporary_buffer、raw_storage_iterator、allocator<void>
//     （后者的 C++98 形态属复用范畴，见文档）；
//   * C 类不提供：shared_ptr 原子接口的弱序形态（memory_order 形参 /
//     *_explicit / volatile 重载）；
//   * make_unique / make_shared / allocate_shared 变参上限 0~8 元（B 类）；
//   * C++98 没有移动构造函数：make_unique 返回 cxx14::rvalue<unique_ptr<...> >
//     载体，必须**直接初始化**接收（`unique_ptr<T> p(make_unique<T>(...))`），
//     写 `= make_unique<T>(...)` 在 C++98 会因要求可访问拷贝构造而失败。
// ===========================================================================

#include "examples.hpp"

#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <string>

namespace
{

// ---------------------------------------------------------------------------
// 演示用类型
// ---------------------------------------------------------------------------
// 带存活计数的资源类型：用 alive 计数直观看到 RAII 的构造/析构平衡。
struct Widget
{
  static int alive;
  int id;
  explicit Widget(int v) : id(v) { ++alive; }
  ~Widget() { --alive; }
};
int Widget::alive = 0;

// 带 8 个整型构造实参的类型：演示 make_unique / make_shared 的 8 元上限。
struct Sum
{
  int total;
  Sum(int a1, int a2, int a3) : total(a1 + a2 + a3) {}
  Sum(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
      : total(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
  }
};

// 自定义删除器：记录被调用次数（函数的"释放责任"可观察）。
struct CountingDeleter
{
  int *count;
  explicit CountingDeleter(int *c) : count(c) {}
  void operator()(int *p) const
  {
    ++*count;
    delete p;
  }
};

// 多态层次：用于 shared_ptr 的跨类型构造 / static/dynamic_pointer_cast。
struct Base
{
  virtual ~Base() {}
  virtual const char *kind() const { return "Base"; }
};

struct Derived : Base
{
  virtual const char *kind() const { return "Derived"; }
  int extra;
  Derived() : extra(7) {}
};

// enable_shared_from_this：对象内部取得"指向自己的 shared_ptr"。
struct Node : public cxx14::enable_shared_from_this<Node>
{
  int value;
  explicit Node(int v) : value(v) {}
};

// ---------------------------------------------------------------------------
// 1. 移动语义的 C++98 写法：cxx14::move(x) + 消费端 const cxx14::tag<T>&
//    演示什么：给用户自定义类型实现"移动构造/移动赋值"的标准写法——
//               消费端形参写 `const cxx14::tag<T>&`，调用点写 `cxx14::move(x)`。
//    为什么：C++98 没有右值引用。库用 tag<T>（一条完整表达式内的借用凭证）
//               复刻 C++14 的移动调用点形状：
//                 C++14:  T y(std::move(x));    T(T&& x) { ... }
//                 C++98:  T y(cxx14::move(x)); T(const cxx14::tag<T>& x) { ... }
//               被标记对象必须允许被搬空：tag<T>::get() 即使从 const tag 上取也
//               返回**可写** T&，消费端负责把源对象置为"有效但内容未指定"。
//    边界与坑：
//      * tag 只是借用凭证，不拥有对象；不要跨语句保存 tag（需要存包装时用
//        cxx14::rvalue<T> 载体，工厂函数就是这么返回的）；
//      * 移动后源对象必须仍可析构（示例把源指针置 0 并让析构 delete[] 0 安全）；
//      * 普通左值不会隐式触发移动：必须显式 cxx14::move(x)（tag 构造 explicit）。
// ---------------------------------------------------------------------------
struct Buffer
{
  int *data;
  int size;

  explicit Buffer(int n) : data(new int[n]), size(n)
  {
    for (int i = 0; i < n; ++i)
      data[i] = i;
  }

  // 移动构造的消费端：从 tag 中取出源对象，窃取资源并把源置空。
  Buffer(const cxx14::tag<Buffer> &other)
      : data(other.get().data), size(other.get().size)
  {
    other.get().data = 0; // 被移动对象进入"有效但内容未指定"状态
    other.get().size = 0;
  }

  // 移动赋值的消费端：先释放自身资源，再窃取源资源。
  Buffer &operator=(const cxx14::tag<Buffer> &other)
  {
    if (data != other.get().data)
      {
        delete[] data;
        data = other.get().data;
        size = other.get().size;
        other.get().data = 0;
        other.get().size = 0;
      }
    return *this;
  }

  ~Buffer() { delete[] data; }

private:
  // C++98 用"私有声明、不定义"表达 C++11 的 = delete：禁止拷贝。
  Buffer(const Buffer &);
  Buffer &operator=(const Buffer &);
};

// 通用消费端形参写法：函数接收 tag 载体，在函数内完成移动。
void
take_buffer(const cxx14::tag<Buffer> &tagged)
{
  Buffer local(tagged);
  std::printf("    take_buffer 内 local.size = %d（已接管资源）\n", local.size);
}

void
demo_tag_move()
{
  std::printf("1. 移动语义的 C++98 写法：cxx14::move + const cxx14::tag<T>&\n");
  Buffer a(3);
  std::printf("  Buffer a(3)：a.size = %d\n", a.size);
  Buffer b(cxx14::move(a)); // tag 移动构造
  std::printf("  Buffer b(cxx14::move(a))：b.size = %d，a.size = %d"
              "（源被搬空、仍可安全析构）\n",
              b.size, a.size);

  Buffer c(2);
  c = cxx14::move(b); // tag 移动赋值
  std::printf("  c = cxx14::move(b)：c.size = %d，b.size = %d\n", c.size,
              b.size);

  take_buffer(cxx14::move(c)); // 消费端形参写法
  std::printf("  take_buffer 消费后 c.size = %d（调用方不再持有资源）\n",
              c.size);
}

// ---------------------------------------------------------------------------
// 2. unique_ptr：独占所有权（不可拷贝，只能显式 tag 移动）
//    演示什么：get/operator*/operator->/bool、reset/release/swap、析构时机。
//    为什么：unique_ptr 是默认的"拥有资源"表达方式；C++14 用移动转移所有权，
//               C++98 用 cxx14::move 显式标记 + tag 消费。
//    边界与坑：
//      * unique_ptr 拷贝构造函数被删除（私有声明），只能 tag 移动；
//      * release() 交出裸指针后必须自己 delete（示例立即 delete）；
//      * 移动后的源 unique_ptr 处于"空"状态（get()==0），仍可安全析构/赋值。
// ---------------------------------------------------------------------------
void
demo_unique_ptr_basics()
{
  std::printf("2. unique_ptr：独占所有权（不可拷贝，只能 tag 移动）\n");
  {
    cxx14::unique_ptr<Widget> up(new Widget(1));
    std::printf("  Widget::alive = %d，up->id = %d，*up 可用 = %s，"
                "operator bool = %s\n",
                Widget::alive, up->id, "是", up ? "真" : "假");

    up.reset(new Widget(2)); // reset 释放旧对象、接管新对象
    std::printf("  reset(new Widget(2))：alive = %d，up->id = %d\n",
                Widget::alive, up->id);

    Widget *raw = up.release(); // release：放弃所有权，不析构
    std::printf("  release()：up.get() == 0 = %s，alive = %d（对象仍活着）\n",
                up.get() == 0 ? "是" : "否", Widget::alive);
    delete raw; // release 之后由调用方负责释放
    std::printf("  delete raw 后 alive = %d\n", Widget::alive);

    // C++14 移动构造/移动赋值的 C++98 等价写法：
    cxx14::unique_ptr<Widget> a(new Widget(3));
    cxx14::unique_ptr<Widget> b(cxx14::move(a)); // 移动构造：a 变空
    std::printf("  b(cxx14::move(a))：b->id = %d，a.get() == 0 = %s，"
                "a 仍可安全析构 = 是\n",
                b->id, a.get() == 0 ? "是" : "否");

    cxx14::unique_ptr<Widget> c;
    c = cxx14::move(b); // 移动赋值：b 变空
    std::printf("  c = cxx14::move(b)：c->id = %d，b.get() == 0 = %s\n", c->id,
                b.get() == 0 ? "是" : "否");

    a.swap(c); // swap 交换所有权
    std::printf("  a.swap(c) 后：a->id = %d，c.get() == 0 = %s\n", a->id,
                c.get() == 0 ? "是" : "否");
  }
  std::printf("  离开作用域后 Widget::alive = %d（全部由 unique_ptr 析构）\n",
              Widget::alive);
}

// ---------------------------------------------------------------------------
// 3. unique_ptr 工厂 / 数组 / 自定义删除器 / 派生到基类转换
//    演示什么：make_unique 0~8 元、unique_ptr<T[]> 下标、自定义删除器 +
//               get_deleter、unique_ptr<Derived> → unique_ptr<Base>。
//    边界与坑：
//      * make_unique 上限 8 元（B 类）；返回载体，必须直接初始化接收；
//      * unique_ptr<T[]> 用 delete[] 释放（默认 default_delete<T[]>）；
//      * 派生到基类转换要求基类有虚析构（否则 delete 不完整类型是未定义行为）；
//      * 无 make_unique 的 C++11 形态限制：数组已知长度被禁用（静态断言）。
// ---------------------------------------------------------------------------
void
demo_unique_ptr_factory()
{
  std::printf("3. unique_ptr 工厂/数组/自定义删除器\n");

  // make_unique 0~8 元：0 元、3 元、8 元（B 类上限）各演示一档。
  cxx14::unique_ptr<Sum> s0(cxx14::make_unique<Sum>(0, 0, 0));
  cxx14::unique_ptr<Sum> s3(cxx14::make_unique<Sum>(1, 2, 3));
  cxx14::unique_ptr<Sum> s8(cxx14::make_unique<Sum>(1, 2, 3, 4, 5, 6, 7, 8));
  std::printf("  make_unique<Sum>：0+0+0=%d，1+2+3=%d，1..8=%d（8 元上限）\n",
              s0->total, s3->total, s8->total);

  // unique_ptr<T[]>：数组特化，支持下标、用 delete[] 释放。
  cxx14::unique_ptr<int[]> arr(cxx14::make_unique<int[]>(4));
  for (int i = 0; i < 4; ++i)
    arr[i] = i * i;
  std::printf("  unique_ptr<int[]>(make_unique<int[]>(4))：arr[3] = %d"
              "（delete[] 语义）\n",
              arr[3]);

  // 自定义删除器：所有权策略可替换；get_deleter 可读取删除器状态。
  int deletions = 0;
  {
    cxx14::unique_ptr<int, CountingDeleter> guarded(
        new int(42), CountingDeleter(&deletions));
    std::printf("  自定义删除器：*guarded = %d，get_deleter().count 指向 = %s\n",
                *guarded, guarded.get_deleter().count == &deletions ? "是" : "否");
  }
  std::printf("  离开作用域后 deletions = %d（删除器被调用一次）\n",
              deletions);

  // 派生到基类：unique_ptr<Derived> → unique_ptr<Base>（要求 Base 虚析构）。
  cxx14::unique_ptr<Derived> dp(new Derived());
  cxx14::unique_ptr<Base> bp(cxx14::move(dp));
  std::printf("  unique_ptr<Derived> → unique_ptr<Base>：kind() = %s，"
              "dp.get() == 0 = %s\n",
              bp->kind(), dp.get() == 0 ? "是" : "否");
}

// ---------------------------------------------------------------------------
// 4. shared_ptr / weak_ptr：共享所有权与观察者
//    演示什么：make_shared、拷贝共享、use_count、reset、weak_ptr 的
//               expired/lock/use_count、enable_shared_from_this、别名构造。
//    为什么：shared_ptr 用控制块引用计数共享对象；weak_ptr 不增加计数，
//               用来观察或打破循环引用。
//    边界与坑：
//      * 不提供 shared_ptr::unique()（C++17 废弃/C++20 移除，D 类）；
//      * use_count() 只是瞬时观测值，不能用于同步判断（并发下无意义）；
//      * weak_ptr::lock() 在对象已销毁时返回空 shared_ptr；
//      * make_shared<T> 把对象和控制块一次分配，allocate_shared 用自定义
//        分配器；两者变参上限 0~8 元（B 类）。
// ---------------------------------------------------------------------------
void
demo_shared_and_weak()
{
  std::printf("4. shared_ptr / weak_ptr：共享所有权与观察者\n");

  cxx14::shared_ptr<Widget> sp = cxx14::make_shared<Widget>(10);
  std::printf("  make_shared<Widget>(10)：sp->id = %d，use_count = %ld\n",
              sp->id, (long)sp.use_count());
  {
    cxx14::shared_ptr<Widget> copy(sp); // 拷贝共享：计数 +1
    std::printf("  拷贝后：copy.use_count = %ld（copied use_count 与 sp 共享）\n",
                (long)copy.use_count());
  }
  std::printf("  拷贝销毁后：sp.use_count = %ld\n", (long)sp.use_count());

  // weak_ptr：观察但不拥有；lock() 成功时临时提升为 shared_ptr。
  cxx14::weak_ptr<Widget> wp(sp);
  std::printf("  weak_ptr：expired = %s，use_count = %ld（不增加强引用计数）\n",
              wp.expired() ? "是" : "否", (long)wp.use_count());
  {
    cxx14::shared_ptr<Widget> locked =
        wp.lock(); // 观察成功：临时提升为 shared_ptr（作用域结束即释放）
    std::printf("  wp.lock() 成功：locked->id = %d\n", locked->id);
  }
  sp.reset(); // 释放最后一个强引用
  cxx14::shared_ptr<Widget> gone = wp.lock();
  std::printf("  sp.reset() 后：wp.expired = %s，lock() 为空 = %s\n",
              wp.expired() ? "是" : "否", gone.get() == 0 ? "是" : "否");

  // enable_shared_from_this：类内部需要 shared_ptr 时安全地取得。
  cxx14::shared_ptr<Node> node = cxx14::make_shared<Node>(42);
  {
    cxx14::shared_ptr<Node> self = node->shared_from_this();
    std::printf("  enable_shared_from_this：self->value = %d，"
                "use_count = %ld（node + self）\n",
                self->value, (long)self.use_count());
  }
  std::printf("  shared_from_this 临时对象析构后：use_count = %ld\n",
              (long)node.use_count());

  // 别名构造（aliasing constructor）：共享所有权、指向不同子对象。
  cxx14::shared_ptr<Widget> owner = cxx14::make_shared<Widget>(77);
  cxx14::shared_ptr<int> alias(owner, &owner->id);
  std::printf("  别名构造：*alias = %d，owner.use_count = %ld"
              "（alias 共享 owner 的控制块）\n",
              *alias, (long)owner.use_count());

  // make_shared 8 元上限（B 类）：一次分配里就地构造。
  cxx14::shared_ptr<Sum> big =
      cxx14::make_shared<Sum>(1, 2, 3, 4, 5, 6, 7, 8);
  std::printf("  make_shared<Sum>(1..8) 8 元上限：total = %d\n", big->total);

  // allocate_shared：用自定义分配器分配对象+控制块（A 类设施）。
  cxx14::shared_ptr<Widget> asp =
      cxx14::allocate_shared<Widget>(std::allocator<Widget>(), 88);
  std::printf("  allocate_shared<Widget>(std::allocator)：asp->id = %d，"
              "use_count = %ld\n",
              asp->id, (long)asp.use_count());

  // bad_weak_ptr：用"已过期/空 weak_ptr"构造 shared_ptr 会抛异常。
  cxx14::weak_ptr<Widget> empty_wp;
  try
    {
      cxx14::shared_ptr<Widget> bad(empty_wp);
      std::printf("  空 weak_ptr 构造 shared_ptr 未抛异常（不应发生）\n");
    }
  catch (const cxx14::bad_weak_ptr &e)
    {
      std::printf("  空 weak_ptr 构造 shared_ptr 抛 cxx14::bad_weak_ptr：%s\n",
                  e.what());
    }
}

// ---------------------------------------------------------------------------
// 5. 转型 / get_deleter / owner_less / 原子自由函数
//    演示什么：static/dynamic/const_pointer_cast、shared_ptr<void> 类型擦除、
//               get_deleter、owner_less 作关联容器比较器、
//               atomic_load/store/exchange/compare_exchange_strong（shared_ptr
//               专用原子自由函数）。
//    为什么：shared_ptr 指针类型可安全转换（共享同一控制块）；owner_less 按
//               **所有权**（控制块地址）比较，用于把 shared_ptr 放进关联容器；
//               多线程共享 shared_ptr 对象本身时要用原子自由函数，不能直接
//               赋值/读取同一个 shared_ptr。
//    边界与坑：
//      * atomic 自由函数只有单一 seq_cst（没有 memory_order 形参、没有
//        *_explicit、没有 volatile 重载，C 类）；本示例单线程演示其 API 形态；
//      * dynamic_pointer_cast 依赖 RTTI；
//      * owner_less 的排序依赖控制块地址，**不要打印元素顺序**（示例只打印
//        size / 查找结果）。
// ---------------------------------------------------------------------------
void
demo_casts_and_memory()
{
  std::printf("5. 转型 / get_deleter / owner_less / shared_ptr 原子自由函数\n");

  // 跨类型构造 + static_pointer_cast / dynamic_pointer_cast。
  cxx14::shared_ptr<Derived> dp = cxx14::make_shared<Derived>();
  cxx14::shared_ptr<Base> bp(dp); // 隐式向上转换：共享控制块
  cxx14::shared_ptr<void> erased(bp); // 类型擦除到 void
  cxx14::shared_ptr<Base> back =
      cxx14::static_pointer_cast<Base>(erased);
  std::printf("  shared_ptr<void> 擦除再 static_pointer_cast：kind() = %s，"
              "use_count = %ld\n",
              back->kind(), (long)back.use_count());

  cxx14::shared_ptr<Derived> down =
      cxx14::dynamic_pointer_cast<Derived>(bp);
  cxx14::shared_ptr<Base> plain = cxx14::make_shared<Base>();
  cxx14::shared_ptr<Derived> not_derived =
      cxx14::dynamic_pointer_cast<Derived>(plain);
  std::printf("  dynamic_pointer_cast：Derived 命中 = %s，纯 Base 转 Derived "
              "为空 = %s\n",
              down.get() != 0 ? "是" : "否",
              not_derived.get() == 0 ? "是" : "否");

  // const_pointer_cast：去掉 const（共享控制块）。
  cxx14::shared_ptr<const Widget> cw = cxx14::make_shared<Widget>(55);
  cxx14::shared_ptr<Widget> mw = cxx14::const_pointer_cast<Widget>(cw);
  mw->id = 56;
  std::printf("  const_pointer_cast：修改后 cw->id = %d，use_count = %ld\n",
              cw->id, (long)mw.use_count());

  // get_deleter：shared_ptr 的删除器可被查询（要求删除器类型完整、RTTI）。
  int deletions = 0;
  {
    cxx14::shared_ptr<int> p(new int(9), CountingDeleter(&deletions));
    CountingDeleter *d = cxx14::get_deleter<CountingDeleter>(p);
    std::printf("  get_deleter<CountingDeleter> 命中 = %s\n",
                d != 0 && d->count == &deletions ? "是" : "否");
  }
  std::printf("  作用域结束 deletions = %d\n", deletions);

  // owner_less：按所有权比较，可作 set/map 的比较器；同一对象的两份
  // shared_ptr 在 owner_less 下等价（set 去重）。
  {
    typedef cxx14::shared_ptr<int> IPtr;
    typedef cxx14::set<IPtr, cxx14::owner_less<IPtr> > OwnerSet;
    IPtr a(new int(1));
    IPtr b(new int(2));
    IPtr a2(a); // 与 a 共享所有权
    OwnerSet owned;
    owned.insert(a);
    owned.insert(a2);
    owned.insert(b);
    std::printf("  owner_less 作 set 比较器：插入 a、a 的拷贝、b 后 size = %ld"
                "（a 与拷贝 owns 相同，去重）\n",
                (long)owned.size());
  }

  // shared_ptr 原子自由函数：只有单一 seq_cst 形态（函数名不带 _explicit、
  // 不带 memory_order 形参）。单线程演示 API 形态；多线程用法见并发示例。
  cxx14::shared_ptr<int> ap = cxx14::make_shared<int>(1);
  cxx14::shared_ptr<int> loaded = cxx14::atomic_load(&ap);
  std::printf("  atomic_load：*loaded = %d，use_count = %ld\n", *loaded,
              (long)ap.use_count());
  cxx14::atomic_store(&ap, cxx14::make_shared<int>(2));
  std::printf("  atomic_store 后 *ap = %d\n", *ap);
  cxx14::shared_ptr<int> old =
      cxx14::atomic_exchange(&ap, cxx14::make_shared<int>(3));
  std::printf("  atomic_exchange：旧值 = %d，新值 = %d\n", *old, *ap);

  cxx14::shared_ptr<int> expected = ap; // 期望值 3
  bool cas_ok = cxx14::atomic_compare_exchange_strong(
      &ap, &expected, cxx14::make_shared<int>(4));
  std::printf("  atomic_compare_exchange_strong 命中 = %s，*ap = %d\n",
              cas_ok ? "是" : "否", *ap);
}

// ---------------------------------------------------------------------------
// 6. <memory> 支撑设施：default_delete / pointer_traits / allocator_traits /
//    uninitialized_copy_n / allocator_arg
//    演示什么：default_delete 直接调用、pointer_traits<T*>::pointer_to、
//               allocator_traits 的 allocate/construct/destroy/deallocate、
//               uninitialized_copy_n（未初始化内存上的复制）、allocator_arg_t。
//    为什么：这些是智能指针/容器的"分配器设施"；理解它们才知道
//               allocate_shared 与 make_shared 的差别（一次分配 vs 分开分配）。
//    边界与坑：
//      * allocate/deallocate 必须严格配对，示例成对出现；
//      * uninitialized_copy_n 只负责在未初始化存储上"构造"，对象生命周期
//        需由调用方 manage（示例用数组，元素是 int，无需显式销毁）；
//      * 不提供 get_temporary_buffer/raw_storage_iterator（D 类）。
// ---------------------------------------------------------------------------
void
demo_memory_facilities()
{
  std::printf("6. <memory> 支撑设施\n");

  // default_delete：默认删除器，可直接调用（unique_ptr 的默认 Deleter）。
  cxx14::default_delete<int> del;
  int *raw = new int(5);
  del(raw); // 等价 delete raw
  std::printf("  default_delete<int>()(new int(5)) 已释放（指针不再访问）\n");

  // pointer_traits<T*>::pointer_to：从对象引用得到指针（花式指针设施的基座）。
  int value = 7;
  int *pv = cxx14::pointer_traits<int *>::pointer_to(value);
  std::printf("  pointer_traits<int*>::pointer_to(value) 指回原对象 = %s\n",
              pv == &value ? "是" : "否");

  // allocator_traits：统一分配器接口（allocate/construct/destroy/deallocate）。
  std::allocator<Widget> alloc;
  typedef cxx14::allocator_traits<std::allocator<Widget> > Traits;
  Widget *slot = Traits::allocate(alloc, 1);
  Traits::construct(alloc, slot, 123); // 在原始内存上构造
  std::printf("  allocator_traits：allocate + construct 后 slot->id = %d\n",
              slot->id);
  Traits::destroy(alloc, slot);
  Traits::deallocate(alloc, slot, 1);
  std::printf("  destroy + deallocate 成对完成\n");

  // uninitialized_copy_n：把 [first, first+n) 复制构造到未初始化存储。
  int src[3] = {1, 2, 3};
  int dst[3] = {0, 0, 0};
  cxx14::uninitialized_copy_n(src, 3, dst);
  std::printf("  uninitialized_copy_n：dst = %d %d %d\n", dst[0], dst[1],
              dst[2]);

  // allocator_arg_t / allocator_arg：把分配器作为首个构造实参的标签类型。
  std::printf("  allocator_arg_t 是空 tag 类型（sizeof = %d、对象 allocator_arg "
              "可用）\n",
              (int)sizeof(cxx14::allocator_arg_t));
}

} // namespace

void
example_smart_ptr()
{
  demo_tag_move();
  demo_unique_ptr_basics();
  demo_unique_ptr_factory();
  demo_shared_and_weak();
  demo_casts_and_memory();
  demo_memory_facilities();
  std::printf("② 智能指针示例结束。\n");
}
