/* concurrency 测试公用握手工具（纯 C++98，只依赖模块公开头）。
 * 并发用例一律用 mutex + condition_variable 握手，禁止 sleep 猜时序。 */
#ifndef CXX14_TESTS_CONCURRENCY_HELPERS_HPP
#define CXX14_TESTS_CONCURRENCY_HELPERS_HPP 1

#include <cxx14/concurrency/concurrency.hpp>

namespace cxx14_test
{

/* 布尔门闩：wait() 阻塞到 set()；用 mutex+cv 实现，无 sleep。 */
class Latch
{
public:
  Latch() : _M_open(false) { }

  void set()
  {
    cxx14::unique_lock<cxx14::mutex> __lk(_M_mutex);
    _M_open = true;
    _M_cv.notify_all();
  }

  void wait()
  {
    cxx14::unique_lock<cxx14::mutex> __lk(_M_mutex);
    while (!_M_open)
      _M_cv.wait(__lk);
  }

  bool is_open()
  {
    cxx14::unique_lock<cxx14::mutex> __lk(_M_mutex);
    return _M_open;
  }

private:
  Latch(const Latch &);
  Latch &operator=(const Latch &);

  cxx14::mutex _M_mutex;
  cxx14::condition_variable _M_cv;
  bool _M_open;
};

/* 引用一个 bool 的谓词（把栈上 flag 传给 wait 的 predicate 重载）。 */
struct PredicateRef
{
  bool *p;
  explicit PredicateRef(bool &__b) : p(&__b) { }
  bool operator()() const { return *p; }
};

/* 多线程起跑栅栏：所有参与者到齐后一起放行（避免创建顺序造成的伪时序）。 */
class Barrier
{
public:
  explicit Barrier(int __n) : _M_n(__n), _M_count(0) { }

  void arrive_and_wait()
  {
    cxx14::unique_lock<cxx14::mutex> __lk(_M_mutex);
    ++_M_count;
    if (_M_count == _M_n)
      _M_cv.notify_all();
    else
      while (_M_count < _M_n)
        _M_cv.wait(__lk);
  }

private:
  Barrier(const Barrier &);
  Barrier &operator=(const Barrier &);

  cxx14::mutex _M_mutex;
  cxx14::condition_variable _M_cv;
  int _M_n;
  int _M_count;
};

} // namespace cxx14_test

#endif
