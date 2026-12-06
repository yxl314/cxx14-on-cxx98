#ifndef TASKFORGE_BOUNDED_QUEUE_HPP
#define TASKFORGE_BOUNDED_QUEUE_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

template <class T>
class BoundedQueue {
 public:
  explicit BoundedQueue(size_t capacity) : capacity_(capacity), closed_(false) {
    if (capacity_ == 0) {
      throw cxx14::invalid_argument("taskforge: BoundedQueue capacity must be > 0");
    }
  }

  bool push(T value) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    not_full_.wait(lock, NotFullPredicate(this));
    if (closed_) {
      return false;
    }
    queue_.push_back(value);
    not_empty_.notify_one();
    return true;
  }

  template <class Rep, class Period>
  bool push_for(T value,
                const cxx14::chrono::duration<Rep, Period>& timeout) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (!not_full_.wait_for(lock, timeout, NotFullPredicate(this))) {
      return false;
    }
    if (closed_) {
      return false;
    }
    queue_.push_back(value);
    not_empty_.notify_one();
    return true;
  }

  bool try_push(T value) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (closed_ || queue_.size() >= capacity_) {
      return false;
    }
    queue_.push_back(value);
    not_empty_.notify_one();
    return true;
  }

  bool pop(T& out) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    not_empty_.wait(lock, NotEmptyPredicate(this));
    if (queue_.empty()) {
      return false;
    }
    out = queue_.front();
    queue_.pop_front();
    not_full_.notify_one();
    return true;
  }

  template <class Rep, class Period>
  bool pop_for(T& out, const cxx14::chrono::duration<Rep, Period>& timeout) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (!not_empty_.wait_for(lock, timeout, NotEmptyPredicate(this))) {
      return false;
    }
    if (queue_.empty()) {
      return false;
    }
    out = queue_.front();
    queue_.pop_front();
    not_full_.notify_one();
    return true;
  }

  bool try_pop(T& out) {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (queue_.empty()) {
      return false;
    }
    out = queue_.front();
    queue_.pop_front();
    not_full_.notify_one();
    return true;
  }

  void close() {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    closed_ = true;
    not_empty_.notify_all();
    not_full_.notify_all();
  }

  bool closed() const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return closed_;
  }

  size_t size() const {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    return queue_.size();
  }

  size_t capacity() const { return capacity_; }

 private:
  BoundedQueue(const BoundedQueue&);
  BoundedQueue& operator=(const BoundedQueue&);

  struct NotFullPredicate {
    const BoundedQueue* self;
    typedef bool result_type;
    explicit NotFullPredicate(const BoundedQueue* s) : self(s) {}
    bool operator()() const {
      return self->closed_ || self->queue_.size() < self->capacity_;
    }
  };

  struct NotEmptyPredicate {
    const BoundedQueue* self;
    typedef bool result_type;
    explicit NotEmptyPredicate(const BoundedQueue* s) : self(s) {}
    bool operator()() const { return self->closed_ || !self->queue_.empty(); }
  };

  mutable cxx14::mutex mutex_;
  cxx14::condition_variable not_empty_;
  cxx14::condition_variable not_full_;
  cxx14::deque<T> queue_;
  size_t capacity_;
  bool closed_;
};

}  // namespace taskforge

#endif  // TASKFORGE_BOUNDED_QUEUE_HPP
