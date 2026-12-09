// ===========================================================================
// cxx14/iterator/iterator.hpp —— <iterator> 的 C++98 改造版
//
// 源：GCC 6.4 libstdc++ 的 C++14 分支（按 __cplusplus == 201402L 求值取分支），
// 逐段拷贝改造：
//   - bits/stl_iterator_base_types.h  (241 行；tags / iterator 基类 / iterator_traits)
//   - bits/stl_iterator_base_funcs.h  (232 行；__distance/distance/__advance/
//                                      advance/next/prev)
//   - bits/stl_iterator.h             (1262 行；reverse_iterator / make_reverse_iterator /
//                                      back/front/insert_iterator / move_iterator；
//                                      __normal_iterator 为 libstdc++ 内部实现，容器各自
//                                      提供适配器，故跳过)
//   - bits/stream_iterator.h          (221 行；istream_iterator / ostream_iterator)
//   - bits/streambuf_iterator.h       (412 行；istreambuf_iterator / ostreambuf_iterator；
//                                      std 内部的 copy/find 优化重载跳过)
//   - bits/range_access.h             (324 行；begin/end/cbegin/cend/rbegin/rend/
//                                      crbegin/crend；size/empty/data 取自同文件 C++17
//                                      分支，按交付清单补齐并按 C++98 词汇重写函数体)
//
// C++98 改造约定（与全库一致）
//   - namespace std → cxx14；constexpr/noexcept/=default/decltype/auto/右值引用按
//     C++98 词汇替换；移动语义用本库 move 模块（tag/rvalue）。
//   - move_iterator::operator* / operator[]：以底层迭代器 reference 为判据
//     （GCC 6.4: conditional<is_reference<__base_ref>, ...>）：普通迭代器
//     （reference = T&）返回 cxx14::tag<T>（类类型）或 T（非类类型）；代理
//     迭代器（reference 非引用，如 vector<bool>::iterator）原样返回代理。
//   - 插入迭代器的 rvalue operator= → tag<value_type> 载体（由容器的 tag 重载消费）。
//   - iostream 依赖：流迭代器使用宿主 C++98 标准库 std::basic_istream /
//     basic_ostream / basic_streambuf（C++98 已存在；本库不重写 iostream）。
//
// 合规口径（docs/cxx14差分-02-STL.md §3/§7、docs/cxx14模拟-02-STL.md §3/§5/§6）：
//   A（必须提供，本头已提供）：next/prev/begin/end/cbegin/cend/rbegin/rend/
//     crbegin/crend/make_reverse_iterator/move_iterator/make_move_iterator、
//     iterator_traits（指针/const 指针两偏特化，GCC 6.4 原文即此两特化）；
//   B（有边界，头内注明）：
//     - move_iterator 解引用返回 tag<T>/T（C++14 为 T&&）；代理引用的迭代器
//       （reference 非引用）按 C++14 原样返回代理。见 iterator_detail::
//       __move_iterator_ref_of 与类内注释；插入迭代器的 tag 移动赋值同理；
//     - 流迭代器依赖宿主 C++98 iostream（C++98 标准库已提供，本库不重写）；
//     - iterator_traits 的 C++14 SFINAE-friendly 规范化（DR 2408）无法用 C++98
//       alias-template 表达：采用 GCC C++98 回退分支的转发结构（行为等价，见
//       iterator_traits 类注释）。
//   C（不提供）：非成员 size/empty/data（GCC 6.4 同文件 C++17 分支，超出 C++14
//     目标范围）；initializer_list 重载（无该语法）。
//   D（不提供）：`iterator` 基类（C++17 废弃/C++20 移除，P6 红线）—— 本头不定义
//     `cxx14::iterator`，GCC 源里继承它的自研迭代器改为直接声明五件套 typedef。
// ===========================================================================
#ifndef CXX14_ITERATOR_ITERATOR_HPP
#define CXX14_ITERATOR_ITERATOR_HPP 1

#include <cstddef>
#include <iterator>
#include <ios>
#include <istream>
#include <ostream>
#include <streambuf>
// range access 的 std::valarray 重载需要完整类型（GCC 6.4 把 valarray 的
// begin/end 前置声明放在 bits/range_access.h，定义在 <valarray>；本库自足地
// 在本头直接提供这份互操作重载，见 §4）。
#include <valarray>

#include <cxx14/detail/iterator/addressof.hpp>
#include <cxx14/type_traits/type_traits.hpp>
#include <cxx14/move/move.hpp>

namespace cxx14
{

using ::std::size_t;
using ::std::ptrdiff_t;

// move_iterator 解引用返回类型：类类型 → tag<T>，非类类型 → T（move() 语义）。
// 判据是**底层迭代器的 reference**（GCC 6.4 原文）：
//   reference = conditional<is_reference<__base_ref>::value,
//                           remove_reference<__base_ref>::type&&,
//                           __base_ref>::type
// 普通迭代器 base_ref = T& → 映射为移动形态（tag<T> / T）；代理迭代器
// （如 vector<bool>::iterator 的 base_ref = _Bit_reference，非引用类型）
// 在 C++14 原样按值返回代理，本移植同样原样返回（否则退化成 value_type，
// 丢失写穿透与 operator[]，见 BUG-ITERATOR-004）。
namespace iterator_detail
{
template <typename _Tp, bool = is_class<_Tp>::value>
struct __move_iterator_ref
{
	typedef _Tp type;
};
template <typename _Tp>
struct __move_iterator_ref<_Tp, true>
{
	typedef cxx14::tag<_Tp> type;
};

// 按底层 reference 选择返回形态（C++98 无法写 remove_reference<...>::type&&，
// 用偏特化表达 conditional）：
//   * base_ref 是引用：remove_reference 后按 类 → tag<T> / 非类 → T 映射；
//   * base_ref 不是引用（代理，如 _Bit_reference）：原样保留代理类型。
template <typename _BaseRef, bool = is_reference<_BaseRef>::value>
struct __move_iterator_ref_of
{
	typedef typename __move_iterator_ref<
		typename remove_cv<
			typename remove_reference<_BaseRef>::type>::type>::type type;
};
template <typename _BaseRef>
struct __move_iterator_ref_of<_BaseRef, false>
{
	typedef _BaseRef type;
};

// GCC 6.4 bits/move.h 的 std::__addressof 等价物：插入迭代器用它避开用户重载
// 的 operator&。P22（D3）起唯一实现是 <detail/container/addressof.hpp> 的
// cxx14::addressof，这里只做薄转发（叶子头，无反向层叠依赖）。
template <typename _Tp>
inline _Tp *
__addressof(_Tp &__r)
{
	return ::cxx14::addressof(__r);
}
} // namespace iterator_detail

// ---------------------------------------------------------------------------
// 1. 迭代器标签 + iterator_traits（GCC: bits/stl_iterator_base_types.h）
//
// D 类（不提供）：`iterator` 基类。它在 C++14 仍存在（C++17 废弃、C++20
//   移除），按 docs/cxx14兼容说明.md P6 与差分-02 §7 一律不实现/不转发。
//   GCC 6.4 C++14 源里 reverse_iterator 与插入/流迭代器继承它，本移植改为
//   由各迭代器类**直接声明五件套 typedef**（C++17 libstdc++ 的等效写法），
//   运行时/类型行为与 C++14 完全一致；唯一差别是用户代码不能再继承
//   `cxx14::iterator` 省 typedef（负向测试 neg_iterator_std_iterator_base.cpp
//   证明该入口不存在）。
// ---------------------------------------------------------------------------
///  Marking input iterators.
  struct input_iterator_tag { };

  ///  Marking output iterators.
  struct output_iterator_tag { };

  /// Forward iterators support a superset of input iterator operations.
  struct forward_iterator_tag : public input_iterator_tag { };

  /// Bidirectional iterators support a superset of forward iterator
  /// operations.
  struct bidirectional_iterator_tag : public forward_iterator_tag { };

  /// Random-access iterators support a superset of bidirectional
  /// iterator operations.
  struct random_access_iterator_tag : public bidirectional_iterator_tag { };
  //@}

  // [D 类删除] GCC 6.4 C++14 源的 `iterator` 基类（Common %iterator class）
  // 不提供：C++17 起废弃、C++20 移除，按 P6 红线不实现/不转发。原继承它的
  // reverse_iterator / 插入/流迭代器改为直接声明五件套 typedef。

  /**
   *  @brief  Traits class for iterators.
   *
   *  This class does nothing but define nested typedefs.  The general
   *  version simply @a forwards the nested typedefs from the Iterator
   *  argument.  Specialized versions for pointers and pointers-to-const
   *  provide tighter, more correct semantics.
   *
   *  C++14 变更（iterator_traits 规范化）：GCC 6.4 的 C++14 分支用
   *  SFINAE-friendly 的 `__void_t` 探测（缺陷 2408）把 iterator_traits 做成
   *  “有全部五件套 typedef 才可见成员”；C++98 没有 alias template，无法表达
   *  同样的别名替换，因此采用 GCC 同文件 **C++98 回退分支**的转发结构：
   *  五件套 typedef 直接从 _Iterator 转发（行为等价），但缺成员的迭代器会在
   *  实例化时报硬错误而非 SFINAE 静默（编译期诊断差异，属 P4 允许范围）。
   *  不保留 GCC C++11 分支的 `__iterator_traits<_Iterator, __void_t<...>>`
   *  内部结构（无法在 C++98 表达，留伪结构反而误导）。
  */
  template<typename _Iterator>
    struct iterator_traits
    {
      typedef typename _Iterator::iterator_category iterator_category;
      typedef typename _Iterator::value_type        value_type;
      typedef typename _Iterator::difference_type   difference_type;
      typedef typename _Iterator::pointer           pointer;
      typedef typename _Iterator::reference         reference;
    };

  /// Partial specialization for pointer types.
  template<typename _Tp>
    struct iterator_traits<_Tp*>
    {
      typedef random_access_iterator_tag iterator_category;
      typedef _Tp                         value_type;
      typedef ::std::ptrdiff_t            difference_type;
      typedef _Tp*                        pointer;
      typedef _Tp&                        reference;
    };

  /// Partial specialization for const pointer types.
  template<typename _Tp>
    struct iterator_traits<const _Tp*>
    {
      typedef random_access_iterator_tag iterator_category;
      typedef _Tp                         value_type;
      typedef ::std::ptrdiff_t            difference_type;
      typedef const _Tp*                  pointer;
      typedef const _Tp&                  reference;
    };

  namespace iterator_detail
  {
  // 正向互操作（BUG-CONTAINER-SEQ-001 / BUG-ALGORITHM-001 统一修法）：
  // 宿主 std 迭代器（std::vector/list/deque/istream_iterator 等）的
  // iterator_category 是 ::std::*_iterator_tag，与本库 tag 是两套不同类型；
  // 本库算法/容器的 tag 分派只认 cxx14::*_iterator_tag，故在"取类别"这一步
  // 把宿主 tag 归一到本库 tag。非 std tag（本库 tag、用户自定义派生 tag）
  // 原样保留，不影响既有行为。
  //
  // 本库 tag 自身仍保持 cxx14::*_iterator_tag 不变；反向不兼容（宿主
  // std::distance/advance/copy 按 std tag 分派，无法接受本库迭代器）是 C++98
  // 语言级 B 类边界，不在本兼容层处理（详见 docs/test-contract/iterator.md §6）。
  template<typename _Tag> struct __host_iterator_tag { typedef _Tag type; };
  template<> struct __host_iterator_tag< ::std::input_iterator_tag>
  { typedef ::cxx14::input_iterator_tag type; };
  template<> struct __host_iterator_tag< ::std::output_iterator_tag>
  { typedef ::cxx14::output_iterator_tag type; };
  template<> struct __host_iterator_tag< ::std::forward_iterator_tag>
  { typedef ::cxx14::forward_iterator_tag type; };
  template<> struct __host_iterator_tag< ::std::bidirectional_iterator_tag>
  { typedef ::cxx14::bidirectional_iterator_tag type; };
  template<> struct __host_iterator_tag< ::std::random_access_iterator_tag>
  { typedef ::cxx14::random_access_iterator_tag type; };
  } // namespace iterator_detail

  /** 迭代器类别（宿主 tag 归一后）：
      算法/容器的 tag 分派请使用本 trait，不要直接写
      iterator_traits<_Iter>::iterator_category（后者可能是 ::std tag）。 */
  template<typename _Iter>
    struct __iterator_category_of
    {
      typedef typename iterator_detail::__host_iterator_tag<
	typename iterator_traits<_Iter>::iterator_category>::type type;
    };

  /**
   *  This function is not a part of the C++ standard but is syntactic
   *  sugar for internal library use only.
   *  cxx14 适配：返回**归一后**的类别 tag（宿主 std tag → 本库 tag），
   *  使算法/容器的 tag 分派同时接受宿主 std 迭代器与本库迭代器。
  */
  template<typename _Iter>
    inline typename __iterator_category_of<_Iter>::type
    __iterator_category(const _Iter&)
    { return typename __iterator_category_of<_Iter>::type(); }

// ---------------------------------------------------------------------------
// 2. distance / advance / next / prev（GCC: bits/stl_iterator_base_funcs.h）
// ---------------------------------------------------------------------------
  template<typename _InputIterator>
    inline typename iterator_traits<_InputIterator>::difference_type
    __distance(_InputIterator __first, _InputIterator __last,
               input_iterator_tag)
    {
      // concept requirements
      

      typename iterator_traits<_InputIterator>::difference_type __n = 0;
      while (__first != __last)
	{
	  ++__first;
	  ++__n;
	}
      return __n;
    }

  template<typename _RandomAccessIterator>
    inline typename iterator_traits<_RandomAccessIterator>::difference_type
    __distance(_RandomAccessIterator __first, _RandomAccessIterator __last,
               random_access_iterator_tag)
    {
      // concept requirements
      
      return __last - __first;
    }


  // ---------------------------------------------------------------------------
  // distance/advance 的宿主迭代器 tag 互操作（本库与宿主 std 分属两个命名空间，
  // cxx14 迭代器 tag 与 std 迭代器 tag 是不同类型；GCC 同命名空间下无需这些重载）。
  // 仅做 tag 归一后转发到上面的 __distance/__advance 主体，行为与 GCC 一致。
  // ---------------------------------------------------------------------------
  template<typename _InputIterator>
    inline typename iterator_traits<_InputIterator>::difference_type
    __distance(_InputIterator __first, _InputIterator __last,
               ::std::input_iterator_tag __tag)
    { (void)__tag; return cxx14::__distance(__first, __last, input_iterator_tag()); }

  template<typename _RandomAccessIterator>
    inline typename iterator_traits<_RandomAccessIterator>::difference_type
    __distance(_RandomAccessIterator __first, _RandomAccessIterator __last,
               ::std::random_access_iterator_tag __tag)
    { (void)__tag; return cxx14::__distance(__first, __last, random_access_iterator_tag()); }

  /**
   *  @brief A generalization of pointer arithmetic.
   *  @param  __first  An input iterator.
   *  @param  __last  An input iterator.
   *  @return  The distance between them.
   *
   *  Returns @c n such that __first + n == __last.  This requires
   *  that @p __last must be reachable from @p __first.  Note that @c
   *  n may be negative.
   *
   *  For random access iterators, this uses their @c + and @c - operations
   *  and are constant time.  For other %iterator classes they are linear time.
  */
  template<typename _InputIterator>
    inline typename iterator_traits<_InputIterator>::difference_type
    distance(_InputIterator __first, _InputIterator __last)
    {
      // concept requirements -- taken care of in __distance
      return cxx14::__distance(__first, __last,
			     cxx14::__iterator_category(__first));
    }

  template<typename _InputIterator, typename _Distance>
    inline void
    __advance(_InputIterator& __i, _Distance __n, input_iterator_tag)
    {
      // concept requirements
      
      ;
      while (__n--)
	++__i;
    }

  template<typename _BidirectionalIterator, typename _Distance>
    inline void
    __advance(_BidirectionalIterator& __i, _Distance __n,
	      bidirectional_iterator_tag)
    {
      // concept requirements
      
      if (__n > 0)
        while (__n--)
	  ++__i;
      else
        while (__n++)
	  --__i;
    }

  template<typename _RandomAccessIterator, typename _Distance>
    inline void
    __advance(_RandomAccessIterator& __i, _Distance __n,
              random_access_iterator_tag)
    {
      // concept requirements
      
      __i += __n;
    }

  // 宿主 input/forward 迭代器（std::istream_iterator / std::istreambuf_iterator
  // / std::forward_list::iterator 等）的 tag 是 ::std::input_iterator_tag；
  // std::forward_iterator_tag 等派生 tag 经 derived-to-base 归一到本重载。
  // 与上面的 ::std::input_iterator_tag 版 __distance 对称（GCC 同命名空间下
  // 无需这些重载，本库为跨命名空间 tag 互操作补齐）。
  template<typename _InputIterator, typename _Distance>
    inline void
    __advance(_InputIterator& __i, _Distance __n,
              ::std::input_iterator_tag __tag)
    { (void)__tag; cxx14::__advance(__i, __n, input_iterator_tag()); }

  template<typename _BidirectionalIterator, typename _Distance>
    inline void
    __advance(_BidirectionalIterator& __i, _Distance __n,
              ::std::bidirectional_iterator_tag __tag)
    { (void)__tag; cxx14::__advance(__i, __n, bidirectional_iterator_tag()); }

  template<typename _RandomAccessIterator, typename _Distance>
    inline void
    __advance(_RandomAccessIterator& __i, _Distance __n,
              ::std::random_access_iterator_tag __tag)
    { (void)__tag; cxx14::__advance(__i, __n, random_access_iterator_tag()); }

  /**
   *  @brief A generalization of pointer arithmetic.
   *  @param  __i  An input iterator.
   *  @param  __n  The @a delta by which to change @p __i.
   *  @return  Nothing.
   *
   *  This increments @p i by @p n.  For bidirectional and random access
   *  iterators, @p __n may be negative, in which case @p __i is decremented.
   *
   *  For random access iterators, this uses their @c + and @c - operations
   *  and are constant time.  For other %iterator classes they are linear time.
  */
  template<typename _InputIterator, typename _Distance>
    inline void
    advance(_InputIterator& __i, _Distance __n)
    {
      // concept requirements -- taken care of in __advance
      typename iterator_traits<_InputIterator>::difference_type __d = __n;
      cxx14::__advance(__i, __d, cxx14::__iterator_category(__i));
    }


  template<typename _ForwardIterator>
    inline _ForwardIterator
    next(_ForwardIterator __x, typename
	 iterator_traits<_ForwardIterator>::difference_type __n = 1)
    {
      // concept requirements
      
      cxx14::advance(__x, __n);
      return __x;
    }

  template<typename _BidirectionalIterator>
    inline _BidirectionalIterator
    prev(_BidirectionalIterator __x, typename
	 iterator_traits<_BidirectionalIterator>::difference_type __n = 1) 
    {
      // concept requirements
      
      cxx14::advance(__x, -__n);
      return __x;
    }



// ---------------------------------------------------------------------------
// 3. reverse_iterator（GCC: bits/stl_iterator.h, 24.4.1）
// ---------------------------------------------------------------------------
  // 24.4.1 Reverse iterators
  /**
   *  Bidirectional and random access iterators have corresponding reverse
   *  %iterator adaptors that iterate through the data structure in the
   *  opposite direction.  They have the same signatures as the corresponding
   *  iterators.  The fundamental relation between a reverse %iterator and its
   *  corresponding %iterator @c i is established by the identity:
   *  @code
   *      &*(reverse_iterator(i)) == &*(i - 1)
   *  @endcode
   *
   *  <em>This mapping is dictated by the fact that while there is always a
   *  pointer past the end of an array, there might not be a valid pointer
   *  before the beginning of an array.</em> [24.4.1]/1,2
   *
   *  Reverse iterators can be tricky and surprising at first.  Their
   *  semantics make sense, however, and the trickiness is a side effect of
   *  the requirement that the iterators must be safe.
  */
  template<typename _Iterator>
    class reverse_iterator
    {
    protected:
      _Iterator current;

      typedef iterator_traits<_Iterator>		__traits_type;

    public:
      // D 类 `std::iterator` 基类不提供（见文件头 §1 注释）：五件套 typedef
      // 在此直接声明（C++17 libstdc++ 的等效写法）。
      typedef typename __traits_type::iterator_category iterator_category;
      typedef typename __traits_type::value_type	value_type;
      typedef _Iterator					iterator_type;
      typedef typename __traits_type::difference_type	difference_type;
      typedef typename __traits_type::pointer		pointer;
      typedef typename __traits_type::reference		reference;

      /**
       *  The default constructor value-initializes member @p current.
       *  If it is a pointer, that means it is zero-initialized.
      */
      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 235 No specification of default ctor for reverse_iterator
      reverse_iterator() : current() { }

      /**
       *  This %iterator will move in the opposite direction that @p x does.
      */
      explicit
      reverse_iterator(iterator_type __x) : current(__x) { }

      /**
       *  The copy constructor is normal.
      */
      reverse_iterator(const reverse_iterator& __x)
      : current(__x.current) { }

      /**
       *  A %reverse_iterator across other types can be copied if the
       *  underlying %iterator can be converted to the type of @c current.
      */
      template<typename _Iter>
        reverse_iterator(const reverse_iterator<_Iter>& __x)
	: current(__x.base()) { }

      /**
       *  @return  @c current, the %iterator used for underlying work.
      */
      iterator_type
      base() const
      { return current; }

      /**
       *  @return  A reference to the value at @c --current
       *
       *  This requires that @c --current is dereferenceable.
       *
       *  @warning This implementation requires that for an iterator of the
       *           underlying iterator type, @c x, a reference obtained by
       *           @c *x remains valid after @c x has been modified or
       *           destroyed. This is a bug: http://gcc.gnu.org/PR51823
      */
      reference
      operator*() const
      {
	_Iterator __tmp = current;
	return *--__tmp;
      }

      /**
       *  @return  A pointer to the value at @c --current
       *
       *  This requires that @c --current is dereferenceable.
      */
      pointer
      operator->() const
      // DR 2188 / LWG 1052：取地址必须绕过用户重载的 operator&
      // （GCC 7.5 起为 std::__addressof(operator*())；裸 & 会返回代理地址/
      //  空指针/const 指针，见 BUG-ITERATOR-002）。
      { return iterator_detail::__addressof(operator*()); }

      /**
       *  @return  @c *this
       *
       *  Decrements the underlying iterator.
      */
      reverse_iterator&
      operator++()
      {
	--current;
	return *this;
      }

      /**
       *  @return  The original value of @c *this
       *
       *  Decrements the underlying iterator.
      */
      reverse_iterator
      operator++(int)
      {
	reverse_iterator __tmp = *this;
	--current;
	return __tmp;
      }

      /**
       *  @return  @c *this
       *
       *  Increments the underlying iterator.
      */
      reverse_iterator&
      operator--()
      {
	++current;
	return *this;
      }

      /**
       *  @return  A reverse_iterator with the previous value of @c *this
       *
       *  Increments the underlying iterator.
      */
      reverse_iterator
      operator--(int)
      {
	reverse_iterator __tmp = *this;
	++current;
	return __tmp;
      }

      /**
       *  @return  A reverse_iterator that refers to @c current - @a __n
       *
       *  The underlying iterator must be a Random Access Iterator.
      */
      reverse_iterator
      operator+(difference_type __n) const
      { return reverse_iterator(current - __n); }

      /**
       *  @return  *this
       *
       *  Moves the underlying iterator backwards @a __n steps.
       *  The underlying iterator must be a Random Access Iterator.
      */
      reverse_iterator&
      operator+=(difference_type __n)
      {
	current -= __n;
	return *this;
      }

      /**
       *  @return  A reverse_iterator that refers to @c current - @a __n
       *
       *  The underlying iterator must be a Random Access Iterator.
      */
      reverse_iterator
      operator-(difference_type __n) const
      { return reverse_iterator(current + __n); }

      /**
       *  @return  *this
       *
       *  Moves the underlying iterator forwards @a __n steps.
       *  The underlying iterator must be a Random Access Iterator.
      */
      reverse_iterator&
      operator-=(difference_type __n)
      {
	current += __n;
	return *this;
      }

      /**
       *  @return  The value at @c current - @a __n - 1
       *
       *  The underlying iterator must be a Random Access Iterator.
      */
      reference
      operator[](difference_type __n) const
      { return *(*this + __n); }
    };

  //@{
  /**
   *  @param  __x  A %reverse_iterator.
   *  @param  __y  A %reverse_iterator.
   *  @return  A simple bool.
   *
   *  Reverse iterators forward many operations to their underlying base()
   *  iterators.  Others are implemented in terms of one another.
   *
  */
  template<typename _Iterator>
    inline bool
    operator==(const reverse_iterator<_Iterator>& __x,
	       const reverse_iterator<_Iterator>& __y)
    { return __x.base() == __y.base(); }

  template<typename _Iterator>
    inline bool
    operator<(const reverse_iterator<_Iterator>& __x,
	      const reverse_iterator<_Iterator>& __y)
    { return __y.base() < __x.base(); }

  template<typename _Iterator>
    inline bool
    operator!=(const reverse_iterator<_Iterator>& __x,
	       const reverse_iterator<_Iterator>& __y)
    { return !(__x == __y); }

  template<typename _Iterator>
    inline bool
    operator>(const reverse_iterator<_Iterator>& __x,
	      const reverse_iterator<_Iterator>& __y)
    { return __y < __x; }

  template<typename _Iterator>
    inline bool
    operator<=(const reverse_iterator<_Iterator>& __x,
	       const reverse_iterator<_Iterator>& __y)
    { return !(__y < __x); }

  template<typename _Iterator>
    inline bool
    operator>=(const reverse_iterator<_Iterator>& __x,
	       const reverse_iterator<_Iterator>& __y)
    { return !(__x < __y); }

  template<typename _Iterator>
    inline typename reverse_iterator<_Iterator>::difference_type
    operator-(const reverse_iterator<_Iterator>& __x,
	      const reverse_iterator<_Iterator>& __y)
    { return __y.base() - __x.base(); }

  template<typename _Iterator>
    inline reverse_iterator<_Iterator>
    operator+(typename reverse_iterator<_Iterator>::difference_type __n,
	      const reverse_iterator<_Iterator>& __x)
    { return reverse_iterator<_Iterator>(__x.base() - __n); }

  // _GLIBCXX_RESOLVE_LIB_DEFECTS
  // DR 280. Comparison of reverse_iterator to const reverse_iterator.
  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator==(const reverse_iterator<_IteratorL>& __x,
	       const reverse_iterator<_IteratorR>& __y)
    { return __x.base() == __y.base(); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator<(const reverse_iterator<_IteratorL>& __x,
	      const reverse_iterator<_IteratorR>& __y)
    { return __y.base() < __x.base(); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator!=(const reverse_iterator<_IteratorL>& __x,
	       const reverse_iterator<_IteratorR>& __y)
    { return !(__x == __y); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator>(const reverse_iterator<_IteratorL>& __x,
	      const reverse_iterator<_IteratorR>& __y)
    { return __y < __x; }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator<=(const reverse_iterator<_IteratorL>& __x,
	       const reverse_iterator<_IteratorR>& __y)
    { return !(__y < __x); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator>=(const reverse_iterator<_IteratorL>& __x,
	       const reverse_iterator<_IteratorR>& __y)
    { return !(__x < __y); }

  // DR 685. C++98 词汇替换：返回类型用 reverse_iterator 的 difference_type。
  template<typename _IteratorL, typename _IteratorR>
    inline typename reverse_iterator<_IteratorL>::difference_type
    operator-(const reverse_iterator<_IteratorL>& __x,
	      const reverse_iterator<_IteratorR>& __y)
    { return __y.base() - __x.base(); }
  //@}


  // Same as C++14 make_reverse_iterator but used in C++03 mode too.
  template<typename _Iterator>
    inline reverse_iterator<_Iterator>
    __make_reverse_iterator(_Iterator __i)
    { return reverse_iterator<_Iterator>(__i); }

  // _GLIBCXX_RESOLVE_LIB_DEFECTS
  // DR 2285. make_reverse_iterator
  /// Generator function for reverse_iterator.
  template<typename _Iterator>
    inline reverse_iterator<_Iterator>
    make_reverse_iterator(_Iterator __i)
    { return reverse_iterator<_Iterator>(__i); }

// ---------------------------------------------------------------------------
// 3b. 插入迭代器（GCC: bits/stl_iterator.h, 24.4.2.2）
// ---------------------------------------------------------------------------
  // 24.4.2.2.1 back_insert_iterator
  /**
   *  @brief  Turns assignment into insertion.
   *
   *  These are output iterators, constructed from a container-of-T.
   *  Assigning a T to the iterator appends it to the container using
   *  push_back.
   *
   *  Tip:  Using the back_inserter function to create these iterators can
   *  save typing.
  */
  template<typename _Container>
    class back_insert_iterator
    {
    protected:
      _Container* container;

    public:
      // D 类 `std::iterator` 基类不提供：输出迭代器五件套直接声明。
      typedef output_iterator_tag iterator_category;
      typedef void                value_type;
      typedef void                difference_type;
      typedef void                pointer;
      typedef void                reference;

      /// A nested typedef for the type of whatever container you used.
      typedef _Container          container_type;

      /// The only way to create this %iterator is with a container.
      explicit
      back_insert_iterator(_Container& __x)
      : container(iterator_detail::__addressof(__x)) { }

      /**
       *  @param  __value  An instance of whatever type
       *                 container_type::const_reference is; presumably a
       *                 reference-to-const T for container<T>.
       *  @return  This %iterator, for chained operations.
       *
       *  This kind of %iterator doesn't really have a @a position in the
       *  container (you can think of the position as being permanently at
       *  the end, if you like).  Assigning a value to the %iterator will
       *  always append the value to the end of the container.
      */
      back_insert_iterator&
      operator=(const typename _Container::value_type& __value)
      {
	container->push_back(__value);
	return *this;
      }

      back_insert_iterator&
      operator=(const cxx14::tag<typename _Container::value_type>& __value)
      {
	container->push_back(__value);
	return *this;
      }

      /// Simply returns *this.
      back_insert_iterator&
      operator*()
      { return *this; }

      /// Simply returns *this.  (This %iterator does not @a move.)
      back_insert_iterator&
      operator++()
      { return *this; }

      /// Simply returns *this.  (This %iterator does not @a move.)
      back_insert_iterator
      operator++(int)
      { return *this; }
    };

  /**
   *  @param  __x  A container of arbitrary type.
   *  @return  An instance of back_insert_iterator working on @p __x.
   *
   *  This wrapper function helps in creating back_insert_iterator instances.
   *  Typing the name of the %iterator requires knowing the precise full
   *  type of the container, which can be tedious and impedes generic
   *  programming.  Using this function lets you take advantage of automatic
   *  template parameter deduction, making the compiler match the correct
   *  types for you.
  */
  template<typename _Container>
    inline back_insert_iterator<_Container>
    back_inserter(_Container& __x)
    { return back_insert_iterator<_Container>(__x); }

  /**
   *  @brief  Turns assignment into insertion.
   *
   *  These are output iterators, constructed from a container-of-T.
   *  Assigning a T to the iterator prepends it to the container using
   *  push_front.
   *
   *  Tip:  Using the front_inserter function to create these iterators can
   *  save typing.
  */
  template<typename _Container>
    class front_insert_iterator
    {
    protected:
      _Container* container;

    public:
      // D 类 `std::iterator` 基类不提供：输出迭代器五件套直接声明。
      typedef output_iterator_tag iterator_category;
      typedef void                value_type;
      typedef void                difference_type;
      typedef void                pointer;
      typedef void                reference;

      /// A nested typedef for the type of whatever container you used.
      typedef _Container          container_type;

      /// The only way to create this %iterator is with a container.
      explicit front_insert_iterator(_Container& __x)
      : container(iterator_detail::__addressof(__x)) { }

      /**
       *  @param  __value  An instance of whatever type
       *                 container_type::const_reference is; presumably a
       *                 reference-to-const T for container<T>.
       *  @return  This %iterator, for chained operations.
       *
       *  This kind of %iterator doesn't really have a @a position in the
       *  container (you can think of the position as being permanently at
       *  the front, if you like).  Assigning a value to the %iterator will
       *  always prepend the value to the front of the container.
      */
      front_insert_iterator&
      operator=(const typename _Container::value_type& __value)
      {
	container->push_front(__value);
	return *this;
      }

      front_insert_iterator&
      operator=(const cxx14::tag<typename _Container::value_type>& __value)
      {
	container->push_front(__value);
	return *this;
      }

      /// Simply returns *this.
      front_insert_iterator&
      operator*()
      { return *this; }

      /// Simply returns *this.  (This %iterator does not @a move.)
      front_insert_iterator&
      operator++()
      { return *this; }

      /// Simply returns *this.  (This %iterator does not @a move.)
      front_insert_iterator
      operator++(int)
      { return *this; }
    };

  /**
   *  @param  __x  A container of arbitrary type.
   *  @return  An instance of front_insert_iterator working on @p x.
   *
   *  This wrapper function helps in creating front_insert_iterator instances.
   *  Typing the name of the %iterator requires knowing the precise full
   *  type of the container, which can be tedious and impedes generic
   *  programming.  Using this function lets you take advantage of automatic
   *  template parameter deduction, making the compiler match the correct
   *  types for you.
  */
  template<typename _Container>
    inline front_insert_iterator<_Container>
    front_inserter(_Container& __x)
    { return front_insert_iterator<_Container>(__x); }

  /**
   *  @brief  Turns assignment into insertion.
   *
   *  These are output iterators, constructed from a container-of-T.
   *  Assigning a T to the iterator inserts it in the container at the
   *  %iterator's position, rather than overwriting the value at that
   *  position.
   *
   *  (Sequences will actually insert a @e copy of the value before the
   *  %iterator's position.)
   *
   *  Tip:  Using the inserter function to create these iterators can
   *  save typing.
  */
  template<typename _Container>
    class insert_iterator
    {
    protected:
      _Container* container;
      typename _Container::iterator iter;

    public:
      // D 类 `std::iterator` 基类不提供：输出迭代器五件套直接声明。
      typedef output_iterator_tag iterator_category;
      typedef void                value_type;
      typedef void                difference_type;
      typedef void                pointer;
      typedef void                reference;

      /// A nested typedef for the type of whatever container you used.
      typedef _Container          container_type;

      /**
       *  The only way to create this %iterator is with a container and an
       *  initial position (a normal %iterator into the container).
      */
      insert_iterator(_Container& __x, typename _Container::iterator __i)
      : container(iterator_detail::__addressof(__x)), iter(__i) {}

      /**
       *  @param  __value  An instance of whatever type
       *                 container_type::const_reference is; presumably a
       *                 reference-to-const T for container<T>.
       *  @return  This %iterator, for chained operations.
       *
       *  This kind of %iterator maintains its own position in the
       *  container.  Assigning a value to the %iterator will insert the
       *  value into the container at the place before the %iterator.
       *
       *  The position is maintained such that subsequent assignments will
       *  insert values immediately after one another.  For example,
       *  @code
       *     // vector v contains A and Z
       *
       *     insert_iterator i (v, ++v.begin());
       *     i = 1;
       *     i = 2;
       *     i = 3;
       *
       *     // vector v contains A, 1, 2, 3, and Z
       *  @endcode
      */
      insert_iterator&
      operator=(const typename _Container::value_type& __value)
      {
	iter = container->insert(iter, __value);
	++iter;
	return *this;
      }

      insert_iterator&
      operator=(const cxx14::tag<typename _Container::value_type>& __value)
      {
	iter = container->insert(iter, __value);
	++iter;
	return *this;
      }

      /// Simply returns *this.
      insert_iterator&
      operator*()
      { return *this; }

      /// Simply returns *this.  (This %iterator does not @a move.)
      insert_iterator&
      operator++()
      { return *this; }

      /// Simply returns *this.  (This %iterator does not @a move.)
      insert_iterator&
      operator++(int)
      { return *this; }
    };

  /**
   *  @param __x  A container of arbitrary type.
   *  @return  An instance of insert_iterator working on @p __x.
   *
   *  This wrapper function helps in creating insert_iterator instances.
   *  Typing the name of the %iterator requires knowing the precise full
   *  type of the container, which can be tedious and impedes generic
   *  programming.  Using this function lets you take advantage of automatic
   *  template parameter deduction, making the compiler match the correct
   *  types for you.
  */
  template<typename _Container, typename _Iterator>
    inline insert_iterator<_Container>
    inserter(_Container& __x, _Iterator __i)
    {
      return insert_iterator<_Container>(__x,
					 typename _Container::iterator(__i));
    }


// ---------------------------------------------------------------------------
// 3c. move_iterator / make_move_iterator（GCC: bits/stl_iterator.h, C++11 分支）
// ---------------------------------------------------------------------------
  template<typename _Iterator>
    class move_iterator
    {
    protected:
      _Iterator _M_current;

      typedef iterator_traits<_Iterator>		__traits_type;
      typedef typename __traits_type::reference		__base_ref;

    public:
      typedef _Iterator					iterator_type;
      typedef typename __traits_type::iterator_category iterator_category;
      typedef typename __traits_type::value_type  	value_type;
      typedef typename __traits_type::difference_type	difference_type;
      // NB: DR 680.
      typedef _Iterator					pointer;
      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 2106. move_iterator wrapping iterators returning prvalues
      // C++14 的 reference 以**底层迭代器 reference** 为判据：
      //   conditional<is_reference<__base_ref>,
      //               remove_reference<__base_ref>::type&&, __base_ref>
      // C++98 词汇替换见 iterator_detail::__move_iterator_ref_of（类类型 →
      // tag<value_type>；非类类型 → value_type；代理引用 → 代理原样）。
      typedef typename iterator_detail::__move_iterator_ref_of<__base_ref>::type
							reference;

      move_iterator()
      : _M_current() { }

      explicit
      move_iterator(iterator_type __i)
      : _M_current(__i) { }

      template<typename _Iter>
	move_iterator(const move_iterator<_Iter>& __i)
	: _M_current(__i.base()) { }

      iterator_type
      base() const
      { return _M_current; }

      reference
      operator*() const
      { return static_cast<reference>(*_M_current); }

      pointer
      operator->() const
      { return _M_current; }

      move_iterator&
      operator++()
      {
	++_M_current;
	return *this;
      }

      move_iterator
      operator++(int)
      {
	move_iterator __tmp = *this;
	++_M_current;
	return __tmp;
      }

      move_iterator&
      operator--()
      {
	--_M_current;
	return *this;
      }

      move_iterator
      operator--(int)
      {
	move_iterator __tmp = *this;
	--_M_current;
	return __tmp;
      }

      move_iterator
      operator+(difference_type __n) const
      { return move_iterator(_M_current + __n); }

      move_iterator&
      operator+=(difference_type __n)
      {
	_M_current += __n;
	return *this;
      }

      move_iterator
      operator-(difference_type __n) const
      { return move_iterator(_M_current - __n); }
    
      move_iterator&
      operator-=(difference_type __n)
      { 
	_M_current -= __n;
	return *this;
      }

      reference
      operator[](difference_type __n) const
      // C++14 为 std::move(_M_current[__n])，但代理迭代器（vector<bool>）的
      // _M_current[__n] 是代理 prvalue，C++98 的 cxx14::move(T&) 只接左值；
      // static_cast<reference> 与 operator* 同形：普通迭代器得 tag<T>/T，
      // 代理迭代器按值返回代理（仍可写穿透，见 BUG-ITERATOR-004）。
      { return static_cast<reference>(_M_current[__n]); }
    };

  // Note: See __normal_iterator operators note from Gaby to understand
  // why there are always 2 versions for most of the move_iterator
  // operators.
  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator==(const move_iterator<_IteratorL>& __x,
	       const move_iterator<_IteratorR>& __y)
    { return __x.base() == __y.base(); }

  template<typename _Iterator>
    inline bool
    operator==(const move_iterator<_Iterator>& __x,
	       const move_iterator<_Iterator>& __y)
    { return __x.base() == __y.base(); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator!=(const move_iterator<_IteratorL>& __x,
	       const move_iterator<_IteratorR>& __y)
    { return !(__x == __y); }

  template<typename _Iterator>
    inline bool
    operator!=(const move_iterator<_Iterator>& __x,
	       const move_iterator<_Iterator>& __y)
    { return !(__x == __y); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator<(const move_iterator<_IteratorL>& __x,
	      const move_iterator<_IteratorR>& __y)
    { return __x.base() < __y.base(); }

  template<typename _Iterator>
    inline bool
    operator<(const move_iterator<_Iterator>& __x,
	      const move_iterator<_Iterator>& __y)
    { return __x.base() < __y.base(); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator<=(const move_iterator<_IteratorL>& __x,
	       const move_iterator<_IteratorR>& __y)
    { return !(__y < __x); }

  template<typename _Iterator>
    inline bool
    operator<=(const move_iterator<_Iterator>& __x,
	       const move_iterator<_Iterator>& __y)
    { return !(__y < __x); }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator>(const move_iterator<_IteratorL>& __x,
	      const move_iterator<_IteratorR>& __y)
    { return __y < __x; }

  template<typename _Iterator>
    inline bool
    operator>(const move_iterator<_Iterator>& __x,
	      const move_iterator<_Iterator>& __y)
    { return __y < __x; }

  template<typename _IteratorL, typename _IteratorR>
    inline bool
    operator>=(const move_iterator<_IteratorL>& __x,
	       const move_iterator<_IteratorR>& __y)
    { return !(__x < __y); }

  template<typename _Iterator>
    inline bool
    operator>=(const move_iterator<_Iterator>& __x,
	       const move_iterator<_Iterator>& __y)
    { return !(__x < __y); }

  // DR 685. C++98 词汇替换：返回类型用 move_iterator 的 difference_type。
  template<typename _IteratorL, typename _IteratorR>
    inline typename move_iterator<_IteratorL>::difference_type
    operator-(const move_iterator<_IteratorL>& __x,
	      const move_iterator<_IteratorR>& __y)
    { return __x.base() - __y.base(); }

  template<typename _Iterator>
    inline typename move_iterator<_Iterator>::difference_type
    operator-(const move_iterator<_Iterator>& __x,
	      const move_iterator<_Iterator>& __y)
    { return __x.base() - __y.base(); }

  template<typename _Iterator>
    inline move_iterator<_Iterator>
    operator+(typename move_iterator<_Iterator>::difference_type __n,
	      const move_iterator<_Iterator>& __x)
    { return __x + __n; }

  template<typename _Iterator>
    inline move_iterator<_Iterator>
    make_move_iterator(_Iterator __i)
    { return move_iterator<_Iterator>(__i); }


// ---------------------------------------------------------------------------
// 4. 流迭代器（GCC: bits/stream_iterator.h / bits/streambuf_iterator.h）
// ---------------------------------------------------------------------------
  /// Provides input iterator semantics for streams.
  template<typename _Tp, typename _CharT = char,
           typename _Traits = ::std::char_traits<_CharT>, typename _Dist = ::std::ptrdiff_t>
    class istream_iterator
    {
    public:
      // D 类 `std::iterator` 基类不提供：输入迭代器五件套直接声明。
      typedef input_iterator_tag                      iterator_category;
      typedef _Tp                                     value_type;
      typedef _Dist                                   difference_type;
      typedef const _Tp*                              pointer;
      typedef const _Tp&                              reference;
      typedef _CharT                         char_type;
      typedef _Traits                        traits_type;
      typedef ::std::basic_istream<_CharT, _Traits> istream_type;

    private:
      istream_type*	_M_stream;
      _Tp		_M_value;
      bool		_M_ok;

    public:
      ///  Construct end of input stream iterator.
       istream_iterator()
      : _M_stream(0), _M_value(), _M_ok(false) {}

      ///  Construct start of input stream iterator.
      istream_iterator(istream_type& __s)
      : _M_stream(&__s), _M_value()
      { _M_read(); }

      istream_iterator(const istream_iterator& __obj)
      : _M_stream(__obj._M_stream), _M_value(__obj._M_value),
        _M_ok(__obj._M_ok)
      { }

      const _Tp&
      operator*() const
      {
	;
	return _M_value;
      }

      const _Tp*
      // DR 2188：同 reverse_iterator::operator->，绕过用户重载的 operator&。
      operator->() const { return iterator_detail::__addressof(operator*()); }

      istream_iterator&
      operator++()
      {
	;
	_M_read();
	return *this;
      }

      istream_iterator
      operator++(int)
      {
	;
	istream_iterator __tmp = *this;
	_M_read();
	return __tmp;
      }

      bool
      _M_equal(const istream_iterator& __x) const
      { return (_M_ok == __x._M_ok) && (!_M_ok || _M_stream == __x._M_stream); }

    private:
      void
      _M_read()
      {
	_M_ok = (_M_stream && *_M_stream) ? true : false;
	if (_M_ok)
	  {
	    *_M_stream >> _M_value;
	    _M_ok = *_M_stream ? true : false;
	  }
      }
    };

  ///  Return true if x and y are both end or not end, or x and y are the same.
  template<typename _Tp, typename _CharT, typename _Traits, typename _Dist>
    inline bool
    operator==(const istream_iterator<_Tp, _CharT, _Traits, _Dist>& __x,
	       const istream_iterator<_Tp, _CharT, _Traits, _Dist>& __y)
    { return __x._M_equal(__y); }

  ///  Return false if x and y are both end or not end, or x and y are the same.
  template <class _Tp, class _CharT, class _Traits, class _Dist>
    inline bool
    operator!=(const istream_iterator<_Tp, _CharT, _Traits, _Dist>& __x,
	       const istream_iterator<_Tp, _CharT, _Traits, _Dist>& __y)
    { return !__x._M_equal(__y); }

  /**
   *  @brief  Provides output iterator semantics for streams.
   *
   *  This class provides an iterator to write to an ostream.  The type Tp is
   *  the only type written by this iterator and there must be an
   *  operator<<(Tp) defined.
   *
   *  @tparam  _Tp  The type to write to the ostream.
   *  @tparam  _CharT  The ostream char_type.
   *  @tparam  _Traits  The ostream char_traits.
  */
  template<typename _Tp, typename _CharT = char,
           typename _Traits = ::std::char_traits<_CharT> >
    class ostream_iterator
    {
    public:
      // D 类 `std::iterator` 基类不提供：输出迭代器五件套直接声明。
      typedef output_iterator_tag                    iterator_category;
      typedef void                                   value_type;
      typedef void                                   difference_type;
      typedef void                                   pointer;
      typedef void                                   reference;
      //@{
      /// Public typedef
      typedef _CharT                         char_type;
      typedef _Traits                        traits_type;
      typedef ::std::basic_ostream<_CharT, _Traits> ostream_type;
      //@}

    private:
      ostream_type*	_M_stream;
      const _CharT*	_M_string;

    public:
      /// Construct from an ostream.
      ostream_iterator(ostream_type& __s) : _M_stream(&__s), _M_string(0) {}

      /**
       *  Construct from an ostream.
       *
       *  The delimiter string @a c is written to the stream after every Tp
       *  written to the stream.  The delimiter is not copied, and thus must
       *  not be destroyed while this iterator is in use.
       *
       *  @param  __s  Underlying ostream to write to.
       *  @param  __c  CharT delimiter string to insert.
      */
      ostream_iterator(ostream_type& __s, const _CharT* __c)
      : _M_stream(&__s), _M_string(__c)  { }

      /// Copy constructor.
      ostream_iterator(const ostream_iterator& __obj)
      : _M_stream(__obj._M_stream), _M_string(__obj._M_string)  { }

      /// Writes @a value to underlying ostream using operator<<.  If
      /// constructed with delimiter string, writes delimiter to ostream.
      ostream_iterator&
      operator=(const _Tp& __value)
      {
	;
	*_M_stream << __value;
	if (_M_string) *_M_stream << _M_string;
	return *this;
      }

      ostream_iterator&
      operator*()
      { return *this; }

      ostream_iterator&
      operator++()
      { return *this; }

      ostream_iterator&
      operator++(int)
      { return *this; }
    };


  /// Provides input iterator semantics for streambufs.
  template<typename _CharT, typename _Traits = ::std::char_traits<_CharT> >
    class istreambuf_iterator
    {
    public:
      // D 类 `std::iterator` 基类不提供：输入迭代器五件套直接声明
      // （参考类型保留 GCC 的 LWG 445 口径：_CharT 而非 _CharT&）。
      typedef input_iterator_tag                          iterator_category;
      typedef _CharT                                      value_type;
      typedef typename _Traits::off_type                  difference_type;
      typedef _CharT*                                     pointer;
      typedef _CharT                                      reference;
      // Types:
      //@{
      /// Public typedefs
      typedef _CharT					char_type;
      typedef _Traits					traits_type;
      typedef typename _Traits::int_type		int_type;
      typedef ::std::basic_streambuf<_CharT, _Traits>		streambuf_type;
      typedef ::std::basic_istream<_CharT, _Traits>		istream_type;
      //@}

    private:
      // 24.5.3 istreambuf_iterator
      // p 1
      // If the end of stream is reached (streambuf_type::sgetc()
      // returns traits_type::eof()), the iterator becomes equal to
      // the "end of stream" iterator value.
      // NB: This implementation assumes the "end of stream" value
      // is EOF, or -1.
      mutable streambuf_type*	_M_sbuf;
      mutable int_type		_M_c;

    public:
      ///  Construct end of input stream iterator.
       istreambuf_iterator() 
      : _M_sbuf(0), _M_c(traits_type::eof()) { }

      ///  Construct start of input stream iterator.
      istreambuf_iterator(istream_type& __s) 
      : _M_sbuf(__s.rdbuf()), _M_c(traits_type::eof()) { }

      ///  Construct start of streambuf iterator.
      istreambuf_iterator(streambuf_type* __s) 
      : _M_sbuf(__s), _M_c(traits_type::eof()) { }

      ///  Return the current character pointed to by iterator.  This returns
      ///  streambuf.sgetc().  It cannot be assigned.  NB: The result of
      ///  operator*() on an end of stream is undefined.
      char_type
      operator*() const
      {
	// Dereferencing a past-the-end istreambuf_iterator is a
	// libstdc++ extension
	;
	return traits_type::to_char_type(_M_get());
      }

      /// Advance the iterator.  Calls streambuf.sbumpc().
      istreambuf_iterator&
      operator++()
      {
	;
	if (_M_sbuf)
	  {
	    _M_sbuf->sbumpc();
	    _M_c = traits_type::eof();
	  }
	return *this;
      }

      /// Advance the iterator.  Calls streambuf.sbumpc().
      istreambuf_iterator
      operator++(int)
      {
	;

	istreambuf_iterator __old = *this;
	if (_M_sbuf)
	  {
	    __old._M_c = _M_sbuf->sbumpc();
	    _M_c = traits_type::eof();
	  }
	return __old;
      }

      // _GLIBCXX_RESOLVE_LIB_DEFECTS
      // 110 istreambuf_iterator::equal not const
      // NB: there is also number 111 (NAD, Future) pending on this function.
      /// Return true both iterators are end or both are not end.
      bool
      equal(const istreambuf_iterator& __b) const
      { return _M_at_eof() == __b._M_at_eof(); }

    private:
      int_type
      _M_get() const
      {
	const int_type __eof = traits_type::eof();
	int_type __ret = __eof;
	if (_M_sbuf)
	  {
	    if (!traits_type::eq_int_type(_M_c, __eof))
	      __ret = _M_c;
	    else if (!traits_type::eq_int_type((__ret = _M_sbuf->sgetc()),
					       __eof))
	      _M_c = __ret;
	    else
	      _M_sbuf = 0;
	  }
	return __ret;
      }

      bool
      _M_at_eof() const
      {
	const int_type __eof = traits_type::eof();
	return traits_type::eq_int_type(_M_get(), __eof);
      }
    };


  template<typename _CharT, typename _Traits>
    inline bool
    operator==(const istreambuf_iterator<_CharT, _Traits>& __a,
	       const istreambuf_iterator<_CharT, _Traits>& __b)
    { return __a.equal(__b); }

  template<typename _CharT, typename _Traits>
    inline bool
    operator!=(const istreambuf_iterator<_CharT, _Traits>& __a,
	       const istreambuf_iterator<_CharT, _Traits>& __b)
    { return !__a.equal(__b); }


  /// Provides output iterator semantics for streambufs.
  template<typename _CharT, typename _Traits = ::std::char_traits<_CharT> >
    class ostreambuf_iterator
    {
    public:
      // D 类 `std::iterator` 基类不提供：输出迭代器五件套直接声明。
      typedef output_iterator_tag                         iterator_category;
      typedef void                                        value_type;
      typedef void                                        difference_type;
      typedef void                                        pointer;
      typedef void                                        reference;
      // Types:
      //@{
      /// Public typedefs
      typedef _CharT                           char_type;
      typedef _Traits                          traits_type;
      typedef ::std::basic_streambuf<_CharT, _Traits> streambuf_type;
      typedef ::std::basic_ostream<_CharT, _Traits>   ostream_type;
      //@}

    private:
      streambuf_type*	_M_sbuf;
      bool		_M_failed;

    public:
      ///  Construct output iterator from ostream.
      ostreambuf_iterator(ostream_type& __s) 
      : _M_sbuf(__s.rdbuf()), _M_failed(!_M_sbuf) { }

      ///  Construct output iterator from streambuf.
      ostreambuf_iterator(streambuf_type* __s) 
      : _M_sbuf(__s), _M_failed(!_M_sbuf) { }

      ///  Write character to streambuf.  Calls streambuf.sputc().
      ostreambuf_iterator&
      operator=(_CharT __c)
      {
	if (!_M_failed &&
	    _Traits::eq_int_type(_M_sbuf->sputc(__c), _Traits::eof()))
	  _M_failed = true;
	return *this;
      }

      /// Return *this.
      ostreambuf_iterator&
      operator*()
      { return *this; }

      /// Return *this.
      ostreambuf_iterator&
      operator++(int)
      { return *this; }

      /// Return *this.
      ostreambuf_iterator&
      operator++()
      { return *this; }

      /// Return true if previous operator=() failed.
      bool
      failed() const 
      { return _M_failed; }

      ostreambuf_iterator&
      _M_put(const _CharT* __ws, ::std::streamsize __len)
      {
	if (!_M_failed && this->_M_sbuf->sputn(__ws, __len) != __len)
	  _M_failed = true;
	return *this;
      }
    };


  // ---------------------------------------------------------------------------
  // 4. 范围访问自由函数（GCC: bits/range_access.h 的 C++14 分支）
  //
  // 提供 begin/end/cbegin/cend/rbegin/rend/crbegin/crend（容器 + 内建数组）。
  // 另按参考实现提供宿主 std::valarray 的 begin/end/cbegin/cend 互操作重载
  // （GCC 6.4 在 range_access.h 的 C++14 分支前置声明 valarray 的 begin/end，
  //  定义在 <valarray>：_Tp* / const _Tp*；rbegin/rend 参考实现同样没有
  //  valarray 重载，故不补）。
  // C 类（不提供，走向负向测试）：
  //   - GCC 6.4 同文件的 C++17 分支 size/empty/data 属 C++17 设施，超出
  //     C++14 目标范围（docs/cxx14兼容说明.md §13 “C++17 及以后一律排除”），
  //     本库不实现 —— 负向测试 neg_iterator_nonmember_size/empty/data.cpp
  //     证明 `cxx14::size/empty/data` 不存在；
  //   - initializer_list 重载不实现（本库无 initializer_list）。
  //
  // task-76（v8.3.1，消费方言）：C++11+ 消费者（`CXX14_LANG_VERSION >= 201103L`）
  // 编译本头时，容器泛型 begin/end/cbegin/cend/rbegin/rend/crbegin/crend 用
  // trailing-return `decltype(...)` 推导返回类型，与 std 的 [iterator.range]
  // 语义一致——接受任何提供对应成员函数的 range（不要求嵌套 iterator /
  // const_iterator / reverse_iterator typedef）。C++98 分支逐字保持原实现
  // （centos6 gcc4.4.7 / clang3.4.2 等 C++98 编译器不解析本分支）；
  // 数组与 valarray 特化两种模式共用、行为不变。
  // ---------------------------------------------------------------------------

  /**
   *  @brief  Return an iterator pointing to the first element of
   *          the container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    begin(_Container& __cont) -> decltype(__cont.begin())
    { return __cont.begin(); }
#else
  template<typename _Container>
    inline typename _Container::iterator
    begin(_Container& __cont)
    { return __cont.begin(); }
#endif

  /**
   *  @brief  Return an iterator pointing to the first element of
   *          the const container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    begin(const _Container& __cont) -> decltype(__cont.begin())
    { return __cont.begin(); }
#else
  template<typename _Container>
    inline typename _Container::const_iterator
    begin(const _Container& __cont)
    { return __cont.begin(); }
#endif

  /**
   *  @brief  Return an iterator pointing to the first element of the array.
   *  @param  __arr  Array.
   */
  template<typename _Tp, ::std::size_t _Nm>
    inline _Tp*
    begin(_Tp (&__arr)[_Nm])
    { return __arr; }

  /**
   *  @brief  Return an iterator pointing to one past the last element
   *          of the container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    end(_Container& __cont) -> decltype(__cont.end())
    { return __cont.end(); }
#else
  template<typename _Container>
    inline typename _Container::iterator
    end(_Container& __cont)
    { return __cont.end(); }
#endif

  /**
   *  @brief  Return an iterator pointing to one past the last element
   *          of the const container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    end(const _Container& __cont) -> decltype(__cont.end())
    { return __cont.end(); }
#else
  template<typename _Container>
    inline typename _Container::const_iterator
    end(const _Container& __cont)
    { return __cont.end(); }
#endif

  /**
   *  @brief  Return an iterator pointing to one past the last element
   *          of the array.
   *  @param  __arr  Array.
   */
  template<typename _Tp, ::std::size_t _Nm>
    inline _Tp*
    end(_Tp (&__arr)[_Nm])
    { return __arr + _Nm; }

  /**
   *  @brief  Return an iterator pointing to the first element of
   *          the const container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    cbegin(const _Container& __cont) -> decltype(cxx14::begin(__cont))
    { return cxx14::begin(__cont); }
#else
  template<typename _Container>
    inline typename _Container::const_iterator
    cbegin(const _Container& __cont)
    { return __cont.begin(); }
#endif

  template<typename _Tp, ::std::size_t _Nm>
    inline const _Tp*
    cbegin(const _Tp (&__arr)[_Nm])
    { return __arr; }

  /**
   *  @brief  Return an iterator pointing to one past the last element
   *          of the const container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    cend(const _Container& __cont) -> decltype(cxx14::end(__cont))
    { return cxx14::end(__cont); }
#else
  template<typename _Container>
    inline typename _Container::const_iterator
    cend(const _Container& __cont)
    { return __cont.end(); }
#endif

  template<typename _Tp, ::std::size_t _Nm>
    inline const _Tp*
    cend(const _Tp (&__arr)[_Nm])
    { return __arr + _Nm; }

  // ---------------------------------------------------------------------------
  // 宿主 std::valarray 的 range access（GCC: bits/range_access.h C++14 分支的
  // valarray begin/end 声明 + <valarray> 中的定义）。
  //
  // GCC 侧只有前置声明：C++14 的 cbegin/cend 是 `decltype(begin(__cont))`
  // trailing-return 泛型，实例化时经 begin/end 取得 valarray 的 _Tp*；本移植的
  // cbegin/cend 是 `typename _Container::const_iterator` 直接实现（无法在
  // C++98 表达 trailing-return），对 valarray 会替换失败，因此这里按参考实现
  // 语义同时给出 begin/end/cbegin/cend 四个重载（rbegin/rend 参考实现没有，
  // 不补）。取址用 addressof，绕过元素的用户重载 operator&（同 DR 2188 口径）；
  // 空 valarray 与 libstdc++ 的 begin/end 实现一样不再单独设防（同 UB 面）。
  // ---------------------------------------------------------------------------
  template<typename _Tp>
    inline _Tp*
    begin(::std::valarray<_Tp>& __va)
    { return ::cxx14::addressof(__va[0]); }

  template<typename _Tp>
    inline const _Tp*
    begin(const ::std::valarray<_Tp>& __va)
    { return ::cxx14::addressof(__va[0]); }

  template<typename _Tp>
    inline _Tp*
    end(::std::valarray<_Tp>& __va)
    { return ::cxx14::addressof(__va[0]) + __va.size(); }

  template<typename _Tp>
    inline const _Tp*
    end(const ::std::valarray<_Tp>& __va)
    { return ::cxx14::addressof(__va[0]) + __va.size(); }

  template<typename _Tp>
    inline const _Tp*
    cbegin(const ::std::valarray<_Tp>& __va)
    { return cxx14::begin(__va); }

  template<typename _Tp>
    inline const _Tp*
    cend(const ::std::valarray<_Tp>& __va)
    { return cxx14::end(__va); }

  /**
   *  @brief  Return a reverse iterator pointing to the last element of
   *          the container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    rbegin(_Container& __cont) -> decltype(__cont.rbegin())
    { return __cont.rbegin(); }
#else
  template<typename _Container>
    inline typename _Container::reverse_iterator
    rbegin(_Container& __cont)
    { return __cont.rbegin(); }
#endif

  /**
   *  @brief  Return a reverse iterator pointing to the last element of
   *          the const container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    rbegin(const _Container& __cont) -> decltype(__cont.rbegin())
    { return __cont.rbegin(); }
#else
  template<typename _Container>
    inline typename _Container::const_reverse_iterator
    rbegin(const _Container& __cont)
    { return __cont.rbegin(); }
#endif

  /**
   *  @brief  Return a reverse iterator pointing to the last element of
   *          the array.
   *  @param  __arr  Array.
   */
  template<typename _Tp, ::std::size_t _Nm>
    inline reverse_iterator<_Tp*>
    rbegin(_Tp (&__arr)[_Nm])
    { return reverse_iterator<_Tp*>(__arr + _Nm); }

  /**
   *  @brief  Return a reverse iterator pointing one past the first element of
   *          the container.
   *  @param  __cont  Container.
   */
#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    rend(_Container& __cont) -> decltype(__cont.rend())
    { return __cont.rend(); }
#else
  template<typename _Container>
    inline typename _Container::reverse_iterator
    rend(_Container& __cont)
    { return __cont.rend(); }
#endif

#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    rend(const _Container& __cont) -> decltype(__cont.rend())
    { return __cont.rend(); }
#else
  template<typename _Container>
    inline typename _Container::const_reverse_iterator
    rend(const _Container& __cont)
    { return __cont.rend(); }
#endif

  /**
   *  @brief  Return a reverse iterator pointing one past the first element of
   *          the array.
   *  @param  __arr  Array.
   */
  template<typename _Tp, ::std::size_t _Nm>
    inline reverse_iterator<_Tp*>
    rend(_Tp (&__arr)[_Nm])
    { return reverse_iterator<_Tp*>(__arr); }

#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    crbegin(const _Container& __cont) -> decltype(cxx14::rbegin(__cont))
    { return cxx14::rbegin(__cont); }
#else
  template<typename _Container>
    inline typename _Container::const_reverse_iterator
    crbegin(const _Container& __cont)
    { return __cont.rbegin(); }
#endif

  template<typename _Tp, ::std::size_t _Nm>
    inline reverse_iterator<const _Tp*>
    crbegin(const _Tp (&__arr)[_Nm])
    { return reverse_iterator<const _Tp*>(__arr + _Nm); }

#if CXX14_LANG_VERSION >= 201103L
  template<typename _Container>
    inline auto
    crend(const _Container& __cont) -> decltype(cxx14::rend(__cont))
    { return cxx14::rend(__cont); }
#else
  template<typename _Container>
    inline typename _Container::const_reverse_iterator
    crend(const _Container& __cont)
    { return __cont.rend(); }
#endif

  template<typename _Tp, ::std::size_t _Nm>
    inline reverse_iterator<const _Tp*>
    crend(const _Tp (&__arr)[_Nm])
    { return reverse_iterator<const _Tp*>(__arr); }

  // [C 类删除] GCC 6.4 bits/range_access.h 的 C++17 分支 size/empty/data
  // 非成员函数不实现（C++17 设施；见本节头部注释与负向测试）。

} // namespace cxx14

#endif // CXX14_ITERATOR_ITERATOR_HPP
