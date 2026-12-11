// B6/B9 新公开 API 探针（main 7fd6b228 / commit 5700aa09）
#include <cxx14/cxx14.hpp>
#include <cstdio>
#include <iterator>

// B9：成员-only range（无嵌套 typedef）
struct member_only_range {
  int data[3];
  member_only_range() { data[0]=1; data[1]=2; data[2]=3; }
  int* begin() { return data; }
  int* end() { return data + 3; }
  const int* begin() const { return data; }
  const int* end() const { return data + 3; }
};

// B6：宿主派生 tag / 本库 tag / 非类 tag
struct derived_host_tag : std::random_access_iterator_tag {};
struct derived_cxx_tag : cxx14::random_access_iterator_tag {};
struct not_a_tag {};

template <typename Tag> struct tag_carrier_iterator {
  typedef Tag iterator_category;
  typedef int value_type;
  typedef long difference_type;
  typedef int* pointer;
  typedef int& reference;
  int* p;
  tag_carrier_iterator() : p(0) {}
  explicit tag_carrier_iterator(int* q) : p(q) {}
  int& operator*() const { return *p; }
  tag_carrier_iterator& operator++() { ++p; return *this; }
  tag_carrier_iterator operator++(int) { tag_carrier_iterator t(*this); ++p; return t; }
};

int main() {
  int failures = 0;
  // B9：8 个成员兜底入口
  member_only_range r;
  int* b = cxx14::begin(r);
  int* e = cxx14::end(r);
  const member_only_range& cr = r;
  const int* cb = cxx14::begin(cr);
  const int* ce = cxx14::end(cr);
  bool b9 = (b == r.data) && (e == r.data + 3) && (cb == r.data) && (ce == r.data + 3)
            && (cxx14::distance(b, e) == 3);
  std::printf("B9 cxx14::begin/end member-only range: %s\n", b9 ? "OK" : "FAIL");
  failures += !b9;

  // B6：tag 层归一
  bool b6a = std::is_same<cxx14::normalize_iterator_tag<std::random_access_iterator_tag>::type,
                           cxx14::random_access_iterator_tag>::value;
  bool b6b = std::is_same<cxx14::normalize_iterator_tag<derived_host_tag>::type,
                           cxx14::random_access_iterator_tag>::value;
  bool b6c = std::is_same<cxx14::normalize_iterator_tag<cxx14::forward_iterator_tag>::type,
                           cxx14::forward_iterator_tag>::value;
  bool b6d = std::is_same<cxx14::normalize_iterator_tag<derived_cxx_tag>::type,
                           derived_cxx_tag>::value;
  bool b6e = std::is_same<cxx14::normalize_iterator_tag<not_a_tag>::type,
                           not_a_tag>::value;
  std::printf("B6 normalize_iterator_tag exact/derivedHost/cxx14/derivedCxx/nonClass: %d%d%d%d%d %s\n",
              b6a, b6b, b6c, b6d, b6e, (b6a&&b6b&&b6c&&b6d&&b6e) ? "OK" : "FAIL");
  failures += !(b6a && b6b && b6c && b6d && b6e);

  // B6：迭代器层入口
  typedef tag_carrier_iterator<derived_host_tag> HostIt;
  typedef tag_carrier_iterator<cxx14::bidirectional_iterator_tag> CxxIt;
  bool b6f = std::is_same<cxx14::iterator_category_t<HostIt>::type,
                           cxx14::random_access_iterator_tag>::value;
  bool b6g = std::is_same<cxx14::iterator_category_t<CxxIt>::type,
                           cxx14::bidirectional_iterator_tag>::value;
  bool b6h = std::is_same<decltype(cxx14::normalize_iterator_category(HostIt())),
                           cxx14::random_access_iterator_tag>::value;
  std::printf("B6 iterator_category_t host/cxx14 + normalize_iterator_category: %d%d%d %s\n",
              b6f, b6g, b6h, (b6f&&b6g&&b6h) ? "OK" : "FAIL");
  failures += !(b6f && b6g && b6h);
  return failures ? 1 : 0;
}
