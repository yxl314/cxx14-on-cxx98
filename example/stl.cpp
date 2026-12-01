// ===========================================================================
// ① STL（容器 / 迭代器 / 算法 / 支撑层）示例
//
// 依据：docs/cxx14差分-02-STL.md（419 条目判定）、docs/cxx14模拟-02-STL.md
//       （A/B/C/D 逐组判定）。
//
// 本域的教学重点：
//   * 容器：vector/deque/list/forward_list/array、map/set/multimap、
//     unordered_*、适配器 —— 全部是 cxx14:: 自研实现（C++98 标准库容器没有
//     emplace/tag 移动，无法注入）；
//   * B 类边界（有边界，必须按此使用才可移植）：
//       - emplace 族变参上限 0~8 元（variadic::construct 定长展开，第 9 个
//         实参编译失败；超出请显式构造 value_type 再插入）；
//       - 右值重载一律改为 cxx14::tag<T>：调用点写 cxx14::move(x) 才命中
//         移动/载体重载，普通左值按 const T& 拷贝；
//       - 透明比较器查找（C++14 is_transparent）只在**有序**关联容器
//         （map/set/multimap/multiset）实现；unordered_* 的异构查找是 C++20
//         才进入标准的能力，C++14 口径内不提供；
//   * C 类不提供：initializer_list 构造/插入（C++98 无该语法）；
//   * D 类不模拟：random_shuffle（C++14 已废弃、C++17 移除）。
//
// 包含：本示例只用伞头 <cxx14/cxx14.hpp>（唯一推荐入口）。若想按域拆编译
// 粒度，也可以只包含模块聚合头（<cxx14/container/container.hpp> 等 17 个），
// 这是布局纪律允许的两级公开面。
//
// 输出确定性：有序容器按 key 排序打印；unordered_* 只打印 size/find 结果，
// 不打印遍历顺序（哈希序依赖实现细节，不作为示例输出）。
// ===========================================================================

#include "examples.hpp"

#include <cxx14/cxx14.hpp>

#include <cstdio>
#include <stdexcept>
#include <string>
#include <typeinfo>

namespace ph = cxx14::placeholders;

namespace
{

// ---------------------------------------------------------------------------
// 演示用类型
// ---------------------------------------------------------------------------
// emplace 0~8 元就地构造的演示类型：记录"用几个实参构造"。
struct Eight
{
  int sum;
  Eight() : sum(0) {}
  Eight(int a1, int a2) : sum(a1 + a2) {}
  Eight(int a1, int a2, int a3, int a4, int a5, int a6, int a7, int a8)
      : sum(a1 + a2 + a3 + a4 + a5 + a6 + a7 + a8)
  {
  }
};

// 简单谓词（C++98 没有 lambda，谓词写成函数对象）。
struct IsEven
{
  bool operator()(int x) const { return x % 2 == 0; }
};

struct IsOdd
{
  bool operator()(int x) const { return x % 2 != 0; }
};

struct Negative
{
  bool operator()(int x) const { return x < 0; }
};

struct LessThan4
{
  bool operator()(int x) const { return x < 4; }
};

// C++14 透明比较器合同：嵌套 typedef is_transparent + 能同时接受 key_type
// 与异构实参的 operator()。只有带 is_transparent 的比较器才启用
// find/count/lower_bound/upper_bound/equal_range 的透明重载（B 类 SFINAE）。
struct TransparentLess
{
  typedef void is_transparent;

  template <class A, class B>
  bool operator()(const A &a, const B &b) const
  {
    return a < b;
  }
};

// 成员函数/成员对象演示（functional 域）。
struct Counter
{
  int base;
  int add(int x) const { return base + x; }
};

// 函数对象演示（functional 域）。
// 注意 result_type：C++98 没有 decltype/result_of 推导可调用对象返回类型，
// cxx14::bind 用 `_Weak_result_type<F>::type` 取返回类型——函数对象必须提供
// 嵌套 typedef result_type（或直接绑函数指针），否则 bind 结果类型按 void
// 处理（文档化边界，见 functional/function.hpp 头注释）。
struct Inc
{
  typedef int result_type;
  int operator()(int x) const { return x + 1; }
};

struct Adder
{
  typedef int result_type;
  int operator()(int a, int b) const { return a + b; }
};

// 顺序容器打印辅助：要求 const_iterator + cbegin/cend（六个容器都提供）。
template <typename Container>
void
print_seq(const char *label, const Container &c)
{
  std::printf("  %-34s:", label);
  for (typename Container::const_iterator it = c.cbegin(); it != c.cend();
       ++it)
    std::printf(" %d", (int)*it);
  std::printf("\n");
}

// ---------------------------------------------------------------------------
// 1. vector：动态数组；emplace 0~8 元、data/shrink_to_fit、tag 移动容器
//    演示什么：push_back/emplace_back/insert/erase 的 C++14 形参（含
//               const_iterator 位置）、data()、shrink_to_fit()、
//               vector<bool> 位代理。
//    为什么：vector 是使用率最高的容器；C++14 相较于 C++98 新增的成员
//               （emplace*/cbegin/cend/shrink_to_fit/data）都在这里演示。
//    边界与坑：
//      * emplace 上限 8 元（B 类）：第 9 个实参是编译错误（库负向用例固化）；
//      * 无 initializer_list 构造（C 类）：`vector<int> v{1,2,3}` 不可用；
//      * 移动容器写 cxx14::move(v)（C++98 无 T&&）：源对象进入"有效但内容
//        未指定"状态，之后只能析构/赋值，不能假设其 size；
//      * vector<bool> 的 operator[] 返回位代理对象（不是 bool&），这是
//        C++98 就有的特化行为，data() 在库中按 GCC 6.4 原文返回 void。
// ---------------------------------------------------------------------------
void
demo_vector()
{
  std::printf("1. vector：动态数组 + emplace 0~8 元 + tag 移动\n");
  cxx14::vector<int> v;
  for (int i = 1; i <= 5; ++i)
    v.push_back(i);
  v.emplace_back(6); // 1 元 emplace_back 就地构造
  print_seq("push_back 1..5 + emplace_back(6)", v);

  // C++14 起 insert/erase/emplace 的位置形参改为 const_iterator。
  v.insert(v.cbegin() + 1, 0);
  print_seq("insert(cbegin()+1, 0)", v);
  v.erase(v.cbegin() + 1);
  print_seq("erase(cbegin()+1)", v);

  v.shrink_to_fit(); // 非绑定请求：容量缩到恰好 size
  std::printf("  data() 首元素 = %d；shrink_to_fit 后 size = %lu\n",
              *v.data(), (unsigned long)v.size());

  // 容器 tag 移动：C++98 无右移构造，用 cxx14::move 显式标记；
  // 移动后源对象有效但内容未指定，示例不再读取它（只让它正常析构）。
  cxx14::vector<int> moved(cxx14::move(v));
  std::printf("  cxx14::move(v) 构造新 vector 后：新 size = %lu"
              "（源对象保持「有效但内容未指定」，示例不再读取）\n",
              (unsigned long)moved.size());

  // emplace 0~8 元就地构造：不产生临时对象（C++14 语义），B 类上限 8 元。
  cxx14::vector<Eight> ve;
  ve.emplace_back();                        // 0 元：默认构造
  ve.emplace_back(1, 2, 3, 4, 5, 6, 7, 8); // 8 元：B 类上限
  ve.emplace(ve.cbegin(), 2, 3);           // 定位 emplace（2 元）
  std::printf("  vector<Eight> emplace：size = %lu，ve[0].sum = %d（2 元），"
              "ve[1].sum = %d（0 元），ve[2].sum = %d（8 元）\n",
              (unsigned long)ve.size(), ve[0].sum, ve[1].sum, ve[2].sum);

  // vector<bool>：位压缩特化，operator[] 返回位代理（可用作 bool）。
  cxx14::vector<bool> bits;
  bits.push_back(true);
  bits.push_back(false);
  bits.push_back(true);
  bits.flip(); // 逐位取反
  std::printf("  vector<bool> size = %lu，flip 后 bits[0] = %d、bits[1] = %d、"
              "bits[2] = %d\n",
              (unsigned long)bits.size(), (int)bits[0], (int)bits[1],
              (int)bits[2]);
}

// ---------------------------------------------------------------------------
// 2. deque / list / forward_list：三种链式/双端序列容器
//    演示什么：deque 的 push_front/emplace_front、list 的 sort/unique/
//               splice/reverse、forward_list 的 before_begin/insert_after/sort
//               （单链表没有 push_back，标准如此）。
//    为什么：它们各自有 C++11 新增的 emplace*/cbegin 等成员，且 list 的
//               splice/sort 是"稳定迭代器 + 节点搬移"的经典用法。
//    边界与坑：
//      * forward_list 没有 size()（C++11 标准如此，节省一个计数器），
//        要统计元素个数用 cxx14::distance(begin, end)；
//      * splice/sort 不使迭代器失效（list 节点搬移），但排序后顺序变了；
//      * 这些容器的 tag 移动语义同 vector（cxx14::move），本段不重复演示。
// ---------------------------------------------------------------------------
void
demo_sequences()
{
  std::printf("2. deque / list / forward_list\n");

  // ---- deque：双端队列，两端插入都是 O(1)。
  cxx14::deque<int> dq;
  dq.push_back(2);
  dq.push_back(3);
  dq.push_front(1);
  dq.emplace_front(0); // C++11：在头部就地构造
  dq.emplace_back(4);
  print_seq("deque push/emplace 两端插入", dq);
  std::printf("  deque[2] = %d（随机访问下标）\n", dq[2]);

  // ---- list：双向链表；sort/unique/splice/reverse 都是成员函数。
  cxx14::list<int> lst;
  lst.push_back(4);
  lst.push_back(1);
  lst.push_back(3);
  lst.push_back(1);
  print_seq("list 原始顺序", lst);
  lst.sort();   // 成员 sort：链表排序（std::sort 不能用，需随机访问迭代器）
  print_seq("list::sort()", lst);
  lst.unique(); // 去掉连续重复值
  print_seq("list::unique()", lst);
  lst.reverse();
  print_seq("list::reverse()", lst);

  cxx14::list<int> other;
  other.push_back(5);
  other.push_back(6);
  // splice：把 other 的节点整体搬到 lst 末尾（O(1)，不复制元素）。
  lst.splice(lst.end(), other);
  print_seq("lst.splice(end, other)", lst);
  std::printf("  splice 后 other.size() = %lu（节点已搬走）\n",
              (unsigned long)other.size());

  // ---- forward_list：单向链表；没有 push_back，用 push_front/insert_after。
  cxx14::forward_list<int> fl;
  fl.push_front(3);
  fl.push_front(1);
  fl.push_front(2);
  fl.sort(); // 单链表成员 sort
  print_seq("forward_list::sort()", fl);
  fl.insert_after(fl.before_begin(), 0); // 在首元素前插入：需要 before_begin
  print_seq("insert_after(before_begin(), 0)", fl);
  std::printf("  forward_list 无 size()（标准如此）：distance = %ld，front = %d\n",
              (long)cxx14::distance(fl.begin(), fl.end()), fl.front());
}

// ---------------------------------------------------------------------------
// 3. array：固定长度数组（<array>，C++11 新增）
//    演示什么：聚合初始化、迭代器/下标/at/front/back/data、fill、排序、
//               tuple 接口 cxx14::get<I>、越界异常。
//    为什么：array 没有构造函数（聚合类型），比 C 数组多了 size()/迭代器/
//               越界检查，是"零开销容器"的推荐替代。
//    边界：C++14 的 std::get<array> 由 tuple 接口提供（本库实现）；
//          array 的 data() 在 N==0 时不保证可解引用（标准如此，本示例不用 N=0）。
// ---------------------------------------------------------------------------
void
demo_array()
{
  std::printf("3. array：固定长度数组（聚合类型）\n");
  // 聚合初始化：外层花括号 + 内层数组花括号（C++98 写法）。
  cxx14::array<int, 5> a = {{5, 3, 1, 4, 2}};
  print_seq("array 原始顺序", a);
  cxx14::sort(a.begin(), a.end()); // 迭代器就是 int*，可直接用算法
  print_seq("cxx14::sort(a.begin(), a.end())", a);
  std::printf("  a.front() = %d，a.back() = %d，a.at(1) = %d，a.size() = %lu\n",
              a.front(), a.back(), a.at(1), (unsigned long)a.size());

  cxx14::array<int, 5> filled;
  filled.fill(7); // 聚合类型也可以有成员函数
  print_seq("filled.fill(7)", filled);

  // tuple 接口：array 的 get<I> 在 C++14 由 <tuple> 提供。
  std::printf("  cxx14::get<2>(a) = %d（array 的 tuple 接口）\n",
              cxx14::get<2>(a));

  // at() 越界抛 std::out_of_range（与 C++14 一致）。
  try
    {
      (void)a.at(99);
      std::printf("  a.at(99) 未抛异常（不应发生）\n");
    }
  catch (const std::out_of_range &e)
    {
      std::printf("  a.at(99) 抛出 std::out_of_range：%s\n", e.what());
    }
}

// ---------------------------------------------------------------------------
// 4. map / set / multimap：有序关联容器 + C++14 透明比较器查找
//    演示什么：insert/emplace/operator[]、有序遍历、find/count/lower_bound、
//               multimap 等键分组（equal_range）、is_transparent 透明查找。
//    为什么：C++14 给 map/set 增加了"透明比较器"重载：比较器带嵌套
//               typedef is_transparent 时，find/count/lower_bound/
//               upper_bound/equal_range 可以接受与 key_type 不同的实参类型，
//               不构造临时 key 对象（节省一次 std::string 构造/拷贝）。
//    边界与坑：
//      * 只有**有序**关联容器有 is_transparent（C++14 标准如此）；
//        unordered_* 的异构查找是 C++20 才有的能力，本库不提供（见第 5 节）；
//      * 没有初始列表构造/插入（C 类）：用 insert(make_pair(...)) 或 emplace；
//      * emplace 直接构造 value_type（pair<const Key, T>），0~8 元上限；
//      * emplace 遇到重复 key 返回 (iterator, false)，**不会覆盖**原值。
// ---------------------------------------------------------------------------
void
demo_associative()
{
  std::printf("4. map / set / multimap：有序关联容器 + 透明比较器\n");

  typedef cxx14::map<std::string, int, TransparentLess> NameMap;
  NameMap m;
  m.insert(cxx14::make_pair(std::string("alpha"), 1));
  m.insert(cxx14::make_pair(std::string("beta"), 2));
  m[std::string("gamma")] = 3;          // operator[]：无则插入默认值再赋值
  m.emplace(std::string("delta"), 4);   // 2 元 emplace：就地构造 value_type
  cxx14::pair<NameMap::iterator, bool> dup =
      m.emplace(std::string("alpha"), 99); // 重复 key：不覆盖
  std::printf("  map 元素（按 key 有序遍历）：");
  for (NameMap::const_iterator it = m.cbegin(); it != m.cend(); ++it)
    std::printf(" %s=%d", it->first.c_str(), it->second);
  std::printf("\n");
  std::printf("  重复键 emplace(alpha,99) 返回 second = %d（未覆盖，alpha 仍 = %d）\n",
              (int)dup.second, m.find(std::string("alpha"))->second);

  // C++14 透明查找：实参是 const char*，比较器同时接受 string 与 const char*，
  // 不构造临时 std::string。若比较器没有 is_transparent，这里会走"先把
  // const char* 隐式转换为 std::string 再查找"的旧路径（仍能编译，但有临时对象）。
  NameMap::iterator beta = m.find("beta");
  std::printf("  m.find(\"beta\")（异构实参）= %d；count(\"gamma\") = %lu；"
              "lower_bound(\"c\")->first = %s\n",
              beta->second, (unsigned long)m.count("gamma"),
              m.lower_bound("c")->first.c_str());

  // set + 透明比较器：查找同样可以用 const char*。
  typedef cxx14::set<std::string, TransparentLess> NameSet;
  NameSet names;
  names.insert(std::string("red"));
  names.insert(std::string("green"));
  names.emplace("blue"); // 1 元 emplace：就地构造 string
  std::printf("  set：size = %lu，find(\"green\") 命中 = %s，"
              "count(\"black\") = %lu\n",
              (unsigned long)names.size(),
              names.find("green") != names.end() ? "是" : "否",
              (unsigned long)names.count("black"));

  // multimap：允许重复键；equal_range 取等键区间。
  cxx14::multimap<std::string, int> mm;
  mm.insert(cxx14::make_pair(std::string("tag"), 1));
  mm.insert(cxx14::make_pair(std::string("tag"), 2));
  mm.insert(cxx14::make_pair(std::string("other"), 3));
  cxx14::pair<cxx14::multimap<std::string, int>::iterator,
              cxx14::multimap<std::string, int>::iterator>
      range = mm.equal_range(std::string("tag"));
  long tag_count = 0;
  for (cxx14::multimap<std::string, int>::iterator it = range.first;
       it != range.second; ++it)
    ++tag_count;
  std::printf("  multimap：size = %lu，等键 \"tag\" 的元素数 = %ld\n",
              (unsigned long)mm.size(), tag_count);
}

// ---------------------------------------------------------------------------
// 5. unordered_map / unordered_set：哈希容器（C++11 新增四个）
//    演示什么：insert/emplace/operator[]、find/count、bucket 接口
//               （bucket_count/bucket/bucket_size/load_factor）、
//               rehash/reserve/max_load_factor。
//    为什么：哈希容器平均 O(1) 查找；C++11 新增"容器可查询自身哈希状态"的
//               bucket 接口与 rehash/reserve 性能控制入口。
//    边界与坑：
//      * **不打印遍历顺序**：哈希序遍历顺序依赖实现细节，示例输出要确定；
//      * 无 is_transparent（C++14 没有；C++20 才加异构查找）；
//      * 无 try_emplace/insert_or_assign/merge/extract/node handle（C++17+）；
//      * 无初始列表构造（C 类）。
// ---------------------------------------------------------------------------
void
demo_unordered()
{
  std::printf("5. unordered_map / unordered_set：哈希容器\n");
  cxx14::unordered_map<std::string, int> um;
  um.insert(cxx14::make_pair(std::string("one"), 1));
  um.insert(cxx14::make_pair(std::string("two"), 2));
  um.emplace(std::string("three"), 3);
  um[std::string("four")] = 4;
  std::printf("  unordered_map：size = %lu，find(\"two\")->second = %d，"
              "count(\"nine\") = %lu\n",
              (unsigned long)um.size(), um.find(std::string("two"))->second,
              (unsigned long)um.count(std::string("nine")));
  std::printf("  bucket 接口：bucket_count > 0 = %s，"
              "bucket(\"two\") < bucket_count = %s，load_factor > 0 = %s\n",
              um.bucket_count() > 0 ? "是" : "否",
              um.bucket(std::string("two")) < um.bucket_count() ? "是" : "否",
              um.load_factor() > 0.0f ? "是" : "否");

  // rehash/reserve 是性能控制入口：语义上只影响桶数量，不影响元素。
  std::size_t before = um.size();
  um.rehash(32);            // 请求桶数 >= 32
  um.reserve(16);           // 请求容纳 16 个元素而不 rehash
  um.max_load_factor(0.75f); // 负载因子上限提示
  std::printf("  rehash(32)/reserve(16)/max_load_factor(0.75) 后 size 不变 = %s"
              "（仍为 %lu 个元素）\n",
              um.size() == before ? "是" : "否", (unsigned long)um.size());

  cxx14::unordered_set<int> us;
  us.insert(10);
  us.insert(20);
  us.insert(10); // 重复插入：唯一键，size 不增
  std::printf("  unordered_set：size = %lu，count(10) = %lu，count(99) = %lu\n",
              (unsigned long)us.size(), (unsigned long)us.count(10),
              (unsigned long)us.count(99));
}

// ---------------------------------------------------------------------------
// 6. 迭代器：工具函数、反向迭代器、move_iterator
//    演示什么：cxx14::next/prev/distance/begin/end、make_reverse_iterator、
//               cbegin/cend、move_iterator（#include 由伞头提供）。
//    为什么：C++11 起 <iterator> 增加了通用 begin/end/cbegin/cend、
//               next/prev、make_reverse_iterator、move_iterator。
//    边界与坑：
//      * C++17 的非成员 size/empty/data 不在本库口径内（C++17+，不提供）；
//      * move_iterator 对类类型元素解引用返回 cxx14::tag<T>（B 类载体，
//        供元素类型的 tag 移动构造消费），对 int 这类平凡类型 move 即拷贝；
//        本段用 int 数组演示迭代器形态，避免引入"元素必须实现 tag 移动构造"
//        的干扰（容器域另有 move 载体演示）。
// ---------------------------------------------------------------------------
void
demo_iterators()
{
  std::printf("6. 迭代器：next/prev/distance/reverse/move_iterator\n");
  cxx14::vector<int> seq;
  for (int i = 1; i <= 5; ++i)
    seq.push_back(i);

  cxx14::vector<int>::iterator it = cxx14::next(seq.begin(), 2);
  std::printf("  cxx14::next(begin, 2) = %d；*cxx14::prev(end) = %d；"
              "distance = %ld\n",
              *it, *cxx14::prev(seq.end()),
              (long)cxx14::distance(seq.begin(), seq.end()));

  cxx14::reverse_iterator<cxx14::vector<int>::iterator> rit =
      cxx14::make_reverse_iterator(seq.end());
  std::printf("  make_reverse_iterator(end) 首元素 = %d；seq.rbegin() 同值 = %s\n",
              *rit, *rit == *seq.rbegin() ? "是" : "否");

  // cbegin/cend：const 迭代器，只读遍历（不依赖容器是否 const）。
  long sum = 0;
  for (cxx14::vector<int>::const_iterator cit = seq.cbegin();
       cit != seq.cend(); ++cit)
    sum += *cit;
  std::printf("  cbegin/cend 求和 = %ld\n", sum);

  // move_iterator：解引用时按 move 语义取值；对 int（平凡类型）就是拷贝。
  int raw[3] = {7, 8, 9};
  cxx14::move_iterator<int *> first = cxx14::make_move_iterator(raw);
  cxx14::move_iterator<int *> last = cxx14::make_move_iterator(raw + 3);
  int copied[3] = {0, 0, 0};
  cxx14::copy(first, last, copied);
  std::printf("  move_iterator<int*> 复制到数组：%d %d %d\n", copied[0],
              copied[1], copied[2]);
}

// ---------------------------------------------------------------------------
// 7. 算法与数值：算法库（C++11/14 新增）+ <numeric>
//    演示什么：all_of/any_of/none_of、count_if/copy_if/copy_n、find_if_not、
//               is_sorted/minmax_element/minmax、partition_point、
//               C++14 四迭代器 equal/mismatch、<numeric> iota。
//    为什么：这些是 C++11 新增的"无 lambda 也能用"的通用算法；C++14 又给
//               equal/mismatch 增加了"四迭代器"重载（可同时校验两个区间长度）。
//    边界与坑：
//      * 没有 initializer_list 重载：min/max/minmax({...}) 不存在（C 类）；
//      * minmax 两值形态在 C++14 返回 pair<const T&,const T&>；本库 C++98
//        pair 不能承载引用成员，返回**按值** pair<T,T>（B 类文档化差异）；
//      * random_shuffle 是 C++14 已废弃/C++17 移除（D 类），不提供；
//        shuffle 是 B 类（接受 operator()(n) 引擎，与 C++11 的
//        UniformRandomBitGenerator 接口不同），为保证输出确定性本示例不演示
//        随机重排。
// ---------------------------------------------------------------------------
void
demo_algorithms()
{
  std::printf("7. 算法与数值\n");
  cxx14::vector<int> data;
  for (int i = 1; i <= 6; ++i)
    data.push_back(i);

  std::printf("  all_of/any_of/none_of(IsEven) = %d/%d/%d；count_if(IsEven) = %ld\n",
              (int)cxx14::all_of(data.begin(), data.end(), IsEven()),
              (int)cxx14::any_of(data.begin(), data.end(), IsEven()),
              (int)cxx14::none_of(data.begin(), data.end(), IsEven()),
              (long)cxx14::count_if(data.begin(), data.end(), IsEven()));

  // copy_if 配合 back_inserter：把偶数复制到新容器（C++11 算法）。
  cxx14::vector<int> evens;
  cxx14::copy_if(data.begin(), data.end(), cxx14::back_inserter(evens),
                 IsEven());
  print_seq("copy_if(IsEven) + back_inserter", evens);

  // copy_n：复制前 3 个元素到已预留空间的容器。
  cxx14::vector<int> three(3);
  cxx14::copy_n(data.begin(), 3, three.begin());
  print_seq("copy_n(begin, 3)", three);

  std::printf("  find_if(IsOdd) = %d（第一个奇数）；子序列 is_sorted = %s\n",
              *cxx14::find_if(data.begin(), data.end(), IsOdd()),
              cxx14::is_sorted(data.begin(), data.end()) ? "是" : "否");

  // minmax_element 用一次遍历同时求最小/最大；minmax 是两值形态。
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator> mm =
      cxx14::minmax_element(data.begin(), data.end());
  int a = 3;
  int b = 7;
  cxx14::pair<int, int> two = cxx14::minmax(a, b); // B 类：本库按值返回
  std::printf("  minmax_element = (%d, %d)；minmax(3, 7) = (%d, %d)"
              "（C++98 按值返回）\n",
              *mm.first, *mm.second, two.first, two.second);

  // partition_point：在已分区的序列上二分找分界点（C++11）。
  // data 是 1..6，用 LessThan4 分区（前 3 个 < 4），分界点偏移 = 3。
  long cut = (long)cxx14::distance(data.begin(),
                                   cxx14::partition_point(data.begin(),
                                                          data.end(),
                                                          LessThan4()));
  std::printf("  partition_point(LessThan4) 偏移 = %ld（前 3 个 < 4）\n", cut);

  // C++14 的四迭代器 equal/mismatch：同时校验两个区间的长度。
  cxx14::vector<int> dup(data);
  std::printf("  C++14 equal(4 迭代器) = %s", 
              cxx14::equal(data.begin(), data.end(), dup.begin(), dup.end())
                  ? "是"
                  : "否");
  dup[2] = 99;
  cxx14::pair<cxx14::vector<int>::iterator, cxx14::vector<int>::iterator>
      diff = cxx14::mismatch(data.begin(), data.end(), dup.begin(), dup.end());
  std::printf("；修改 dup[2] 后 mismatch 首个差异位置偏移 = %ld\n",
              (long)cxx14::distance(data.begin(), diff.first));

  // <numeric> iota：用递增序列填充区间。
  cxx14::vector<int> fill(5);
  cxx14::iota(fill.begin(), fill.end(), 10);
  print_seq("iota(10) 填充", fill);
}

// ---------------------------------------------------------------------------
// 8. 支撑层：functional / tuple / bitset / typeindex / pair
//    演示什么：cxx14::function、bind + placeholders、mem_fn、ref/cref；
//               tuple（make_tuple/get/tie/tuple_cat）；bitset（set/test/count/
//               to_string/to_ulong）；type_index（typeid 包装 + 作 map 键）；
//               pair/make_pair（容器 value_type 的基础）。
//    为什么：这些是 STL 的"支撑层"，C++11/14 新增的 function/bind/tuple 让
//               C++98 也能写回调/元组；bitset 和 type_index 常被忽略但很有用。
//    边界与坑：
//      * function/bind/tuple 变参上限 0~8 元（B 类，同 emplace）；
//      * function/bind 的 operator() 形参是 `A&`（非 const 左值引用，
//        C++98 无完美转发），**调用点必须传左值变量**，字面量/临时量绑不上；
//      * bind 需要函数对象提供嵌套 typedef result_type（C++98 无 decltype
//        推导返回类型），否则结果类型按 void 处理；
//      * tuple 没有 apply（C++17 名字，GCC 6.4 也没有，不提供）；
//      * function 调用空对象抛 std::bad_function_call（库提供同义类型）；
//      * type_index 依赖 RTTI（-fno-rtti 下不可用）；name() 是 mangled 名，
//        本例不打印 name（不同编译器/命名空间的拼写可能不同）。
// ---------------------------------------------------------------------------
void
demo_support_layer()
{
  std::printf("8. 支撑层：functional / tuple / bitset / typeindex / pair\n");

  // ---- pair：容器的 value_type 基础；make_pair 做类型推导。--------------
  cxx14::pair<int, std::string> p =
      cxx14::make_pair(1, std::string("one"));
  std::printf("  pair：first = %d，second = %s\n", p.first, p.second.c_str());

  // ---- functional：function / bind / mem_fn / ref。--------------------
  // function：类型擦除的可调用对象容器（C++11）。
  // B 类边界（C++98 无完美转发）：function 的形参类型是 `_Fn_arg<A>::type`，
  // 对非引用形参即 `A&`（非 const 左值引用），所以调用点必须传**左值变量**；
  // 直接写 inc(41) 绑不上字面量。这是本库对 C++14 转发语义的定长近似。
  cxx14::function<int(int)> inc = Inc();
  cxx14::function<int(int, int)> add = Adder();
  int arg41 = 41;
  int arg2 = 2;
  int arg3 = 3;
  std::printf("  function<int(int)> inc(arg41) = %d，"
              "function<int(int,int)> add(arg2,arg3) = %d"
              "（实参须为左值，见注释）\n",
              inc(arg41), add(arg2, arg3));

  // bind：绑定部分实参/重排占位符。placeholder 在 cxx14::placeholders。
  // 同样受"实参须为左值"约束（bind 的 operator() 形参也是 _A1&）。
  int five = 5;
  cxx14::function<int(int)> add10 = cxx14::bind(Adder(), ph::_1, 10);
  int two_args_1 = 1;
  int two_args_2 = 2;
  std::printf("  bind(Adder(), _1, 10)(five) = %d（占位符重排）\n", add10(five));
  std::printf("  bind(Adder(), _2, _1)(1, 2) = %d\n",
              cxx14::bind(Adder(), ph::_2, ph::_1)(two_args_1, two_args_2));

  // mem_fn：成员函数指针变成可调用对象（C++11）。实参同样须为左值。
  Counter c;
  c.base = 10;
  int mem_arg = 5;
  std::printf("  mem_fn(&Counter::add)(c, mem_arg) = %d\n",
              cxx14::mem_fn(&Counter::add)(c, mem_arg));

  // ref/cref：reference_wrapper 保存引用，避免 function/bind 复制对象。
  int x = 1;
  cxx14::reference_wrapper<int> rx = cxx14::ref(x);
  rx.get() = 2; // 通过 wrapper 写回原对象
  std::printf("  ref(x).get() = 2 后 x = %d\n", x);

  // ---- tuple：固定大小的异构值组（C++11）。----------------------------
  cxx14::tuple<int, std::string, double> t =
      cxx14::make_tuple(7, std::string("seven"), 2.5);
  std::printf("  tuple：get<0> = %d，get<1> = %s，get<2> = %.1f\n",
              cxx14::get<0>(t), cxx14::get<1>(t).c_str(),
              cxx14::get<2>(t));
  int ta = 0;
  char tb = '?';
  cxx14::tie(ta, tb) = cxx14::make_tuple(42, 'z'); // tie：解包到已有变量
  std::printf("  tie 解包：ta = %d，tb = %c\n", ta, tb);
  cxx14::tuple<int, int, int> tc =
      cxx14::tuple_cat(cxx14::make_tuple(1), cxx14::make_tuple(2, 3));
  std::printf("  tuple_cat：size = %d，get<2> = %d\n",
              (int)cxx14::tuple_size<cxx14::tuple<int, int, int> >::value,
              cxx14::get<2>(tc));

  // ---- bitset：固定长度位集合。----------------------------------------
  cxx14::bitset<8> bs;
  bs.set(0);
  bs.set(3);
  bs.set(7);
  std::printf("  bitset<8> set(0,3,7)：count = %lu，test(3) = %d，"
              "to_string = %s，to_ulong = %lu\n",
              (unsigned long)bs.count(), (int)bs.test(3),
              bs.to_string().c_str(), (unsigned long)bs.to_ulong());
  bs.reset(3);
  std::printf("  reset(3) 后 test(3) = %d，count = %lu\n", (int)bs.test(3),
              (unsigned long)bs.count());

  // ---- typeindex：type_info 的可拷贝包装，可作 map/set 的键。----------
  cxx14::type_index ti_int(typeid(int));
  cxx14::type_index ti_int2(typeid(int));
  cxx14::type_index ti_double(typeid(double));
  cxx14::map<cxx14::type_index, int> type_map;
  type_map[ti_int] = 1;
  type_map[ti_double] = 2;
  std::printf("  type_index：int 与 int 相等 = %s，int 与 double 相等 = %s，"
              "作 map 键 size = %lu\n",
              ti_int == ti_int2 ? "是" : "否", ti_int == ti_double ? "是" : "否",
              (unsigned long)type_map.size());
  std::printf("  边界：type_index 依赖 RTTI；name() 是 mangled 名，"
              "示例不打印（跨编译器拼写可能不同）。\n");
}

} // namespace

void
example_stl()
{
  demo_vector();
  demo_sequences();
  demo_array();
  demo_associative();
  demo_unordered();
  demo_iterators();
  demo_algorithms();
  demo_support_layer();
  std::printf("① STL 示例结束。\n");
}
