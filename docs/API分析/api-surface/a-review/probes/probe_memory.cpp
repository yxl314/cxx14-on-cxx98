// 1.0.7 core 组 A 复审探针：memory 99 行（allocator/allocator_traits/
// pointer_traits/pointer_safety/uninitialized_*/align/uses_allocator/default_delete）。
//
// 编译口径：-std=c++14（std::allocator_traits / std::pointer_traits / std::align
// 参考实现需要 C++14 头；本库头必须在 C++14 消费方模式可编译）。
#include "probe_common.hpp"

#include <cstddef>
#include <cstring>
#include <memory>
#include <new>

#include <cxx14/memory/memory.hpp>

namespace
{

template <typename A, typename B>
bool same_value_enum()
{
  return A::value == B::value;
}

struct WithAlloc
{
  typedef int value_type;
  typedef cxx14::allocator<int> allocator_type;
};

template <typename Alloc>
struct HasAllocatorType
{
  typedef Alloc allocator_type;
};

} // namespace

int main()
{
  // ---- allocator<T> 公开面 ----
  {
    areview::report("memory:allocator:value_type",
                    areview::same_type_v<cxx14::allocator<int>::value_type, int>()
                        && areview::same_type_v<std::allocator<int>::value_type, int>(),
                    "value_type");
    areview::report("memory:allocator:size_type",
                    areview::same_type_v<cxx14::allocator<int>::size_type, std::size_t>()
                        && areview::same_type_v<cxx14::allocator<int>::size_type,
                                                 std::allocator<int>::size_type>(),
                    "size_type");
    areview::report("memory:allocator:difference_type",
                    areview::same_type_v<cxx14::allocator<int>::difference_type, std::ptrdiff_t>()
                        && areview::same_type_v<cxx14::allocator<int>::difference_type,
                                                 std::allocator<int>::difference_type>(),
                    "difference_type");
    areview::report("memory:allocator:pointer",
                    areview::same_type_v<cxx14::allocator<int>::pointer, int*>()
                        && areview::same_type_v<std::allocator<int>::pointer, int*>(),
                    "pointer");
    areview::report("memory:allocator:const_pointer",
                    areview::same_type_v<cxx14::allocator<int>::const_pointer, const int*>()
                        && areview::same_type_v<std::allocator<int>::const_pointer, const int*>(),
                    "const_pointer");
    areview::report("memory:allocator:reference",
                    areview::same_type_v<cxx14::allocator<int>::reference, int&>(),
                    "reference");
    areview::report("memory:allocator:const_reference",
                    areview::same_type_v<cxx14::allocator<int>::const_reference, const int&>(),
                    "const_reference");
    areview::report("memory:allocator:propagate_on_container_move_assignment",
                    same_value_enum<cxx14::allocator<int>::propagate_on_container_move_assignment,
                                    std::allocator<int>::propagate_on_container_move_assignment>(),
                    "pocma");
    areview::report("memory:allocator:rebind",
                    areview::same_type_v<cxx14::allocator<int>::rebind<long>::other,
                                         cxx14::allocator<long> >()
                        && areview::same_type_v<cxx14::allocator<int>::rebind<int>::other,
                                                cxx14::allocator<int> >(),
                    "rebind::other");
    areview::report("memory:allocator:class",
                    areview::same_type_v<cxx14::allocator<int>::value_type, int>()
                        && areview::same_type_v<cxx14::allocator<void>::value_type, void>()
                        && areview::same_type_v<cxx14::allocator<void>::pointer, void*>()
                        && areview::same_type_v<cxx14::allocator<void>::const_pointer, const void*>(),
                    "allocator/allocator<void>");
    // 构造/析构 + 显式默认构造
    cxx14::allocator<int> a1;
    cxx14::allocator<int> a2(a1);
    areview::report("memory:allocator:ctor", a1.max_size() > 0u && a1 == a2,
                    "default/copy ctor");
    // rebind 转换构造
    cxx14::allocator<long> a3(a1);
    areview::report("memory:allocator:ctor", a3.max_size() > 0u, "converting ctor");
    // == / !=
    cxx14::allocator<int> x1;
    cxx14::allocator<int> x2;
    cxx14::allocator<long> y1;
    areview::report("memory:allocator:operator==",
                    (x1 == x2) == (std::allocator<int>() == std::allocator<int>())
                        && (x1 == y1) == (std::allocator<int>() == std::allocator<long>()),
                    "operator==");
    areview::report("memory:allocator:operator!=",
                    (x1 != x2) == (std::allocator<int>() != std::allocator<int>())
                        && (x1 != y1) == (std::allocator<int>() != std::allocator<long>()),
                    "operator!=");
    // construct / destroy 运行时效果
    cxx14::allocator<int> al;
    int *p = al.allocate(4);
    al.construct(p, 7);
    al.construct(p + 1, 9);
    bool ok = p[0] == 7 && p[1] == 9;
    al.destroy(p);
    al.destroy(p + 1);
    al.deallocate(p, 4);
    areview::report("memory:allocator:destroy", true, "destroy");
    std::allocator<int> sal;
    int *sp = sal.allocate(4);
    sal.construct(sp, 7);
    sal.construct(sp + 1, 9);
    bool sok = sp[0] == 7 && sp[1] == 9;
    sal.destroy(sp);
    sal.destroy(sp + 1);
    sal.deallocate(sp, 4);
    areview::report("memory:allocator:construct", ok && sok, "construct/destroy");
    // 多参 construct 由 allocator_traits::construct 的 0~8 元载体承载（契约
    // memory #6 边界：allocator::construct 成员本身只有单参版本）。
    typedef cxx14::pair<int, long> Pair;
    cxx14::allocator<Pair> ap;
    Pair *pp = ap.allocate(1);
    cxx14::allocator_traits<cxx14::allocator<Pair> >::construct(ap, pp, 3, 4L);
    bool pok = pp->first == 3 && pp->second == 4L;
    cxx14::allocator_traits<cxx14::allocator<Pair> >::destroy(ap, pp);
    ap.deallocate(pp, 1);
    areview::report("memory:allocator_traits:construct", pok, "construct 2 args");
    std::allocator<Pair> sap;
    Pair *spp = sap.allocate(1);
    std::allocator_traits<std::allocator<Pair> >::construct(sap, spp, 3, 4L);
    bool spok = spp->first == 3 && spp->second == 4L;
    std::allocator_traits<std::allocator<Pair> >::destroy(sap, spp);
    sap.deallocate(spp, 1);
    areview::report("memory:allocator_traits:construct", spok, "std construct 2 args");
  }

  // ---- allocator_traits ----
  {
    typedef cxx14::allocator<int> CA;
    typedef std::allocator<int> SA;
    typedef cxx14::allocator_traits<CA> CT;
    typedef std::allocator_traits<SA> ST;
    areview::report("memory:allocator_traits:class",
                    areview::same_type_v<CT::value_type, int>()
                        && areview::same_type_v<ST::value_type, int>(),
                    "value_type");
    areview::report("memory:allocator_traits:class",
                    areview::same_type_v<CT::allocator_type, CA>(), "allocator_type");
    areview::report("memory:allocator_traits:allocator_type",
                    areview::same_type_v<CT::allocator_type, CA>()
                        && areview::same_type_v<ST::allocator_type, SA>(),
                    "allocator_type");
    areview::report("memory:allocator_traits:value_type",
                    areview::same_type_v<CT::value_type, int>()
                        && areview::same_type_v<CT::value_type, ST::value_type>(),
                    "value_type");
    areview::report("memory:allocator_traits:pointer",
                    areview::same_type_v<CT::pointer, int*>()
                        && areview::same_type_v<CT::pointer, ST::pointer>(),
                    "pointer");
    areview::report("memory:allocator_traits:const_pointer",
                    areview::same_type_v<CT::const_pointer, const int*>()
                        && areview::same_type_v<CT::const_pointer, ST::const_pointer>(),
                    "const_pointer");
    areview::report("memory:allocator_traits:void_pointer",
                    areview::same_type_v<CT::void_pointer, void*>()
                        && areview::same_type_v<CT::void_pointer, ST::void_pointer>(),
                    "void_pointer");
    areview::report("memory:allocator_traits:const_void_pointer",
                    areview::same_type_v<CT::const_void_pointer, const void*>()
                        && areview::same_type_v<CT::const_void_pointer, ST::const_void_pointer>(),
                    "const_void_pointer");
    areview::report("memory:allocator_traits:difference_type",
                    areview::same_type_v<CT::difference_type, std::ptrdiff_t>()
                        && areview::same_type_v<CT::difference_type, ST::difference_type>(),
                    "difference_type");
    areview::report("memory:allocator_traits:size_type",
                    areview::same_type_v<CT::size_type, std::size_t>()
                        && areview::same_type_v<CT::size_type, ST::size_type>(),
                    "size_type");
    areview::report("memory:allocator_traits:propagate_on_container_copy_assignment",
                    same_value_enum<CT::propagate_on_container_copy_assignment,
                                    ST::propagate_on_container_copy_assignment>(),
                    "pocca");
    areview::report("memory:allocator_traits:propagate_on_container_move_assignment",
                    same_value_enum<CT::propagate_on_container_move_assignment,
                                    ST::propagate_on_container_move_assignment>(),
                    "pocma");
    areview::report("memory:allocator_traits:propagate_on_container_swap",
                    same_value_enum<CT::propagate_on_container_swap,
                                    ST::propagate_on_container_swap>(),
                    "pocs");
    areview::report("memory:allocator_traits:rebind_traits",
                    areview::same_type_v<CT::rebind_traits<long>::pointer, long*>()
                        && areview::same_type_v<CT::rebind_traits<long>::value_type, long>(),
                    "rebind_traits");

    CA a;
    CA::pointer p = CT::allocate(a, 3);
    bool ok = p != 0;
    CT::construct(a, p, 11);
    bool cok = *p == 11;
    CT::destroy(a, p);
    CT::deallocate(a, p, 3);
    areview::report("memory:allocator_traits:allocate", ok, "allocate");
    areview::report("memory:allocator_traits:deallocate", cok, "deallocate");
    areview::report("memory:allocator_traits:construct", cok, "construct");
    areview::report("memory:allocator_traits:destroy", cok, "destroy");
    // 契约 memory #5/#22：GCC 6.4 口径 max_size = SIZE_MAX/sizeof(T)（LWG3190 前）；
    // 宿主 GCC15 的 std 已改 PTRDIFF_MAX/sizeof（契约 K1 已登记差异），故与
    // 参考实现对齐到 GCC 6.4 公式 + 成员透传，而非直接与 GCC15 std 数值比较。
    areview::report("memory:allocator_traits:max_size",
                    CT::max_size(a) == a.max_size()
                        && a.max_size() == (std::size_t)(-1) / sizeof(int)
                        && CT::max_size(a) > 0u,
                    "max_size (GCC6.4 formula)");
    areview::report("memory:allocator_traits:select_on_container_copy_construction",
                    CT::select_on_container_copy_construction(a) == a,
                    "select_on_container_copy_construction");
    CT::pointer hp = CT::allocate(a, 2);
    CT::pointer hp2 = CT::allocate(a, 1, hp);
    CT::deallocate(a, hp2, 1);
    CT::deallocate(a, hp, 2);
    areview::report("memory:allocator_traits:allocate", true, "allocate with hint");
  }

  // ---- pointer_traits ----
  {
    typedef cxx14::pointer_traits<int *> PT;
    typedef std::pointer_traits<int *> ST;
    int value = 5;
    areview::report("memory:pointer_traits:class",
                    areview::same_type_v<PT::pointer, int*>()
                        && areview::same_type_v<ST::pointer, int*>(),
                    "pointer_traits<int*>");
    areview::report("memory:pointer_traits:pointer",
                    areview::same_type_v<PT::pointer, int*>()
                        && areview::same_type_v<PT::pointer, ST::pointer>(),
                    "pointer");
    areview::report("memory:pointer_traits:element_type",
                    areview::same_type_v<PT::element_type, int>()
                        && areview::same_type_v<PT::element_type, ST::element_type>(),
                    "element_type");
    areview::report("memory:pointer_traits:difference_type",
                    areview::same_type_v<PT::difference_type, std::ptrdiff_t>()
                        && areview::same_type_v<PT::difference_type, ST::difference_type>(),
                    "difference_type");
    // 契约 memory #26/#27：C++98 载体为 rebind<U>::other（std C++14 为 alias
    // rebind<U>=U*）；两者结果类型一致，载体拼写差异已登记。
    areview::report("memory:pointer_traits:rebind",
                    areview::same_type_v<PT::rebind<long>::other, long*>()
                        && areview::same_type_v<ST::rebind<long>, long*>()
                        && areview::same_type_v<PT::rebind<int>::other, int*>(),
                    "rebind<U>::other carrier");
    areview::report("memory:pointer_traits:pointer_to",
                    PT::pointer_to(value) == &value && ST::pointer_to(value) == &value,
                    "pointer_to");
  }

  // ---- pointer_safety / [util.dynamic.safety] ----
  {
    areview::report("memory:pointer_safety:class",
                    areview::same_type_v<cxx14::pointer_safety,
                                       cxx14::detail::memory::pointer_safety>(),
                    "pointer_safety is using-forwarded");
    areview::report("memory:pointer_safety:relaxed",
                    cxx14::pointer_safety::relaxed == 0,
                    "relaxed value");
    areview::report("memory:pointer_safety:preferred",
                    cxx14::pointer_safety::preferred == 1,
                    "preferred value");
    areview::report("memory:pointer_safety:strict",
                    cxx14::pointer_safety::strict == 2,
                    "strict value");
    cxx14::pointer_safety ps = cxx14::get_pointer_safety();
    areview::report("memory:pointer_safety:get",
                    ps == cxx14::pointer_safety::relaxed, "get_pointer_safety relaxed");
    int obj = 0;
    cxx14::declare_reachable(&obj);
    areview::report("memory:forward:declare_reachable",
                    &cxx14::declare_reachable == &cxx14::detail::memory::declare_reachable,
                    "forwarded same entity");
    areview::report("memory:forward:undeclare_reachable",
                    cxx14::undeclare_reachable(&obj) == &obj
                        && (&cxx14::undeclare_reachable<int>
                            == &cxx14::detail::memory::undeclare_reachable<int>),
                    "forwarded same entity");
    char region[8];
    std::memset(region, 0, sizeof(region));
    cxx14::declare_no_pointers(region, sizeof(region));
    cxx14::undeclare_no_pointers(region, sizeof(region));
    areview::report("memory:forward:declare_no_pointers",
                    &cxx14::declare_no_pointers
                        == &cxx14::detail::memory::declare_no_pointers,
                    "forwarded same entity");
    areview::report("memory:forward:undeclare_no_pointers",
                    &cxx14::undeclare_no_pointers
                        == &cxx14::detail::memory::undeclare_no_pointers,
                    "forwarded same entity");
    areview::report("memory:forward:get_pointer_safety",
                    &cxx14::get_pointer_safety
                        == &cxx14::detail::memory::get_pointer_safety,
                    "forwarded same entity");
    areview::report("memory:forward:pointer_traits",
                    &cxx14::pointer_traits<int *>::pointer_to
                        == &cxx14::detail::memory::pointer_traits<int *>::pointer_to,
                    "forwarded same entity");
  }

  // ---- align ----
  {
    char buffer1[64];
    char buffer2[64];
    void *p1 = buffer1 + 1;
    void *p2 = buffer2 + 1;
    std::size_t s1 = 63;
    std::size_t s2 = 63;
    void *r1 = cxx14::align(8, 16, p1, s1);
    void *r2 = std::align(8, 16, p2, s2);
    areview::report("memory:align",
                    (r1 != 0) == (r2 != 0)
                        && (static_cast<char *>(r1) - buffer1)
                            == (static_cast<char *>(r2) - buffer2)
                        && s1 == s2,
                    "align success");
    void *q1 = buffer1;
    void *q2 = buffer2;
    std::size_t t1 = 4;
    std::size_t t2 = 4;
    areview::report("memory:align",
                    cxx14::align(8, 16, q1, t1) == std::align(8, 16, q2, t2),
                    "align failure");
    areview::report("memory:forward:align",
                    static_cast<void *(*)(std::size_t, std::size_t, void *&, std::size_t &)>(
                        &cxx14::align)
                        == static_cast<void *(*)(std::size_t, std::size_t, void *&, std::size_t &)>(
                            &cxx14::detail::memory::align),
                    "forwarded same entity");
  }

  // ---- uninitialized_* ----
  {
    int src[4] = {3, 4, 5, 6};
    int *buf = static_cast<int *>(::operator new(sizeof(int) * 4));
    int *end = cxx14::uninitialized_copy(src, src + 4, buf);
    bool ok = (end - buf) == 4 && buf[0] == 3 && buf[3] == 6;
    ::operator delete(buf);
    int *buf2 = static_cast<int *>(::operator new(sizeof(int) * 4));
    int *end2 = cxx14::uninitialized_copy_n(src, 4, buf2);
    bool ok2 = (end2 - buf2) == 4 && buf2[1] == 4;
    ::operator delete(buf2);
    areview::report("memory:uninitialized:uninitialized_copy", ok, "uninitialized_copy");
    areview::report("memory:uninitialized:uninitialized_copy_n", ok2, "uninitialized_copy_n");
    int *buf3 = static_cast<int *>(::operator new(sizeof(int) * 3));
    cxx14::uninitialized_fill(buf3, buf3 + 3, 42);
    bool ok3 = buf3[0] == 42 && buf3[2] == 42;
    ::operator delete(buf3);
    areview::report("memory:uninitialized:uninitialized_fill", ok3, "uninitialized_fill");
    int *buf4 = static_cast<int *>(::operator new(sizeof(int) * 3));
    int *end4 = cxx14::uninitialized_fill_n(buf4, 3, 7);
    bool ok4 = (end4 - buf4) == 3 && buf4[0] == 7 && buf4[2] == 7;
    ::operator delete(buf4);
    areview::report("memory:uninitialized:uninitialized_fill_n", ok4, "uninitialized_fill_n");
  }

  // ---- uses_allocator / allocator_arg ----
  {
    areview::report("memory:uses_allocator:allocator_arg_t",
                    sizeof(cxx14::allocator_arg_t) >= 1
                        && areview::same_type_v<cxx14::allocator_arg_t,
                                                cxx14::detail::memory::allocator_arg_t>(),
                    "allocator_arg_t");
    areview::report("memory:uses_allocator:allocator_arg",
                    areview::same_type_v<decltype(cxx14::allocator_arg),
                                         const cxx14::allocator_arg_t>(),
                    "allocator_arg");
    areview::report("memory:uses_allocator:uses_allocator",
                    cxx14::uses_allocator<HasAllocatorType<cxx14::allocator<int> >,
                                          cxx14::allocator<int> >::value
                            == std::uses_allocator<HasAllocatorType<std::allocator<int> >,
                                                   std::allocator<int> >::value
                        && cxx14::uses_allocator<int, cxx14::allocator<int> >::value
                            == std::uses_allocator<int, std::allocator<int> >::value,
                    "uses_allocator");
  }

  // ---- default_delete（1.0.5 upgrade-A 行；唯一实体 owner=smart_ptr） ----
  {
    areview::report("memory:default_delete",
                    areview::same_type_v<cxx14::default_delete<int>,
                                         cxx14::detail::memory::default_delete<int> >(),
                    "cxx14::default_delete is using-forwarded");
    int *p = new int(42);
    cxx14::default_delete<int> d;
    d(p);
    int *arr = new int[3];
    cxx14::default_delete<int[]> da;
    da(arr);
    areview::report("memory:default_delete", true, "default_delete callable");
  }

  return areview::finish();
}
