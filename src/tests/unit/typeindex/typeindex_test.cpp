// ===========================================================================
// typeindex_test.cpp —— cxx14::type_index 自测（由 bitset_typeindex_test.cpp 拆分）
//
// 覆盖：构造、==/!=/</<=/>/>=、hash_code/name、hash<type_index>、容器键用法
// （cxx14::map / cxx14::set / cxx14::unordered_map / cxx14::unordered_set 以
// type_index 为键）、hash_code 单一定义（BUG-TYPEINDEX-002）。C++14 下与
// std::type_index 的差分由 integration/bitset/bitset_typeindex_cxx14_diff_test.cpp
// 覆盖；C++14 编译模式下的 hash_code 单一定义固定由同目录
// typeindex_hash_cxx14_diff_test.cpp 覆盖（本文件全库 C++98 口径编译）。
// ===========================================================================
#include <gtest/gtest.h>
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <cstring>
#include <string>
#include <typeinfo>

TEST(Typeindex, basic)
{
  cxx14::type_index ti(typeid(int));
  cxx14::type_index ti2(typeid(int));
  cxx14::type_index td(typeid(double));

  EXPECT_TRUE(ti == ti2);
  EXPECT_TRUE(!(ti != ti2));
  EXPECT_TRUE(ti != td);
  EXPECT_EQ(ti.hash_code(), ti2.hash_code());
  EXPECT_TRUE(ti.hash_code() != td.hash_code());
  EXPECT_EQ(std::string(ti.name()), std::string(typeid(int).name()));
  EXPECT_EQ(std::string(td.name()), std::string(typeid(double).name()));

  // 严格弱序（std::map 键要求）
  EXPECT_TRUE(!(ti < ti2));
  EXPECT_TRUE(ti < td || td < ti);
  EXPECT_TRUE(ti <= ti2);
  EXPECT_TRUE(ti >= ti2);
  bool consistent = (ti < td) ? !(td < ti) : true;
  EXPECT_TRUE(consistent);

  // hash<type_index>
  cxx14::hash<cxx14::type_index> h;
  EXPECT_EQ(h(ti), ti.hash_code());
  EXPECT_EQ(h(ti), h(ti2));
  cxx14::hash<cxx14::type_index>::result_type r = h(td);
  (void)r;

  // 容器键用法
  cxx14::map<cxx14::type_index, int> m;
  m[ti] = 1;
  m[td] = 2;
  EXPECT_EQ(m.size(), std::size_t(2));
  EXPECT_EQ(m[ti], 1);
  EXPECT_EQ(m[td], 2);

  cxx14::set<cxx14::type_index> st;
  st.insert(ti);
  st.insert(ti2);
  st.insert(td);
  EXPECT_EQ(st.size(), std::size_t(2));

  // std::map 键用法（宿主 C++98 也有 std::type_info 排序，但用自定义比较器）
}

// ---------------------------------------------------------------------------
// BUG-TYPEINDEX-001 回归：type_index 作 unordered 键时 swap()/operator= 必须
// 可编译且保持容器语义。修前 hashtable_policy.hpp 的 _M_swap 用非限定
// `swap(_M_eq(), ...)` + `using ::std::swap`，键类型位于 cxx14 命名空间时
// ADL 同时引入 cxx14::swap ⇒ 调用二义（12 编译器/ABI 全复现）。
// ---------------------------------------------------------------------------
TEST(Typeindex, unorderedMapKey)
{
  typedef cxx14::unordered_map<cxx14::type_index, int> map_t;

  map_t a;
  a[cxx14::type_index(typeid(int))] = 1;
  a[cxx14::type_index(typeid(double))] = 2;
  map_t b;
  b[cxx14::type_index(typeid(char))] = 3;

  // 成员 swap（BUG-001 触发点 1）
  a.swap(b);
  EXPECT_EQ(a.size(), std::size_t(1));
  EXPECT_EQ(b.size(), std::size_t(2));
  EXPECT_EQ(a.count(cxx14::type_index(typeid(char))), std::size_t(1));
  EXPECT_EQ(b[cxx14::type_index(typeid(int))], 1);
  EXPECT_EQ(b[cxx14::type_index(typeid(double))], 2);

  // 非成员 swap（经 cxx14::swap 泛型重载）
  cxx14::swap(a, b);
  EXPECT_EQ(a.size(), std::size_t(2));
  EXPECT_EQ(b.size(), std::size_t(1));

  // operator=（BUG-001 触发点 2：经 _Hashtable 的 swap 分支）
  map_t c;
  c = a;
  EXPECT_EQ(c.size(), std::size_t(2));
  EXPECT_EQ(c[cxx14::type_index(typeid(int))], 1);

  // 拷贝构造 / 自赋值 / 自 swap 不受影响
  map_t d(a);
  EXPECT_EQ(d.size(), std::size_t(2));
  const map_t& c_self = c;
  c = c_self;
  EXPECT_EQ(c.size(), std::size_t(2));
  c.swap(c);
  EXPECT_EQ(c.size(), std::size_t(2));

  // insert/find/rehash/erase 语义不变
  c.rehash(64);
  c[cxx14::type_index(typeid(long))] = 4;
  EXPECT_EQ(c.size(), std::size_t(3));
  map_t::iterator it = c.find(cxx14::type_index(typeid(long)));
  ASSERT_TRUE(it != c.end());
  EXPECT_EQ(it->second, 4);
  EXPECT_EQ(c.erase(cxx14::type_index(typeid(long))), std::size_t(1));
  EXPECT_EQ(c.size(), std::size_t(2));
}

TEST(Typeindex, unorderedSetKey)
{
  typedef cxx14::unordered_set<cxx14::type_index> set_t;

  set_t a;
  a.insert(cxx14::type_index(typeid(int)));
  set_t b;
  b.insert(cxx14::type_index(typeid(double)));
  b.insert(cxx14::type_index(typeid(char)));

  a.swap(b);
  EXPECT_EQ(a.size(), std::size_t(2));
  EXPECT_EQ(b.size(), std::size_t(1));
  EXPECT_EQ(a.count(cxx14::type_index(typeid(double))), std::size_t(1));
  EXPECT_EQ(b.count(cxx14::type_index(typeid(int))), std::size_t(1));

  cxx14::swap(a, b);
  EXPECT_EQ(a.size(), std::size_t(1));
  EXPECT_EQ(b.size(), std::size_t(2));

  set_t c;
  c = a;
  EXPECT_EQ(c.size(), std::size_t(1));
  c.insert(a.begin(), a.end());
  EXPECT_EQ(c.size(), std::size_t(1));

  // 自 swap 与非成员自 swap
  c.swap(c);
  cxx14::swap(c, c);
  EXPECT_EQ(c.size(), std::size_t(1));
}

// ---------------------------------------------------------------------------
// BUG-TYPEINDEX-002 回归：hash_code() 必须是文档化的单一定义（name() 字节
// 哈希），不得随 __cplusplus 切换实现路径。本 TU 以 C++98 编译；
// typeindex_hash_cxx14_diff_test.cpp 以 C++14 编译同一断言 —— 两标准模式
// 都锚定 name() 字节哈希，等价于该 inline 成员只有一份定义（ODR 一致）。
// ---------------------------------------------------------------------------
TEST(Typeindex, hashCodeSingleDefinition)
{
  typedef cxx14::type_index ti_t;
  const ti_t ints[2] = {ti_t(typeid(int)), ti_t(typeid(double))};

  for (int i = 0; i < 2; ++i)
    {
      const char* name = ints[i].name();
      const std::size_t len = std::strlen(name);
      EXPECT_EQ(ints[i].hash_code(),
                cxx14::container::_Hash_impl::hash(name, len));
      EXPECT_EQ(cxx14::hash<ti_t>()(ints[i]), ints[i].hash_code());
      // 同一类型重复构造（不同 type_info 对象）必须同 hash
      const ti_t again(typeid(int));
      EXPECT_EQ(ints[0].hash_code(), again.hash_code());
    }
  EXPECT_TRUE(ints[0].hash_code() != ints[1].hash_code());
}
