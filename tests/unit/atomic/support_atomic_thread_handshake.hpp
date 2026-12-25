#ifndef CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_THREAD_HANDSHAKE_HPP
#define CXX14_TESTS_UNIT_ATOMIC_SUPPORT_ATOMIC_THREAD_HANDSHAKE_HPP

#include <cxx14/concurrency/concurrency.hpp>

namespace atomic_test_support
{

class start_gate
{
public:
  start_gate() : _M_mutex(), _M_condition(), _M_open(false) { }

  void wait()
  {
    cxx14::unique_lock<cxx14::mutex> lock(_M_mutex);
    while (!_M_open)
      _M_condition.wait(lock);
  }

  void release()
  {
    cxx14::unique_lock<cxx14::mutex> lock(_M_mutex);
    _M_open = true;
    _M_condition.notify_all();
  }

private:
  start_gate(const start_gate &);
  start_gate &operator=(const start_gate &);

  cxx14::mutex _M_mutex;
  cxx14::condition_variable _M_condition;
  bool _M_open;
};

class completion_flag
{
public:
  completion_flag() : _M_mutex(), _M_condition(), _M_done(false) { }

  void done()
  {
    cxx14::unique_lock<cxx14::mutex> lock(_M_mutex);
    _M_done = true;
    _M_condition.notify_all();
  }

  void wait_done()
  {
    cxx14::unique_lock<cxx14::mutex> lock(_M_mutex);
    while (!_M_done)
      _M_condition.wait(lock);
  }

private:
  completion_flag(const completion_flag &);
  completion_flag &operator=(const completion_flag &);

  cxx14::mutex _M_mutex;
  cxx14::condition_variable _M_condition;
  bool _M_done;
};

}

#endif
