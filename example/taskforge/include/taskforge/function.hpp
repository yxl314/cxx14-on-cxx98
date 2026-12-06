#ifndef TASKFORGE_FUNCTION_HPP
#define TASKFORGE_FUNCTION_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

// cxx14_on_cxx98 的 cxx14::function 使用 C++98 weak result_type：C++14
// lambda 没有 result_type，不能直接塞进 taskforge::Function。这个适配层把
// 任意可调用体包成带 result_type 的 functor，再交给 taskforge::Function。
template <class Signature>
class Function;

template <class R, class... Args>
class Function<R(Args...)> {
 public:
  Function() {}

  template <class F>
  Function(F callable)
      : impl_(make_wrapper(callable)) {}

  Function(const Function& other) : impl_(other.impl_) {}
  Function& operator=(const Function& other) {
    impl_ = other.impl_;
    return *this;
  }

  R operator()(Args... args) const { return impl_(args...); }
  explicit operator bool() const { return static_cast<bool>(impl_); }

 private:
  template <class F>
  struct Wrapper {
    mutable F callable_;
    typedef R result_type;

    explicit Wrapper(F callable) : callable_(callable) {}
    R operator()(Args... args) const { return callable_(args...); }
  };

  template <class F>
  static cxx14::function<R(Args...)> make_wrapper(F callable) {
    return cxx14::function<R(Args...)>(Wrapper<F>(callable));
  }

  cxx14::function<R(Args...)> impl_;
};

}  // namespace taskforge

#endif  // TASKFORGE_FUNCTION_HPP
