#include "taskforge/scheduler.hpp"

namespace taskforge {

namespace {

struct FunctionTask {
  cxx14::function<void()> work;
  typedef void result_type;
  explicit FunctionTask(cxx14::function<void()> w) : work(w) {}
  void operator()() const { work(); }
};

}  // namespace

Scheduler::Scheduler(ThreadPool& pool)
    : pool_(pool), stopping_(false), sequence_(0) {
  cxx14::thread timer(&Scheduler::timer_loop, this);
  timer_ = cxx14::move(timer);
}

Scheduler::~Scheduler() {
  try {
    stop();
  } catch (...) {
  }
}

TimerHandle Scheduler::schedule_after(cxx14::chrono::milliseconds delay,
                                       cxx14::function<void()> work,
                                       int priority) {
  return schedule_at(cxx14::chrono::steady_clock::now() + delay, work,
                     priority);
}

TimerHandle Scheduler::schedule_at(
    cxx14::chrono::steady_clock::time_point when,
    cxx14::function<void()> work, int priority) {
  TimerHandle handle;
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (stopping_) {
      throw TaskStopped("taskforge: schedule after stop");
    }
    ScheduledItem item;
    item.when = when;
    item.sequence = ++sequence_;
    item.priority = priority;
    item.state = handle.state_;
    item.work = work;
    handle.state_->id.store(item.sequence);
    queue_.push(item);
  }
  condition_.notify_all();
  return handle;
}

void Scheduler::timer_loop() {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  while (!stopping_) {
    if (queue_.empty()) {
      condition_.wait(lock);
      continue;
    }
    const cxx14::chrono::steady_clock::time_point next = queue_.top().when;
    const cxx14::chrono::steady_clock::time_point now =
        cxx14::chrono::steady_clock::now();
    if (now < next) {
      condition_.wait_until(lock, next);
      continue;
    }
    ScheduledItem item = queue_.top();
    queue_.pop();
    if (!item.state->cancelled.load()) {
      try {
        pool_.submit(item.priority, FunctionTask(item.work));
      } catch (...) {
      }
    }
  }
}

void Scheduler::stop() {
  {
    cxx14::unique_lock<cxx14::mutex> lock(mutex_);
    if (stopping_) {
      return;
    }
    stopping_ = true;
  }
  condition_.notify_all();
  if (timer_.joinable()) {
    timer_.join();
  }
}

size_t Scheduler::pending() const {
  cxx14::unique_lock<cxx14::mutex> lock(mutex_);
  return queue_.size();
}

}  // namespace taskforge
