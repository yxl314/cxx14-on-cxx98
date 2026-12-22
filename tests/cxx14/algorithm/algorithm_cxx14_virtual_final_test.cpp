// Copyright (C) 2026 yxl <yxl3.14@qq.com>
// SPDX-License-Identifier: GPL-3.0-or-later WITH GCC-exception-3.1
// 本文件为本仓库原创实现（未改造自 GCC 源码）。按 GNU GPL v3（或更新版本）
// 授权，并依 GCC Runtime Exception v3.1 授予额外许可；
// 条款全文见仓库根目录 COPYING3 与 COPYING.RUNTIME。

// algorithm · 1.1.7 接口属性族（虚析构 / override / final / 访问控制）回归
//
// 口径：algorithm 模块（含 numeric）全部为函数模板，无公开多态类、无 virtual /
// override / final 代码与继承，-Wsuggest-override 探针 0 告警（GCC 6.4 同源套件
// 亦无 override）。本 TU 以用户自定义多态基类、final 派生元素类型、final 可调用
// 体为探针，覆盖：
//   * 基类指针/引用虚派发、虚析构与经基类指针销毁（存活计数归零）；
//   * final 元素类型经 stable_sort / stable_partition / inplace_merge 实例化内部
//     _Temporary_buffer<FinalOrder>（tag 搬移构造/赋值/析构路径）与稳定语义；
//   * override 覆盖签名（多态比较器、谓词、visitor、纯虚实现）与 final 函数对象；
//   * 返回类型不被切片（迭代器 / const 引用 / pair<It,It> / void / 函数对象）。
// 内部类 _Temporary_buffer 的私有拷贝访问控制由 tests/negative/algorithm 负向锁定。
// 不写平台/编译器条件分支；不推导宿主 std 实现定义差异（GCC 6.4 为统一基准）。
// 覆盖契约行见各 TEST 前的 // CONTRACT: algorithm:<row>。

#include <cxx14/algorithm/algorithm.hpp>

#include <gtest/gtest.h>

#include <type_traits>
#include <utility>

namespace
{

// ---- 多态基类（虚派发、虚析构存活计数、继承自 Form 的最终类） ----

class Form
{
public:
  static int alive()
  {
    return alive_count();
  }

  Form(int id, int priority)
      : id_(id), priority_(priority), weight_(0)
  {
    ++alive_count();
  }

  Form(const Form& other)
      : id_(other.id_), priority_(other.priority_), weight_(other.weight_)
  {
    ++alive_count();
  }

  Form& operator=(const Form& other)
  {
    id_ = other.id_;
    priority_ = other.priority_;
    weight_ = other.weight_;
    return *this;
  }

  virtual ~Form()
  {
    --alive_count();
  }

  int id() const
  {
    return id_;
  }

  int priority() const
  {
    return priority_;
  }

  int weight() const
  {
    return weight_;
  }

  void set_weight(int w)
  {
    weight_ = w;
  }

  virtual const char* name() const
  {
    return "form";
  }

  virtual int score() const
  {
    return 0;
  }

  bool operator<(const Form& other) const
  {
    return priority_ < other.priority_;
  }

  bool operator==(const Form& other) const
  {
    return id_ == other.id_;
  }

private:
  static int& alive_count()
  {
    static int count = 0;
    return count;
  }

  int id_;
  int priority_;
  int weight_;
};

// final 派生元素：经 final 类 + override 覆盖签名；提供 cxx14::tag 搬移入口，
// 使 stable_sort / stable_partition / inplace_merge 的 _Temporary_buffer 走
// tag 构造/赋值/析构路径（1.1.7 内部类与访问控制审计探针）。
class FinalOrder final : public Form
{
public:
  FinalOrder(int id, int priority)
      : Form(id, priority)
  {
  }

  FinalOrder(const cxx14::tag<FinalOrder>& other)
      : Form(other.get())
  {
  }

  FinalOrder(const FinalOrder& other)
      : Form(other)
  {
  }

  FinalOrder& operator=(const cxx14::tag<FinalOrder>& other)
  {
    Form::operator=(other.get());
    return *this;
  }

  FinalOrder& operator=(const FinalOrder& other)
  {
    Form::operator=(other);
    return *this;
  }

  ~FinalOrder() override
  {
  }

  const char* name() const override
  {
    return "final";
  }

  int score() const override
  {
    return priority() * 2;
  }
};

// ---- 多态比较器/谓词/visitor：override 覆盖签名与 final 类 ----

class FormCompare
{
public:
  virtual ~FormCompare()
  {
  }

  virtual bool operator()(const Form& lhs, const Form& rhs) const
  {
    return lhs.priority() < rhs.priority();
  }
};

class FinalOrderCompare final : public FormCompare
{
public:
  ~FinalOrderCompare() override
  {
  }

  bool operator()(const Form& lhs, const Form& rhs) const override
  {
    return lhs.priority() < rhs.priority();
  }
};

class ScoreOp
{
public:
  virtual ~ScoreOp()
  {
  }

  virtual int operator()(const Form& form) const = 0;
};

class FinalScore final : public ScoreOp
{
public:
  ~FinalScore() override
  {
  }

  int operator()(const Form& form) const override
  {
    return form.priority() * 2;
  }
};

class KeepPredicate
{
public:
  virtual ~KeepPredicate()
  {
  }

  virtual bool operator()(const Form& form) const = 0;
};

class KeepOddId final : public KeepPredicate
{
public:
  ~KeepOddId() override
  {
  }

  bool operator()(const Form& form) const override
  {
    return (form.id() & 1) != 0;
  }
};

class FormVisitor
{
public:
  virtual ~FormVisitor()
  {
  }

  virtual void operator()(Form& form) const = 0;
};

// 带状态 visitor：for_each 返回值按值复制，调用次数可观察（[alg.foreach]）。
class AddWeightVisitor final : public FormVisitor
{
public:
  AddWeightVisitor() : calls_(0)
  {
  }

  ~AddWeightVisitor() override
  {
  }

  void operator()(Form& form) const override
  {
    form.set_weight(form.weight() + 1);
    ++calls_;
  }

  int calls() const
  {
    return calls_;
  }

private:
  mutable int calls_;
};

// ---- 编译期类型属性断言（1.1.7 属性族） ----

static_assert(std::is_polymorphic<Form>::value, "Form 为多态基类");
static_assert(std::has_virtual_destructor<Form>::value, "Form 必须虚析构");
static_assert(std::has_virtual_destructor<FinalOrder>::value,
              "FinalOrder 继承虚析构");
static_assert(std::is_final<FinalOrder>::value, "FinalOrder 声明 final");
static_assert(std::is_polymorphic<FormCompare>::value, "FormCompare 为多态基类");
static_assert(std::has_virtual_destructor<FormCompare>::value,
              "FormCompare 虚析构");
static_assert(std::is_final<FinalOrderCompare>::value,
              "FinalOrderCompare 声明 final");
static_assert(std::is_final<FinalScore>::value, "FinalScore 声明 final");
static_assert(std::is_final<KeepOddId>::value, "KeepOddId 声明 final");
static_assert(std::is_final<AddWeightVisitor>::value,
              "AddWeightVisitor 声明 final");
static_assert(std::is_abstract<ScoreOp>::value, "ScoreOp 为纯虚接口");
static_assert(std::is_abstract<KeepPredicate>::value,
              "KeepPredicate 为纯虚接口");
static_assert(std::is_abstract<FormVisitor>::value, "FormVisitor 为纯虚接口");
static_assert(!std::is_abstract<FinalScore>::value, "FinalScore 实现纯虚");
static_assert(!std::is_abstract<KeepOddId>::value, "KeepOddId 实现纯虚");
static_assert(!std::is_abstract<AddWeightVisitor>::value,
              "AddWeightVisitor 实现纯虚");

TEST(AlgorithmCxx14VirtualFinal, PolymorphicBasesRespectVirtualDispatch)
{
  EXPECT_EQ(Form::alive(), 0);
  {
    FinalOrder order(3, 40);
    Form& base = order;
    const Form& const_base = order;
    EXPECT_STREQ(base.name(), "final");
    EXPECT_STREQ(const_base.name(), "final");
    EXPECT_EQ(base.score(), 80);
    EXPECT_EQ(base.priority(), 40);

    Form lower(1, 10);
    FormCompare compare;
    FinalOrderCompare final_compare;
    FormCompare& compare_base = final_compare;
    EXPECT_TRUE(compare(lower, base));
    EXPECT_FALSE(compare(base, lower));
    EXPECT_TRUE(compare_base(lower, base));
    EXPECT_FALSE(compare_base(base, lower));

    const Form& const_lower = lower;
    EXPECT_TRUE(const_lower < const_base);
    EXPECT_FALSE(const_base < const_lower);
    EXPECT_EQ(const_lower, lower);
    EXPECT_FALSE(const_lower == const_base);
  }
  EXPECT_EQ(Form::alive(), 0);

  // 经基类指针虚析构：delete Form* 必须分派到 FinalOrder 析构并回落到 Form。
  {
    Form* heap_form = new FinalOrder(7, 70);
    EXPECT_EQ(Form::alive(), 1);
    EXPECT_STREQ(heap_form->name(), "final");
    EXPECT_EQ(heap_form->score(), 140);
    delete heap_form;
  }
  EXPECT_EQ(Form::alive(), 0);
}

// CONTRACT: algorithm:56
// CONTRACT: algorithm:51
// CONTRACT: algorithm:67
TEST(AlgorithmCxx14VirtualFinal, FinalElementTypesThroughStableAlgorithms)
{
  EXPECT_EQ(Form::alive(), 0);
  {
    FinalOrder orders[6] = {
        FinalOrder(1, 30), FinalOrder(2, 10), FinalOrder(3, 30),
        FinalOrder(4, 20), FinalOrder(5, 10), FinalOrder(6, 40)};
    EXPECT_EQ(Form::alive(), 6);

    FinalOrderCompare compare;
    cxx14::stable_sort(orders, orders + 6, compare);
    EXPECT_EQ(orders[0].id(), 2);
    EXPECT_EQ(orders[1].id(), 5);
    EXPECT_EQ(orders[2].id(), 4);
    EXPECT_EQ(orders[3].id(), 1);
    EXPECT_EQ(orders[4].id(), 3);
    EXPECT_EQ(orders[5].id(), 6);
    EXPECT_EQ(Form::alive(), 6);

    KeepOddId keep_odd;
    FinalOrder* partition_end =
        cxx14::stable_partition(orders, orders + 6, keep_odd);
    EXPECT_EQ(partition_end, orders + 3);
    EXPECT_EQ(orders[0].id(), 5);
    EXPECT_EQ(orders[1].id(), 1);
    EXPECT_EQ(orders[2].id(), 3);
    EXPECT_EQ(orders[3].id(), 2);
    EXPECT_EQ(orders[4].id(), 4);
    EXPECT_EQ(orders[5].id(), 6);
    EXPECT_EQ(Form::alive(), 6);

    for (int i = 0; i < 6; ++i)
    {
      const Form& base = orders[i];
      EXPECT_STREQ(base.name(), "final");
      EXPECT_EQ(base.score(), orders[i].priority() * 2);
    }
  }
  EXPECT_EQ(Form::alive(), 0);

  {
    FinalOrder merged[6] = {
        FinalOrder(1, 10), FinalOrder(3, 20), FinalOrder(5, 30),
        FinalOrder(2, 10), FinalOrder(4, 20), FinalOrder(6, 30)};
    FinalOrderCompare compare;
    cxx14::inplace_merge(merged, merged + 3, merged + 6, compare);
    EXPECT_EQ(merged[0].id(), 1);
    EXPECT_EQ(merged[1].id(), 2);
    EXPECT_EQ(merged[2].id(), 3);
    EXPECT_EQ(merged[3].id(), 4);
    EXPECT_EQ(merged[4].id(), 5);
    EXPECT_EQ(merged[5].id(), 6);
    for (int i = 0; i < 6; ++i)
    {
      const Form& base = merged[i];
      EXPECT_STREQ(base.name(), "final");
    }
  }
  EXPECT_EQ(Form::alive(), 0);
}

// CONTRACT: algorithm:4
// CONTRACT: algorithm:34
// CONTRACT: algorithm:35
// CONTRACT: algorithm:48
// CONTRACT: algorithm:79
// CONTRACT: algorithm:80
// CONTRACT: algorithm:81
// CONTRACT: algorithm:82
// CONTRACT: algorithm:83
// CONTRACT: algorithm:84
TEST(AlgorithmCxx14VirtualFinal, FinalCallableObjectsAndExtrema)
{
  EXPECT_EQ(Form::alive(), 0);
  {
    FinalOrder orders[6] = {
        FinalOrder(1, 50), FinalOrder(2, 10), FinalOrder(3, 40),
        FinalOrder(4, 20), FinalOrder(5, 30), FinalOrder(6, 60)};

    AddWeightVisitor returned =
        cxx14::for_each(orders, orders + 6, AddWeightVisitor());
    EXPECT_EQ(returned.calls(), 6);
    EXPECT_EQ(orders[0].weight(), 1);
    EXPECT_EQ(orders[5].weight(), 1);
    const Form& base0 = orders[0];
    EXPECT_EQ(base0.weight(), 1);

    FinalOrderCompare compare;
    const FinalOrder& smaller = cxx14::min(orders[0], orders[1]);
    const FinalOrder& larger = cxx14::max(orders[0], orders[1]);
    EXPECT_EQ(&smaller, &orders[1]);
    EXPECT_EQ(&larger, &orders[0]);
    EXPECT_EQ(smaller.id(), 2);
    EXPECT_EQ(larger.id(), 1);

    const cxx14::pair<const FinalOrder&, const FinalOrder&> range =
        cxx14::minmax(orders[0], orders[1]);
    EXPECT_EQ(&range.first, &orders[1]);
    EXPECT_EQ(&range.second, &orders[0]);

    FinalOrder* min_it = cxx14::min_element(orders, orders + 6, compare);
    FinalOrder* max_it = cxx14::max_element(orders, orders + 6, compare);
    cxx14::pair<FinalOrder*, FinalOrder*> both =
        cxx14::minmax_element(orders, orders + 6, compare);
    EXPECT_EQ(min_it, orders + 1);
    EXPECT_EQ(max_it, orders + 5);
    EXPECT_EQ(both.first, orders + 1);
    EXPECT_EQ(both.second, orders + 5);
    EXPECT_EQ(min_it->id(), 2);
    EXPECT_EQ(max_it->id(), 6);
    const Form& min_base = *min_it;
    EXPECT_STREQ(min_base.name(), "final");
    EXPECT_EQ(min_base.score(), 20);

    FinalOrder removed[6] = {
        FinalOrder(1, 10), FinalOrder(2, 20), FinalOrder(3, 30),
        FinalOrder(4, 40), FinalOrder(5, 50), FinalOrder(6, 60)};
    FinalOrder* removed_end =
        cxx14::remove(removed, removed + 6, FinalOrder(5, 50));
    EXPECT_EQ(removed_end, removed + 5);
    EXPECT_EQ(removed[0].id(), 1);
    EXPECT_EQ(removed[1].id(), 2);
    EXPECT_EQ(removed[2].id(), 3);
    EXPECT_EQ(removed[3].id(), 4);
    EXPECT_EQ(removed[4].id(), 6);

    FinalOrder odd_removed[6] = {
        FinalOrder(1, 10), FinalOrder(2, 20), FinalOrder(3, 30),
        FinalOrder(4, 40), FinalOrder(5, 50), FinalOrder(6, 60)};
    FinalOrder* even_end =
        cxx14::remove_if(odd_removed, odd_removed + 6, KeepOddId());
    EXPECT_EQ(even_end, odd_removed + 3);
    EXPECT_EQ(odd_removed[0].id(), 2);
    EXPECT_EQ(odd_removed[1].id(), 4);
    EXPECT_EQ(odd_removed[2].id(), 6);

    FinalOrder dups[6] = {
        FinalOrder(1, 10), FinalOrder(1, 20), FinalOrder(2, 30),
        FinalOrder(2, 40), FinalOrder(2, 50), FinalOrder(3, 60)};
    FinalOrder* unique_end = cxx14::unique(dups, dups + 6);
    EXPECT_EQ(unique_end, dups + 3);
    EXPECT_EQ(dups[0].id(), 1);
    EXPECT_EQ(dups[1].id(), 2);
    EXPECT_EQ(dups[2].id(), 3);

    EXPECT_EQ(Form::alive(), 24);
  }
  EXPECT_EQ(Form::alive(), 0);
}

TEST(AlgorithmCxx14VirtualFinal, ReturnTypesAndAutoDeductionKeepElementTypes)
{
  static_assert(std::is_same<decltype(cxx14::stable_sort(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<FinalOrderCompare>())), void>::value,
      "stable_sort 返回 void");
  static_assert(std::is_same<decltype(cxx14::inplace_merge(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<FinalOrder*>(), std::declval<FinalOrderCompare>())),
      void>::value, "inplace_merge 返回 void");
  static_assert(std::is_same<decltype(cxx14::stable_partition(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<KeepOddId>())), FinalOrder*>::value,
      "stable_partition 返回迭代器而非基类迭代器");
  static_assert(std::is_same<decltype(cxx14::remove(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<const FinalOrder&>())), FinalOrder*>::value,
      "remove 返回迭代器");
  static_assert(std::is_same<decltype(cxx14::remove_if(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<KeepOddId>())), FinalOrder*>::value,
      "remove_if 返回迭代器");
  static_assert(std::is_same<decltype(cxx14::unique(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>())),
      FinalOrder*>::value, "unique 返回迭代器");
  static_assert(std::is_same<decltype(cxx14::for_each(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<AddWeightVisitor>())), AddWeightVisitor>::value,
      "for_each 按值返回函数对象");
  static_assert(std::is_same<decltype(cxx14::min_element(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<FinalOrderCompare>())), FinalOrder*>::value,
      "min_element 返回迭代器");
  static_assert(std::is_same<decltype(cxx14::max_element(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<FinalOrderCompare>())), FinalOrder*>::value,
      "max_element 返回迭代器");
  static_assert(std::is_same<decltype(cxx14::minmax_element(
      std::declval<FinalOrder*>(), std::declval<FinalOrder*>(),
      std::declval<FinalOrderCompare>())),
      cxx14::pair<FinalOrder*, FinalOrder*>>::value,
      "minmax_element 返回迭代器对");
  static_assert(std::is_same<decltype(cxx14::min(
      std::declval<const FinalOrder&>(),
      std::declval<const FinalOrder&>())), const FinalOrder&>::value,
      "min 按 const 引用返回不切片");
  static_assert(std::is_same<decltype(cxx14::max(
      std::declval<const FinalOrder&>(),
      std::declval<const FinalOrder&>())), const FinalOrder&>::value,
      "max 按 const 引用返回不切片");
  static_assert(std::is_same<decltype(cxx14::minmax(
      std::declval<const FinalOrder&>(),
      std::declval<const FinalOrder&>())),
      cxx14::pair<const FinalOrder&, const FinalOrder&>>::value,
      "minmax 按引用对返回不切片");

  EXPECT_EQ(Form::alive(), 0);
  {
    FinalOrder orders[4] = {
        FinalOrder(1, 30), FinalOrder(2, 10),
        FinalOrder(3, 40), FinalOrder(4, 20)};
    auto min_it = cxx14::min_element(orders, orders + 4, FinalOrderCompare());
    auto max_it = cxx14::max_element(orders, orders + 4, FinalOrderCompare());
    auto both_it =
        cxx14::minmax_element(orders, orders + 4, FinalOrderCompare());
    static_assert(std::is_same<decltype(min_it), FinalOrder*>::value,
                  "auto 推导为最终元素迭代器");
    static_assert(std::is_same<decltype(max_it), FinalOrder*>::value,
                  "auto 推导为最终元素迭代器");
    static_assert(std::is_same<decltype(both_it),
        cxx14::pair<FinalOrder*, FinalOrder*>>::value,
        "auto 推导为最终元素迭代器对");
    EXPECT_EQ(min_it, orders + 1);
    EXPECT_EQ(max_it, orders + 2);
    EXPECT_EQ(both_it.first, orders + 1);
    EXPECT_EQ(both_it.second, orders + 2);
    EXPECT_EQ(min_it->id(), 2);
    EXPECT_EQ(max_it->id(), 3);

    const FinalOrder& ref_min = cxx14::min(orders[0], orders[3]);
    const FinalOrder& ref_max = cxx14::max(orders[0], orders[3]);
    EXPECT_EQ(&ref_min, &orders[3]);
    EXPECT_EQ(&ref_max, &orders[0]);
    EXPECT_EQ(ref_min.id(), 4);
    EXPECT_EQ(ref_max.id(), 1);
    decltype(auto) ref_min_d = cxx14::min(orders[1], orders[2]);
    static_assert(std::is_same<decltype(ref_min_d),
        const FinalOrder&>::value, "decltype(auto) 保留 const 引用");
    EXPECT_EQ(&ref_min_d, &orders[1]);
    EXPECT_EQ(ref_min_d.id(), 2);

    auto visitor = cxx14::for_each(orders, orders + 4, AddWeightVisitor());
    static_assert(std::is_same<decltype(visitor), AddWeightVisitor>::value,
                  "auto 推导 for_each 返回函数对象");
    EXPECT_EQ(visitor.calls(), 4);
    EXPECT_EQ(orders[3].weight(), 1);
  }
  EXPECT_EQ(Form::alive(), 0);
}

} // namespace
