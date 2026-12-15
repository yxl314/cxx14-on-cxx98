// 1.0.7 core 组 A 复审探针：typeindex 9 行（type_index/hash<type_index>）。
//
// 编译口径：-std=c++14（std::type_index / std::hash 参考实现）。
#include "probe_common.hpp"

#include <cstddef>
#include <functional>
#include <string>
#include <typeindex>
#include <typeinfo>

#include <cxx14/typeindex/typeindex.hpp>

struct SampleType
{
  int value;
};

int main()
{
  const std::type_info &ti_int = typeid(int);
  const std::type_info &ti_long = typeid(long);
  cxx14::type_index ci(ti_int);
  cxx14::type_index cl(ti_long);
  cxx14::type_index ci2(ti_int);
  std::type_index si(ti_int);
  std::type_index sl(ti_long);

  // name()：与本库 hash 实现相关（按 name() 字节哈希），语义要求与 type_info
  // name 指针/内容一致；std::type_index::name() 返回 type_info::name()。
  areview::report("typeindex:name",
                  std::string(ci.name()) == std::string(si.name())
                      && std::string(ci.name()) == std::string(ti_int.name()),
                  "name");
  areview::report("typeindex:name", std::string(ci.name()) != std::string(cl.name()),
                  "different types differ");

  // hash_code()：等类型同值；hash<type_index> 与 hash_code 一致。
  areview::report("typeindex:hash_code", ci.hash_code() == ci2.hash_code(),
                  "equal types same hash_code");
  areview::report("typeindex:hash_code", areview::same_type_v<
                                            decltype(ci.hash_code()), std::size_t>(),
                  "hash_code type size_t");
  cxx14::hash<cxx14::type_index> h;
  areview::report("typeindex:hash::operator()",
                  h(ci) == ci.hash_code() && h(ci) == h(ci2)
                      && areview::same_type_v<decltype(h(ci)), std::size_t>(),
                  "hash<type_index> follows hash_code");

  // 比较运算符：与 type_info::before 语义一致（严格弱序全序）。
  areview::report("typeindex:operator==", (ci == ci2) == (si == si),
                  "operator==");
  areview::report("typeindex:operator==", (ci == cl) == (si == sl), "operator== mixed");
  areview::report("typeindex:operator!=", (ci != cl) == (si != sl), "operator!=");
  areview::report("typeindex:operator<", (ci < cl) == (si < sl), "operator<");
  areview::report("typeindex:operator>", (ci > cl) == (si > sl), "operator>");
  areview::report("typeindex:operator<=",
                  (ci <= cl) == (si <= sl) && (ci <= ci2) == (si <= si),
                  "operator<=");
  areview::report("typeindex:operator>=",
                  (ci >= cl) == (si >= sl) && (ci >= ci2) == (si >= si),
                  "operator>=");
  // 全序一致性：a<b 与 b<a 互斥且 == 时都不成立
  areview::report("typeindex:operator<",
                  (ci < cl) != (cl < ci) && !(ci < ci2), "strict weak order");

  // 可用于关联容器键（C++14 std::type_index 的用途）。
  cxx14::type_index key = ci;
  areview::report("typeindex:hash_code", key.hash_code() == ci.hash_code(),
                  "copyable key");

  return areview::finish();
}
