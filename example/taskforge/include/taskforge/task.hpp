#ifndef TASKFORGE_TASK_HPP
#define TASKFORGE_TASK_HPP

#include "taskforge/compat.hpp"

namespace taskforge {

typedef cxx14::uint64_t TaskId;

struct TaskState {
  cxx14::atomic<TaskId> id;
  cxx14::atomic<bool> cancelled;

  TaskState() : id(0), cancelled(false) {}
};

class TaskHandle {
 public:
  TaskHandle() : state_(cxx14::make_shared<TaskState>()) {}

  void cancel() { state_->cancelled.store(true); }
  bool cancelled() const { return state_->cancelled.load(); }
  TaskId id() const { return state_->id.load(); }
  const cxx14::shared_ptr<TaskState>& state() const { return state_; }

 private:
  friend class ThreadPool;
  cxx14::shared_ptr<TaskState> state_;
};

struct TaskStats {
  cxx14::uint64_t submitted;
  cxx14::uint64_t completed;
  cxx14::uint64_t cancelled;
  cxx14::uint64_t failed;
  cxx14::uint64_t rejected;
  size_t queued;
  size_t active;
  size_t workers;

  TaskStats()
      : submitted(0), completed(0), cancelled(0), failed(0), rejected(0),
        queued(0), active(0), workers(0) {}
};

class TaskRejected : public cxx14::system_error {
 public:
  explicit TaskRejected(const char* what)
      : cxx14::system_error(
            cxx14::make_error_code(cxx14::errc::resource_unavailable_try_again),
            what) {}
};

class TaskStopped : public cxx14::system_error {
 public:
  explicit TaskStopped(const char* what)
      : cxx14::system_error(
            cxx14::make_error_code(cxx14::errc::operation_canceled), what) {}
};

struct QueuedTask {
  int priority;
  cxx14::uint64_t sequence;
  cxx14::shared_ptr<TaskState> state;
  cxx14::function<void()> work;

  QueuedTask() : priority(0), sequence(0) {}
};

struct QueuedTaskCompare {
  bool operator()(const QueuedTask& lhs, const QueuedTask& rhs) const {
    if (lhs.priority != rhs.priority) {
      return lhs.priority < rhs.priority;
    }
    return lhs.sequence > rhs.sequence;
  }
};

}  // namespace taskforge

#endif  // TASKFORGE_TASK_HPP
