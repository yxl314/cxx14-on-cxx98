// cxx14::smart_ptr 使用示例（纯 C++98 编译）。
//
// 演示：unique_ptr（独占、工厂、数组、自定义删除器）、shared_ptr（共享、弱引用、
// enable_shared_from_this、别名构造、转型）、weak_ptr（观察、lock、过期检测）。

#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <cstdlib>

namespace
{

struct Widget
{
  explicit Widget(int v) : value(v) { std::printf("Widget(%d) 构造\n", value); }
  ~Widget() { std::printf("Widget(%d) 析构\n", value); }
  int value;
};

struct Deleter
{
  void
  operator()(int *p) const
  {
    std::printf("自定义删除器释放 %d\n", *p);
    delete p;
  }
};

struct Node : public cxx14::enable_shared_from_this<Node>
{
  explicit Node(int v) : value(v) {}
  int value;
};

int checks = 0;

void
check(bool ok, const char *what)
{
  ++checks;
  if (!ok)
    {
      std::printf("FAIL: %s\n", what);
      std::exit(1);
    }
}

} // namespace

int
main()
{
  // ---- unique_ptr -------------------------------------------------------
  cxx14::unique_ptr<Widget> up(new Widget(1));
  check(up.get() != 0 && up->value == 1, "unique_ptr 持有对象");

  // 工厂（C++98 无移动语义，make_unique 返回 rvalue 载体，直接初始化）
  cxx14::unique_ptr<Widget> up2(cxx14::make_unique<Widget>(2));
  check(up2->value == 2, "make_unique");

  // 转移所有权：C++98 用 cxx14::move 显式标记
  cxx14::unique_ptr<Widget> up3(cxx14::move(up2));
  check(up2.get() == 0 && up3->value == 2, "move 转移所有权");

  // 数组形态
  cxx14::unique_ptr<int[]> arr(new int[4]);
  for (int i = 0; i < 4; ++i)
    arr[i] = i * i;
  check(arr[3] == 9, "unique_ptr<T[]> 下标");

  // 自定义删除器
  cxx14::unique_ptr<int, Deleter> guarded(new int(7), Deleter());
  check(*guarded == 7, "自定义删除器构造");

  // ---- shared_ptr / weak_ptr ------------------------------------------
  cxx14::shared_ptr<Widget> sp1(cxx14::make_shared<Widget>(3));
  check(sp1.use_count() == 1, "make_shared use_count");

  cxx14::shared_ptr<Widget> sp2(sp1); // 共享
  cxx14::weak_ptr<Widget> wp(sp1);    // 观察
  check(sp1.use_count() == 2, "拷贝后 use_count==2");
  check(!wp.expired() && wp.lock()->value == 3, "weak_ptr::lock");

  // enable_shared_from_this
  cxx14::shared_ptr<Node> node(cxx14::make_shared<Node>(42));
  cxx14::shared_ptr<Node> self(node->shared_from_this());
  check(self.use_count() == 2 && self->value == 42, "enable_shared_from_this");

  // 别名构造：共享所有权、指向不同子对象
  cxx14::shared_ptr<int> alias(sp1, &sp1->value);
  check(*alias == 3 && sp1.use_count() == 3, "别名构造");

  // 转型
  cxx14::shared_ptr<Node> base(node);
  cxx14::shared_ptr<void> erased(base);
  cxx14::shared_ptr<Node> back(cxx14::static_pointer_cast<Node>(erased));
  check(back->value == 42, "static_pointer_cast");

  // 释放全部共享引用（含别名构造），验证弱引用过期
  alias.reset();
  sp2.reset();
  sp1.reset();
  check(wp.expired(), "weak_ptr 在对象销毁后过期");

  std::printf("\n全部示例通过（%d 项检查）。%s\n",
              checks,
              cxx14::smart_ptr_module_version());
  return 0;
}
