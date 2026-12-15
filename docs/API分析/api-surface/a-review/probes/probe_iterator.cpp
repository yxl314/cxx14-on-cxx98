// 1.0.7 core 组 A 复审探针：iterator 72 行（traits/适配器 typedefs/range access/
// 反向与移动迭代器差/流迭代器/valarray 互操作）。
//
// 编译口径：-std=c++14（std 参考实现需要；宿主 std 迭代器互操作是契约明确面）。
#include "probe_common.hpp"

#include <deque>
#include <iterator>
#include <list>
#include <sstream>
#include <string>
#include <valarray>
#include <vector>

#include <cxx14/iterator/iterator.hpp>

namespace
{

// 迭代器类别序：0=none 1=input 2=forward 3=bidirectional 4=random/output=5
inline int cat_cxx(cxx14::input_iterator_tag) { return 1; }
inline int cat_cxx(cxx14::forward_iterator_tag) { return 2; }
inline int cat_cxx(cxx14::bidirectional_iterator_tag) { return 3; }
inline int cat_cxx(cxx14::random_access_iterator_tag) { return 4; }
inline int cat_cxx(cxx14::output_iterator_tag) { return 5; }

// 宿主 std 迭代器经 traits 转发后 category 仍是 std tag（契约 iterator #12 推论）。
inline int cat_cxx(std::input_iterator_tag) { return 1; }
inline int cat_cxx(std::forward_iterator_tag) { return 2; }
inline int cat_cxx(std::bidirectional_iterator_tag) { return 3; }
inline int cat_cxx(std::random_access_iterator_tag) { return 4; }
inline int cat_cxx(std::output_iterator_tag) { return 5; }

inline int cat_std(std::input_iterator_tag) { return 1; }
inline int cat_std(std::forward_iterator_tag) { return 2; }
inline int cat_std(std::bidirectional_iterator_tag) { return 3; }
inline int cat_std(std::random_access_iterator_tag) { return 4; }
inline int cat_std(std::output_iterator_tag) { return 5; }

// 比较一个 cxx14 适配器与 std 适配器的五件套（类别按类别序比较）。
template <typename C, typename S>
bool same_traits()
{
  return areview::same_type_v<typename C::value_type, typename S::value_type>()
      && areview::same_type_v<typename C::difference_type, typename S::difference_type>()
      && areview::same_type_v<typename C::pointer, typename S::pointer>()
      && areview::same_type_v<typename C::reference, typename S::reference>()
      && cat_cxx(typename C::iterator_category())
          == cat_std(typename S::iterator_category());
}

} // namespace

int main()
{
  // ---- iterator_traits ----
  {
    areview::report("iterator:iterator_traits:value_type",
                    areview::same_type_v<cxx14::iterator_traits<int *>::value_type,
                                         std::iterator_traits<int *>::value_type>(),
                    "int* value_type");
    areview::report("iterator:iterator_traits:value_type",
                    areview::same_type_v<cxx14::iterator_traits<const int *>::value_type,
                                         std::iterator_traits<const int *>::value_type>()
                        && areview::same_type_v<cxx14::iterator_traits<const int *>::value_type, int>(),
                    "const int* value_type");
    areview::report("iterator:iterator_traits:difference_type",
                    areview::same_type_v<cxx14::iterator_traits<int *>::difference_type,
                                         std::iterator_traits<int *>::difference_type>()
                        && areview::same_type_v<cxx14::iterator_traits<int *>::difference_type,
                                                std::ptrdiff_t>(),
                    "difference_type");
    areview::report("iterator:iterator_traits:pointer",
                    areview::same_type_v<cxx14::iterator_traits<int *>::pointer, int *>()
                        && areview::same_type_v<cxx14::iterator_traits<int *>::pointer,
                                                std::iterator_traits<int *>::pointer>(),
                    "pointer");
    areview::report("iterator:iterator_traits:reference",
                    areview::same_type_v<cxx14::iterator_traits<int *>::reference, int &>()
                        && areview::same_type_v<cxx14::iterator_traits<const int *>::reference,
                                                const int &>()
                        && areview::same_type_v<cxx14::iterator_traits<int *>::reference,
                                                std::iterator_traits<int *>::reference>(),
                    "reference");
    areview::report("iterator:iterator_traits:iterator_category",
                    cat_cxx(typename cxx14::iterator_traits<int *>::iterator_category())
                            == cat_std(typename std::iterator_traits<int *>::iterator_category())
                        && cat_cxx(typename cxx14::iterator_traits<int *>::iterator_category()) == 4,
                    "pointer specialization random access");
    areview::report("iterator:iterator_traits:iterator_category",
                    cat_cxx(typename cxx14::iterator_traits<
                               std::vector<int>::iterator>::iterator_category())
                            == cat_std(typename std::iterator_traits<
                                       std::vector<int>::iterator>::iterator_category()),
                    "std vector iterator forwarded");
  }

  // ---- 适配器五件套 ----
  {
    typedef std::vector<int> CXV;
    typedef std::vector<int> STDV;
    typedef std::deque<int> CXD;
    typedef std::deque<int> STDD;
    areview::report("iterator:back_insert_iterator:value_type",
                    same_traits<cxx14::back_insert_iterator<CXV>,
                                std::back_insert_iterator<STDV> >(),
                    "back_insert_iterator");
    areview::report("iterator:front_insert_iterator:value_type",
                    same_traits<cxx14::front_insert_iterator<CXD>,
                                std::front_insert_iterator<STDD> >(),
                    "front_insert_iterator");
    areview::report("iterator:insert_iterator:value_type",
                    same_traits<cxx14::insert_iterator<CXV>,
                                std::insert_iterator<STDV> >(),
                    "insert_iterator");
    areview::report("iterator:istream_iterator:value_type",
                    same_traits<cxx14::istream_iterator<int>,
                                std::istream_iterator<int> >(),
                    "istream_iterator");
    areview::report("iterator:istreambuf_iterator:value_type",
                    same_traits<cxx14::istreambuf_iterator<char>,
                                std::istreambuf_iterator<char> >(),
                    "istreambuf_iterator");
    areview::report("iterator:ostream_iterator:value_type",
                    same_traits<cxx14::ostream_iterator<int>,
                                std::ostream_iterator<int> >(),
                    "ostream_iterator");
    areview::report("iterator:ostreambuf_iterator:value_type",
                    same_traits<cxx14::ostreambuf_iterator<char>,
                                std::ostreambuf_iterator<char> >(),
                    "ostreambuf_iterator");
    areview::report("iterator:reverse_iterator:value_type",
                    areview::same_type_v<cxx14::reverse_iterator<int *>::value_type, int>()
                        && areview::same_type_v<cxx14::reverse_iterator<int *>::value_type,
                                                std::reverse_iterator<int *>::value_type>(),
                    "reverse_iterator value_type");
    areview::report("iterator:reverse_iterator:iterator_category",
                    cat_cxx(typename cxx14::reverse_iterator<int *>::iterator_category())
                            == cat_std(typename std::reverse_iterator<int *>::iterator_category()),
                    "reverse_iterator category");
  }

  // ---- range access ----
  {
    std::vector<int> v;
    v.push_back(1);
    v.push_back(2);
    v.push_back(3);
    const std::vector<int> &cv = v;
    int arr[3] = {7, 8, 9};
    const int carr[3] = {7, 8, 9};
    std::valarray<int> va(3);
    va[0] = 4;
    va[1] = 5;
    va[2] = 6;

    areview::report("iterator:begin",
                    cxx14::begin(v) == std::begin(v) && cxx14::begin(cv) == std::begin(cv)
                        && cxx14::begin(arr) == std::begin(arr)
                        && cxx14::begin(carr) == std::begin(carr)
                        && cxx14::begin(va) == std::begin(va),
                    "begin");
    areview::report("iterator:end",
                    cxx14::end(v) == std::end(v) && cxx14::end(arr) == std::end(arr)
                        && cxx14::end(va) == std::end(va),
                    "end");
    areview::report("iterator:cbegin",
                    cxx14::cbegin(v) == std::cbegin(v) && cxx14::cbegin(arr) == std::cbegin(arr)
                        && cxx14::cbegin(va) == std::cbegin(va),
                    "cbegin");
    areview::report("iterator:cend",
                    cxx14::cend(v) == std::cend(v) && cxx14::cend(arr) == std::cend(arr),
                    "cend");
    areview::report("iterator:rbegin",
                    cxx14::rbegin(v).base() == std::rbegin(v).base()
                        && cxx14::rbegin(arr).base() == std::rbegin(arr).base(),
                    "rbegin");
    areview::report("iterator:rend",
                    cxx14::rend(v).base() == std::rend(v).base()
                        && cxx14::rend(arr).base() == std::rend(arr).base(),
                    "rend");
    areview::report("iterator:crbegin",
                    cxx14::crbegin(v).base() == std::crbegin(v).base()
                        && cxx14::crbegin(arr).base() == std::crbegin(arr).base(),
                    "crbegin");
    areview::report("iterator:crend",
                    cxx14::crend(v).base() == std::crend(v).base()
                        && cxx14::crend(arr).base() == std::crend(arr).base(),
                    "crend");
    // 写穿透语义（begin/end 返回真实首元素指针，valarray 用 addressof）
    areview::report("iterator:begin",
                    *cxx14::begin(v) == 1 && *cxx14::begin(va) == 4,
                    "begin dereference");
  }

  // ---- reverse/move iterator operator- ----
  {
    std::vector<int> v;
    for (int i = 0; i < 6; ++i)
    {
      v.push_back(i);
    }
    cxx14::reverse_iterator<std::vector<int>::iterator> ra(v.end());
    cxx14::reverse_iterator<std::vector<int>::iterator> rb(v.end() - 2);
    std::reverse_iterator<std::vector<int>::iterator> sa(v.end());
    std::reverse_iterator<std::vector<int>::iterator> sb(v.end() - 2);
    // reverse_iterator 的 a-b 语义 = b.base()-a.base()（方向反转），故
    // ra(在 end)、rb(在 end-2) 的差为 -2；只要求与 std 参考一致。
    areview::report("iterator:operator-",
                    (ra - rb) == (sa - sb) && (ra - rb) == -2,
                    "reverse_iterator diff");
    cxx14::reverse_iterator<std::vector<int>::iterator> rc(v.begin() + 3);
    cxx14::reverse_iterator<std::vector<int>::iterator> rd(v.begin() + 1);
    areview::report("iterator:operator-",
                    (rc - rd) == -2, "reverse_iterator mixed diff");
    cxx14::move_iterator<std::vector<int>::iterator> ma(v.begin());
    cxx14::move_iterator<std::vector<int>::iterator> mb(v.begin() + 3);
    std::move_iterator<std::vector<int>::iterator> na(v.begin());
    std::move_iterator<std::vector<int>::iterator> nb(v.begin() + 3);
    areview::report("iterator:operator-",
                    (mb - ma) == (nb - na) && (mb - ma) == 3, "move_iterator diff");
  }

  // ---- 流迭代器 ----
  {
    std::istringstream iss("11 22 33");
    cxx14::istream_iterator<int> ci(iss);
    std::istringstream iss2("11 22 33");
    std::istream_iterator<int> si(iss2);
    bool ok = *ci == *si;
    ++ci;
    ++si;
    ok = ok && *ci == *si && *ci == 22 && *ci != *cxx14::istream_iterator<int>();
    areview::report("iterator:istream_iterator", ok, "istream_iterator read");
    std::istringstream iss3("ab");
    cxx14::istreambuf_iterator<char> cb(iss3);
    std::istringstream iss4("ab");
    std::istreambuf_iterator<char> sb(iss4);
    bool ok2 = *cb == *sb && *cb == 'a';
    ++cb;
    ++sb;
    ok2 = ok2 && *cb == *sb && *cb == 'b'
        && (cxx14::istreambuf_iterator<char>() == cxx14::istreambuf_iterator<char>());
    areview::report("iterator:istreambuf_iterator", ok2, "istreambuf_iterator read");
    // 默认构造/拷贝/析构（reference_only 行：=default 隐式成员等价）
    cxx14::istreambuf_iterator<char> def;
    cxx14::istreambuf_iterator<char> copy(def);
    areview::report("iterator:istreambuf_iterator", def == copy,
                    "default ctor/copy/==");
    std::ostringstream oss;
    cxx14::ostream_iterator<int> co(oss, ",");
    co = 5;
    co = 6;
    areview::report("iterator:ostream_iterator", oss.str() == "5,6,", "ostream_iterator write");
    std::ostringstream oss2;
    cxx14::ostreambuf_iterator<char> cbo(oss2);
    cbo = 'x';
    bool failed = cbo.failed();
    std::ostringstream oss3;
    std::ostreambuf_iterator<char> sbo(oss3);
    sbo = 'x';
    areview::report("iterator:ostreambuf_iterator", oss2.str() == "x",
                    "ostreambuf_iterator write");
    areview::report("iterator:ostreambuf_iterator:failed",
                    failed == sbo.failed() && failed == false, "failed()");
  }

  // ---- valarray 互操作（契约 iterator #32） ----
  {
    std::valarray<int> va(4);
    for (int i = 0; i < 4; ++i)
    {
      va[i] = i * 2;
    }
    cxx14::begin(va);
    bool ok = &*cxx14::begin(va) == &va[0] && &*cxx14::end(va) == &va[0] + 4;
    const std::valarray<int> &cva = va;
    ok = ok && &*cxx14::cbegin(cva) == &cva[0];
    areview::report("iterator:valarray", ok, "valarray begin/end interop");
  }

  return areview::finish();
}
