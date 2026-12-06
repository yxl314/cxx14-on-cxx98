#include "taskforge/thread_pool.hpp"

namespace taskforge {

ThreadPool::ThreadPool(size_t workers, size_t capacity)
    : stopping_(false), capacity_(capacity), active_(0), sequence_(0),
      submitted_(0), completed_(0), cancelled_(0), failed_(0), rejected_(0) {
  if (workers == 0) {
    workers = 1;
  }
  workers_.reserve(workers);
  for (size_t i = 0; i < workers; ++i) {
    workers_.emplace_back(&ThreadPool::worker_loop, this);
  }
}

ThreadPool::~ThreadPool() {
  try {
    stop();
  } catch (...) {
  }
}

void ThreadPool::worker_loop() {
  for (;;) {
    QueuedTask item;
    {
      cxx14::unique_lock<cxx14::mutex> lock(mutex_);
      condition_.wait(lock, StoppingOrNotEmpty(this));
      if (queue_.empty()) {
        if (stopping_) {
          return;
        }
        continue;
      }
      item = queue_.top();
      queue_.pop();
      ++active_;
    }

    if (item.state->cancelled.load()) {
      cancelled_.fetch_add(1);
    } else {
      try {
        item.work();
      } catch (...) {
        failed_.fetch_add(1);
      }
      completed_.fetch_add(1);
    }

    {
      cxx14::unique_lock<cxx14::mutex> lock(mutex_);
      --active_;
    }
    idle_condition_.notify_all();
  }
}

void ThreadPool::stop() {
  cxx14::vector<cxx14::thread> to_join;
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (stopping_) {
      return;
    }
    stopping_ = true;
    to_join.swap(workers_);
  }
  condition_.notify_all();
  for (size_t i = 0; i < to_join.size(); ++i) {
    if (to_join[i].joinable()) {
      to_join[i].join();
    }
  }
}

void ThreadPool::wait_idle() {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  idle_condition_.wait(lock, IdlePredicate(this));
}

size_t ThreadPool::queue_depth() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  return queue_.size();
}

TaskStats ThreadPool::stats() const {
  TaskStats result;
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    result.queued = queue_.size();
    result.active = active_;
    result.workers = workers_.size();
  }
  result.submitted = submitted_.load();
  result.completed = completed_.load();
  result.cancelled = cancelled_.load();
  result.failed = failed_.load();
  result.rejected = rejected_.load();
  return result;
}

}  // namespace taskforge
