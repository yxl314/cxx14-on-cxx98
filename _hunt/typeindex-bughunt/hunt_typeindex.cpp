// ===========================================================================
// _hunt/typeindex-bughunt/hunt_typeindex.cpp —— typeindex 单 TU 核心狩猎（C++98）
//   相等/序公理、hash_code 不变量与稳定性、name 一致性、容器键、动态类型、
//   内部链接类型、布局、长名字/大量类型 hash 分发。
// ===========================================================================
#include <cxx14/typeindex/typeindex.hpp>
#include <cxx14/container/container.hpp>

#include <typeinfo>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <vector>

#include "tu_shared_types.hpp"

static int g_fails = 0;
static int g_checks = 0;
static void ck(bool ok, int line, const char* what)
{
  ++g_checks;
  if (!ok) { ++g_fails; std::printf("FAIL %d: %s\n", line, what); }
}
#define CK(x) ck((x), __LINE__, #x)

namespace { struct hidden_type { int v; }; }

struct Base { virtual ~Base() { } int b; };
struct Derived : Base { int d; };
struct Other : Base { int o; };

struct DynamicCheck
{
  static const std::type_info* dyn(const Base* p) { return &typeid(*p); }
};

typedef void (*fn_ptr)();

static const std::type_info* const g_tis[] = {
  &typeid(int),
  &typeid(unsigned int),
  &typeid(long),
  &typeid(unsigned long),
  &typeid(short),
  &typeid(char),
  &typeid(unsigned char),
  &typeid(float),
  &typeid(double),
  &typeid(long double),
  &typeid(bool),
  &typeid(void*),
  &typeid(const int*),
  &typeid(int*),
  &typeid(fn_ptr),
  &typeid(ti_hunt::alpha),
  &typeid(ti_hunt::beta),
  &typeid(ti_hunt::gamma),
  &typeid(ti_hunt::empty),
  &typeid(ti_hunt::color),
  &typeid(ti_hunt::number),
  &typeid(ti_hunt::outer::inner),
  &typeid(ti_hunt::box3),
  &typeid(ti_hunt::box6),
  &typeid(ti_hunt::very_long_type_name_for_hash_coverage_abcdefghijklmnopqrstuvwxyz_0123456789),
  &typeid(hidden_type),
  &typeid(Base),
  &typeid(Derived),
  &typeid(int[3]),
  &typeid(int[7])
};
static const int g_n = (int)(sizeof(g_tis) / sizeof(g_tis[0]));

int main()
{
  std::vector<cxx14::type_index> v;
  for (int i = 0; i < g_n; ++i)
    v.push_back(cxx14::type_index(*g_tis[i]));

  // 1) 类型多样性 / name 一致性
  CK((int)v.size() == g_n);
  for (int i = 0; i < g_n; ++i)
  {
    CK(v[i].name() != 0 && v[i].name()[0] != '\0');
    CK(std::strcmp(v[i].name(), g_tis[i]->name()) == 0);
    CK(v[i].hash_code() == v[i].hash_code());
  }
  for (int i = 0; i < g_n; ++i)
    for (int j = i + 1; j < g_n; ++j)
      CK(std::strcmp(v[i].name(), v[j].name()) != 0); // 选择的外部类型两两不同

  // 2) 相等 / 序公理（全矩阵；含传递性抽样 O(n^3)）
  cxx14::hash<cxx14::type_index> hasher;
  for (int i = 0; i < g_n; ++i)
  {
    CK(v[i] == v[i] && !(v[i] != v[i]));
    CK(!(v[i] < v[i]));
    CK(v[i] <= v[i] && v[i] >= v[i] && !(v[i] > v[i]));
    CK(hasher(v[i]) == v[i].hash_code());
    for (int j = 0; j < g_n; ++j)
    {
      CK((v[i] == v[j]) == (v[j] == v[i]));
      CK((v[i] != v[j]) == !(v[i] == v[j]));
      CK((v[i] < v[j]) == (v[j] > v[i]));
      CK((v[i] <= v[j]) == !(v[j] < v[i]));
      CK((v[i] >= v[j]) == !(v[i] < v[j]));
      const int rel = (v[i] < v[j] ? 1 : 0) + (v[j] < v[i] ? 1 : 0) + (v[i] == v[j] ? 1 : 0);
      CK(rel == 1); // 三歧：恰有一种关系
      if (v[i] == v[j]) CK(v[i].hash_code() == v[j].hash_code());
    }
  }
  for (int i = 0; i < g_n; ++i)
    for (int j = 0; j < g_n; ++j)
      for (int k = 0; k < g_n; ++k)
        if (v[i] < v[j] && v[j] < v[k]) CK(v[i] < v[k]);
  for (int i = 0; i < g_n; ++i)
    for (int j = 0; j < g_n; ++j)
      for (int k = 0; k < g_n; ++k)
      {
        const bool ij_eq = !(v[i] < v[j]) && !(v[j] < v[i]);
        const bool jk_eq = !(v[j] < v[k]) && !(v[k] < v[j]);
        if (ij_eq && jk_eq) CK(!(v[i] < v[k]) && !(v[k] < v[i]));
      }

  // 3) hash 关系：同型同 hash；不同型碰撞计数（标准允许，仅报告）
  int collisions = 0;
  for (int i = 0; i < g_n; ++i)
    for (int j = i + 1; j < g_n; ++j)
      if (v[i].hash_code() == v[j].hash_code()) ++collisions;
  std::printf("INFO distinct_types=%d hash_collisions=%d\n", g_n, collisions);
  // FNV-1a 对 30 个不同 name 不应碰撞；若碰撞则记录（不直接判标准违规）
  CK(collisions == 0);

  // hash 低位/桶分发粗检（仅信息）
  int buckets[64];
  for (int i = 0; i < 64; ++i) buckets[i] = 0;
  for (int i = 0; i < g_n; ++i) ++buckets[v[i].hash_code() % 64];
  int used = 0;
  for (int i = 0; i < 64; ++i) if (buckets[i]) ++used;
  std::printf("INFO hash_mod64_used=%d/%d\n", used, 64);

  // 4) 动态类型 / 异常动态类型
  {
    Base* p = new Derived();
    CK(cxx14::type_index(typeid(*p)) == cxx14::type_index(typeid(Derived)));
    CK(cxx14::type_index(typeid(*p)) != cxx14::type_index(typeid(Base)));
    Base* q = new Other();
    CK(cxx14::type_index(typeid(*q)) != cxx14::type_index(typeid(*p)));
    delete p;
    delete q;
  }
  {
    bool caught = false;
    try { throw Derived(); }
    catch (Base& e)
    {
      caught = true;
      CK(cxx14::type_index(typeid(e)) == cxx14::type_index(typeid(Derived)));
    }
    CK(caught);
  }

  // 5) 引用/顶层 cv 剥离语义（C++14 [type.info]）
  CK(cxx14::type_index(typeid(int&)) == cxx14::type_index(typeid(int)));
  CK(cxx14::type_index(typeid(const int)) == cxx14::type_index(typeid(int)));

  // 6) 容器键（有序 + 无序），含跨类型查找与 swap
  {
    cxx14::set<cxx14::type_index> s;
    cxx14::map<cxx14::type_index, int> m;
    cxx14::unordered_set<cxx14::type_index> us;
    cxx14::unordered_map<cxx14::type_index, int> um;
    for (int i = 0; i < g_n; ++i)
    {
      s.insert(v[i]); m[v[i]] = i; us.insert(v[i]); um[v[i]] = i;
    }
    CK((int)s.size() == g_n && (int)m.size() == g_n);
    CK((int)us.size() == g_n && (int)um.size() == g_n);
    for (int i = 0; i < g_n; ++i)
    {
      CK(s.count(v[i]) == 1);
      CK(m.find(v[i]) != m.end() && m[v[i]] == i);
      CK(us.count(v[i]) == 1);
      CK(um.find(v[i]) != um.end() && um[v[i]] == i);
    }
    cxx14::set<cxx14::type_index> s2; s2.swap(s);
    CK((int)s2.size() == g_n && s.empty());
    cxx14::unordered_set<cxx14::type_index> us2; us2.swap(us);
    CK((int)us2.size() == g_n && us.empty());
  }

  // 7) 布局：type_index 只持有 type_info 指针
  CK(sizeof(cxx14::type_index) == sizeof(void*));
  // 拷贝/赋值后等价
  {
    cxx14::type_index a(*g_tis[0]);
    cxx14::type_index b(a);
    cxx14::type_index c(*g_tis[1]);
    c = b;
    CK(a == c && a.hash_code() == c.hash_code());
  }

  std::printf("SUMMARY hunt_typeindex checks=%d failures=%d types=%d\n",
              g_checks, g_fails, g_n);
  return g_fails ? 1 : 0;
}
