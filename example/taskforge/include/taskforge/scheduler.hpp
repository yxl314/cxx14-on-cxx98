#ifndef TASKFORGE_SCHEDULER_HPP
#define TASKFORGE_SCHEDULER_HPP

#include "taskforge/thread_pool.hpp"

namespace taskforge {

struct TimerState {
  cxx14::atomic<cxx14::uint64_t> id;
  cxx14::atomic<bool> cancelled;

  TimerState() : id(0), cancelled(false) {}
};

class TimerHandle {
 public:
  TimerHandle() : state_(cxx14::make_shared<TimerState>()) {}

  void cancel() { state_->cancelled.store(true); }
  bool cancelled() const { return state_->cancelled.load(); }
  cxx14::uint64_t id() const { return state_->id.load(); }

 private:
  friend class Scheduler;
  cxx14::shared_ptr<TimerState> state_;
};

struct ScheduledItem {
  cxx14::chrono::steady_clock::time_point when;
  cxx14::uint64_t sequence;
  int priority;
  cxx14::shared_ptr<TimerState> state;
  cxx14::function<void()> work;

  ScheduledItem() : sequence(0), priority(kPriorityNormal) {}
};

struct ScheduledItemCompare {
  bool operator()(const ScheduledItem& lhs, const ScheduledItem& rhs) const {
    if (lhs.when != rhs.when) {
      return lhs.when > rhs.when;
    }
    return lhs.sequence > rhs.sequence;
  }
};

class Scheduler {
 public:
  explicit Scheduler(ThreadPool& pool);
  ~Scheduler();

  TimerHandle schedule_after(cxx14::chrono::milliseconds delay,
                             cxx14::function<void()> work,
                             int priority = kPriorityNormal);
  TimerHandle schedule_at(cxx14::chrono::steady_clock::time_point when,
                          cxx14::function<void()> work,
                          int priority = kPriorityNormal);

  void stop();
  size_t pending() const;

 private:
  Scheduler(const Scheduler&);
  Scheduler& operator=(const Scheduler&);

  void timer_loop();

  ThreadPool& pool_;
  mutable cxx14::mutex mutex_;
  cxx14::condition_variable condition_;
  cxx14::priority_queue<ScheduledItem, cxx14::vector<ScheduledItem>,
                        ScheduledItemCompare> queue_;
  cxx14::thread timer_;
  bool stopping_;
  cxx14::uint64_t sequence_;
};

}  // namespace taskforge

#endif  // TASKFORGE_SCHEDULER_HPP
