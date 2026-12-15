// 1.0.7 core 组 A 复审探针：tuple 28 行 + utility 21 行（pair/tuple 协议/get/
// 比较/swap/addressof/piecewise_construct）。
//
// 编译口径：-std=c++14（std::pair/std::tuple/std::tuple_element 参考实现）。
#include "probe_common.hpp"

#include <array>
#include <string>
#include <tuple>
#include <utility>

#include <cxx14/container/array.hpp>
#include <cxx14/tuple/tuple.hpp>
#include <cxx14/utility/utility.hpp>

namespace
{

struct AddressHijacker
{
  AddressHijacker *operator&() { return 0; }
  const AddressHijacker *operator&() const { return 0; }
};

} // namespace

int main()
{
  // ---- pair 类型/字段/嵌套 typedef ----
  {
    cxx14::pair<int, long> p(3, 4L);
    areview::report("tuple:pair:first_type",
                    areview::same_type_v<cxx14::pair<int, long>::first_type, int>()
                        && areview::same_type_v<std::pair<int, long>::first_type, int>(),
                    "first_type");
    areview::report("tuple:pair:second_type",
                    areview::same_type_v<cxx14::pair<int, long>::second_type, long>()
                        && areview::same_type_v<std::pair<int, long>::second_type, long>(),
                    "second_type");
    areview::report("tuple:pair:first", p.first == 3 && p.second == 4L, "fields");
    areview::report("tuple:pair:second", p.second == 4L, "second field");
    p.first = 9;
    areview::report("tuple:pair:first", p.first == 9, "field writable");
  }

  // ---- pair 构造/赋值 ----
  {
    cxx14::pair<int, long> p1;
    cxx14::pair<int, long> p2(3, 4L);
    cxx14::pair<int, long> p3(p2);
    cxx14::pair<long, long> p4(p2);
    areview::report("tuple:pair:pair", p1.first == 0 && p1.second == 0L, "default ctor");
    areview::report("tuple:pair:pair", p3 == p2, "copy ctor");
    areview::report("tuple:pair:pair", p4.first == 3L && p4.second == 4L, "converting ctor");
    cxx14::pair<long, long> q(7L, 8L);
    cxx14::pair<int, long> r;
    r = q;
    areview::report("tuple:pair:operator=", r.first == 7 && r.second == 8L,
                    "converting assignment");
    cxx14::pair<int, long> s;
    s = r;
    areview::report("tuple:pair:operator=", s == r, "copy assignment");
  }

  // ---- pair swap（成员 + 自由 swap 特化） ----
  {
    cxx14::pair<int, long> a(1, 2L);
    cxx14::pair<int, long> b(3, 4L);
    a.swap(b);
    areview::report("tuple:pair:swap", a.first == 3 && b.first == 1, "member swap");
    cxx14::pair<int, long> c(5, 6L);
    cxx14::pair<int, long> d(7, 8L);
    cxx14::swap(c, d);
    areview::report("utility:swap_pair", c.first == 7 && d.first == 5, "free swap(pair)");
    std::pair<int, long> e(5, 6L);
    std::pair<int, long> f(7, 8L);
    std::swap(e, f);
    areview::report("utility:swap_pair", e.first == 7 && f.first == 5, "std free swap(pair)");
  }

  // ---- pair get ----
  {
    cxx14::pair<int, long> p(11, 12L);
    const cxx14::pair<int, long> cp(13, 14L);
    std::pair<int, long> sp(11, 12L);
    areview::report("tuple:get:pair",
                    cxx14::get<0>(p) == std::get<0>(sp)
                        && cxx14::get<1>(p) == std::get<1>(sp)
                        && cxx14::get<0>(p) == 11 && cxx14::get<1>(cp) == 14L,
                    "get<0>/get<1> pair");
    // C++14 [pair.astuple] 的按类型 get：get<T>(pair&) / get<T>(const pair&)，
    // 取第一个/第二个元素取决于 T 在 pair 中的位置。
    areview::report("utility:get:pair_by_type",
                    cxx14::get<int>(p) == std::get<int>(sp)
                        && cxx14::get<long>(p) == std::get<long>(sp)
                        && &cxx14::get<int>(p) == &p.first
                        && &cxx14::get<long>(p) == &p.second
                        && cxx14::get<int>(cp) == 13
                        && &cxx14::get<long>(cp) == &cp.second,
                    "get<T>(pair)");
    // const pair 引用行（reference_only 行）与 lvalue 引用形态
    areview::report("tuple:get:pair",
                    &cxx14::get<0>(p) == &p.first && &cxx14::get<1>(cp) == &cp.second,
                    "get returns references");
  }

  // ---- pair 比较 ----
  {
    cxx14::pair<int, int> a(1, 2);
    cxx14::pair<int, int> b(1, 3);
    std::pair<int, int> sa(1, 2);
    std::pair<int, int> sb(1, 3);
    areview::report("tuple:operator==",
                    (a == a) == (sa == sa) && (a == b) == (sa == sb), "operator==");
    areview::report("tuple:operator!=", (a != b) == (sa != sb), "operator!=");
    areview::report("tuple:operator<", (a < b) == (sa < sb), "operator<");
    areview::report("tuple:operator>", (a > b) == (sa > sb), "operator>");
    areview::report("tuple:operator<=", (a <= b) == (sa <= sb), "operator<=");
    areview::report("tuple:operator>=", (a >= b) == (sa >= sb), "operator>=");
  }

  // ---- tuple 协议：tuple_size / tuple_element（pair/array/tuple/cv） ----
  {
    areview::report("utility:tuple_size",
                    cxx14::tuple_size<cxx14::pair<int, long> >::value == 2
                        && std::tuple_size<std::pair<int, long> >::value == 2,
                    "tuple_size<pair>");
    areview::report("utility:tuple_element",
                    areview::same_type_v<
                        cxx14::tuple_element<0, cxx14::pair<int, long> >::type, int>()
                        && areview::same_type_v<
                            cxx14::tuple_element<1, cxx14::pair<int, long> >::type, long>(),
                    "tuple_element<pair>");
    areview::report("utility:tuple_element",
                    areview::same_type_v<
                        cxx14::tuple_element<1, cxx14::array<int, 3> >::type, int>()
                        && areview::same_type_v<
                            std::tuple_element<1, std::array<int, 3> >::type, int>(),
                    "tuple_element<array>");
    areview::report("utility:tuple_size",
                    cxx14::tuple_size<cxx14::array<int, 3> >::value == 3
                        && std::tuple_size<std::array<int, 3> >::value == 3,
                    "tuple_size<array>");
    // cv 限定（tuple-protocol reference_only 行）
    areview::report("utility:tuple_size",
                    cxx14::tuple_size<const cxx14::pair<int, long> >::value == 2
                        && cxx14::tuple_size<volatile cxx14::pair<int, long> >::value == 2
                        && cxx14::tuple_size<const volatile cxx14::pair<int, long> >::value == 2
                        && std::tuple_size<const std::pair<int, long> >::value == 2,
                    "tuple_size cv-qualified");
    areview::report("utility:tuple_element",
                    areview::same_type_v<
                        cxx14::tuple_element<0, const cxx14::pair<int, long> >::type,
                        const int>()
                        && areview::same_type_v<
                            std::tuple_element<0, const std::pair<int, long> >::type,
                            const int>(),
                    "tuple_element cv-qualified");
    areview::report("utility:tuple_size",
                    cxx14::tuple_size<cxx14::tuple<int, long, char> >::value == 3,
                    "tuple_size<tuple>");
    areview::report("utility:tuple_element",
                    areview::same_type_v<
                        cxx14::tuple_element<2, cxx14::tuple<int, long, char> >::type, char>(),
                    "tuple_element<tuple>");
  }

  // ---- tuple get（lvalue：按 index / 按类型） ----
  {
    cxx14::tuple<int, long, char> t(1, 2L, 'c');
    areview::report("utility:get",
                    cxx14::get<0>(t) == 1 && cxx14::get<1>(t) == 2L
                        && cxx14::get<2>(t) == 'c',
                    "get<index>(tuple)");
    areview::report("tuple:get:tuple",
                    cxx14::get<1>(t) == std::get<1>(std::make_tuple(1, 2L, 'c'))
                        && &cxx14::get<0>(t) == &cxx14::get<0>(t),
                    "get<index> tuple ref");
    areview::report("utility:get",
                    cxx14::get<long>(t) == 2L
                        && &cxx14::get<long>(t) == &cxx14::get<1>(t),
                    "get<T>(tuple)");
    const cxx14::tuple<int, long, char> ct(3, 4L, 'd');
    areview::report("utility:get",
                    cxx14::get<0>(ct) == 3 && cxx14::get<long>(ct) == 4L,
                    "const tuple get");
  }

  // ---- piecewise_construct_t（signature_mismatch A 行：explicit 默认构造） ----
  {
    cxx14::piecewise_construct_t pc = cxx14::piecewise_construct_t();
    std::piecewise_construct_t spc = std::piecewise_construct_t();
    (void)pc;
    (void)spc;
    areview::report("tuple:piecewise_construct_t::piecewise_construct_t",
                    sizeof(cxx14::piecewise_construct_t) >= 1
                        && sizeof(cxx14::piecewise_construct) >= 1,
                    "piecewise_construct_t constructible");
  }

  // ---- addressof（重载 operator& 的真实地址） ----
  {
    AddressHijacker obj;
    areview::report("utility:addressof",
                    cxx14::addressof(obj) == std::addressof(obj)
                        && cxx14::addressof(obj) != 0,
                    "addressof bypasses operator&");
    const int value = 5;
    areview::report("utility:addressof", cxx14::addressof(value) == &value,
                    "addressof const");
  }

  return areview::finish();
}
